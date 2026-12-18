// fk_host.cpp - fake-08 host for the FunKey S: one PICO-8 game per OPK.
//
//   screen   240x240 RGB565. SMOOTH (default): 128 -> 240 with soft pixel edges, so no column is
//            thinner than its neighbours. SHARP: plain nearest pixels. R switches, L shows FPS/CPU.
//   buttons  A = O (z), B = X (x), Y = O, X = X, d-pad, START = pause menu, MENU = quit
//   saves    cartdata in /mnt/FunKey/.fkp8/cdata (written within 2 s of dset and on exit)
//   lid      SIGUSR1 -> powerdown handle, save, Instant Play brings the game back on reopen
//   speed    when a frame runs late, the next _draw is skipped (as PICO-8 does), never two in a row
//
// Test hooks (PC and qemu): FK_FRAMES=n run n frames unthrottled, FK_KEYS="start+len:KEYS,..."
// (L R U D O X P=pause S=screen F=fps M=menu), FK_SHOTS=dir + FK_SHOT="f1,f2" or FK_SHOT_EVERY=n
// (PNG of the 240x240 screen), FK_WAV=file (sound rendered per frame, no sound card),
// FK_PROF=1 (time per frame), FK_SCREEN=smooth|sharp, FK_HOME (instead of /mnt/FunKey).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <errno.h>
#include <signal.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>

#include <string>
#include <vector>
#include <algorithm>

#include "../fake08/source/host.h"
#include "../fake08/source/hostVmShared.h"
#include "../fake08/source/logger.h"
#include "../fake08/source/filehelpers.h"
#include "lodepng.h"
#include "lua.h"

#include <SDL/SDL.h>
#include "font8x8_basic.h"

#define W 240
#define H 240
#define SAMPLERATE 22050

// ---------------------------------------------------------------- state
static SDL_Surface *screen;
static Audio *g_audio;
static bool audio_open;
static uint16_t mapped[144];          // PICO-8 palette (0-15, 128-143) in RGB565
static uint16_t src565[128 * 128];    // the PICO-8 screen after draw mode and palette
static uint16_t hrows[128][W];        // SMOOTH: each source row stretched to 240
static uint8_t x0s[W], xws[W], y0s[H], yws[H];   // SMOOTH tables: source pixel, weight of the next (0..32)
static uint8_t sharpx[W], sharpy[H];          // SHARP tables
static uint16_t modemap[128 * 128];   // draw modes other than 0: source offset for each pixel
static int modemap_for = -1;

static int screen_mode;               // 0 SMOOTH, 1 SHARP
static bool show_fps;
static int overlay_frames;            // frames left to show the screen-mode label
static char overlay_text[32];

static volatile sig_atomic_t lid_closed;
static bool lid_handled;
static bool quit_requested;
static bool test_mode;                // FK_FRAMES: no waiting, no skipping
static long max_frames, frame_no;

// timing
static double next_deadline_us, frame_us = 1e6 / 60.0;
static bool late, skip_request, last_skipped, skip_called;
static double t_step0, step_sum, draw_sum, step_max, audio_sum; static long step_n, draws, skipped;
static std::vector<float> step_hist;
static double fps_t0; static int fps_draws, fps_steps; static double fps_step_sum;
static int fps_shown = 0, cpu_shown = 0;

// presented-frame check
static uint32_t last_sum = 0xffffffff; static bool force_present = true;

// input script
struct KeyEv { long start, len; uint8_t keys; bool screen, fps, menu, done; };
static std::vector<KeyEv> script;
static uint8_t prev_script_keys;

// shots / wav
static const char *shot_dir; static std::vector<long> shot_at; static long shot_every;
static FILE *wav; static long wav_samples; static double wav_acc;

static std::string g_home, g_settings_path;

static double now_us()
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1e6 + ts.tv_nsec / 1e3;
}

static void on_sigusr1(int) { lid_closed = 1; }

bool fk_lid_closed() { return lid_closed != 0; }

// ---------------------------------------------------------------- Lua hooks (registered by the patched vm.cpp)
int fk_lua_exit(lua_State *L) { (void)L; quit_requested = true; return 0; }

int fk_lua_skip(lua_State *L)
{
    bool s = skip_request && !last_skipped;
    skip_called = true;
    last_skipped = s;
    if (s) skipped++;
    lua_pushboolean(L, s);
    return 1;
}

