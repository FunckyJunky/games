/* main.c - SNAKE for the FunKey S (SDL 1.2, 240 x 240 RGB565)
 *
 *   D-pad    steer
 *   A/Start  start, restart
 *   Start    pause during a game
 *   Menu     quit
 *
 * Best score is kept in /mnt/FunKey/.snake/best.txt. Closing the lid saves it
 * and hands over to Instant Play like the other FunKey apps.
 *
 * Test helpers (PC or qemu): GAME_FRAMES=n quits after n frames, SNAKE_AUTO=1
 * steers by itself, SNAKE_SHOT=file.ppm saves the last frame.
 */
#include <SDL/SDL.h>
#include "fkmath.h"
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define APP "snake"

/* ---- buttons ---------------------------------------------------- */
enum { B_UP, B_DOWN, B_LEFT, B_RIGHT, B_A, B_B, B_X, B_Y, B_L, B_R, B_START, B_FN, B_MENU, NBTN };
static int btn[NBTN], pressed[NBTN];

static int key_to_btn(SDLKey k)
{
    switch (k) {
    case SDLK_u: return B_UP;    case SDLK_d: return B_DOWN;
    case SDLK_l: return B_LEFT;  case SDLK_r: return B_RIGHT;
    case SDLK_a: return B_A;     case SDLK_b: return B_B;
    case SDLK_x: return B_X;     case SDLK_y: return B_Y;
    case SDLK_m: return B_L;     case SDLK_n: return B_R;
    case SDLK_s: return B_START; case SDLK_k: return B_FN;
    case SDLK_q: return B_MENU;
    case SDLK_UP: return B_UP;       case SDLK_DOWN: return B_DOWN;
    case SDLK_LEFT: return B_LEFT;   case SDLK_RIGHT: return B_RIGHT;
    case SDLK_SPACE: return B_A;     case SDLK_RETURN: return B_START;
    case SDLK_ESCAPE: return B_MENU;
    default: return -1;
    }
}

/* ---- screen ------------------------------------------------------- */
static SDL_Surface *screen;
static uint16_t fbuf[240 * 240];
static int scale = 1;

#define RGB(r, g, b) ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))

static void present(void)
{
    int y, x;
    if (SDL_MUSTLOCK(screen)) SDL_LockSurface(screen);
    for (y = 0; y < 240 * scale; y++) {
        uint16_t *row = (uint16_t *)((uint8_t *)screen->pixels + y * screen->pitch);
        const uint16_t *src = fbuf + (y / scale) * 240;
        if (scale == 1) memcpy(row, src, 480);
        else for (x = 0; x < 240 * scale; x++) row[x] = src[x / scale];
    }
    if (SDL_MUSTLOCK(screen)) SDL_UnlockSurface(screen);
    SDL_Flip(screen);
}

static void rect(int x0, int y0, int w, int h, uint16_t c)
{
    int x, y;
    for (y = y0; y < y0 + h; y++) {
        if (y < 0 || y >= 240) continue;
        for (x = x0; x < x0 + w; x++)
            if (x >= 0 && x < 240) fbuf[y * 240 + x] = c;
    }
}

