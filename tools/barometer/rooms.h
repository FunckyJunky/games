/* rooms.h - the eight floors.  A room is a real box seen from the front, a little from above: back wall, side wall, ceiling, floor, things at their own depth. */
enum { CELLAR, LOBBY, KITCHEN, BALL, BATHS, LIBR, GARDEN, SIX, NF };
static const char *FN[NF] = { "CELLAR", "LOBBY", "KITCHEN", "BALLROOM", "BATHS", "LIBRARY", "GARDEN", "FLOOR 6" };
static const char *FS[NF] = { "C", "L", "1", "2", "3", "4", "5", "6" };
#define WW 130
#define WHH 54
#define RH 70
#define FH 80                 /* one floor to the next */
#define BK .76f               /* size of the back wall */
#define VX 66
typedef struct { Sp s; float x, z; } Obj;
typedef struct { float x, y, r, k; u32 c; int fl; } Lamp;
typedef struct { int x, y, w, h, k; } Win;      /* k 0 window, 1 arched */
typedef struct { u32 *c; uint8_t *n; Obj o[10]; int no; Lamp l[5]; int nl; Win w[6]; int nw; u32 side, side2, ceil, fa, fb; int fk, gloss, sg; } Room;
static Room RM[NF];
static u32 wc[WW * WHH]; static int8_t hh[WW * WHH];
static void wr(int x, int y, int w, int h, u32 c, int z) { int i, j; for (j = y < 0 ? 0 : y; j < y + h && j < WHH; j++) for (i = x < 0 ? 0 : x; i < x + w && i < WW; i++) { wc[j * WW + i] = c; hh[j * WW + i] = z; } }
static void wdisc(int x, int y, float r, u32 c, int z, int round) { int i, j; for (j = -(int)r - 1; j <= r + 1; j++) for (i = -(int)r - 1; i <= r + 1; i++) { float d = i * i + j * j; if (d <= r * r + .4f && x + i >= 0 && x + i < WW && y + j >= 0 && y + j < WHH) { wc[(y + j) * WW + x + i] = c; hh[(y + j) * WW + x + i] = z + (round ? (int)(sqrtf(maxf(0, r * r - d)) * .8f) : 0); } } }
static void wpipe(int x, int y, int len, int th, int vert, u32 c, int z) { int k; for (k = 0; k < th; k++) { int q = (int)(sqrtf(maxf(0, .25f - (k + .5f - th * .5f) * (k + .5f - th * .5f) / (float)(th * th))) * 2 * 3); if (vert) wr(x + k, y, 1, len, c, z + q); else wr(x, y + k, len, 1, c, z + q); } }
static void wwin(Room *r, int x, int y, int w, int h, int k, u32 frame) { wr(x - 2, y - 2, w + 4, h + 4, frame, 3); wr(x - 3, y + h + 1, w + 6, 2, frame, 5); wr(x, y, w, h, SH_(0x203050, 1), 0); r->w[r->nw].x = x; r->w[r->nw].y = y; r->w[r->nw].w = w; r->w[r->nw].h = h; r->w[r->nw++].k = k; }
static void lamp(Room *r, float x, float y, float rad, u32 c, float k, int fl) { Lamp *l = &r->l[r->nl++]; l->x = x; l->y = y; l->r = rad; l->c = c; l->k = k; l->fl = fl; }
static void put(Room *r, int w, int h, float x, float z, float S) { Obj *o = &r->o[r->no++]; o->s = bake(w, h, w / 2, h - 2, S, 0); o->x = x; o->z = z; }
static u32 jit(u32 c, int a, int b, float k) { float q = 1 - k + 2 * k * rnd(a, b); return (c & 0xff000000u) | (scl(c, q) & 0xffffff); }
static void wall_done(Room *r)                   /* relief -> directions; old paint on the edges */
{
    int x, y; r->c = malloc(WW * WHH * 4); r->n = malloc(WW * WHH);
    for (y = 0; y < WHH; y++) for (x = 0; x < WW; x++) {
#define HX(a, b) hh[((b) < 0 ? 0 : (b) > WHH - 1 ? WHH - 1 : (b)) * WW + ((a) < 0 ? 0 : (a) > WW - 1 ? WW - 1 : (a))]
        int nx = (HX(x - 1, y) - HX(x + 1, y)) * 2, ny = (HX(x, y + 1) - HX(x, y - 1)) * 2; u32 c = wc[y * WW + x]; float w = n1(x * .23f + y * .11f, 60 + (y >> 2));
        if ((nx || ny) && w > .72f) { c = mixc(c | 0xff000000u, C(0xe8d0a8), .22f) & 0xffffff; ny += 1; }             /* wear where edges are touched */
        if (y > WHH - 7) c = (c & 0xff000000u) | (scl(c, .82f + .02f * (WHH - y)) & 0xffffff);                          /* dirt gathers low */
        nx = nx < -7 ? -7 : nx > 7 ? 7 : nx; ny = ny < -7 ? -7 : ny > 7 ? 7 : ny; r->c[y * WW + x] = c; r->n[y * WW + x] = NR(nx, ny); }
    memset(hh, 0, sizeof hh);
}
static void number(Room *r, int f) { (void)r; { int i, j, k = FS[f][0] - 32, w = fb_i[k].w; const uint8_t *d = fb_d + fb_i[k].o; wdisc(12, 17, 10, SH_(0xc89a4a, 90), 2, 0); wdisc(12, 17, 8.4f, 0x2c1830, 0, 0); for (j = 0; j < fb_H; j++) for (i = 0; i < w; i++) if (d[j * w + i] > 110) { int X = 12 - w / 2 + i, Y = 5 + j; if (X >= 0 && Y >= 0 && Y < WHH) { wc[Y * WW + X] = 0x90ffd890u; hh[Y * WW + X] = 1; } } } }
static void rooms_bake(void)
{
    int i, j, x, y; Room *r; Prim *p; memset(RM, 0, sizeof RM);
    /* ---- CELLAR ---- */
    r = &RM[CELLAR]; for (y = 0; y < WHH; y++) for (x = 0; x < WW; x++) { int cy = y / 6, bxx = x + (cy & 1) * 6, m = y % 6 == 5 || bxx % 12 == 11; wc[y * WW + x] = m ? 0x3a2c38 : jit(0x8a5a50, bxx / 12, cy, .16f); hh[y * WW + x] = m ? 0 : 1; }
    wpipe(0, 5, WW, 6, 0, SH_(0xb87a48, 80), 2); wpipe(84, 8, 46, 5, 1, SH_(0xb87a48, 80), 2); wpipe(24, 14, 80, 3, 0, SH_(0x7a8a90, 80), 2); wpipe(24, 14, 40, 3, 1, SH_(0x7a8a90, 80), 2); for (i = 0; i < 5; i++) wr(14 + i * 24, 4, 3, 8, SH_(0xd8a868, 90), 7); wdisc(105, 28, 6, SH_(0xd8b060, 90), 4, 0); wdisc(105, 28, 4.6f, 0xf0e6d0, 2, 0); wr(105, 25, 1, 4, 0xa03020, 2); number(r, 0); wall_done(r);
    p = tz(0, -46, 44, 0, 48, 0, SH_(0x5a6a78, 60)); p->pat = 4; p->c2 = SH_(0xb0643a, 30); el(0, -46, 0, 22, 8, SH_(0x64748a, 60)); bx(-12, -26, 24, 18, 18, SH_(0x30343e, 60)); bx(-9, -23, 18, 12, 19, EM(0xff8a2a)); for (i = 0; i < 4; i++) bx(-8 + i * 5, -23, 1.6f, 12, 20, 0x30343e); bx(-22, -36, 44, 2, 17, SH_(0xd0a050, 100)); bx(-6, -62, 12, 16, -2, SH_(0xb87a48, 80)); el(12, -38, 18, 5, 5, SH_(0xe0c070, 100)); el(12, -38, 20, 3.6f, 3.6f, 0xf4ecd8); put(r, 58, 66, 200, .15f, .95f);
    bx(-9, -14, 18, 14, 0, 0x8a5a34); bx(-8, -12, 16, 2, 1, 0x6a4024); bx(-8, -6, 16, 2, 1, 0x6a4024); cp(-4, -16, 2, 4, -17, 2, 2, 0xc8c0b0); put(r, 26, 24, 132, .12f, 1);
    lamp(r, 196, 54, 120, 0xff8a3a, 1.05f, 2); lamp(r, 110, 18, 74, 0xffd8a0, .55f, 0); r->side = 0x6a4442; r->side2 = 0x4a3236; r->ceil = 0x4a3640; r->fa = 0x6a5a5e; r->fb = 0x5a4c54; r->fk = 0; r->gloss = 90; r->sg = 70;
    /* ---- LOBBY ---- */
    r = &RM[LOBBY]; for (y = 0; y < WHH; y++) for (x = 0; x < WW; x++) { int pn_ = x % 26; wc[y * WW + x] = y > 32 ? (pn_ < 2 ? SH_(0x7a4426, 50) : 0x5e3220) : ((x / 3 + y / 4) & 1) ? 0x8e2f42 : 0x86293c; hh[y * WW + x] = y > 32 ? (pn_ < 3 ? 2 : y > 36 && y < 50 && pn_ > 5 && pn_ < 23 ? 2 : 0) : 0; }
    wr(0, 31, WW, 3, SH_(0xd8a850, 100), 3); wr(0, 0, WW, 3, SH_(0xd8a850, 100), 3); wdisc(58, 17, 14, SH_(0xe0b058, 110), 4, 0); wdisc(58, 17, 12, 0xf6ead0, 2, 0); for (i = 0; i < 9; i++) { float a = -2.3f + i * .575f; wr(58 + (int)(sn(a) * 10), 17 - (int)(cs(a) * 10), 1 + (i == 4), 2, 0x5a2030, 2); } wr(36, 35, 1, 1, 0, 0); wwin(r, 92, 6, 24, 24, 0, SH_(0xc8984a, 90)); number(r, 1); wall_done(r);
    bx(-26, -24, 52, 24, 0, 0x7a4426); bx(-28, -26, 56, 4, 3, SH_(0xe0b058, 110)); for (i = 0; i < 4; i++) bx(-22 + i * 12, -18, 9, 14, 2, SH_(0x90542e, 40)); el(-16, -28, 4, 4, 3, SH_(0xffd870, 127)); bx(6, -30, 12, 5, 2, 0xb04050); bx(7, -31, 10, 2, 2, 0xf0e6d0); put(r, 60, 36, 178, .1f, 1);
    tz(0, -14, 9, 0, 7, 0, SH_(0xc07040, 80)); for (i = 0; i < 7; i++) cp(0, -13, 1.2f, (i - 3) * 4.2f, -28 - (i & 1) * 5 + absf(i - 3) * 2, .6f, i, 0x4a9a5a); put(r, 34, 42, 100, .1f, 1);
    lamp(r, 150, 8, 130, 0xffc070, 1.1f, 0); lamp(r, 186, 38, 50, 0xffd890, .5f, 0); r->side = 0x7a2438; r->side2 = 0x5e3220; r->ceil = 0x6a3a3a; r->fa = 0xe8dcc8; r->fb = 0x4a2438; r->fk = 1; r->gloss = 110; r->sg = 60;
    /* ---- KITCHEN ---- */
    r = &RM[KITCHEN]; for (y = 0; y < WHH; y++) for (x = 0; x < WW; x++) { int m = x % 6 == 5 || y % 6 == 5; wc[y * WW + x] = m ? 0xa89a90 : y > 24 && y < 30 ? SH_(0x2f8a88, 60) : jit(SH_(0xc9b89c, 50), x / 6, y / 6, .06f); hh[y * WW + x] = m ? 0 : 1; }
    wpipe(30, 6, 66, 2, 0, SH_(0xb0b8c4, 100), 4); for (i = 0; i < 5; i++) { int X = 36 + i * 13; wr(X, 8, 1, 6, 0x6a6a74, 3); wdisc(X, 17 + (i & 1), 4 + (i & 1), SH_(0xd87a40, 120), 2, 1); } wwin(r, 104, 6, 20, 18, 0, 0xd8cdb8); number(r, 2); wall_done(r);
    bx(-20, -26, 40, 26, 0, SH_(0x384058, 50)); bx(-21, -28, 42, 4, 2, SH_(0x8a94a8, 90)); bx(-16, -20, 22, 14, 2, SH_(0x20242e, 50)); bx(-13, -17, 16, 8, 3, EM(0xff9a3a)); for (i = 0; i < 3; i++) el(10 + (i % 2) * 5, -20 + i * 5, 3, 1.8f, 1.8f, SH_(0xf0d080, 100)); tz(-7, -41, 16, -28, 15, 3, SH_(0xd87a40, 110)); bx(-16, -39, 18, 2, 12, SH_(0xf0a060, 110)); cp(1, -36, 1, 6, -37, 1, 6, SH_(0xf0a060, 110)); put(r, 46, 48, 136, .1f, 1);
    bx(-13, -44, 26, 44, 0, SH_(0x9fbcc4, 80)); bx(-11, -42, 22, 14, 2, SH_(0xb4d0d6, 90)); bx(-11, -26, 22, 24, 2, SH_(0xb4d0d6, 90)); bx(7, -38, 2, 8, 4, SH_(0x8a94a8, 110)); bx(7, -22, 2, 10, 4, SH_(0x8a94a8, 110)); put(r, 32, 48, 176, .08f, 1);
    lamp(r, 128, 34, 70, 0xff9a4a, .75f, 2); lamp(r, 160, 6, 125, 0xffe6b8, .95f, 0); r->side = 0x2f7a7a; r->side2 = 0xc8bca8; r->ceil = 0x8a7a70; r->fa = 0xc05a3c; r->fb = 0xa84c34; r->fk = 1; r->gloss = 60; r->sg = 40;
    /* ---- BALLROOM ---- */
    r = &RM[BALL]; for (y = 0; y < WHH; y++) for (x = 0; x < WW; x++) { wc[y * WW + x] = (x % 32 < 2) ? SH_(0xe0b860, 110) : ((x + y) % 8 == 0 || (x - y + 800) % 8 == 0) ? 0x3a4a8a : 0x2c3872; hh[y * WW + x] = (x % 32 < 3) ? 3 : 0; }
    wr(0, 0, WW, 4, SH_(0xe0b860, 110), 4); wr(0, 44, WW, 2, SH_(0xe0b860, 110), 3); wwin(r, 36, 7, 18, 34, 1, SH_(0xe0b860, 110)); wwin(r, 68, 7, 18, 34, 1, SH_(0xe0b860, 110)); wwin(r, 100, 7, 18, 34, 1, SH_(0xe0b860, 110));
    for (j = 0; j < 4; j++) for (i = 0; i < 7; i++) { int X = 28 + j * 32 + i - (j ? 3 : 0); if (X < WW) wr(X, 5, 1, 40 - (i == 3 ? 0 : 2), 0xa02a48, 2 + ((i & 1) ? 2 : 0)); } number(r, 3); wall_done(r);
    bx(-22, -20, 44, 7, 0, SH_(0x201830, 120)); p = cp(-18, -20, 1, 22, -36, 1, -3, SH_(0x2a2040, 120)); cp(-20, -20, 1, -16, -34, 1.4f, -3, SH_(0x2a2040, 120)); cp(-16, -34, 1.4f, 20, -36, 1.4f, -3, SH_(0x2a2040, 120)); for (i = 0; i < 12; i++) bx(-22 + i, -34 + (12 - i) * .2f, 40 - i, 14, -4, SH_(0x261c3a, 120)); bx(-24, -14, 30, 3, 5, 0xf4ecdc); for (i = 0; i < 9; i++) bx(-23 + i * 3.2f, -14, 1.2f, 1.6f, 6, 0x201830); cp(-18, -12, 1.6f, -18, 0, 1.4f, 2, SH_(0x201830, 120)); cp(18, -14, 1.6f, 18, 0, 1.4f, 2, SH_(0x201830, 120)); put(r, 52, 42, 176, .12f, 1);
    cp(0, -40, .5f, 0, -30, .5f, 0, SH_(0xe0b860, 110)); cp(-14, -26, 1, 14, -26, 1, 0, SH_(0xe0b860, 120)); el(0, -27, 0, 4, 4, SH_(0xf0cc70, 120)); for (i = 0; i < 5; i++) { cp((i - 2) * 7, -26, .8f, (i - 2) * 7, -29, .8f, 1, 0xf6f0e0); el((i - 2) * 7, -31.4f, 2, 1.1f, 2, EM(0xffdf90)); el((i - 2) * 7, -22.6f, 2, 1.2f, 1.7f, SH_(0xcfe8ff, 127)); } put(r, 40, 44, 142, .4f, 1);
    lamp(r, 142, 22, 135, 0xffd28a, 1.15f, 1); r->side = 0x26306a; r->side2 = 0xb08a48; r->ceil = 0x3a3a62; r->fa = 0xb87a48; r->fb = 0xa0663a; r->fk = 2; r->gloss = 120; r->sg = 80;
    /* ---- BATHS ---- */
    r = &RM[BATHS]; for (y = 0; y < WHH; y++) for (x = 0; x < WW; x++) { int m = x % 4 == 3 || y % 4 == 3; u32 c = ((x / 4) * 7 + (y / 4) * 3) % 11 < 2 ? 0x7fe0d0 : ((x / 4) + (y / 4) * 5) % 7 < 2 ? 0x2a8aa0 : 0x3fb0b4; if (y / 4 == 3 || y / 4 == 4) c = ((x / 4 + y / 4) & 1) ? 0xf0d890 : 0x20688a; wc[y * WW + x] = m ? 0x2a6a78 : jit(SH_(c, 80), x / 4, y / 4, .1f); hh[y * WW + x] = m ? 0 : 1; }
    wdisc(56, 24, 12, SH_(0xe8c070, 120), 4, 0); wdisc(56, 24, 10, SH_(0x9ac8d8, 120), 1, 0); for (i = 0; i < 9; i++) wr(50 + i, 28 - i, 2, 1, SH_(0xe8fbff, 120), 1); wwin(r, 100, 8, 20, 20, 0, SH_(0xe8c070, 100)); number(r, 4); wall_done(r);
    tz(0, -20, 58, -4, 46, 0, SH_(0xf4f0ea, 110)); el(-20, -4, 4, 4, 4, SH_(0xe8c070, 120)); el(20, -4, 4, 4, 4, SH_(0xe8c070, 120)); cp(-29, -20, 1.8f, 29, -20, 1.8f, 20, SH_(0xffffff, 120)); bx(-27, -22, 54, 2, 10, EM(0x5fd0e0)); cp(26, -20, 1.2f, 26, -31, 1.2f, 2, SH_(0xe8c070, 120)); cp(26, -31, 1.2f, 19, -31, 1.2f, 2, SH_(0xe8c070, 120)); el(-12, -24, 12, 3.4f, 2.6f, 0xffd23c); el(-14.6f, -27.4f, 13, 2.2f, 2, 0xffd23c); bx(-18.6f, -27.6f, 2.4f, 1.2f, 14, 0xff8a3a); el(-15, -28, 15, .6f, .6f, 0x201020); put(r, 66, 38, 156, .16f, 1);
    lamp(r, 112, 14, 110, 0xffe0b0, .8f, 0); lamp(r, 160, 50, 70, 0x60e8f0, .6f, 3); r->side = 0x2a8a98; r->side2 = 0x1f6078; r->ceil = 0x4a7a86; r->fa = 0xdce8e4; r->fb = 0x2a7a90; r->fk = 1; r->gloss = 127; r->sg = 110;
    /* ---- LIBRARY ---- */
    r = &RM[LIBR]; for (y = 0; y < WHH; y++) for (x = 0; x < WW; x++) { wc[y * WW + x] = 0x3a2018; hh[y * WW + x] = 0; }
    for (j = 0; j < 4; j++) { static const u32 BC[8] = { 0xb0403a, 0x3a7a5a, 0x3a5a9a, 0xc89a40, 0x7a3a6a, 0xd8c8a0, 0x4a8a94, 0x8a5030 }; x = 1; i = 0; while (x < WW - 2) { int w = 2 + (int)(rnd(i, j + 50) * 3), h = 8 + (int)(rnd(i, j + 70) * 3); if (rnd(i, j + 90) > .08f) { u32 c = BC[(int)(rnd(i, j + 80) * 8) & 7]; wr(x, 1 + j * 13 + 11 - h, w, h, c, 2); wr(x, 1 + j * 13 + 13 - h, w, 1, SH_(0xe8c870, 100), 2); } x += w; i++; } wr(0, 12 + j * 13, WW, 2, SH_(0x8a5430, 50), 5); }
    for (i = 0; i < 4; i++) wr(23 + i * 34, 0, 3, WHH, SH_(0x8a5430, 50), 6); wdisc(12, 17, 11, 0x5a3420, 3, 0); number(r, 5); wall_done(r);
    bx(-20, -40, 40, 40, 0, 0x8a7a78); bx(-23, -43, 46, 5, 4, 0xb0a098); bx(-13, -28, 26, 28, 1, 0x201418); for (i = 0; i < 5; i++) cp(-8 + i * 4, -3, 2.6f, -7 + i * 3.6f, -13 - (i * 7 % 5) * 2, .5f, 4 + (i & 1), i & 1 ? EM(0xffc040) : EM(0xff7a2a)); cp(-9, -2, 1.8f, 9, -3, 1.8f, 8, 0x5a3420); tz(-14, -52, 4, -43, 5, 4, SH_(0xe0b058, 110)); el(12, -47, 4, 4, 4, SH_(0x5a9ab8, 110)); put(r, 50, 58, 192, .06f, 1);
    bx(-10, -28, 20, 28, 0, 0x7a2c3a); el(0, -28, 0, 10, 5, 0x7a2c3a); bx(-9, -13, 18, 6, 5, 0x9a3a48); cp(-10, -14, 3, -10, -3, 2.6f, 6, 0x8a3242); cp(10, -14, 3, 10, -3, 2.6f, 6, 0x8a3242); put(r, 32, 38, 146, .3f, 1);
    lamp(r, 190, 50, 105, 0xff9440, 1.05f, 2); lamp(r, 116, 16, 84, 0xb8e890, .6f, 0); r->side = 0x5a3020; r->side2 = 0x44241a; r->ceil = 0x4a2c22; r->fa = 0x9a2f3a; r->fb = 0x7a2434; r->fk = 3; r->gloss = 20; r->sg = 40;
    /* ---- GARDEN ---- */
    r = &RM[GARDEN]; for (y = 0; y < WHH; y++) for (x = 0; x < WW; x++) { wc[y * WW + x] = y > 40 ? (jit(0x8a6a50, (x + (y / 5 % 2) * 5) / 10, y / 5, .15f)) : 0x9ab8a0; hh[y * WW + x] = y > 40 ? ((x + (y / 5 % 2) * 5) % 10 < 9 && y % 5 ? 1 : 0) : 2; } for (i = 0; i < 4; i++) wwin(r, 26 + i * 26, 3, 23, 34, 0, SH_(0xa8c8b0, 70)); number(r, 6); wall_done(r);
    for (j = 0; j < 3; j++) { int q; bx(-15, -8, 30, 8, 2, 0x9a5a3a); bx(-16, -9, 32, 2.4f, 4, 0xb87048); for (i = 0; i < 8; i++) { float X = -13 + i * 3.7f, h = 9 + rnd(i, j + 300) * (j == 1 ? 24 : 13); cp(X, -8, .9f, X + (rnd(i, j + 310) - .5f) * 6, -8 - h, .6f, i & 3, 0x3f8a4a); for (q = 1; q < 4; q++) el(X + (q & 1 ? 2.4f : -2.4f), -8 - h * q / 4, 2 + (i & 1), 2.6f, 1.5f, q & 1 ? 0x58aa50 : 0x3f8f58); el(X + (rnd(i, j + 310) - .5f) * 6, -9 - h, 5, 2.2f, 2, j == 0 ? 0xe86a8a : j == 1 ? 0x6ab85a : 0xf0c050); } put(r, 44, 46, 104 + j * 46, .1f + .1f * (j & 1), 1); }
    cp(0, -44, .5f, 0, -30, .5f, 0, 0x4a3a30); tz(0, -30, 5, -26, 10, 1, SH_(0xc89040, 100)); tz(0, -26, 8, -18, 8, 0, EM(0xffe090)); tz(0, -18, 10, -16, 8, 1, SH_(0xc89040, 100)); put(r, 16, 46, 168, .45f, 1);
    lamp(r, 168, 26, 110, 0xffd080, .95f, 0); lamp(r, 100, 10, 90, 0x80a8ff, .45f, 0); r->side = 0x7a9a80; r->side2 = 0x8a6a50; r->ceil = 0x7aa088; r->fa = 0x6a7a4a; r->fb = 0x7a6248; r->fk = 4; r->gloss = 10; r->sg = 60;
    /* ---- FLOOR SIX ---- */
    r = &RM[SIX]; for (y = 0; y < WHH; y++) for (x = 0; x < WW; x++) { int fx = (x + (y / 12 % 2) * 7) % 14 - 7, fy = y % 12 - 6, q = fx * fx + fy * fy; wc[y * WW + x] = q < 3 ? 0xf0c0c8 : q < 8 ? 0xa8c8a0 : 0xbab2a4; } wr(0, 42, WW, 2, 0xf0eadc, 3); for (y = 44; y < WHH; y++) for (x = 0; x < WW; x++) { wc[y * WW + x] = 0xc4bcae; hh[y * WW + x] = x % 16 < 2 ? 0 : 1; } wwin(r, 58, 6, 40, 30, 0, 0xf4eee2); wr(77, 6, 2, 30, 0xf4eee2, 3); number(r, 7); wall_done(r);
    r->w[0].w = 19; r->w[1] = r->w[0]; r->w[1].x = 79; r->nw = 2;
    bx(-30, -14, 60, 12, 0, 0xc89a68); bx(-32, -30, 5, 30, 1, SH_(0xa87848, 60)); bx(27, -20, 5, 20, 1, SH_(0xa87848, 60)); cp(-26, -16, 4, 24, -15, 4, 4, 0xf4f0ea); for (i = 0; i < 6; i++) bx(-14 + i * 7, -18, 6.6f, 14, 6, i & 1 ? 0xa8d0b0 : 0xf0c8d0); el(-20, -20, 6, 7, 4, 0xffffff); put(r, 68, 36, 180, .2f, 1);
    bx(-8, -16, 16, 2, 2, SH_(0xa87848, 60)); cp(-6, -14, 1, -7, 0, 1, 0, 0xa87848); cp(6, -14, 1, 7, 0, 1, 0, 0xa87848); tz(-1, -25, 5, -16, 7, 3, SH_(0x9ac8d8, 110)); bx(2, -17.6f, 6, 1.4f, 5, 0xfff8e8); put(r, 22, 32, 118, .16f, 1);
    lamp(r, 142, 24, 130, 0xb8ccff, .75f, 0); r->side = 0xb8b0a4; r->side2 = 0xd8d2c4; r->ceil = 0xc8c0b4; r->fa = 0xb09070; r->fb = 0xa08260; r->fk = 2; r->gloss = 50; r->sg = 30;
}