// ---------------------------------------------------------------- settings
static void load_settings()
{
    std::string s = get_file_contents(g_settings_path);
    if (s.find("screen=sharp") != std::string::npos) screen_mode = 1;
    if (s.find("fps=1") != std::string::npos) show_fps = true;
    const char *e = getenv("FK_SCREEN");
    if (e) screen_mode = !strcmp(e, "sharp") ? 1 : 0;
}

static void save_settings()
{
    if (test_mode) return;
    FILE *f = fopen(g_settings_path.c_str(), "w");
    if (!f) return;
    fprintf(f, "screen=%s\nfps=%d\n", screen_mode ? "sharp" : "smooth", show_fps ? 1 : 0);
    fclose(f);
}

static void say(const char *t)
{
    snprintf(overlay_text, sizeof overlay_text, "%s", t);
    overlay_frames = 75;
    force_present = true;
}

// ---------------------------------------------------------------- scaling tables
static void make_tables()
{
    for (int d = 0; d < W; d++) {
        int i0 = d * 128 / W;                 // first source pixel under this screen pixel
        int b = (i0 + 1) * W;                 // its right edge, in 1/240 source pixels
        int end = (d + 1) * 128;
        int w = end <= b ? 0 : ((end - b) * 32 + 64) / 128;
        if (i0 >= 127) { i0 = 127; w = 0; }
        if (w >= 32) { i0++; w = 0; }
        x0s[d] = y0s[d] = (uint8_t)i0;
        xws[d] = yws[d] = (uint8_t)w;
        sharpx[d] = sharpy[d] = (uint8_t)((d * 256 + 128) / 480);   // centre of the pixel
    }
}

static inline uint16_t blend565(uint16_t a, uint16_t b, int w)
{
    uint32_t A = (a | ((uint32_t)a << 16)) & 0x07E0F81Fu;
    uint32_t B = (b | ((uint32_t)b << 16)) & 0x07E0F81Fu;
    uint32_t C = ((A * (uint32_t)(32 - w) + B * (uint32_t)w) >> 5) & 0x07E0F81Fu;
    return (uint16_t)(C | (C >> 16));
}

// where each pixel of the 128x128 picture comes from, for the screen modes of poke(0x5f2c, n)
static void make_modemap(int mode)
{
    for (int y = 0; y < 128; y++)
        for (int x = 0; x < 128; x++) {
            int sx = x, sy = y;
            switch (mode) {
            case 1: sx = x / 2; break;
            case 2: sy = y / 2; break;
            case 3: sx = x / 2; sy = y / 2; break;
            case 5: sx = x < 64 ? x : 127 - x; break;
            case 6: sy = y < 64 ? y : 127 - y; break;
            case 7: sx = x < 64 ? x : 127 - x; sy = y < 64 ? y : 127 - y; break;
            case 129: sx = 127 - x; break;
            case 130: sy = 127 - y; break;
            case 131: sx = 127 - x; sy = 127 - y; break;
            case 133: sx = y; sy = 127 - x; break;
            case 134: sx = 127 - x; sy = 127 - y; break;
            case 135: sx = 127 - y; sy = x; break;
            default: break;
            }
            modemap[y * 128 + x] = (uint16_t)(sy * 128 + sx);
        }
    modemap_for = mode;
}

// ---------------------------------------------------------------- overlay text (font8x8, 1x)
static void text(uint16_t *px, int pitch, int x, int y, const char *s, uint16_t fg)
{
    int n = (int)strlen(s);
    for (int yy = y - 2; yy < y + 10; yy++)
        for (int xx = x - 3; xx < x + n * 8 + 3; xx++)
            if (xx >= 0 && xx < W && yy >= 0 && yy < H) px[yy * pitch + xx] = 0;
    for (int i = 0; s[i]; i++) {
        unsigned char c = (unsigned char)s[i] & 127;
        for (int r = 0; r < 8; r++) {
            unsigned char bits = font8x8_basic[c][r];
            for (int k = 0; k < 8; k++)
                if (bits & (1 << k)) {
                    int xx = x + i * 8 + k, yy = y + r;
                    if (xx < W && yy < H) px[yy * pitch + xx] = fg;
                }
        }
    }
}

// ---------------------------------------------------------------- sound
static void audio_cb(void *ud, Uint8 *stream, int len)
{
    (void)ud;
    g_audio->FillMonoAudioBuffer(stream, 0, len / 2);
}