/* ---- 5x7 font ------------------------------------------------------ */
static const char *glyph(char ch)
{
    static const char *g[] = {
        " ### #   ##  ### # ###  ##   # ### ", "  #   ##    #    #    #    #   ### ", " ### #   #    #   #   #   #   #####",
        "#####   #   #     #     ##   # ### ", "   #   ##  # # #  # #####   #    # ", "######    ####     #    ##   # ### ",
        "  ##  #   #    #### #   ##   # ### ", "#####    #   #   #   #    #    #   ", " ### #   ##   # ### #   ##   # ### ",
        " ### #   ##   # ####    #   #  ##  ", " ### #   ##   #######   ##   ##   #", "#### #   ##   ##### #   ##   ##### ",
        " ### #   ##    #    #    #   # ### ", "#### #   ##   ##   ##   ##   ##### ", "######    #    #### #    #    #####",
        "######    #    #### #    #    #    ", " ### #   ##    # ####   ##   # ####", "#   ##   ##   #######   ##   ##   #",
        " ###   #    #    #    #    #   ### ", "  ###   #    #    #    # #  #  ##  ", "#   ##  # # #  ##   # #  #  # #   #",
        "#    #    #    #    #    #    #####", "#   ### ### # ## # ##   ##   ##   #", "#   ##   ###  ## # ##  ###   ##   #",
        " ### #   ##   ##   ##   ##   # ### ", "#### #   ##   ##### #    #    #    ", " ### #   ##   ##   ## # ##  #  ## #",
        "#### #   ##   ##### # #  #  # #   #", " #####    #     ###     #    ##### ", "#####  #    #    #    #    #    #  ",
        "#   ##   ##   ##   ##   ##   # ### ", "#   ##   ##   ##   ##   # # #   #  ", "#   ##   ##   ## # ## # ## # # # # ",
        "#   ##   # # #   #   # # #   ##   #", "#   ##   # # #   #    #    #    #  ", "#####    #   #   #   #   #    #####",
    };
    if (ch >= '0' && ch <= '9') return g[ch - '0'];
    if (ch >= 'A' && ch <= 'Z') return g[10 + ch - 'A'];
    if (ch == ':') return "       ##   ##       ##   ##       ";
    if (ch == '-') return "               #####               ";
    if (ch == '!') return "  #    #    #    #    #         #  ";
    return NULL;
}

/* draws text at x,y with pixel size s; x < 0 centres it */
static void text(int x, int y, int s, const char *str, uint16_t c)
{
    int len = (int)strlen(str), i, r, k;
    if (x < 0) x = (240 - (len * 6 - 1) * s) / 2;
    for (i = 0; i < len; i++) {
        const char *gl = glyph(str[i]);
        if (gl)
            for (r = 0; r < 7; r++)
                for (k = 0; k < 5; k++)
                    if (gl[r * 5 + k] == '#') rect(x + (i * 6 + k) * s, y + r * s, s, s, c);
    }
}

/* ---- sound -------------------------------------------------------- */
static volatile int snd_req;     /* 1 = eat, 2 = game over, 3 = start */
static void audio_cb(void *ud, Uint8 *stream, int len)
{
    static float ph, env, freq, slide;
    int16_t *out = (int16_t *)stream;
    int i, n = len / 2;
    (void)ud;
    if (snd_req) {
        if (snd_req == 1) { freq = 880.f; slide = 1.00012f; env = 0.9f; }
        else if (snd_req == 2) { freq = 330.f; slide = 0.99985f; env = 1.f; }
        else { freq = 520.f; slide = 1.00006f; env = 0.7f; }
        snd_req = 0;
    }
    for (i = 0; i < n; i++) {
        float v = 0.f;
        if (env > 0.001f) {
            ph += freq / 22050.f;
            if (ph >= 1.f) ph -= 1.f;
            v = (ph < 0.5f ? 1.f : -1.f) * env * 0.18f;      /* square wave, retro */
            env *= 0.99965f;
            freq *= slide;
        }
        out[i] = (int16_t)(v * 30000.f);
    }
}

/* ---- the game ----------------------------------------------------- */
#define GW 20
#define GH 18
#define CELL 12
#define TOP 24
enum { S_TITLE, S_PLAY, S_PAUSE, S_OVER };

static int state = S_TITLE;
static int sx[GW * GH], sy[GW * GH], slen, dir, qdir[2], nq;   /* dir: 0 up 1 right 2 down 3 left */
static int ax, ay, score, best, step_ms, acc_ms, flash;
static const int DX[4] = { 0, 1, 0, -1 }, DY[4] = { -1, 0, 1, 0 };
static unsigned rnd = 12345;
static int rnd_n(int n) { rnd = rnd * 1103515245u + 12345u; return (int)((rnd >> 16) % (unsigned)n); }

