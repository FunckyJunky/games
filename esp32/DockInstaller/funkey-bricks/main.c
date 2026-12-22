/* main.c - BRICKS for the FunKey S (SDL 1.2, 240 x 240 RGB565)
 *
 *   Left/Right  move the paddle (hold A or B to move faster)
 *   A           launch the ball, start, restart
 *   Start       pause
 *   Menu        quit
 *
 * Best score is kept in /mnt/FunKey/.bricks/best.txt. Closing the lid saves it
 * and hands over to Instant Play like the other FunKey apps.
 *
 * Test helpers (PC or qemu): GAME_FRAMES=n quits after n frames, BRICKS_AUTO=1
 * plays by itself, BRICKS_SHOT=file.ppm saves the last frame.
 */
#include <SDL/SDL.h>
#include "fkmath.h"
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define APP "bricks"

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
static volatile int snd_req;     /* 1 paddle, 2 brick, 3 wall, 4 lost, 5 start/level */
static void audio_cb(void *ud, Uint8 *stream, int len)
{
    static float ph, env, freq, slide, decay;
    int16_t *out = (int16_t *)stream;
    int i, n = len / 2;
    (void)ud;
    if (snd_req) {
        switch (snd_req) {
        case 1: freq = 440.f; slide = 1.f; env = 0.7f; decay = 0.9993f; break;
        case 2: freq = 880.f + (float)(rand() % 5) * 110.f; slide = 1.f; env = 0.6f; decay = 0.9992f; break;
        case 3: freq = 260.f; slide = 1.f; env = 0.4f; decay = 0.999f; break;
        case 4: freq = 330.f; slide = 0.99985f; env = 1.f; decay = 0.99985f; break;
        default: freq = 520.f; slide = 1.00006f; env = 0.8f; decay = 0.9997f; break;
        }
        snd_req = 0;
    }
    for (i = 0; i < n; i++) {
        float v = 0.f;
        if (env > 0.001f) {
            ph += freq / 22050.f;
            if (ph >= 1.f) ph -= 1.f;
            v = (ph < 0.5f ? 1.f : -1.f) * env * 0.16f;
            env *= decay;
            freq *= slide;
        }
        out[i] = (int16_t)(v * 30000.f);
    }
}

/* ---- the game ----------------------------------------------------- */
#define COLS 10
#define ROWS 6
#define BW 24              /* brick cell 24 x 10, drawn 22 x 8 */
#define BH 10
#define BTOP 34
#define PY 222             /* paddle top */
#define PH 6
#define BALL 5
enum { S_TITLE, S_SERVE, S_PLAY, S_PAUSE, S_OVER };

static int state = S_TITLE, prev_state;
static unsigned char brick[ROWS][COLS];   /* 0 gone, 1..2 hits left */
static int left, score, best, lives, level, flash, msg_ms;
static float px, pw = 44.f, bx, by, vx, vy, speed;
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

static void build_level(void)
{
    int r, c;
    left = 0;
    for (r = 0; r < ROWS; r++)
        for (c = 0; c < COLS; c++) {
            int on = 1;
            if (level % 3 == 2) on = ((r + c) & 1) == 0 || r == 0;      /* checkers */
            else if (level % 3 == 0) on = abs(c * 2 - (COLS - 1)) <= (ROWS - r) * 2 + 1;   /* a pyramid */
            brick[r][c] = on ? (r < level - 1 && r < 2 ? 2 : 1) : 0;    /* later levels: top rows take two hits */
            left += on;
        }
}

static void serve(void)
{
    state = S_SERVE;
    bx = px + pw / 2 - BALL / 2.f;
    by = PY - BALL - 1;
}

static void new_game(void)
{
    score = 0; lives = 3; level = 1; px = 120 - pw / 2;
    speed = 130.f;
    build_level();
    serve();
    snd_req = 5;
}

static void launch(void)
{
    float a = -0.6f + (float)rnd_n(1000) / 1000.f * 1.2f;   /* -0.6 .. 0.6 rad off vertical */
    vx = sinf(a) * speed; vy = -cosf(a) * speed;
    state = S_PLAY;
}

/* the brick under a point, or -1 */
static int brick_at(float x, float y, int *rr, int *cc)
{
    int c = (int)(x / BW), r = (int)((y - BTOP) / BH);
    if (y < BTOP || r < 0 || r >= ROWS || c < 0 || c >= COLS || !brick[r][c]) return 0;
    *rr = r; *cc = c;
    return 1;
}