static void wav_header(FILE *f, long samples)
{
    uint32_t data = (uint32_t)samples * 2, riff = 36 + data, sr = SAMPLERATE, br = SAMPLERATE * 2;
    uint16_t pcm = 1, ch = 1, ba = 2, bits = 16; uint32_t fmt = 16;
    fseek(f, 0, SEEK_SET);
    fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    fwrite(&fmt, 4, 1, f); fwrite(&pcm, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&sr, 4, 1, f);
    fwrite(&br, 4, 1, f); fwrite(&ba, 2, 1, f); fwrite(&bits, 2, 1, f); fwrite("data", 1, 4, f);
    fwrite(&data, 4, 1, f);
}

// ---------------------------------------------------------------- Host
Host::Host(int windowWidth, int windowHeight)
{
    (void)windowWidth; (void)windowHeight;
    const char *home = getenv("FK_HOME");
#ifdef FUNKEY
    g_home = home ? home : "/mnt/FunKey";
#else
    g_home = home ? home : (std::string(getenv("HOME") ? getenv("HOME") : ".") + "");
#endif
    _logFilePrefix = g_home + "/.fkp8/";
    mkdir(g_home.c_str(), 0755);
    mkdir(_logFilePrefix.c_str(), 0755);
    mkdir((_logFilePrefix + "cdata").c_str(), 0755);
    g_settings_path = _logFilePrefix + "settings.txt";
    _cartDirectory = ".";
}

void Host::oneTimeSetup(Audio *audio)
{
    g_audio = audio;
    const char *e;
    if ((e = getenv("FK_FRAMES"))) { max_frames = atol(e); test_mode = max_frames > 0; }
    if ((e = getenv("FK_KEYS"))) {
        std::string s = e; size_t p = 0;
        while (p < s.size()) {
            size_t q = s.find(',', p); if (q == std::string::npos) q = s.size();
            std::string it = s.substr(p, q - p); p = q + 1;
            KeyEv k = {0, 1, 0, false, false, false, false};
            long a = 0, b = 1; char keys[32] = "";
            if (sscanf(it.c_str(), "%ld+%ld:%31s", &a, &b, keys) >= 2 || sscanf(it.c_str(), "%ld:%31s", &a, keys) == 2) {
                k.start = a; k.len = b < 1 ? 1 : b;
                for (char *c = keys; *c; c++) switch (*c) {
                    case 'L': k.keys |= P8_KEY_LEFT; break;  case 'R': k.keys |= P8_KEY_RIGHT; break;
                    case 'U': k.keys |= P8_KEY_UP; break;    case 'D': k.keys |= P8_KEY_DOWN; break;
                    case 'O': k.keys |= P8_KEY_O; break;     case 'X': k.keys |= P8_KEY_X; break;
                    case 'P': k.keys |= P8_KEY_PAUSE; break; case 'S': k.screen = true; break;
                    case 'F': k.fps = true; break;           case 'M': k.menu = true; break;
                }
                script.push_back(k);
            }
        }
    }
    shot_dir = getenv("FK_SHOTS");
    if ((e = getenv("FK_SHOT"))) { std::string s = e; size_t p = 0; while (p < s.size()) { shot_at.push_back(atol(s.c_str() + p)); size_t q = s.find(',', p); if (q == std::string::npos) break; p = q + 1; } }
    if ((e = getenv("FK_SHOT_EVERY"))) shot_every = atol(e);

    if (SDL_Init(SDL_INIT_VIDEO | (getenv("FK_WAV") ? 0 : SDL_INIT_AUDIO)) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        exit(1);
    }
    SDL_WM_SetCaption("fkp8", NULL);
    SDL_ShowCursor(SDL_DISABLE);
    screen = SDL_SetVideoMode(W, H, 16, SDL_SWSURFACE);
    if (!screen) { fprintf(stderr, "SDL_SetVideoMode: %s\n", SDL_GetError()); exit(1); }
    for (int i = 0; i < 144; i++)
        mapped[i] = (uint16_t)SDL_MapRGB(screen->format, _paletteColors[i].Red, _paletteColors[i].Green, _paletteColors[i].Blue);
    make_tables();
    load_settings();

    if ((e = getenv("FK_WAV"))) {
        wav = fopen(e, "wb");
        if (wav) wav_header(wav, 0);
    } else {
        SDL_AudioSpec want, have;
        memset(&want, 0, sizeof want);
        want.freq = SAMPLERATE; want.format = AUDIO_S16SYS; want.channels = 1;
        want.samples = 1024; want.callback = audio_cb;
        if (SDL_OpenAudio(&want, &have) == 0) { SDL_PauseAudio(0); audio_open = true; }
        else fprintf(stderr, "no sound: %s\n", SDL_GetError());
    }

    signal(SIGUSR1, on_sigusr1);
#ifdef FUNKEY
    if (!test_mode) {
        char cmd[64];
        snprintf(cmd, sizeof cmd, "pid record %d", (int)getpid());   // the lid's SIGUSR1 comes to us
        if (system(cmd)) { }
    }
#endif
    fps_t0 = now_us();
}

