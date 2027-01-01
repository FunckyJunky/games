/* world.h - a house on the screen.  The baker made the light; here the layers come together: still light + lamps that are on (kept, until a lamp changes) + rockets and flicker (each frame).
 * All sums are made in real light (squares), then one table gives the film look. */
__asm__(".section .rodata\n.global hs_data\n.balign 16\nhs_data:\n.incbin \"houses.bin\"\n.byte 0\n.previous\n"); extern const uint8_t hs_data[];
#include "houses_idx.h"
#define CMAX (424 * 300)
static struct { int w, h, nl; const uint8_t *alb[3], *st[3], *dep, *id, *ly[5], *grid; } HD;      /* ly[0] rockets, 1.. lamps */
static uint16_t cb_[3][CMAX], sq[256]; static uint8_t alb2[3][CMAX], fl_[2][CMAX], dep_[CMAX], id_[CMAX]; static int lev = -1, lampon[4], cb_dirty, flick = -1; static uint8_t film[3][4096 + 1];
static int camx, camy; static float camfx, camfy; static float rk, rkc[3] = { 1, .6f, .8f };      /* how bright the rocket is now, and its colour */
static uint8_t litA[GY][GX], litB[GY][GX]; static float lumS[GY][GX];
static void film_init(void)                                        /* light 0..4095 -> screen: a soft film curve, blue in the dark, warm in the light */
{
    int i, k; static const float SH[3] = { .020f, .016f, .060f }, HI[3] = { 1.04f, 1.0f, .93f }; for (i = 0; i < 256; i++) sq[i] = (uint16_t)((i * i * 2048) / (255 * 255));
    for (i = 0; i <= 4096; i++) { float x = i / 2048.f * 2.3f, y = (x * (2.51f * x + .03f)) / (x * (2.43f * x + .59f) + .14f); y = sqrtf(cl01(y)); y = mixf(y, sqrtf(y), .13f * (1 - y) * cl01(y * 8)); for (k = 0; k < 3; k++) { float z = mixf(y, y * HI[k], y); z = z * (1 - SH[k]) + SH[k] * (1 - y) * 1.0f + 0 * k; film[k][i] = (uint8_t)(255 * cl01(z)); } }
}
static void lights_mix(void)                                       /* still light and the lamps that burn */
{
    int i, k, n = HD.w * HD.h, c, x, y; for (c = 0; c < 3; c++) { uint16_t *o = cb_[c]; const uint8_t *s = HD.st[c], *a = HD.alb[c]; for (i = 0; i < n; i++) o[i] = sq[s[i]]; for (k = 0; k < HD.nl - 1; k++) { const Lamp *l = &HS.l[k]; int w = (int)((c == 0 ? l->r : c == 1 ? l->g : l->b) * 256); const uint8_t *q = HD.ly[1 + k]; if (!lampon[k] || k == flick) continue; for (i = 0; i < n; i++) if (q[i]) { int v = o[i] + (((((sq[a[i]] * sq[q[i]]) >> 10) * w) >> 8)); o[i] = v > 4000 ? 4000 : v; } } }
    for (y = 0; y < GY; y++) for (x = 0; x < GX; x++) { const uint8_t *g = HD.grid + y * GX + x; float s = (sq[g[0]] * .3f + sq[g[GX * GY]] * .5f + sq[g[2 * GX * GY]] * .2f) / 2048.f; for (k = 0; k < HD.nl - 1; k++) if (lampon[k]) s += sq[g[(4 + k) * GX * GY]] / 1024.f * .7f; lumS[y][x] = s; litA[y][x] = s > .085f; litB[y][x] = s + .55f * sq[g[3 * GX * GY]] / 1024.f > .085f; }
    cb_dirty = 0;
}
static void house_load(int n)
{
    const uint8_t *p = hs_data + HX[n]; const int *hd = (const int *)p; int i, k, N; house_build(n); lev = n; HD.w = hd[0]; HD.h = hd[1]; HD.nl = hd[2]; N = HD.w * HD.h; p += 16; for (k = 0; k < 3; k++, p += N) HD.alb[k] = p; for (k = 0; k < 3; k++, p += N) HD.st[k] = p; HD.dep = p; p += N; HD.id = p; p += N; for (k = 0; k < HD.nl; k++, p += N) HD.ly[k] = p; HD.grid = p;
    memcpy(dep_, HD.dep, N); memcpy(id_, HD.id, N); for (k = 0; k < 3; k++) for (i = 0; i < N; i++) alb2[k][i] = sq[HD.alb[k][i]] >> 3 > 255 ? 255 : sq[HD.alb[k][i]] >> 3; flick = -1; for (k = 0; k < HS.nl; k++) { lampon[k] = 1; if (HS.l[k].kind == 1 || HS.l[k].kind == 2) flick = k; } for (i = 0; i < N; i++) { int a = sq[HD.ly[0][i]] >> 3, b = flick >= 0 ? sq[HD.ly[1 + flick][i]] >> 3 : 0; fl_[0][i] = a > 255 ? 255 : a; fl_[1][i] = b > 255 ? 255 : b; }
    if (n == 7) lampon[1] = 0; lights_mix();
}
static inline int gix(float x) { int i = fli(x * 4); return i < 0 ? 0 : i >= GX ? GX - 1 : i; } static inline int giy(float y) { int i = fli(y * 4); return i < 0 ? 0 : i >= GY ? GY - 1 : i; }
static float lum_at(float x, float y) { int i = gix(x), j = giy(y); return lumS[j][i] + rk * .55f * sq[HD.grid[(3 * GY + j) * GX + i]] / 1024.f; }
static inline void proj(float x, float y, float z, float *sx, float *sy) { *sx = (x + .3f) * 30 - camx; *sy = HD.h - ((y + z) * .70710678f + .25f) * 30 - camy; }
static float flk(void) { int t = (int)(rt * 12); return flick < 0 ? 0 : HS.l[flick].kind == 2 ? .78f + .34f * rnd(t, 5) + .12f * sn(rt * 7) : .65f + .5f * n1(rt * 1.7f, 9) + .12f * rnd(t, 8); }
static void sky_dots(void);
static void house_draw(void)
{
    int y, x, c, W_0[3], W_1[3]; float f = flk() * (flick >= 0 && lampon[flick]); if (cb_dirty) lights_mix(); for (c = 0; c < 3; c++) { W_0[c] = (int)(rk * rkc[c] * 256 * 1.3f); W_1[c] = flick < 0 ? 0 : (int)(f * 256 * (c == 0 ? HS.l[flick].r : c == 1 ? HS.l[flick].g : HS.l[flick].b)); }
    for (y = 0; y < H; y++) {
        u32 *o = fb + y * W; int cy = y + camy, x0 = -camx, x1 = HD.w - camx, b; if (x0 < 0) x0 = 0; if (x1 > W) x1 = W; if (cy < 0 || cy >= HD.h) { for (x = 0; x < W; x++) o[x] = C(0x070616); continue; } for (x = 0; x < x0; x++) o[x] = C(0x070616); for (x = x1; x < W; x++) o[x] = C(0x070616); b = cy * HD.w + camx;
        { const uint16_t *r = cb_[0] + b, *g = cb_[1] + b, *l = cb_[2] + b; const uint8_t *ar = alb2[0] + b, *ag = alb2[1] + b, *ab = alb2[2] + b, *p0 = fl_[0] + b, *p1 = fl_[1] + b;
          if (!W_0[0] && !W_0[2] && !W_1[0] && !W_1[2]) for (x = x0; x < x1; x++) o[x] = RGB(film[0][r[x]], film[1][g[x]], film[2][l[x]]);
          else for (x = x0; x < x1; x++) { int R_ = r[x] + ((ar[x] * ((p0[x] * W_0[0] + p1[x] * W_1[0]) >> 7)) >> 5), G_ = g[x] + ((ag[x] * ((p0[x] * W_0[1] + p1[x] * W_1[1]) >> 7)) >> 5), B_ = l[x] + ((ab[x] * ((p0[x] * W_0[2] + p1[x] * W_1[2]) >> 7)) >> 5); o[x] = RGB(film[0][R_ > 4095 ? 4095 : R_], film[1][G_ > 4095 ? 4095 : G_], film[2][B_ > 4095 ? 4095 : B_]); } }
    }
    sky_dots();
}
#define IDAT(x, y) ((unsigned)((x) + camx) < (unsigned)HD.w && (unsigned)((y) + camy) < (unsigned)HD.h ? id_[((y) + camy) * HD.w + (x) + camx] : 3)
#define DPAT(x, y) ((unsigned)((x) + camx) < (unsigned)HD.w && (unsigned)((y) + camy) < (unsigned)HD.h ? dep_[((y) + camy) * HD.w + (x) + camx] : 255)
/* ---- rockets: a seed gives one burst; drawn in the windows, and big over the roofs ---- */
static const u32 RCOL[6] = { C(0xff70a0), C(0xffb040), C(0x70d0ff), C(0xa0ff90), C(0xd090ff), C(0xfff0b0) };
static void burst(float x, float y, float R_, float t, int seed, int win)      /* t 0..1.6 */
{
    int i, n = win ? 22 : 46; u32 c = RCOL[seed % 6], c2 = RCOL[(seed * 7 + 2) % 6]; float e = 1 - (1 - minf(1, t * 1.1f)) * (1 - minf(1, t * 1.1f)) * (1 - minf(1, t * 1.1f)), a = cl01(1.7f - t) ; if (t < 0 || t > 1.7f) return;
    for (i = 0; i < n; i++) { float an = i * 2.39996f, r = R_ * e * sqrtf((i + .5f) / n), dx = r * cs(an), dy = r * sn(an) * .92f + t * t * R_ * .30f; int k, X = (int)(x + dx), Y_ = (int)(y + dy); for (k = 0; k < (win ? 2 : 4); k++) { int xx = (int)(X - dx * k * .05f), yy = (int)(Y_ - dy * k * .05f - k); if ((unsigned)xx < W && (unsigned)yy < H && (!win || IDAT(xx, yy) == 2)) { u32 q = k == 0 && t < .7f ? C(0xfff8e8) : i & 1 ? c : c2; float al = a * (1 - k * .22f) * (t > .9f && ((i * 7 + (int)(rt * 14)) & 3) == 0 ? .3f : 1); px(xx, yy, q, al); if (!win && k == 0) { px(xx + 1, yy, q, al * .8f); px(xx, yy + 1, q, al * .6f); } } } }
}
static struct { float ph, T; int n; } FW = { 0, 9.5f, 0 };          /* the clock of the rockets */
#define FLASH0 (FW.T - 3.3f)
#define BANG0 (FW.T - 2.6f)
static float flash_at(float ph) { float q = ph - FLASH0; return q < 0 ? 0 : q < .3f ? q / .3f : q < 1.1f ? 1 : cl01(1 - (q - 1.1f) / 1.0f); }
static int mask_at(float ph) { return ph >= BANG0 && ph < FW.T - .05f; }
static void sky_dots(void)                                          /* what is behind the glass: night, far lights, a rocket */
{
    int x, y, wx; if (HS.dim == 2) return; for (y = maxf(0, -camy); y < 80 - camy && y < H; y++) for (x = maxf(0, -camx); x < W && x + camx < HD.w; x++) if (id_[(y + camy) * HD.w + x + camx] == 2) { int cx = x + camx, cy = y + camy; u32 c = mixc(C(0x0c1034), C(0x2c2a5c), cl01((cy - 12) / 44.f)); if (cy > 40 + (int)(hsh(cx / 9, 4) % 9)) c = (hsh(cx / 3, cy / 3) % 9) == 0 ? C(0xe8a850) : C(0x0c0c26); else if ((hsh(cx, cy) & 127) == 0) c = C(0x8890c8); if (rk > 0) c = mixc(c, RCOL[FW.n % 6], rk * .30f); if (HS.dim == 3) c = cy > 36 + (int)(hsh(cx / 7, 4) % 9) ? (cy < 39 + (int)(hsh(cx / 7, 4) % 9) ? C(0xf0e8f4) : C(0x8c7090)) : mixc(C(0x7c98d8), C(0xffc890), cl01((cy - 10) / 30.f)); fb[y * W + x] = c; }
    if (FW.ph > FLASH0 && HS.dim != 3) for (wx = 0; wx < 3; wx++) { float q = HS.wx * (.2f + .3f * wx + .07f * (FW.n % 4)); burst((q + .3f) * 30 - camx, 26 - camy, 26, FW.ph - FLASH0, FW.n + wx * 3, 1); }
}