static int hit_bricks(void)
{
    /* the ball's four corners: the first one inside a brick breaks it */
    float xs[2] = { bx, bx + BALL - 1 }, ys[2] = { by, by + BALL - 1 };
    int i, j, r, c;
    for (i = 0; i < 2; i++)
        for (j = 0; j < 2; j++)
            if (brick_at(xs[i], ys[j], &r, &c)) {
                if (--brick[r][c] == 0) { left--; score += 10 + (ROWS - r) * 2; }
                else score += 2;
                snd_req = 2;
                return 1;
            }
    return 0;
}

static void move_ball(float dt)
{
    int steps = (int)(speed * dt / 2.f) + 1, s;
    float sx = vx * dt / steps, sy = vy * dt / steps;
    for (s = 0; s < steps && state == S_PLAY; s++) {
        bx += sx;
        if (bx < 0) { bx = 0; vx = -vx; sx = -sx; snd_req = 3; }
        if (bx > 240 - BALL) { bx = 240 - BALL; vx = -vx; sx = -sx; snd_req = 3; }
        if (hit_bricks()) { bx -= sx; vx = -vx; sx = -sx; }
        by += sy;
        if (by < 22) { by = 22; vy = -vy; sy = -sy; snd_req = 3; }
        if (hit_bricks()) { by -= sy; vy = -vy; sy = -sy; }
        /* the paddle: where it hits sets the angle */
        if (vy > 0 && by + BALL >= PY && by + BALL <= PY + PH + 2 && bx + BALL >= px && bx <= px + pw) {
            float t = ((bx + BALL / 2.f) - (px + pw / 2)) / (pw / 2 + BALL / 2.f);   /* -1 .. 1 */
            float a;
            if (t < -1.f) t = -1.f;
            if (t > 1.f) t = 1.f;
            a = t * 1.05f;                                          /* up to 60 degrees */
            vx = sinf(a) * speed; vy = -cosf(a) * speed;
            sx = vx * dt / steps; sy = vy * dt / steps;
            by = PY - BALL;
            snd_req = 1;
        }
        if (by > 240) {
            lives--; snd_req = 4;
            if (lives <= 0) {
                state = S_OVER; flash = 0;
                if (score > best) { best = score; save_best(); }
            } else serve();
        }
        if (left == 0) {
            level++; speed += 20.f; if (pw > 30.f) pw -= 3.f;
            build_level(); serve(); msg_ms = 1500; snd_req = 5;
        }
    }
}

/* autopilot for tests: keep the paddle under the ball, launch at once */
static void autopilot(void)
{
    float want = bx + BALL / 2.f - pw / 2 + (float)((rnd_n(9)) - 4);
    btn[B_LEFT] = px > want + 2;
    btn[B_RIGHT] = px < want - 2;
    btn[B_A] = 1;
    if (state == S_SERVE) pressed[B_A] = 1;
}

static void update(int dt_ms)
{
    float dt = (float)dt_ms * 0.001f;
    flash += dt_ms;
    if (msg_ms > 0) msg_ms -= dt_ms;
    if (state == S_TITLE || state == S_OVER) {
        if (pressed[B_A] || pressed[B_START]) new_game();
        return;
    }
    if (state == S_PAUSE) { if (pressed[B_START] || pressed[B_A]) state = prev_state; return; }
    if (pressed[B_START]) { prev_state = state; state = S_PAUSE; return; }
    if (getenv("BRICKS_AUTO")) autopilot();
    {
        float sp = (btn[B_A] || btn[B_B] ? 260.f : 170.f) * dt;
        if (btn[B_LEFT]) px -= sp;
        if (btn[B_RIGHT]) px += sp;
        if (px < 0) px = 0;
        if (px > 240 - pw) px = 240 - pw;
    }
    if (state == S_SERVE) {
        bx = px + pw / 2 - BALL / 2.f; by = PY - BALL - 1;
        if (pressed[B_A] || pressed[B_UP]) launch();
        return;
    }
    move_ball(dt);
}

static const uint16_t ROWCOL[ROWS] = {
    RGB(255, 70, 90), RGB(255, 150, 40), RGB(255, 220, 60), RGB(80, 220, 110), RGB(60, 190, 255), RGB(170, 110, 255)
};