void Host::oneTimeCleanup()
{
    if (audio_open) { SDL_PauseAudio(1); SDL_CloseAudio(); audio_open = false; }
    if (wav) { wav_header(wav, wav_samples); fclose(wav); wav = NULL; }
    save_settings();
    if (getenv("FK_PROF") && step_n) {
        std::sort(step_hist.begin(), step_hist.end());
        fprintf(stdout, "frames %ld  step avg %.2f ms  p95 %.2f  max %.2f  | present avg %.2f ms (%ld presents)  | sound %.2f ms per 1/60 s  | skipped draws %ld\n",
                step_n, step_sum / step_n / 1000, step_hist[step_hist.size() * 95 / 100] / 1000, step_max / 1000,
                draws ? draw_sum / draws / 1000 : 0, draws, audio_sum / step_n / 1000, skipped);
    }
    SDL_Quit();
}

void Host::setTargetFps(int targetFps) { frame_us = 1e6 / (targetFps > 0 ? targetFps : 60); }

void Host::changeStretch() {}
void Host::forceStretch(StretchOption newStretch) { (void)newStretch; }

InputState_t Host::scanInput()
{
    uint8_t down = 0, held = 0;
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) quit_requested = true;
        if (ev.type != SDL_KEYDOWN) continue;
        switch (ev.key.keysym.sym) {
        // FunKey (fkgpiod) keys
        case SDLK_l: down |= P8_KEY_LEFT; break;   case SDLK_r: down |= P8_KEY_RIGHT; break;
        case SDLK_u: down |= P8_KEY_UP; break;     case SDLK_d: down |= P8_KEY_DOWN; break;
        case SDLK_a: case SDLK_y: down |= P8_KEY_O; break;
        case SDLK_b: case SDLK_x: down |= P8_KEY_X; break;
        case SDLK_s: down |= P8_KEY_PAUSE; break;
        case SDLK_n: screen_mode ^= 1; say(screen_mode ? "SHARP" : "SMOOTH"); save_settings(); break;   // R
        case SDLK_m: show_fps = !show_fps; force_present = true; save_settings(); break;                // L
        case SDLK_q: quit_requested = true; break;                                                       // MENU
        // a PC keyboard (PICO-8's own keys)
        case SDLK_LEFT: down |= P8_KEY_LEFT; break; case SDLK_RIGHT: down |= P8_KEY_RIGHT; break;
        case SDLK_UP: down |= P8_KEY_UP; break;     case SDLK_DOWN: down |= P8_KEY_DOWN; break;
        case SDLK_z: case SDLK_c: down |= P8_KEY_O; break;
        case SDLK_v: down |= P8_KEY_X; break;
        case SDLK_RETURN: case SDLK_p: down |= P8_KEY_PAUSE; break;
        case SDLK_ESCAPE: quit_requested = true; break;
        default: break;
        }
    }
    const Uint8 *k = SDL_GetKeyState(NULL);
    if (k[SDLK_l] || k[SDLK_LEFT]) held |= P8_KEY_LEFT;
    if (k[SDLK_r] || k[SDLK_RIGHT]) held |= P8_KEY_RIGHT;
    if (k[SDLK_u] || k[SDLK_UP]) held |= P8_KEY_UP;
    if (k[SDLK_d] || k[SDLK_DOWN]) held |= P8_KEY_DOWN;
    if (k[SDLK_a] || k[SDLK_y] || k[SDLK_z] || k[SDLK_c]) held |= P8_KEY_O;
    if (k[SDLK_b] || k[SDLK_x] || k[SDLK_v]) held |= P8_KEY_X;
    if (k[SDLK_s] || k[SDLK_RETURN] || k[SDLK_p]) held |= P8_KEY_PAUSE;

    // scripted buttons (tests)
    uint8_t sk = 0;
    for (KeyEv &e : script)
        if (frame_no >= e.start && frame_no < e.start + e.len) {
            sk |= e.keys;
            if (!e.done) {
                e.done = true;
                if (e.screen) { screen_mode ^= 1; say(screen_mode ? "SHARP" : "SMOOTH"); }
                if (e.fps) { show_fps = !show_fps; force_present = true; }
                if (e.menu) quit_requested = true;
            }
        }
    held |= sk;
    down |= sk & ~prev_script_keys;
    prev_script_keys = sk;

    InputState_t st;
    st.KDown = down; st.KHeld = held;
    st.mouseX = 0; st.mouseY = 0; st.mouseBtnState = 0; st.KBdown = false; st.KBkey = "";
    return st;
}

