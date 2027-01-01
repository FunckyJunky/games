/* MY FUNKEY - the first start of error.dos HOME (and an app to see it again). SDL 1.2, 240x240.
 * It takes someone who has never seen this FunKey to a FunKey with their games, one step at a time, and says at every moment what to do:
 *   WELCOME  ->  1 the QR of its own page (error.blue/my/#id)  ->  2 the code that opens the page  ->  3 the cable
 * There is no MOUNT USB to find: the moment a computer or the dock is on the cable the card is lent to it and the screen follows what happens
 * (connected, syncing with a bar, copied, done), up to "you can unplug now", which only comes when the card is back in the FunKey.
 * Writes FunKey/.errorlink/link.txt (id and code): the dock and the page read the id there. */
#include <SDL/SDL.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "link.h"
#include "qr.h"
#include "font.h"
#include "usb.h"
#define W 240
#define H 240
#define C(x) (uint16_t)(((x) >> 8 & 0xf800) | ((x) >> 5 & 0x7e0) | ((x) >> 3 & 0x1f))
#define BG C(0x04140a)
#define GRN C(0x5dff9a)
#define DIM C(0x2f9a5c)
#define HI C(0xe9fff0)
#define WHT C(0xffffff)
#define AMB C(0xffc24a)
enum { HELLO, QR, CODE, PLUG, ONLYPOWER, ON, BUSY, COPIED, BACK, DONE, FAILED, EARLY, NOUSB };
static uint16_t fb[W * H]; static SDL_Surface *scr; static char dir[300], id[20], code[12]; static int mode, running = 1, had; static uint32_t t0;
static void box(int x, int y, int w, int h, uint16_t c) { int i, j; for (j = y; j < y + h; j++) for (i = x; i < x + w; i++) if (i >= 0 && j >= 0 && i < W && j < H) fb[j * W + i] = c; }
static void text(int x, int y, int s, const char *t, uint16_t c) { int i, j; for (; *t; t++, x += 8 * s) if (*t >= 32 && *t < 127) for (j = 0; j < 16; j++) for (i = 0; i < 8; i++) if (FONT[*t - 32][j] >> (7 - i) & 1) box(x + i * s, y + j * s, s, s, c); }
static void mid(int y, int s, const char *t, uint16_t c) { text((W - (int)strlen(t) * 8 * s) / 2, y, s, t, c); }
static void keys(const char *l, const char *r) { box(0, 218, W, 22, GRN); text(8, 221, 1, l, BG); text(W - 8 - (int)strlen(r) * 8, 221, 1, r, BG); }
static void steps(int n)       /* where you are: 1 SCAN  2 CODE  3 CABLE */
{
    static const char *T[3] = { "1 SCAN", "2 CODE", "3 CABLE" }; int i;
    for (i = 0; i < 3; i++) { box(i * 80, 0, 79, 19, i + 1 == n ? GRN : C(0x0a3018)); text(i * 80 + (80 - (int)strlen(T[i]) * 8) / 2, 1, 1, T[i], i + 1 == n ? BG : i + 1 < n ? GRN : DIM); }
}
static void num(int y, int n, const char *t, const char *u) { char b[4]; snprintf(b, sizeof b, "%d", n); box(10, y, 16, 17, DIM); text(14, y, 1, b, HI); text(34, y, 1, t, HI); if (u) text(34, y + 15, 1, u, GRN); }
static void cable(int y, int on)      /* a little FunKey and a plug that comes to it */
{
    int k = on ? 0 : 14 + ((int)(SDL_GetTicks() / 120) % 12), x = 92;
    box(x - 34, y, 34, 32, GRN); box(x - 29, y + 4, 24, 15, BG); box(x - 28, y + 23, 5, 5, BG); box(x - 12, y + 23, 5, 5, BG);
    box(x + k, y + 11, 10, 10, HI); box(x + 10 + k, y + 8, 18, 16, GRN); box(x + 28 + k, y + 14, W - x - 28 - k, 4, GRN);
}
static prog_t P; static unsigned long long w0; static int by_dock, hold;
static void draw(void)
{
    char b[60]; int i, j; for (i = 0; i < W * H; i++) fb[i] = BG;
    switch (mode) {
    case HELLO: mid(12, 3, "WELCOME", HI); mid(66, 1, "In 3 steps this FunKey gets", GRN); mid(82, 1, "your games.", GRN);
        num(110, 1, "Scan a QR with your phone", NULL); num(134, 2, "Type a code", NULL); num(158, 3, "Plug in the cable", NULL); mid(190, 1, "It takes a few minutes.", DIM); keys("A START", "START SKIP"); break;
    case QR: steps(1); box(23, 21, 194, 194, WHT); for (j = 0; j < 29; j++) for (i = 0; i < 29; i++) if (qrm[j][i] & 1) box(33 + i * 6, 31 + j * 6, 6, 6, C(0)); keys("SCAN WITH PHONE", "A NEXT"); break;
    case CODE: steps(2); mid(30, 1, "Type this on the page:", GRN); box(12, 52, 216, 56, C(0x0a3018)); snprintf(b, sizeof b, "%.4s", code); text(20, 56, 3, b, HI); box(115, 78, 10, 3, DIM); text(W - 20 - 96 + 4, 56, 3, code + 5, HI);
        mid(120, 1, "No phone? On a computer open", GRN); mid(136, 1, "error.blue/my", HI); mid(168, 1, "Keep the code to yourself:", DIM); mid(184, 1, "it opens your page.", DIM); keys("B BACK", "A NEXT"); break;
    case PLUG: steps(3); cable(28, 0); mid(68, 1, "Plug it in now. USB is on.", HI);
        text(10, 94, 1, "IN A COMPUTER", AMB); text(10, 110, 1, "Open error.blue/my there", GRN); text(10, 125, 1, "and press SYNC NOW.", GRN);
        text(10, 151, 1, "OR IN THE ERROR.SYNC DOCK", AMB); text(10, 167, 1, "Just wait. It does the rest.", GRN); mid(194, 1, hold ? "Cable still in? Take it out" : SDL_GetTicks() / 600 & 1 ? "Waiting for the cable..." : "Waiting for the cable", hold ? AMB : DIM); keys("B BACK", "START SKIP"); break;
    case ONLYPOWER: steps(3); cable(30, 1); mid(74, 2, "ONLY POWER", AMB); mid(112, 1, "This cable charges, but no", GRN); mid(128, 1, "computer or dock answers.", GRN); mid(154, 1, "Use a cable that also does", HI); mid(170, 1, "data, in a computer or dock.", HI); keys("B BACK", "START SKIP"); break;
    case ON: steps(3); mid(24, 2, "CONNECTED", HI); text(10, 60, 1, "On this computer:", GRN); num(80, 1, "Open error.blue/my", "in Chrome or Edge"); snprintf(b, sizeof b, "Type %s", code); num(115, 2, b, NULL); num(137, 3, "Press SYNC NOW and", "choose the FunKey's drive");
        mid(175, 1, "In the dock? Just wait.", DIM); mid(196, 1, "Don't unplug yet", AMB); keys("B CODE", "A STOP USB"); break;
    case BUSY: steps(3); mid(30, 2, "SYNCING", HI); box(12, 74, 216, 24, DIM); box(14, 76, 212, 20, BG); i = P.pct < 0 ? 0 : P.pct > 100 ? 100 : P.pct; box(16, 78, 208 * i / 100, 16, GRN); snprintf(b, sizeof b, "%d%%", i); mid(102, 1, b, HI);
        snprintf(b, sizeof b, "%.28s", P.title); mid(124, 1, b, GRN); snprintf(b, sizeof b, "%.28s", P.detail); mid(140, 1, b, DIM); mid(172, 2, "DON'T UNPLUG", SDL_GetTicks() / 500 & 1 ? AMB : C(0xa87a20)); keys("IT SAYS WHEN", "IT IS DONE"); break;
    case COPIED: steps(3); mid(28, 2, "COPIED", HI); mid(64, 1, "One more thing. On the", GRN); mid(80, 1, "computer:", GRN); num(104, 1, "Eject the FunKey's drive", NULL); text(34, 121, 1, "Windows: right-click it", DIM); text(34, 136, 1, "Mac: the arrow next to it", DIM); num(160, 2, "Look here again", NULL); mid(192, 1, "Don't unplug yet", AMB); keys("", "A I DID THAT"); break;
    case BACK: mid(86, 2, "ONE MOMENT", HI); mid(124, 1, "The FunKey takes its card", GRN); mid(140, 1, "back.", GRN); mid(180, 1, "Don't unplug yet", AMB); break;
    case DONE: for (i = 0; i < 22; i++) { box(88 + i, 34 + i, 9, 9, GRN); } for (i = 0; i < 46; i++) box(109 + i, 55 - i, 9, 9, GRN); mid(82, 3, "DONE", HI); mid(134, 1, "You can unplug it now.", HI); mid(158, 1, "Your games are in the menu.", GRN); mid(182, 1, "New ones come the next time", DIM); mid(197, 1, "it syncs.", DIM); keys("", "A PLAY"); break;
    case FAILED: steps(3); mid(30, 2, "NOT ALL OF IT", AMB); mid(70, 1, "Something didn't come over.", GRN); if (by_dock) { mid(100, 1, "The dock tries again by", HI); mid(116, 1, "itself in a minute.", HI); } else { mid(100, 1, "Press SYNC NOW again on the", HI); mid(116, 1, "page. It goes on from here.", HI); } mid(160, 1, "Don't unplug yet", AMB); keys("", "A STOP USB"); break;
    case EARLY: steps(3); mid(30, 1, "THE CABLE CAME OUT", AMB); mid(50, 1, "before it was done.", AMB); cable(78, 0); mid(128, 1, "No problem. Plug it in", HI); mid(144, 1, "again and sync once more:", HI); mid(160, 1, "it goes on where it stopped.", HI); keys("B BACK", "START SKIP"); break;
    case NOUSB: steps(3); mid(40, 2, "USB IS BUSY", AMB); mid(84, 1, "Take the cable out, wait a", HI); mid(100, 1, "moment and plug it in again.", HI); keys("B BACK", "A TRY AGAIN"); break;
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
/* ---- the cable ---- */
static int lent, seq0, got, powered; static uint32_t quiet, next_; static unsigned long long wl;
static void base(void) { prog_t p; seq0 = prog_read(&p) ? p.seq : 0; memset(&P, 0, sizeof P); got = 0; w0 = wl = usb_wrote(); quiet = SDL_GetTicks(); }
static int take(void)                 /* the card comes back; 0 = the computer still holds it */
{
    int i, was = mode; mode = BACK; draw(); for (i = 0; i < 6; i++) { if (usb_back()) { lent = 0; return 1; } SDL_Delay(700); } mode = was; return 0;
}
static void finish(void) { if (lent && !take()) return; put("done", "1\n"); running = 0; }
static void ended(int whole) { hold = 1; if (whole) { put("done", "1\n"); mode = DONE; } else mode = PLUG; }
static void usb(void)                 /* twice a second: what does the cable do? */
{
    prog_t p; int host = usb_host(), pw = usb_power(); unsigned long long w; uint32_t now = SDL_GetTicks();
    if (!pw) { powered = 0; if (!lent) hold = 0; }
    else if (!powered) powered = now ? now : 1;
    if (!lent) {
        if (host && !hold && mode != NOUSB && mode != DONE) { base(); if (usb_lend()) { lent = 1; mode = ON; } else { hold = 1; mode = NOUSB; } }
        else if (pw && !host && mode == PLUG && now - powered > 6000) mode = ONLYPOWER; else if ((!pw || host) && mode == ONLYPOWER) mode = PLUG; else if (!pw && mode == NOUSB) mode = PLUG;
        return;
    }
    if (!usb_lent()) { int all = got == 2; if (take()) ended(all); return; }        /* ejected on the computer */
    if (!host) { int all = got == 2, mid_ = got == 1; if (take()) { ended(all); if (mid_) mode = EARLY; hold = pw; } return; }   /* pulled out */
    w = usb_wrote(); if (w != wl) { wl = w; quiet = now; }
    if (prog_read(&p) && p.seq != seq0 && p.state) {
        P = p; by_dock = p.dock; got = p.state; if (mode != CODE) mode = p.state == 1 ? BUSY : p.state == 2 ? COPIED : FAILED;
        if (p.state == 2 && p.dock && now - quiet > 4000 && take()) ended(1);      /* the dock has written everything: no eject needed */
    }
}
static volatile sig_atomic_t lid; static void on_usr1(int s) { (void)s; lid = 1; }
static void press(SDLKey k)
{
    int a = k == SDLK_a, b = k == SDLK_b, st = k == SDLK_s || k == SDLK_RETURN;
    if (SDL_GetTicks() - t0 < 250) return;             /* not the press that started it */
    if (k == SDLK_q || k == SDLK_ESCAPE) st = 1;
    if (st && mode != BUSY && mode != BACK && mode != COPIED && mode != FAILED) { finish(); return; }
    switch (mode) {
    case HELLO: if (a) mode = QR; break;
    case QR: if (a) mode = CODE; break;
    case CODE: if (a) mode = lent ? ON : PLUG; else if (b) mode = QR; break;
    case PLUG: case ONLYPOWER: case EARLY: if (b) mode = CODE; break;
    case ON: if (b) mode = CODE; else if (a && take()) ended(0); break;
    case COPIED: if (a && take()) ended(1); break;
    case FAILED: if (a && take()) ended(0); break;
    case NOUSB: if (a) { hold = 0; mode = PLUG; } else if (b) mode = CODE; break;
    case DONE: if (a) finish(); break;
    }
}
int main(int argc, char **argv)
{
    (void)argc; (void)argv; if (chdir("/")) { }
#ifdef FUNKEY
    { char c[64]; snprintf(c, sizeof c, "pid record %d", (int)getpid()); if (system(c)) { } }
#endif
    snprintf(dir, sizeof dir, "%s", getenv("MF_DIR") ? getenv("MF_DIR") : "/mnt/FunKey/.errorlink"); mkdir(dir, 0755); signal(SIGUSR1, on_usr1);
    had = load(); if (!had) make(); ready(); mode = had ? QR : HELLO;
    if (SDL_Init(SDL_INIT_VIDEO) < 0) return 1;
    if (!(scr = SDL_SetVideoMode(W, H, 16, SDL_SWSURFACE))) { SDL_Quit(); return 1; }
    SDL_ShowCursor(SDL_DISABLE); t0 = SDL_GetTicks();
#ifdef TEST
    { char l[200]; setvbuf(stdout, NULL, _IOLBF, 0); t0 -= 1000; while (running && fgets(l, sizeof l, stdin)) { l[strcspn(l, "\n")] = 0; if (!strncmp(l, "key ", 4)) press((SDLKey)l[4]); else if (!strcmp(l, "usb")) usb(); else if (!strncmp(l, "shot ", 5)) { draw(); SDL_SaveBMP(scr, l + 5); } else if (!strncmp(l, "wait ", 5)) SDL_Delay(atoi(l + 5)); printf("%d %d %d %s\n", mode, lent, running, id); } return 0; }
#endif
    while (running) {
        SDL_Event e; while (SDL_PollEvent(&e)) { if (e.type == SDL_QUIT) running = 0; if (e.type == SDL_KEYDOWN) press(e.key.keysym.sym); }
        if (lid) {                                       /* the lid closed: off, and the next start shows this again. Not while a computer has the card */
#ifdef FUNKEY
            if (system("powerdown handle")) { }
            if (!lent) { SDL_Quit(); execlp("powerdown", "powerdown", "now", (char *)NULL); }
#endif
            lid = 0;
        }
        if ((int32_t)(SDL_GetTicks() - next_) >= 0) { usb(); next_ = SDL_GetTicks() + 500; }
        draw(); SDL_Delay(50);
    }
    SDL_Quit(); return 0;
}