static void draw(void)
{
    char buf[32];
    int r, c, i, y;
    /* background: deep blue with faint scanlines */
    for (y = 0; y < 240; y++) rect(0, y, 240, 1, (y & 1) ? RGB(8, 10, 40) : RGB(10, 14, 50));
    rect(0, 0, 240, 20, RGB(4, 6, 24));
    rect(0, 20, 240, 2, RGB(90, 120, 255));
    if (state != S_TITLE) {
        snprintf(buf, sizeof buf, "%d", score);
        text(6, 4, 2, buf, RGB(255, 255, 255));
        snprintf(buf, sizeof buf, "L%d", level);
        text(-1, 4, 2, buf, RGB(140, 170, 255));
        for (i = 0; i < lives && i < 6; i++) rect(234 - i * 12 - 8, 8, 8, 5, RGB(255, 120, 140));
    } else text(-1, 4, 2, "FUNKEY S", RGB(140, 170, 255));

    if (state != S_TITLE) {
        for (r = 0; r < ROWS; r++)
            for (c = 0; c < COLS; c++)
                if (brick[r][c]) {
                    uint16_t col = brick[r][c] == 2 ? RGB(230, 230, 240) : ROWCOL[r];
                    rect(c * BW + 1, BTOP + r * BH + 1, BW - 2, BH - 2, col);
                    rect(c * BW + 1, BTOP + r * BH + 1, BW - 2, 2, RGB(255, 255, 255));   /* shine */
                }
        /* paddle and ball */
        rect((int)px, PY, (int)pw, PH, RGB(120, 200, 255));
        rect((int)px + 2, PY, (int)pw - 4, 2, RGB(230, 250, 255));
        rect((int)bx, (int)by, BALL, BALL, RGB(255, 255, 255));
    }

    if (state == S_TITLE) {
        text(-1, 60, 5, "BRICKS", RGB(255, 200, 60));
        for (c = 0; c < COLS; c++) rect(c * BW + 1, 110, BW - 2, 8, ROWCOL[c % ROWS]);
        text(-1, 134, 2, "LEFT RIGHT MOVE", RGB(170, 190, 255));
        text(-1, 154, 2, "A LAUNCHES", RGB(170, 190, 255));
        if ((flash / 400) % 2 == 0) text(-1, 185, 2, "PRESS A", RGB(255, 255, 255));
        snprintf(buf, sizeof buf, "BEST %d", best);
        text(-1, 210, 1, buf, RGB(140, 170, 255));
        text(-1, 225, 1, "SENT BY YOUR ESP32-S3", RGB(100, 120, 200));
    } else if (state == S_SERVE) {
        if (msg_ms > 0) { snprintf(buf, sizeof buf, "LEVEL %d", level); text(-1, 150, 3, buf, RGB(255, 220, 80)); }
        else if ((flash / 400) % 2 == 0) text(-1, 160, 2, "A LAUNCHES", RGB(200, 210, 255));
    } else if (state == S_PAUSE) {
        rect(40, 120, 160, 40, RGB(4, 6, 24));
        text(-1, 132, 3, "PAUSED", RGB(255, 255, 255));
    } else if (state == S_OVER) {
        rect(20, 120, 200, 76, RGB(4, 6, 24));
        text(-1, 130, 3, "GAME OVER", RGB(255, 110, 130));
        snprintf(buf, sizeof buf, "BEST %d", best);
        text(-1, 158, 2, buf, RGB(140, 170, 255));
        if ((flash / 400) % 2 == 0) text(-1, 178, 2, "PRESS A", RGB(255, 255, 255));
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
    SDL_WM_SetCaption("BRICKS", NULL);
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
    if (getenv("BRICKS_AUTO")) { rnd = 7; new_game(); }

    last = SDL_GetTicks();
    while (running) {
        uint32_t now = SDL_GetTicks();
        int dt = (int)(now - last);
        SDL_Event e;
        last = now;
        if (dt > 50) dt = 50;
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
    if (getenv("BRICKS_SHOT")) save_ppm(getenv("BRICKS_SHOT"));
    if (score > best) best = score;
    save_best();
    SDL_CloseAudio();
    SDL_Quit();
#ifdef FUNKEY
    if (system("keymap default")) { }
#endif
    if (max_frames) printf("ran %d frames, score %d, level %d, lives %d, bricks left %d, state %d\n", frames, score, level, lives, left, state);
    return 0;
}
