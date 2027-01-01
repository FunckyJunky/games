/* geo.h - what a house is made of.  Read by the baker (bake.c: every box, ball and cone becomes light and shade) and by the game (main.c: only where you can not walk,
 * what hides you, lamps, people, things to do).  Metres: x east, y north, z up.  Everything stands straight, so that up on the cross is always north. */
#ifndef GEO_H
#define GEO_H
enum { MA_NONE, MA_WOOD, MA_WOOD2, MA_DARKW, MA_TILE, MA_TILE2, MA_CARPET, MA_WALL, MA_WALL2, MA_WALL3, MA_TRIM, MA_WHITE, MA_RED, MA_BLUE, MA_GREEN, MA_YELL, MA_PINK, MA_BLACK, MA_STEEL, MA_BRASS, MA_CLOTH, MA_CLOTH2, MA_LEAF, MA_POT, MA_BOOKS, MA_PAPER, MA_RUG, MA_RUG2, MA_RUG3, MA_GLASS, MA_CREAK, MA_LAMP, MA_SCREEN, MA_FIRE, MA_STONE, MA_KEYS, MA_CREAM, MA_ORANGE, MA_SNOW, MA_BRICK, MA_BOARD, MA_FACE, MA_PICT, MA_STRING, MA_N };
#define GC .25f                                                    /* one cell of the walking grid */
#define GX 56
#define GY 52
enum { P_BOX, P_ELL, P_CYL };
typedef struct { uint8_t type, mat, nocam, yaw; float x, y, z, a, b, c, s, k; } Prim;       /* box: middle and half sizes; ell: middle and radii; cyl: foot, a = radius below, b = above, c = height */
typedef struct { float x, y, z, r, g, b, pow; int kind; const char *sw; float fx, fy; } Lamp;    /* kind 0 ball, 1 screen (shines south), 2 fire, 3 screen (shines north) */
typedef struct { float x0, y0, x1, y1; } Zone;
enum { WHO_SLEEP, WHO_WALK, WHO_SIT, WHO_DOG, WHO_GUEST, WHO_STAND };
typedef struct { int kind, look; float x, y, ang; int n; float p[12][3]; float spd; const char *say; } Actor;      /* p: x, y, wait */
enum { O_GO, O_PUT, O_SWITCH, O_CAT, O_EXIT, O_TALK, O_KNOCK, O_DO };
typedef struct { int kind; float x, y; int arg; const char *goal, *help; int vo; const char *verb, *after; } Obj;
typedef struct { float x, y; const char *t; } Find;
static struct {
    float wx, wy, ex, ey; int np; Prim p[900]; int nl; Lamp l[4]; int nc; Zone cr[16]; int na; Actor a[9]; int no; Obj o[12]; int nf; Find f[4]; int npl; float pl[6][2];
    uint8_t solid[GY][GX], tall[GY][GX]; float moon[3], moonp; int dim;
} HS;
static float COSY(int q) { return q == 0 ? 1 : q == 1 ? .7071f : q == 2 ? 0 : q == 3 ? .9239f : .9239f; }
static float SINY(int q) { return q == 0 ? 0 : q == 1 ? .7071f : q == 2 ? 1 : q == 3 ? .3827f : -.3827f; }
static Prim *P(int t, int m, float x, float y, float z, float a, float b, float c) { static Prim junk; Prim *p; if (HS.np >= 900) return &junk; p = &HS.p[HS.np++]; memset(p, 0, sizeof *p); p->type = t; p->mat = m; p->x = x; p->y = y; p->z = z; p->a = a; p->b = b; p->c = c; p->k = 1; return p; }
static Prim *B(float x0, float y0, float z0, float x1, float y1, float z1, int m) { return P(P_BOX, m, (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2, (x1 - x0) / 2, (y1 - y0) / 2, (z1 - z0) / 2); }
static Prim *BY(float cx, float cy, float z0, float w, float d, float h, int yaw, int m) { Prim *p = P(P_BOX, m, cx, cy, z0 + h / 2, w / 2, d / 2, h / 2); p->yaw = yaw; p->k = COSY(yaw); p->s = SINY(yaw); return p; }
static void E(float x, float y, float z, float a, float b, float c, int m) { P(P_ELL, m, x, y, z, a, b, c); }
static void Y(float x, float y, float z, float r0, float r1, float h, int m) { P(P_CYL, m, x, y, z, r0, r1, h); }
static void sol(float x0, float y0, float x1, float y1, float h)       /* you can not walk here; high things also stop a look */
{
    int i, j; for (j = 0; j < GY; j++) for (i = 0; i < GX; i++) { float cx = (i + .5f) * GC, cy = (j + .5f) * GC, e = .17f; if (cx > x0 - e && cx < x1 + e && cy > y0 - e && cy < y1 + e) HS.solid[j][i] = 1; if (h > 1.3f && cx > x0 - .12f && cx < x1 + .12f && cy > y0 - .12f && cy < y1 + .12f) HS.tall[j][i] = 1; }
}
#define CUT 1.0f
#define CEIL 2.35f
static int wallmat;
/* a wall with holes.  ax 0: along x at y = at; ax 1: along y at x = at.  The camera sees only the lower metre, light sees it all */
typedef struct { float a, b; int k; } Hole;       /* k 0 door, 1 window */
static void wbox(int ax, float at, float a, float b, float z0, float z1, int m, int nocam) { Prim *p; float t = .07f; if (b - a < .01f) return; p = ax ? B(at - t, a, z0, at + t, b, z1, m) : B(a, at - t, z0, b, at + t, z1, m); p->nocam = nocam; }
static void wall_(int ax, float at, float a, float b, const Hole *h, int n, int full)
{
    float p = a; int i; while (n > 0 && h[n - 1].a > b) n--;
    for (i = 0; i <= n; i++) {
        float e = i < n ? h[i].a : b; if (full) wbox(ax, at, p, e, 0, CEIL, wallmat, 0); else { wbox(ax, at, p, e, 0, CUT, wallmat, 0); wbox(ax, at, p, e, CUT, CEIL, wallmat, 1); }
        if (e > p) { if (ax) sol(at - .07f, p, at + .07f, e, 3); else sol(p, at - .07f, e, at + .07f, 3); if (full && !ax) { B(p, at - .11f, 0, e, at - .07f, .12f, MA_TRIM); } }
        if (i == n) break;
        if (h[i].k == 0) { wbox(ax, at, h[i].a, h[i].b, 2.0f, CEIL, wallmat, 1);                                     /* above a door */
            if (ax) { B(at - .10f, h[i].a - .05f, 0, at + .10f, h[i].a, CUT + .04f, MA_TRIM); B(at - .10f, h[i].b, 0, at + .10f, h[i].b + .05f, CUT + .04f, MA_TRIM); B(at - .08f, h[i].a, 0, at + .08f, h[i].b, .012f, MA_DARKW); }
            else { B(h[i].a - .05f, at - .10f, 0, h[i].a, at + .10f, full ? 2.05f : CUT + .04f, MA_TRIM); B(h[i].b, at - .10f, 0, h[i].b + .05f, at + .10f, full ? 2.05f : CUT + .04f, MA_TRIM); if (full) B(h[i].a - .05f, at - .10f, 2.0f, h[i].b + .05f, at + .10f, 2.06f, MA_TRIM); B(h[i].a, at - .08f, 0, h[i].b, at + .08f, .012f, MA_DARKW); } }
        else { float w = h[i].b - h[i].a, z0 = .75f, z1 = 2.0f; int c = !full; if (full) { wbox(ax, at, h[i].a, h[i].b, 0, z0, wallmat, 0); } else wbox(ax, at, h[i].a, h[i].b, 0, z0, wallmat, 0); wbox(ax, at, h[i].a, h[i].b, z1, CEIL, wallmat, c);
            { Prim *q; float m = (h[i].a + h[i].b) / 2, t = .025f; int k; (void)w;
#define WB(a0, a1, zz0, zz1, tt) do { q = ax ? B(at - tt, a0, zz0, at + tt, a1, zz1, MA_TRIM) : B(a0, at - tt, zz0, a1, at + tt, zz1, MA_TRIM); q->nocam = c && (zz1) > CUT; } while (0)
                WB(m - t, m + t, z0, z1, .025f); WB(h[i].a, h[i].b, (z0 + z1) / 2 - t, (z0 + z1) / 2 + t, .025f); WB(h[i].a - .05f, h[i].b + .05f, z0 - .04f, z0 + .02f, .13f); for (k = 0; k < 2; k++) { float u = k ? h[i].b - .05f : h[i].a; WB(u, u + .05f, z0, z1, .04f); } WB(h[i].a, h[i].b, z1 - .05f, z1, .04f); }
            if (ax) sol(at - .07f, h[i].a, at + .07f, h[i].b, 3); else sol(h[i].a, at - .07f, h[i].b, at + .07f, 3); }
        p = h[i].b;
    }
}
#define WALLX(y, a, b, full, ...) do { static const Hole h_[] = { __VA_ARGS__ }; wall_(0, y, a, b, h_, sizeof h_ / sizeof *h_, full); } while (0)
#define WALLY(x, a, b, ...) do { static const Hole h_[] = { __VA_ARGS__ }; wall_(1, x, a, b, h_, sizeof h_ / sizeof *h_, 0); } while (0)
#define D_(a) { a, (a) + 1.0f, 0 }
#define W_(a, b) { a, b, 1 }
#define NO_ { 99, 99, 0 }
static void wallx(float y, float a, float b, int full) { wall_(0, y, a, b, 0, 0, full); }
static void wally(float x, float a, float b) { wall_(1, x, a, b, 0, 0, 0); }
static void floor_(float x0, float y0, float x1, float y1, int m) { B(x0, y0, -.2f, x1, y1, 0, m); }
static void rug(float x0, float y0, float x1, float y1, int m) { B(x0, y0, 0, x1, y1, .018f, m); }
static void creak(float x0, float y0, float x1, float y1) { Zone *z = &HS.cr[HS.nc++]; float y; z->x0 = x0; z->y0 = y0; z->x1 = x1; z->y1 = y1; for (y = y0; y < y1 - .1f; y += .25f) B(x0 + .02f, y + .015f, 0, x1 - .02f, y + .235f, .02f + .02f * ((int)(y * 4) & 1), MA_CREAK); }
static void lamp(int kind, float x, float y, float z, float r, float g, float b, float pow) { Lamp *l = &HS.l[HS.nl++]; l->kind = kind; l->x = x; l->y = y; l->z = z; l->r = r; l->g = g; l->b = b; l->pow = pow; l->sw = 0; }
/* ---- furniture ---- */
static void legs(float x0, float y0, float x1, float y1, float h, float t, int m) { B(x0, y0, 0, x0 + t, y0 + t, h, m); B(x1 - t, y0, 0, x1, y0 + t, h, m); B(x0, y1 - t, 0, x0 + t, y1, h, m); B(x1 - t, y1 - t, 0, x1, y1, h, m); }
static void bed(float x, float y, float w, int cloth)       /* x, y: the south-west corner; the head is north */
{
    float l = 2.0f; int i, n = w > 1.3f ? 2 : 1; B(x, y, .10f, x + w, y + l, .30f, MA_DARKW); B(x, y + l, 0, x + w, y + l + .08f, .95f, MA_DARKW); B(x, y - .06f, 0, x + w, y, .50f, MA_DARKW); B(x + .03f, y + .03f, .30f, x + w - .03f, y + l, .48f, MA_WHITE);
    B(x - .03f, y + .02f, .30f, x + w + .03f, y + 1.35f, .54f, cloth); B(x - .03f, y + 1.35f, .44f, x + w + .03f, y + 1.50f, .565f, MA_WHITE);
    for (i = 0; i < n; i++) E(x + w * (i + .5f) / n, y + 1.74f, .53f, w / n * .40f, .19f, .09f, MA_WHITE);
    sol(x, y - .05f, x + w, y + l + .08f, .6f);
}
static void table(float x0, float y0, float x1, float y1, int m) { legs(x0 + .04f, y0 + .04f, x1 - .04f, y1 - .04f, .70f, .07f, m); B(x0, y0, .70f, x1, y1, .76f, m); sol(x0, y0, x1, y1, .8f); }
static void rtable(float x, float y, float r, int m) { Y(x, y, 0, .22f, .06f, .12f, m); Y(x, y, .10f, .05f, .05f, .6f, m); Y(x, y, .68f, r, r, .05f, m); sol(x - r * .8f, y - r * .8f, x + r * .8f, y + r * .8f, .8f); }
static void chair(float x, float y, int dir, int m)          /* dir: where the back is. 0 n 1 e 2 s 3 w */
{
    float r = .21f; legs(x - r, y - r, x + r, y + r, .42f, .045f, m); B(x - r, y - r, .42f, x + r, y + r, .47f, m);
    if (dir == 0) B(x - r, y + r - .05f, .47f, x + r, y + r, .95f, m); if (dir == 2) B(x - r, y - r, .47f, x + r, y - r + .05f, .95f, m); if (dir == 1) B(x + r - .05f, y - r, .47f, x + r, y + r, .95f, m); if (dir == 3) B(x - r, y - r, .47f, x - r + .05f, y + r, .95f, m); sol(x - r, y - r, x + r, y + r, .9f);
}
static void sofa(float x0, float y0, float x1, int back, int m)     /* back 0: north, 2: south */
{
    float d = .85f, y1 = y0 + d; int i, n = (int)((x1 - x0 - .3f) / .6f); if (n < 1) n = 1; B(x0, y0, .08f, x1, y1, .36f, m); B(x0, y0, .08f, x0 + .17f, y1, .62f, m); B(x1 - .17f, y0, .08f, x1, y1, .62f, m);
    if (back == 0) B(x0, y1 - .2f, .08f, x1, y1, .88f, m); else B(x0, y0, .08f, x1, y0 + .2f, .88f, m);
    for (i = 0; i < n; i++) { float w = (x1 - x0 - .36f) / n, a = x0 + .18f + i * w, o = back == 0 ? y0 + .02f : y0 + .22f; B(a + .01f, o, .36f, a + w - .01f, o + .62f, .47f, m); }
    E(x0 + .34f, back == 0 ? y1 - .28f : y0 + .30f, .60f, .17f, .09f, .15f, MA_YELL); sol(x0, y0, x1, y1, .9f);
}
static void books(float x0, float y, float x1, float z, float h, int seed)           /* a row of books: their backs to the south */
{
    float x = x0; int k = seed; static const uint8_t M[7] = { MA_RED, MA_BLUE, MA_GREEN, MA_CREAM, MA_ORANGE, MA_DARKW, MA_PINK }; while (x < x1 - .05f) { float w = .035f + .012f * ((k * 7) % 5), hh = h * (.72f + .05f * ((k * 11) % 6)); if ((k * 13) % 9 == 0) { x += .09f; k++; continue; } B(x, y - .17f, z, x + w - .004f, y - .01f, z + hh, M[(k * 5 + (k >> 2)) % 7]); x += w; k++; }
}
static void shelf(float x0, float y, float x1, float h, int seed)     /* bookcase, its back on the wall at y */
{
    float z; int k = seed; B(x0, y - .30f, 0, x0 + .05f, y, h, MA_DARKW); B(x1 - .05f, y - .30f, 0, x1, y, h, MA_DARKW); B(x0, y - .03f, 0, x1, y, h, MA_DARKW); for (z = .06f; z < h; z += .40f) { B(x0, y - .29f, z - .04f, x1, y, z, MA_DARKW); if (z + .3f < h) books(x0 + .06f, y - .07f, x1 - .06f, z, .34f, k += 17); } B(x0, y - .30f, h - .03f, x1, y, h, MA_DARKW); sol(x0, y - .30f, x1, y, h);
}
static void wardrobe(float x0, float y, float x1) { B(x0, y - .55f, .06f, x1, y, 1.95f, MA_WOOD2); B(x0 + .03f, y - .575f, .14f, (x0 + x1) / 2 - .01f, y - .55f, 1.88f, MA_WOOD2); B((x0 + x1) / 2 + .01f, y - .575f, .14f, x1 - .03f, y - .55f, 1.88f, MA_WOOD2); E((x0 + x1) / 2 - .06f, y - .59f, 1.0f, .025f, .025f, .025f, MA_BRASS); E((x0 + x1) / 2 + .06f, y - .59f, 1.0f, .025f, .025f, .025f, MA_BRASS); B(x0 - .03f, y - .58f, 1.95f, x1 + .03f, y, 2.02f, MA_DARKW); sol(x0, y - .55f, x1, y, 2); }
static void chest(float x0, float y, float x1, float h, int m) { int i, n = (int)(h / .26f); B(x0, y - .45f, .05f, x1, y, h, m); for (i = 0; i < n; i++) { float z = .10f + i * (h - .12f) / n; B(x0 + .03f, y - .47f, z, x1 - .03f, y - .45f, z + (h - .12f) / n - .03f, m); E((x0 + x1) / 2, y - .48f, z + .1f, .03f, .02f, .02f, MA_BRASS); } B(x0 - .02f, y - .48f, h, x1 + .02f, y, h + .04f, m); sol(x0, y - .45f, x1, y, h); }
static void counter(float x0, float y, float x1, int m) { float x; B(x0, y - .58f, .08f, x1, y, .86f, m); for (x = x0; x < x1 - .2f; x += .55f) { B(x + .02f, y - .60f, .14f, minf(x + .53f, x1 - .02f), y - .58f, .80f, MA_WHITE); B(x + .2f, y - .625f, .72f, x + .34f, y - .60f, .74f, MA_STEEL); } B(x0 - .01f, y - .62f, .86f, x1 + .01f, y, .91f, MA_STONE); sol(x0, y - .6f, x1, y, .9f); }
static void stove(float x0, float y) { int i; B(x0, y - .6f, .05f, x0 + .62f, y, .90f, MA_BLACK); B(x0 + .06f, y - .615f, .18f, x0 + .56f, y - .6f, .62f, MA_STEEL); for (i = 0; i < 4; i++) Y(x0 + .17f + .28f * (i & 1), y - .44f + .26f * (i >> 1), .90f, .09f, .09f, .02f, MA_STEEL); Y(x0 + .45f, y - .18f, .92f, .11f, .12f, .14f, MA_RED); Y(x0 + .45f, y - .18f, 1.06f, .12f, .02f, .04f, MA_RED); sol(x0, y - .6f, x0 + .62f, y, .9f); }
static void fridge(float x0, float y, int m) { B(x0, y - .62f, .04f, x0 + .68f, y, 1.75f, m); B(x0 + .01f, y - .65f, .06f, x0 + .67f, y - .62f, 1.10f, m); B(x0 + .01f, y - .65f, 1.13f, x0 + .67f, y - .62f, 1.73f, m); B(x0 + .07f, y - .68f, .7f, x0 + .10f, y - .65f, 1.05f, MA_STEEL); B(x0 + .07f, y - .68f, 1.18f, x0 + .10f, y - .65f, 1.45f, MA_STEEL); sol(x0, y - .62f, x0 + .68f, y, 1.8f); }
static void plant(float x, float y, float s) { int i; if (HS.npl < 6) { HS.pl[HS.npl][0] = x; HS.pl[HS.npl++][1] = y; } Y(x, y, 0, .13f * s, .18f * s, .30f * s, MA_POT); for (i = 0; i < 11; i++) { float a = i * 2.4f, r = (.10f + .035f * (i % 4)) * s; E(x + r * cs(a), y + r * sn(a), (.42f + .075f * i) * s, .13f * s, .13f * s, .08f * s, MA_LEAF); } sol(x - .15f * s, y - .15f * s, x + .15f * s, y + .15f * s, .9f); }
static void tree(float x, float y)          /* still a Christmas tree */
{
    int i; static const uint8_t M[5] = { MA_RED, MA_BRASS, MA_BLUE, MA_BRASS, MA_PINK }; Y(x, y, 0, .2f, .24f, .22f, MA_RED); Y(x, y, .2f, .05f, .05f, .2f, MA_DARKW); for (i = 0; i < 5; i++) Y(x, y, .32f + i * .29f, .56f - i * .09f, .16f - i * .025f, .36f, MA_LEAF);
    for (i = 0; i < 26; i++) { float a = i * 2.4f, h = i / 26.f, r = .52f * (1 - h * .82f); E(x + r * cs(a), y + r * sn(a), .42f + h * 1.3f, .045f, .045f, .045f, M[i % 5]); } E(x, y, 1.88f, .07f, .07f, .09f, MA_LAMP); sol(x - .4f, y - .4f, x + .4f, y + .4f, 1.7f);
}
static void flamp(float x, float y, int li) { Y(x, y, 0, .15f, .13f, .03f, MA_BRASS); Y(x, y, .03f, .018f, .018f, 1.3f, MA_BRASS); Y(x, y, 1.28f, .20f, .12f, .26f, li ? MA_LAMP : MA_CREAM); sol(x - .1f, y - .1f, x + .1f, y + .1f, .8f); }
static void tlamp(float x, float y, float z, int li) { Y(x, y, z, .07f, .05f, .03f, MA_BRASS); Y(x, y, z + .03f, .05f, .03f, .15f, MA_BLUE); Y(x, y, z + .17f, .13f, .08f, .17f, li ? MA_LAMP : MA_CREAM); }
static void piano(float x0, float y) { B(x0, y - .32f, 0, x0 + 1.45f, y, 1.15f, MA_BLACK); B(x0, y - .62f, .60f, x0 + 1.45f, y - .32f, .68f, MA_BLACK); B(x0 + .06f, y - .60f, .68f, x0 + 1.39f, y - .38f, .705f, MA_KEYS); B(x0, y - .62f, 0, x0 + .09f, y - .32f, .74f, MA_BLACK); B(x0 + 1.36f, y - .62f, 0, x0 + 1.45f, y - .32f, .74f, MA_BLACK); B(x0 + .4f, y - .37f, .78f, x0 + 1.05f, y - .34f, 1.05f, MA_PAPER); B(x0 - .02f, y - .34f, 1.15f, x0 + 1.47f, y, 1.19f, MA_BLACK); E(x0 + .2f, y - .15f, 1.27f, .07f, .07f, .09f, MA_BRASS); sol(x0, y - .62f, x0 + 1.45f, y, 1.2f); Y(x0 + .72f, y - .98f, 0, .14f, .17f, .46f, MA_RED); sol(x0 + .6f, y - 1.1f, x0 + .85f, y - .85f, .5f); }
static void gclock(float x0, float y) { B(x0, y - .32f, 0, x0 + .5f, y, .35f, MA_DARKW); B(x0 + .06f, y - .26f, .35f, x0 + .44f, y, 1.35f, MA_DARKW); B(x0 + .13f, y - .275f, .45f, x0 + .37f, y - .26f, 1.25f, MA_GLASS); B(x0, y - .32f, 1.35f, x0 + .5f, y, 1.9f, MA_DARKW); B(x0 + .07f, y - .335f, 1.43f, x0 + .43f, y - .32f, 1.79f, MA_FACE); E(x0 + .25f, y - .28f, .62f, .07f, .03f, .07f, MA_BRASS); sol(x0, y - .32f, x0 + .5f, y, 1.9f); }
static void tv(float x0, float y, int south)        /* the screen looks south (1) or north (0) */
{
    B(x0, y - .4f, .05f, x0 + 1.3f, y, .42f, MA_DARKW); B(x0 + .1f, y - .27f, .46f, x0 + 1.2f, y - .17f, 1.10f, MA_BLACK); B(x0 + .5f, y - .30f, .42f, x0 + .8f, y - .12f, .46f, MA_BLACK);
    if (south) B(x0 + .14f, y - .28f, .50f, x0 + 1.16f, y - .265f, 1.06f, MA_SCREEN); else B(x0 + .14f, y - .175f, .50f, x0 + 1.16f, y - .16f, 1.06f, MA_SCREEN); sol(x0, y - .4f, x0 + 1.3f, y, .9f);
}
static void pict(float x, float y, float z, float w, float h, int s) { Prim *p; B(x - w / 2 - .04f, y - .10f, z - h / 2 - .04f, x + w / 2 + .04f, y - .07f, z + h / 2 + .04f, s & 1 ? MA_BRASS : MA_DARKW); p = B(x - w / 2, y - .115f, z - h / 2, x + w / 2, y - .10f, z + h / 2, MA_PICT); p->s = 0; p->yaw = 0; p->k = 1; }
static void fireplace(float x0, float y) { B(x0, y - .40f, 0, x0 + .25f, y, 1.0f, MA_BRICK); B(x0 + 1.05f, y - .40f, 0, x0 + 1.3f, y, 1.0f, MA_BRICK); B(x0, y - .40f, .78f, x0 + 1.3f, y, 1.0f, MA_BRICK); B(x0 - .07f, y - .46f, 1.0f, x0 + 1.37f, y, 1.07f, MA_DARKW); B(x0 + .2f, y - 1.2f * .1f, 1.07f, x0 + 1.1f, y, CEIL, MA_BRICK); B(x0 - .05f, y - .75f, 0, x0 + 1.35f, y - .40f, .05f, MA_STONE); Y(x0 + .5f, y - .2f, .05f, .07f, .07f, .1f, MA_DARKW); Y(x0 + .8f, y - .2f, .05f, .07f, .07f, .1f, MA_DARKW); E(x0 + .65f, y - .2f, .18f, .2f, .08f, .15f, MA_FIRE); sol(x0, y - .70f, x0 + 1.3f, y, 1.1f); }
static void tub(float x0, float y0) { B(x0, y0, .05f, x0 + .75f, y0 + 1.6f, .30f, MA_WHITE); B(x0, y0, .30f, x0 + .09f, y0 + 1.6f, .58f, MA_WHITE); B(x0 + .66f, y0, .30f, x0 + .75f, y0 + 1.6f, .58f, MA_WHITE); B(x0, y0, .30f, x0 + .75f, y0 + .09f, .58f, MA_WHITE); B(x0, y0 + 1.51f, .30f, x0 + .75f, y0 + 1.6f, .58f, MA_WHITE); Y(x0 + .37f, y0 + 1.5f, .58f, .02f, .02f, .16f, MA_BRASS); E(x0 + .37f, y0 + .5f, .36f, .10f, .10f, .08f, MA_YELL); sol(x0, y0, x0 + .75f, y0 + 1.6f, .6f); }
static void toilet(float x, float y) { B(x - .19f, y - .2f, .35f, x + .19f, y, .80f, MA_WHITE); Y(x, y - .40f, 0, .11f, .18f, .38f, MA_WHITE); Y(x, y - .40f, .38f, .2f, .2f, .04f, MA_WOOD2); sol(x - .19f, y - .55f, x + .19f, y, .8f); }
static void basin(float x, float y) { Y(x, y - .22f, 0, .07f, .07f, .7f, MA_WHITE); Y(x, y - .22f, .70f, .14f, .24f, .14f, MA_WHITE); Y(x, y - .08f, .84f, .015f, .015f, .13f, MA_BRASS); B(x - .2f, y - .09f, 1.2f, x + .2f, y - .075f, 1.75f, MA_GLASS); sol(x - .22f, y - .42f, x + .22f, y, .85f); }
static void box_(float x, float y, float s, int yaw, int m) { BY(x, y, 0, s, s * .9f, s * .8f, yaw, m); BY(x, y, s * .8f, s * .12f, s * .9f, .006f, yaw, MA_CREAM); sol(x - s * .5f, y - s * .5f, x + s * .5f, y + s * .5f, s * .8f); }
static void cup(float x, float y, float z, int m) { Y(x, y, z, .035f, .045f, .08f, m); }
static void plate(float x, float y, float z, int cookies) { int i; Y(x, y, z, .09f, .13f, .018f, MA_WHITE); for (i = 0; i < cookies; i++) { float a = i * 2.1f; Y(x + .05f * cs(a), y + .05f * sn(a), z + .018f + .012f * (i / 3), .04f, .036f, .018f, MA_ORANGE); } }
static void drum(float x, float y, float r, float h, int m) { Y(x, y, 0, r, r, h, m); Y(x, y, h, r, r, .01f, MA_CREAM); Y(x, y, h - .03f, r + .012f, r + .012f, .03f, MA_STEEL); Y(x, y, .02f, r + .012f, r + .012f, .03f, MA_STEEL); sol(x - r, y - r, x + r, y + r, h); }
static void cello(float x, float y) { E(x, y, .36f, .20f, .09f, .22f, MA_ORANGE); E(x, y, .66f, .15f, .08f, .17f, MA_ORANGE); B(x - .02f, y - .05f, .8f, x + .02f, y - .01f, 1.35f, MA_BLACK); E(x, y - .03f, 1.38f, .04f, .04f, .06f, MA_DARKW); sol(x - .18f, y - .12f, x + .18f, y + .12f, 1.2f); }
static void curtain(float x0, float x1, float y, int m) { float x; int i = 0; for (x = x0; x < x1 - .01f; x += .07f, i++) B(x, y - .12f - .03f * (i & 1), .08f, x + .07f, y - .07f, 2.12f, m); B(x0 - .1f, y - .15f, 2.12f, x1 + .1f, y - .11f, 2.16f, MA_BRASS); }
static void basket(float x, float y, int m) { Y(x, y, 0, .33f, .38f, .17f, MA_ORANGE); E(x, y, .16f, .30f, .30f, .07f, m); sol(x - .33f, y - .33f, x + .33f, y + .33f, .2f); }
static void stairs(float x0, float y0, float w) { int i; for (i = 0; i < 7; i++) B(x0, y0 + i * .24f, 0, x0 + w, y0 + i * .24f + .24f, .17f * (i + 1), MA_WOOD2); sol(x0, y0, x0 + w, y0 + 1.7f, 1.4f); }
static Obj *obj(int k, float x, float y, int arg, const char *g, const char *h, int vo) { Obj *o = &HS.o[HS.no++]; o->kind = k; o->x = x; o->y = y; o->arg = arg; o->goal = g; o->help = h; o->vo = vo; o->verb = o->after = 0; return o; }
/* one small kindness in each house, on the way out */
static void kind_(float x, float y, const char *g, const char *h, const char *verb, const char *after) { Obj *o = obj(O_DO, x, y, 0, g, h, -1); o->verb = verb; o->after = after; }
static void find_(float x, float y, const char *t) { Find *f = &HS.f[HS.nf++]; f->x = x; f->y = y; f->t = t; }
static Actor *actor(int k, int look, float x, float y, float ang, const char *say) { Actor *a = &HS.a[HS.na++]; memset(a, 0, sizeof *a); a->kind = k; a->look = look; a->x = x; a->y = y; a->ang = ang; a->say = say; a->spd = .8f; return a; }
static void way(Actor *a, float x, float y, float w) { a->p[a->n][0] = x; a->p[a->n][1] = y; a->p[a->n][2] = w; a->n++; }
static void house_begin(float wx, float wy, float ex, float ey) { memset(&HS, 0, sizeof HS); HS.wx = wx; HS.wy = wy; HS.ex = ex; HS.ey = ey; HS.moon[0] = .55f; HS.moon[1] = -.48f; HS.moon[2] = .68f; HS.moonp = 1; { int i, j; for (j = 0; j < GY; j++) for (i = 0; i < GX; i++) if ((i + .5f) * GC < .2f || (i + .5f) * GC > wx - .2f || (j + .5f) * GC < .2f || (j + .5f) * GC > wy - .2f) HS.solid[j][i] = 1; } { Prim *p = B(-.1f, -.1f, CEIL, wx + .1f, wy + .1f, CEIL + .1f, MA_WHITE); p->nocam = 1; } }
#endif