bool Host::shouldQuit() { return quit_requested || lid_closed; }

bool Host::shouldRunMainLoop()
{
    if (lid_closed && !lid_handled) {
        lid_handled = true;
#ifdef FUNKEY
        if (system("powerdown handle")) { }   // within 0.1 s, or the FunKey switches off by itself
#endif
    }
    if (max_frames && frame_no >= max_frames) quit_requested = true;
    return !shouldQuit();
}

void Host::waitForTargetFps()
{
    double t = now_us();
    if (!test_mode) {
        if (next_deadline_us == 0) next_deadline_us = t;
        if (t < next_deadline_us) {
            double wait = next_deadline_us - t;
            if (wait > 1000) SDL_Delay((Uint32)((wait - 500) / 1000));
            while ((t = now_us()) < next_deadline_us) { }
            late = false;
        } else late = (t - next_deadline_us) > 2000;
        next_deadline_us += frame_us;
        if (t - next_deadline_us > 100000) next_deadline_us = t + frame_us;   // far behind: start again
        skip_request = late;
    }
    skip_called = false;
    t_step0 = now_us();
}

void Host::drawFrame(uint8_t *picoFb, uint8_t *screenPaletteMap, uint8_t drawMode)
{
    double t1 = now_us(), st = t1 - t_step0;
    step_sum += st; step_n++; if (st > step_max) step_max = st;
    if (getenv("FK_PROF")) step_hist.push_back((float)st);
    fps_steps++; fps_step_sum += st;
    frame_no++;

    // sound rendered with the frames (tests)
    if (wav) {
        double ta = now_us();
        wav_acc += SAMPLERATE / 60.0;
        int n = (int)wav_acc; wav_acc -= n;
        int16_t buf[1024];
        g_audio->FillMonoAudioBuffer(buf, 0, n);
        fwrite(buf, 2, n, wav); wav_samples += n;
        audio_sum += now_us() - ta;
    }

    // has anything changed since the last picture?
    uint32_t sum = 2166136261u;
    const uint32_t *w32 = (const uint32_t *)picoFb;
    for (int i = 0; i < 128 * 64 / 4; i++) sum = (sum ^ w32[i]) * 16777619u;
    for (int i = 0; i < 16; i++) sum = (sum ^ screenPaletteMap[i]) * 16777619u;
    sum = (sum ^ drawMode) * 16777619u;
    bool shot = shot_dir && ((shot_every && frame_no % shot_every == 0) ||
                             std::find(shot_at.begin(), shot_at.end(), frame_no) != shot_at.end());

    // FPS / CPU, once a second
    double tn = now_us();
    if (tn - fps_t0 >= 1e6 || (test_mode && fps_steps >= 60)) {
        double secs = test_mode ? fps_steps / 60.0 : (tn - fps_t0) / 1e6;
        int nf = (int)(fps_draws / secs + 0.5), nc = (int)(fps_step_sum / fps_steps / (1e6 / 60) * 100 + 0.5);
        if (show_fps && (nf != fps_shown || nc != cpu_shown)) force_present = true;
        fps_shown = nf; cpu_shown = nc;
        fps_t0 = tn; fps_draws = 0; fps_steps = 0; fps_step_sum = 0;
    }
    if (overlay_frames > 0 && --overlay_frames == 0) force_present = true;

    if (sum == last_sum && !force_present && !shot) return;
    last_sum = sum; force_present = false;
    fps_draws++;

    // 1. PICO-8 screen -> RGB565, through the screen palette and the draw mode
    uint16_t pal[16];
    for (int i = 0; i < 16; i++) pal[i] = mapped[screenPaletteMap[i] & 0x8f];
    if (drawMode == 0) {
        for (int i = 0; i < 128 * 64; i++) {
            uint8_t b = picoFb[i];
            src565[i * 2] = pal[b & 15];
            src565[i * 2 + 1] = pal[b >> 4];
        }
    } else {
        if (modemap_for != drawMode) make_modemap(drawMode);
        for (int i = 0; i < 128 * 128; i++) {
            int o = modemap[i];
            uint8_t b = picoFb[o >> 1];
            src565[i] = pal[(o & 1) ? (b >> 4) : (b & 15)];
        }
    }

    // 2. scale to 240x240
    if (SDL_MUSTLOCK(screen)) SDL_LockSurface(screen);
    uint16_t *px = (uint16_t *)screen->pixels;
    int pitch = screen->pitch / 2;
    if (screen_mode == 0) {
        for (int y = 0; y < 128; y++) {
            const uint16_t *s = src565 + y * 128;
            uint16_t *o = hrows[y];
            for (int d = 0; d < W; d++) {
                int i = x0s[d], w = xws[d];
                o[d] = w ? blend565(s[i], s[i + 1], w) : s[i];
            }
        }
        for (int d = 0; d < H; d++) {
            uint16_t *o = px + d * pitch;
            int i = y0s[d], w = yws[d];
            if (!w) memcpy(o, hrows[i], W * 2);
            else {
                const uint16_t *a = hrows[i], *b = hrows[i + 1];
                for (int x = 0; x < W; x++) o[x] = a[x] == b[x] ? a[x] : blend565(a[x], b[x], w);
            }
        }
    } else {
        for (int d = 0; d < H; d++) {
            uint16_t *o = px + d * pitch;
            if (d > 0 && sharpy[d] == sharpy[d - 1]) { memcpy(o, o - pitch, W * 2); continue; }
            const uint16_t *s = src565 + sharpy[d] * 128;
            for (int x = 0; x < W; x++) o[x] = s[sharpx[x]];
        }
    }

    // 3. labels
    if (overlay_frames > 0) text(px, pitch, (W - (int)strlen(overlay_text) * 8) / 2, 8, overlay_text, 0xFFFF);
    if (show_fps) {
        char t[32];
        snprintf(t, sizeof t, "%d FPS %d%%", fps_shown, cpu_shown);
        text(px, pitch, 4, H - 12, t, cpu_shown > 100 ? 0xF800 : 0x07E0);
    }
    if (SDL_MUSTLOCK(screen)) SDL_UnlockSurface(screen);

    double t_shot = now_us();
    if (shot) {
        std::vector<unsigned char> rgb(W * H * 3);
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) {
                uint16_t c = px[y * pitch + x];
                unsigned char *p = &rgb[(y * W + x) * 3];
                p[0] = (unsigned char)(((c >> 11) & 31) * 255 / 31);
                p[1] = (unsigned char)(((c >> 5) & 63) * 255 / 63);
                p[2] = (unsigned char)((c & 31) * 255 / 31);
            }
        char path[512];
        snprintf(path, sizeof path, "%s/f%05ld.png", shot_dir, frame_no);
        lodepng::encode(path, rgb, W, H, LCT_RGB, 8);
    }

    double shot_us = now_us() - t_shot;
    SDL_Flip(screen);
    double t2 = now_us();
    draw_sum += t2 - t1 - (shot ? shot_us : 0); draws++;
}

bool Host::shouldFillAudioBuff() { return false; }
void *Host::getAudioBufferPointer() { return nullptr; }
size_t Host::getAudioBufferSize() { return 0; }
void Host::playFilledAudioBuffer() {}

std::vector<std::string> Host::listcarts()
{
    std::vector<std::string> carts;
    DIR *dir = opendir(_cartDirectory.c_str());
    if (!dir) return carts;
    struct dirent *ent;
    while ((ent = readdir(dir)) != NULL) {
        std::string n = ent->d_name;
        if (n.size() > 3 && (n.compare(n.size() - 3, 3, ".p8") == 0 || n.compare(n.size() - 4, 4, ".png") == 0))
            carts.push_back(_cartDirectory + "/" + n);
    }
    closedir(dir);
    return carts;
}

std::vector<std::string> Host::listdirs() { return std::vector<std::string>(); }

const char *Host::logFilePrefix() { return _logFilePrefix.c_str(); }

std::string Host::customBiosLua()
{
    return "cartpath = \"\"\n"
           "selectbtn = \"a\"\n"
           "pausebtn = \"start\"\n"
           "exitbtn = \"menu\"\n"
           "sizebtn = \"r\"";
}

std::string Host::getCartDirectory() { return _cartDirectory; }