static char save_dir[400], save_path[512];
static void save_best(void)
{
    FILE *f;
    mkdir(save_dir, 0755);
    if ((f = fopen(save_path, "w"))) { fprintf(f, "%d\n", best); fclose(f); }
}
static void load_best(void)
{
    FILE *f = fopen(save_path, "r");
    if (f) { if (fscanf(f, "%d", &best) != 1) best = 0; fclose(f); }
}

static int on_snake(int x, int y, int skip_tail)
{
    int i;
    for (i = 0; i < slen - skip_tail; i++) if (sx[i] == x && sy[i] == y) return 1;
    return 0;
}

static void place_apple(void)
{
    int free_cells = GW * GH - slen, k, x, y;
    if (free_cells <= 0) return;
    k = rnd_n(free_cells);
    for (y = 0; y < GH; y++)
        for (x = 0; x < GW; x++)
            if (!on_snake(x, y, 0) && k-- == 0) { ax = x; ay = y; return; }
}

static void new_game(void)
{
    int i;
    slen = 4; dir = 1; nq = 0;
    for (i = 0; i < slen; i++) { sx[i] = 8 - i; sy[i] = GH / 2; }
    score = 0; step_ms = 150; acc_ms = 0;
    place_apple();
    state = S_PLAY;
    snd_req = 3;
}

static void queue_dir(int d)
{
    int last = nq ? qdir[nq - 1] : dir;
    if (nq >= 2 || d == last || d == ((last + 2) & 3)) return;   /* no reversing into yourself */
    qdir[nq++] = d;
}

static void step(void)
{
    int nx, ny, i, grow;
    if (nq) { dir = qdir[0]; qdir[0] = qdir[1]; nq--; }
    nx = sx[0] + DX[dir]; ny = sy[0] + DY[dir];
    grow = (nx == ax && ny == ay);
    if (nx < 0 || ny < 0 || nx >= GW || ny >= GH || on_snake(nx, ny, grow ? 0 : 1)) {
        state = S_OVER; flash = 0; snd_req = 2;
        if (score > best) { best = score; save_best(); }
        return;
    }
    if (grow) slen++;
    for (i = slen - 1; i > 0; i--) { sx[i] = sx[i - 1]; sy[i] = sy[i - 1]; }
    sx[0] = nx; sy[0] = ny;
    if (grow) {
        score++; snd_req = 1;
        if (step_ms > 70) step_ms -= 4;
        if (slen == GW * GH) { state = S_OVER; if (score > best) { best = score; save_best(); } return; }
        place_apple();
    }
}

/* autopilot for tests: go toward the apple, never straight into a wall or itself */
static void autopilot(void)
{
    int d, best_d = -1, best_score = -100000;
    for (d = 0; d < 4; d++) {
        int nx = sx[0] + DX[d], ny = sy[0] + DY[d], s;
        if (d == ((dir + 2) & 3)) continue;
        if (nx < 0 || ny < 0 || nx >= GW || ny >= GH || on_snake(nx, ny, 1)) continue;
        s = -(abs(nx - ax) + abs(ny - ay)) * 10 + rnd_n(3);
        if (s > best_score) { best_score = s; best_d = d; }
    }
    if (best_d >= 0 && best_d != dir) queue_dir(best_d);
}

static void update(int dt_ms)
{
    flash += dt_ms;
    if (state == S_TITLE || state == S_OVER) {
        if (pressed[B_A] || pressed[B_START]) new_game();
        return;
    }
    if (state == S_PAUSE) { if (pressed[B_START] || pressed[B_A]) state = S_PLAY; return; }
    if (pressed[B_START]) { state = S_PAUSE; return; }
    if (pressed[B_UP]) queue_dir(0);
    if (pressed[B_RIGHT]) queue_dir(1);
    if (pressed[B_DOWN]) queue_dir(2);
    if (pressed[B_LEFT]) queue_dir(3);
    acc_ms += dt_ms;
    while (acc_ms >= step_ms && state == S_PLAY) {
        acc_ms -= step_ms;
        if (getenv("SNAKE_AUTO")) autopilot();
        step();
    }
}

