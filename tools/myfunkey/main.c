/* MY FUNKEY - the first start of error.dos HOME, and an app to see it again (SDL 1.2, 240x240).
 * Shows the QR of this FunKey's own page (error.blue/my/#id) and, on the next screen, the code that opens it.
 * Writes FunKey/.errorlink/link.txt on the card (id and code): the dock and the page read the id there. */
#include <SDL/SDL.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "link.h"
#include "qr.h"
#include "font.h"
#define W 240
#define H 240
#define C(x) (uint16_t)(((x) >> 8 & 0xf800) | ((x) >> 5 & 0x7e0) | ((x) >> 3 & 0x1f))
#define BG C(0x04140a)
#define GRN C(0x5dff9a)
#define DIM C(0x2f9a5c)
#define HI C(0xe9fff0)
#define WHT C(0xffffff)
enum { HELLO, MAKE, QR, CODE, END };
static uint16_t fb[W * H]; static SDL_Surface *scr; static char dir[300], id[20], code[12]; static int mode, running = 1, had; static uint32_t t0;
static void box(int x, int y, int w, int h, uint16_t c) { int i, j; for (j = y; j < y + h; j++) for (i = x; i < x + w; i++) if (i >= 0 && j >= 0 && i < W && j < H) fb[j * W + i] = c; }
static void text(int x, int y, int s, const char *t, uint16_t c) { int i, j; for (; *t; t++, x += 8 * s) if (*t >= 32 && *t < 127) for (j = 0; j < 16; j++) for (i = 0; i < 8; i++) if (FONT[*t - 32][j] >> (7 - i) & 1) box(x + i * s, y + j * s, s, s, c); }
static void mid(int y, int s, const char *t, uint16_t c) { text((W - (int)strlen(t) * 8 * s) / 2, y, s, t, c); }
static void keys(const char *l, const char *r) { box(0, 218, W, 22, GRN); text(8, 221, 1, l, BG); text(W - 8 - (int)strlen(r) * 8, 221, 1, r, BG); }
static void draw(void)
{
    char b[40]; int i, j; for (i = 0; i < W * H; i++) fb[i] = BG;
    switch (mode) {
    case HELLO: mid(26, 2, "WELCOME", HI); mid(64, 1, "error.dos HOME", GRN);
        mid(98, 1, "This FunKey gets its own", GRN); mid(114, 1, "page on error.blue.", GRN); mid(138, 1, "There you choose its games,", GRN); mid(154, 1, "news and updates.", GRN);
        mid(184, 1, "Keep your phone ready.", DIM); keys("A START", "B LATER"); break;
    case MAKE: mid(96, 2, "ONE MOMENT", HI); mid(136, 1, "Making your page's code", GRN); break;
    case QR: box(20, 8, 201, 201, WHT); for (j = 0; j < 37; j++) for (i = 0; i < 37; i++) if (qrm[j][i] & 1) box(28 + i * 5, 16 + j * 5, 5, 5, C(0)); keys("SCAN ME", "A THE CODE"); break;
    case CODE: mid(20, 1, "Type this on the page:", GRN); box(16, 52, 208, 64, C(0x0a3018)); snprintf(b, sizeof b, "%.4s", code); text(28, 60, 3, b, HI); snprintf(b, sizeof b, "%.4s", code + 5); box(115, 84, 10, 3, DIM);
        mid(124, 1, "", DIM); text(W - 28 - 96 + 12, 60, 3, b, HI);
        mid(134, 1, "Keep it to yourself: it", DIM); mid(150, 1, "opens this FunKey's page.", DIM); mid(178, 1, "error.blue/my", GRN); keys("B QR", "A DONE"); break;
    case END: mid(24, 2, "DONE", HI); mid(66, 1, "Your choices come over the", GRN); mid(82, 1, "next time it syncs:", GRN); mid(110, 1, "- in the error.sync dock", HI); mid(126, 1, "- or on a computer, with", HI); mid(142, 1, "the button on your page", HI);
        mid(174, 1, "See this again: MY FUNKEY", DIM); mid(190, 1, "in Applications.", DIM); keys("B BACK", "A OK"); break;
    }
    if (SDL_MUSTLOCK(scr)) SDL_LockSurface(scr);
    for (j = 0; j < H; j++) memcpy((uint8_t *)scr->pixels + j * scr->pitch, fb + j * W, W * 2);
    if (SDL_MUSTLOCK(scr)) SDL_UnlockSurface(scr);
    SDL_Flip(scr);
}
static int put(const char *name, const char *txt) { char p[340], q[350]; FILE *f; int ok; snprintf(p, sizeof p, "%s/%s", dir, name); snprintf(q, sizeof q, "%s.part", p); if (!(f = fopen(q, "w"))) return 0; ok = fputs(txt, f) >= 0; ok &= fflush(f) == 0; fsync(fileno(f)); ok &= fclose(f) == 0; return ok && rename(q, p) == 0; }
static int good(const char *c) { int i; for (i = 0; i < 9; i++) if (i == 4 ? c[i] != '-' : !c[i] || !strchr(AL, c[i])) return 0; return !c[9]; }
static void ready(void) { char u[80]; snprintf(u, sizeof u, "https://error.blue/my/#%s", id); qrcode(u); }
static int load(void)
{
    char p[340], l[80]; FILE *f; snprintf(p, sizeof p, "%s/link.txt", dir); id[0] = code[0] = 0; if (!(f = fopen(p, "r"))) return 0;
    while (fgets(l, sizeof l, f)) { l[strcspn(l, "\r\n")] = 0; if (!strncmp(l, "id=", 3) && strlen(l) == 19) strcpy(id, l + 3); if (!strncmp(l, "code=", 5) && strlen(l) == 14) strcpy(code, l + 5); }
    fclose(f); return id[0] && good(code);
}
static void make(void)
{
    sha_t s; uint8_t d[64]; struct timespec ts; char c[9], txt[200]; int fd, n; FILE *p;
    sha_init(&s); if ((fd = open("/dev/urandom", O_RDONLY)) >= 0) { if ((n = (int)read(fd, d, 64)) > 0) sha_add(&s, d, n); close(fd); }
#ifdef FUNKEY
    if ((p = popen("get_sid", "r"))) { while ((n = (int)fread(d, 1, 64, p)) > 0) sha_add(&s, d, n); pclose(p); }   /* the chip's own number: no two FunKeys start the same */
#else
    (void)p;
#endif
    clock_gettime(CLOCK_MONOTONIC, &ts); sha_add(&s, &ts, sizeof ts); clock_gettime(CLOCK_REALTIME, &ts); sha_add(&s, &ts, sizeof ts); sha_end(&s, d);
    b32(d, 8, c); snprintf(code, sizeof code, "%.4s-%.4s", c, c + 4); link_id(c, id);
    snprintf(txt, sizeof txt, "errorlink 1\nid=%s\ncode=%s\n", id, code); if (!put("link.txt", txt)) fprintf(stderr, "myfunkey: cannot write %s\n", dir);
}
static void finish(void) { put("done", "1\n"); running = 0; }
static volatile sig_atomic_t lid; static void on_usr1(int s) { (void)s; lid = 1; }
static void press(SDLKey k)
{
    int a = k == SDLK_a || k == SDLK_s || k == SDLK_RETURN, b = k == SDLK_b;
    if (k == SDLK_q || k == SDLK_ESCAPE) { finish(); return; }
    if (SDL_GetTicks() - t0 < 250) return;             /* not the press that started it */
    if (mode == HELLO) { if (a) { mode = MAKE; draw(); make(); ready(); mode = QR; } else if (b) finish(); }
    else if (mode == QR) { if (a) mode = CODE; else if (b && had) finish(); }
    else if (mode == CODE) { if (a) mode = END; else if (b) mode = QR; }
    else if (mode == END) { if (a) finish(); else if (b) mode = CODE; }
}
int main(int argc, char **argv)
{
    (void)argc; (void)argv;
#ifdef FUNKEY
    { char c[64]; snprintf(c, sizeof c, "pid record %d", (int)getpid()); if (system(c)) { } }
#endif
    snprintf(dir, sizeof dir, "%s", getenv("MF_DIR") ? getenv("MF_DIR") : "/mnt/FunKey/.errorlink"); mkdir(dir, 0755); signal(SIGUSR1, on_usr1);
    had = load(); if (had) { ready(); mode = QR; }
    if (SDL_Init(SDL_INIT_VIDEO) < 0) return 1;
    if (!(scr = SDL_SetVideoMode(W, H, 16, SDL_SWSURFACE))) { SDL_Quit(); return 1; }
    SDL_ShowCursor(SDL_DISABLE); t0 = SDL_GetTicks();
#ifdef TEST
    { const char *k = getenv("KEYS"); char p[40]; int n = 0; t0 -= 1000; draw(); for (;; k++) { snprintf(p, sizeof p, "scr%d.bmp", n++); SDL_SaveBMP(scr, p); if (!k || !*k || !running) break; press((SDLKey)*k); draw(); } printf("%s %s\n", id, code); return 0; }
#endif
    while (running) {
        SDL_Event e; while (SDL_PollEvent(&e)) { if (e.type == SDL_QUIT) running = 0; if (e.type == SDL_KEYDOWN) press(e.key.keysym.sym); }
        if (lid) { SDL_Quit();                           /* the lid closed: off, and the next start shows this again if it was not done */
#ifdef FUNKEY
            if (system("powerdown handle")) { }
            execlp("powerdown", "powerdown", "now", (char *)NULL);
#endif
            return 0; }
        draw(); SDL_Delay(50);
    }
    SDL_Quit(); return 0;
}
