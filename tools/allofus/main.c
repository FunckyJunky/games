/* ALL OF US - you are a flock of a thousand birds.  A game for the FunKey S (SDL 1.2, 240x240). */
#include <SDL/SDL.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
static float rt;
#include "gfx.h"
#include "audio.h"
#define APP "allofus"
enum { B_UP, B_DOWN, B_LEFT, B_RIGHT, B_A, B_B, B_X, B_Y, B_L, B_R, B_START, B_FN, B_MENU, NBTN };
static int btn[NBTN], pressed[NBTN], running = 1;
static int key_to_btn(SDLKey k)
{
    switch (k) {
    case SDLK_u: case SDLK_UP: return B_UP; case SDLK_d: case SDLK_DOWN: return B_DOWN; case SDLK_l: case SDLK_LEFT: return B_LEFT; case SDLK_r: case SDLK_RIGHT: return B_RIGHT;
    case SDLK_a: return B_A; case SDLK_b: case SDLK_SPACE: return B_B; case SDLK_x: return B_X; case SDLK_y: return B_Y; case SDLK_m: return B_L; case SDLK_n: return B_R;
    case SDLK_s: case SDLK_RETURN: return B_START; case SDLK_k: return B_FN; case SDLK_q: case SDLK_ESCAPE: return B_MENU; default: return -1; }
}
#include "ui.h"
#include "view.h"
#include "flock.h"
#include "props.h"
static void enter_title(void);
#include "game.h"
#include "scene.h"
static char sdir[400], spath[460];
static int sv_ch(void) { return tr_ch >= 0 ? tr_ch : replay ? rep_ch : keep_ch >= 0 ? keep_ch : G.ch; }
static int sv_cp(void) { return replay ? rep_cp : keep_ch >= 0 ? 0 : G.cp; }
static void save_state(void)
{
    char t[480]; FILE *f; if (!sdir[0]) return; mkdir(sdir, 0755); snprintf(t, sizeof t, "%s.new", spath); f = fopen(t, "w"); if (!f) return; fprintf(f, "1 %d %d %d %d %d %d %d %d %d %d\n", sv_ch(), sv_cp(), G.vol, G.voice, G.guide, G.seen, G.finished, G.sec, G.best, G.top); fflush(f); fsync(fileno(f)); fclose(f); rename(t, spath);
}
static void defaults(void) { memset(&G, 0, sizeof G); G.vol = 2; G.voice = 3; G.guide = 1; }
static int load_state(void)
{
    FILE *f = fopen(spath, "r"); int v = 0, ok; if (!f) return 0; ok = fscanf(f, "%d %d %d %d %d %d %d %d %d %d %d", &v, &G.ch, &G.cp, &G.vol, &G.voice, &G.guide, &G.seen, &G.finished, &G.sec, &G.best, &G.top) == 11 && v == 1; fclose(f);
    if (!ok || G.ch < 0 || G.ch >= NCH || G.cp < 0 || G.cp > 511) { defaults(); return 0; } G.vol &= 3; G.voice &= 3; G.guide &= 1; G.sec &= 0x3fffffff; if (G.top < 0 || G.top > 10) G.top = G.ch; if ((G.ch == 2 && G.cp > 4) || (G.ch == 3 && G.cp > 4) || (G.ch == CITY && G.cp >= NLAMP) || (G.ch == BELL && G.cp > 6) || (G.ch == OTHR && G.cp > 5) || (G.ch == 4 && G.cp > 8) || (G.ch == 5 && G.cp > 27) || (G.ch == 1 && G.cp > 71) || ((G.ch == 6 || G.ch == 7) && G.cp)) G.cp = 0; return 1;
}
static uint16_t out[W * H];
static void film565(void) { to565(out); }
#include "trailer.h"
#include "menus.h"
static void frame(float dt)
{
    rt += dt; if (rt > 6000) rt -= 6000; mt += dt; A.voice = G.voice; A.master = (float[4]){ 0, .4f, .8f, 1.3f }[G.vol]; g_btn = -1; g_arrow = 0; band = nb; rimk = G.ch == 4 || (G.ch == CITY && mode != M_TITLE) ? .12f : .42f;
    { int pl = mode == M_PLAY || mode == M_NIGHT; float sp = sqrtf(F.vx * F.vx + F.va * F.va) * .004f; A.wings = mode == M_PAUSE ? 0 : hero_on ? .05f : (.03f + .10f * sp + .10f * F.tight) * sqrtf(nb * .001f) * (pl || mode == M_TRAILER || mode == M_FREE ? 1.3f : .7f); A.wind = mode == M_PAUSE ? 0 : G.ch == 6 && (pl || mode == M_TRAILER) ? .22f + .25f * Q.gust : G.ch == 4 && pl ? .04f + .22f * Q.strikeT : G.ch == 7 && pl ? .10f : .03f; A.water = mode != M_PAUSE && ground == SEA && pl && G.ch != 6 ? .035f : G.ch == 6 && pl ? .07f : 0; }
    switch (mode) { case M_TRAILER: trailer_frame(dt); break; case M_TITLE: title_frame(dt); break; case M_HOW: how_frame(dt); break; case M_CARD: if (pressed[B_MENU]) { open_pause(); break; } card_frame(dt); break; case M_PAUSE: pause_frame(); break; case M_CHAPS: chaps_frame(dt); break; case M_FREE: if (pressed[B_MENU] || pressed[B_START]) { open_pause(); break; } free_frame(dt); break; case M_NIGHT: if (pressed[B_MENU] || pressed[B_START]) { open_pause(); break; } night_frame(dt); break; case M_OVER: over_frame(dt); break; case M_CREDITS: credits_frame(dt); break; case M_END: if (pressed[B_MENU]) { open_pause(); break; } end_frame(dt); break;
    case M_PLAY: if (pressed[B_MENU] || pressed[B_START]) { open_pause(); break; } play_step(dt); if (mode == M_PLAY) { scene_draw(); hud(); warm_bar(); secret_note(); if (help_on) help_draw(); } break; default: break; }
    if (fade > 0) { shade_box(0, 240, C(0x180f18), minf(1, fade)); fade -= dt * 2.2f; } film565();
}
static volatile sig_atomic_t lid; static void on_usr1(int s) { (void)s; lid = 1; }
static SDL_Surface *screen; static int scale = 1; static char **g_argv;
static void present(void)
{
    int x, y; if (SDL_MUSTLOCK(screen)) SDL_LockSurface(screen);
    if (scale == 1) for (y = 0; y < H; y++) memcpy((uint8_t *)screen->pixels + y * screen->pitch, out + y * W, W * 2);
    else for (y = 0; y < H * scale; y++) { uint16_t *d = (uint16_t *)((uint8_t *)screen->pixels + y * screen->pitch); const uint16_t *s = out + (y / scale) * W; for (x = 0; x < W * scale; x++) d[x] = s[x / scale]; }
    if (SDL_MUSTLOCK(screen)) SDL_UnlockSurface(screen); SDL_Flip(screen);
}
static int in_game(void) { int m = mode == M_PAUSE ? pmode : mode; return !replay && (m == M_PLAY || m == M_CARD || m == M_END || m == M_HOW); }
static void quit_for_lid(void)
{
    save_state(); { char p[480]; FILE *f; snprintf(p, sizeof p, "%s/resume", sdir); if (in_game() && (f = fopen(p, "w"))) fclose(f); } SDL_Quit();
#ifdef FUNKEY
    if (system("keymap default")) { }
    execlp("instant_play", "instant_play", "save", g_argv[0], (char *)NULL); execlp("powerdown", "powerdown", "now", (char *)NULL);
#endif
    exit(0);
}
static void resume_game(void) { replay = 0; if (G.finished && !started()) enter_title(); else chapter_start(G.ch, G.cp); }
static void init_all(void) { sin_init(); noise_init(); vig_init(); audio_init(); view_init(); spr_init(); flock_init(); defaults(); }
#ifdef TEST
#include "test.h"
#endif
int main(int argc, char **argv)
{
    uint32_t last; int resumed = 0, nosound = 0; g_argv = argv; (void)argc;
#ifdef FUNKEY
    { char c[64]; snprintf(c, sizeof c, "pid record %d", (int)getpid()); if (system(c)) { } } snprintf(sdir, sizeof sdir, "/mnt/FunKey/.%s", APP);
    if (getenv("TC_DIR")) snprintf(sdir, sizeof sdir, "%s", getenv("TC_DIR"));
#else
    scale = getenv("SDL_VIDEODRIVER") ? 1 : 3; snprintf(sdir, sizeof sdir, "%s", getenv("TC_DIR") ? getenv("TC_DIR") : ".allofus");
#endif
    snprintf(spath, sizeof spath, "%s/save.txt", sdir); signal(SIGUSR1, on_usr1); init_all();
#ifdef TEST
    return test_main(argc, argv);
#endif
    has_save = load_state(); { char p[480]; FILE *f; snprintf(p, sizeof p, "%s/resume", sdir); if ((f = fopen(p, "r"))) { fclose(f); remove(p); if (has_save) { resume_game(); resumed = 1; } } }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
#ifdef FUNKEY
    screen = SDL_SetVideoMode(240, 240, 16, SDL_HWSURFACE | SDL_DOUBLEBUF);
#else
    screen = SDL_SetVideoMode(240 * scale, 240 * scale, 16, SDL_SWSURFACE); SDL_WM_SetCaption("All of Us", NULL);
#endif
    if (!screen) return 1;
    SDL_ShowCursor(SDL_DISABLE); if (!resumed) { if (!G.seen) trailer_start(); else enter_title(); }
    { SDL_AudioSpec w; memset(&w, 0, sizeof w); w.freq = SR; w.format = AUDIO_S16SYS; w.channels = 1; w.samples = 512; w.callback = audio_cb; if (SDL_OpenAudio(&w, NULL) == 0) SDL_PauseAudio(0); else nosound = 1; }
    last = SDL_GetTicks();
    { int maxf_ = getenv("TC_FRAMES") ? atoi(getenv("TC_FRAMES")) : 0, n = 0;
    while (running) {
        uint32_t now = SDL_GetTicks(); float dt = (now - last) * .001f; SDL_Event e; last = now; if (dt > .066f) dt = .066f; if (dt < .001f) dt = .001f; memset(pressed, 0, sizeof pressed);
        while (SDL_PollEvent(&e)) { if (e.type == SDL_QUIT) running = 0; else if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) { int b = key_to_btn(e.key.keysym.sym); if (b >= 0) { if (e.type == SDL_KEYDOWN && !btn[b]) pressed[b] = 1; btn[b] = e.type == SDL_KEYDOWN; } } }
        if (lid) quit_for_lid();
        if (nosound) { static int16_t nb[1600]; audio_cb(0, (Uint8 *)nb, (int)(dt * SR) * 2); }      /* the clock of the band lives in the sound: without sound it is turned by hand */
        frame(dt); present(); if (maxf_ && ++n >= maxf_) running = 0;
        { uint32_t sp_ = SDL_GetTicks() - now; if (sp_ < 28) SDL_Delay(28 - sp_); } } }
    save_state(); SDL_CloseAudio(); SDL_Quit();
#ifdef FUNKEY
    if (system("keymap default")) { }
#endif
    return 0;
}