static void draw(void)
{
    char buf[32];
    int x, y, i;
    /* HUD bar and the board (soft checkerboard) */
    rect(0, 0, 240, TOP, RGB(10, 24, 14));
    for (y = 0; y < GH; y++)
        for (x = 0; x < GW; x++)
            rect(x * CELL, TOP + y * CELL, CELL, CELL, ((x + y) & 1) ? RGB(18, 40, 22) : RGB(22, 48, 26));
    rect(0, TOP - 2, 240, 2, RGB(90, 200, 110));
    snprintf(buf, sizeof buf, "SCORE %d", score);
    text(6, 6, 2, buf, RGB(170, 255, 180));
    snprintf(buf, sizeof buf, "BEST %d", best);
    text(240 - 6 - ((int)strlen(buf) * 6 - 1) * 2, 6, 2, buf, RGB(90, 200, 110));

    if (state != S_TITLE) {
        /* apple */
        rect(ax * CELL + 2, TOP + ay * CELL + 2, CELL - 4, CELL - 4, RGB(230, 50, 60));
        rect(ax * CELL + 3, TOP + ay * CELL + 3, 3, 3, RGB(255, 170, 170));
        rect(ax * CELL + 6, TOP + ay * CELL, 2, 3, RGB(120, 80, 30));
        /* snake, tail to head so the head is on top */
        for (i = slen - 1; i >= 0; i--) {
            int g = 255 - (i * 120) / (slen > 1 ? slen : 1);
            uint16_t c = (state == S_OVER && (flash / 200) % 2) ? RGB(255, 80, 80) : RGB(60, g, 90);
            rect(sx[i] * CELL + 1, TOP + sy[i] * CELL + 1, CELL - 2, CELL - 2, c);
        }
        /* eyes on the head */
        {
            int hx = sx[0] * CELL + 6, hy = TOP + sy[0] * CELL + 6, px = -DY[dir], py = DX[dir];
            rect(hx + DX[dir] * 2 + px * 3 - 1, hy + DY[dir] * 2 + py * 3 - 1, 2, 2, RGB(10, 20, 10));
            rect(hx + DX[dir] * 2 - px * 3 - 1, hy + DY[dir] * 2 - py * 3 - 1, 2, 2, RGB(10, 20, 10));
        }
    }

    if (state == S_TITLE) {
        text(-1, 80, 6, "SNAKE", RGB(120, 255, 140));
        text(-1, 140, 2, "D-PAD TO STEER", RGB(170, 230, 180));
        if ((flash / 400) % 2 == 0) text(-1, 175, 2, "PRESS A", RGB(255, 255, 255));
        text(-1, 215, 1, "SENT BY YOUR ESP32-S3", RGB(90, 160, 100));
    } else if (state == S_PAUSE) {
        rect(40, 105, 160, 40, RGB(10, 24, 14));
        text(-1, 118, 3, "PAUSED", RGB(255, 255, 255));
    } else if (state == S_OVER) {
        rect(20, 90, 200, 70, RGB(10, 24, 14));
        text(-1, 100, 3, "GAME OVER", RGB(255, 110, 110));
        if ((flash / 400) % 2 == 0) text(-1, 135, 2, "PRESS A", RGB(255, 255, 255));
    }
}

/* ---- lid close: save fast (power goes about 3 s later) ------------- */
static volatile sig_atomic_t lid_closed;
static char **g_argv;
static void on_sigusr1(int sig) { (void)sig; lid_closed = 1; }

static void quit_for_lid(void)
{
#ifdef FUNKEY
    if (system("powerdown handle")) { }
#endif
    if (score > best) best = score;
    save_best();
    SDL_Quit();
#ifdef FUNKEY
    if (system("keymap default")) { }
    execlp("instant_play", "instant_play", "save", g_argv[0], (char *)NULL);
    execlp("powerdown", "powerdown", "now", (char *)NULL);
#endif
    exit(0);
}

static void save_ppm(const char *path)
{
    FILE *f = fopen(path, "wb");
    int i;
    if (!f) return;
    fprintf(f, "P6\n240 240\n255\n");
    for (i = 0; i < 240 * 240; i++) {
        uint16_t p = fbuf[i];
        unsigned char rgb[3] = { (unsigned char)((p >> 11) << 3), (unsigned char)(((p >> 5) & 63) << 2), (unsigned char)((p & 31) << 3) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

int main(int argc, char **argv)
{
    uint32_t last;
    int running = 1, frames = 0, i;
    int max_frames = getenv("GAME_FRAMES") ? atoi(getenv("GAME_FRAMES")) : 0;
    g_argv = argv;
    for (i = 1; i < argc; i++) if (!strcmp(argv[i], "-s") && i + 1 < argc) scale = atoi(argv[++i]);
#ifdef FUNKEY
    scale = 1;
    snprintf(save_dir, sizeof save_dir, "/mnt/FunKey/.%s", APP);
    {
        char cmd[64];
        snprintf(cmd, sizeof cmd, "pid record %d", (int)getpid());
        if (system(cmd)) { }
    }
#else
    if (scale < 1) scale = 1;
    if (argc < 2 && !max_frames) scale = 3;
    snprintf(save_dir, sizeof save_dir, "%s/.%s", getenv("HOME") ? getenv("HOME") : ".", APP);
#endif
    snprintf(save_path, sizeof save_path, "%s/best.txt", save_dir);
    signal(SIGUSR1, on_sigusr1);

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) { fprintf(stderr, "SDL_Init: %s\n", SDL_GetError()); return 1; }
#ifdef FUNKEY
    screen = SDL_SetVideoMode(240, 240, 16, SDL_HWSURFACE | SDL_DOUBLEBUF);
#else
    screen = SDL_SetVideoMode(240 * scale, 240 * scale, 16, SDL_SWSURFACE);
    SDL_WM_SetCaption("SNAKE", NULL);
#endif
    if (!screen) { fprintf(stderr, "SDL_SetVideoMode: %s\n", SDL_GetError()); return 1; }
    SDL_ShowCursor(SDL_DISABLE);
    {
        SDL_AudioSpec want;
        memset(&want, 0, sizeof want);
        want.freq = 22050; want.format = AUDIO_S16SYS; want.channels = 1; want.samples = 512;
        want.callback = audio_cb;
        if (SDL_OpenAudio(&want, NULL) == 0) SDL_PauseAudio(0);
    }

    load_best();
    rnd ^= (unsigned)SDL_GetTicks() * 2654435761u ^ (unsigned)getpid();
    if (getenv("SNAKE_AUTO")) { rnd = 7; new_game(); }

    last = SDL_GetTicks();
    while (running) {
        uint32_t now = SDL_GetTicks();
        int dt = (int)(now - last);
        SDL_Event e;
        last = now;
        if (dt > 100) dt = 100;
        if (max_frames) dt = 33;
        memset(pressed, 0, sizeof pressed);
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = 0;
            else if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) {
                int b = key_to_btn(e.key.keysym.sym);
                if (b >= 0) {
                    if (e.type == SDL_KEYDOWN && !btn[b]) pressed[b] = 1;
                    btn[b] = e.type == SDL_KEYDOWN;
                }
            }
        }
        if (lid_closed) quit_for_lid();
        if (pressed[B_MENU]) running = 0;
        update(dt);
        draw();
        present();
        if (max_frames && ++frames >= max_frames) running = 0;
        if (!max_frames) {
            uint32_t spent = SDL_GetTicks() - now;
            if (spent < 16) SDL_Delay(16 - spent);
        }
    }
    if (getenv("SNAKE_SHOT")) save_ppm(getenv("SNAKE_SHOT"));
    if (score > best) best = score;
    save_best();
    SDL_CloseAudio();
    SDL_Quit();
#ifdef FUNKEY
    if (system("keymap default")) { }
#endif
    if (max_frames) printf("ran %d frames, score %d, length %d, state %d\n", frames, score, slen, state);
    return 0;
}
