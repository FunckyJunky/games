/* gfx.h - 240x240 software painting: anti-aliased shapes, sprites, a low-res light map, text.
 * No libm at all except sqrtf: the FunKey's sin/floor/exp are unreliable. */
#ifndef GFX_H
#define GFX_H
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
typedef uint32_t u32;
#define W 240
#define H 240
static u32 fb[W * H];
static inline int fli(float x) { int i = (int)x; return i > x ? i - 1 : i; }
static inline float cl01(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
static inline float clf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float mixf(float a, float b, float t) { return a + (b - a) * t; }
static inline float sst(float a, float b, float x) { x = cl01((x - a) / (b - a)); return x * x * (3 - 2 * x); }
static inline float absf(float x) { return x < 0 ? -x : x; }
#define minf(a, b) ((a) < (b) ? (a) : (b))
#define maxf(a, b) ((a) > (b) ? (a) : (b))

/* ---- sine from a table made by rotation (no libm) ---- */
static float sintab[1025];
static void sin_init(void)
{
    double s = 0, c = 1, a = 6.283185307179586 / 1024, a2 = a * a;
    double ds = a * (1 - a2 / 6 * (1 - a2 / 20)), dc = 1 - a2 / 2 * (1 - a2 / 12 * (1 - a2 / 30));
    int i;
    for (i = 0; i <= 1024; i++) { double t; sintab[i] = (float)s; t = s * dc + c * ds; c = c * dc - s * ds; s = t; }
}
static inline float sn(float a)
{
    float p = a * 162.97466f; int i = fli(p); float f = p - i; i &= 1023;
    return sintab[i] + (sintab[i + 1] - sintab[i]) * f;
}
static inline float cs(float a) { return sn(a + 1.57079633f); }

/* ---- noise ---- */
static inline u32 hsh(int a, int b) { u32 h = (u32)a * 374761393u + (u32)b * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
static inline float rnd(int a, int b) { return (hsh(a, b) & 0xffff) * (1.f / 65536.f); }
static inline float n1(float x, int s)
{
    int i = fli(x); float f = x - i, a = rnd(i, s), b = rnd(i + 1, s);
    f = f * f * (3 - 2 * f); return a + (b - a) * f;
}
static uint8_t ntex[256 * 256];
static void noise_init(void)
{
    int x, y, o;
    for (y = 0; y < 256; y++) for (x = 0; x < 256; x++) {
        float v = 0, am = .5f;
        for (o = 0; o < 5; o++) {
            int p = 4 << o; float fx = x * p / 256.f, fy = y * p / 256.f; int ix = (int)fx, iy = (int)fy;
            float ux = fx - ix, uy = fy - iy, a, b; int s = 77 + o;
            ux = ux * ux * (3 - 2 * ux); uy = uy * uy * (3 - 2 * uy);
#define NN(i, j) rnd(((i) % p) * 131 + ((j) % p), s)
            a = mixf(NN(ix, iy), NN(ix + 1, iy), ux); b = mixf(NN(ix, iy + 1), NN(ix + 1, iy + 1), ux);
            v += am * mixf(a, b, uy); am *= .5f;
        }
        ntex[y * 256 + x] = (uint8_t)clf((v - .16f) * 380.f, 0, 255);
    }
}

/* ---- colour ---- */
#define RGB(r, g, b) (0xff000000u | ((u32)(r) << 16) | ((u32)(g) << 8) | (u32)(b))
#define C(h) (0xff000000u | (h))
static inline u32 mix(u32 a, u32 b, int t)          /* t 0..256, all four bytes */
{
    u32 rb = ((a & 0xff00ffu) * (256 - t) + (b & 0xff00ffu) * t) >> 8;
    u32 ag = ((a >> 8) & 0xff00ffu) * (256 - t) + ((b >> 8) & 0xff00ffu) * t;
    return (rb & 0xff00ffu) | (ag & 0xff00ff00u);
}
static inline u32 mixc(u32 a, u32 b, float t) { return mix(a, b, (int)(cl01(t) * 256)); }
static inline u32 mulc(u32 a, u32 m)
{
    u32 r = (((a >> 16) & 255) * ((m >> 16) & 255)) >> 8, g = (((a >> 8) & 255) * ((m >> 8) & 255)) >> 8, b = ((a & 255) * (m & 255)) >> 8;
    return RGB(r, g, b);
}
static inline u32 scl(u32 a, float k)
{
    int r = (int)(((a >> 16) & 255) * k), g = (int)(((a >> 8) & 255) * k), b = (int)((a & 255) * k);
    return RGB(r > 255 ? 255 : r, g > 255 ? 255 : g, b > 255 ? 255 : b);
}

/* ---- shapes.  a = opacity 0..1 ---- */
static inline void px(int x, int y, u32 c, float a)
{
    int t = (int)(a * 256);
    if ((unsigned)x < W && (unsigned)y < H && t > 0) fb[y * W + x] = mix(fb[y * W + x], c, t > 256 ? 256 : t);
}
static void span(int y, float x0, float x1, u32 c, float a)     /* anti-aliased ends */
{
    int i0, i1, x, t = (int)(a * 256); u32 *p;
    if ((unsigned)y >= H || x1 <= x0 || t <= 0) return;
    if (t > 256) t = 256;
    if (x0 < 0) x0 = 0;
    if (x1 > W) x1 = W;
    if (x1 <= x0) return;
    i0 = (int)x0; i1 = (int)x1; p = fb + y * W;
    if (i0 == i1) { p[i0] = mix(p[i0], c, (int)(t * (x1 - x0))); return; }
    p[i0] = mix(p[i0], c, (int)(t * (1 - (x0 - i0))));
    if (t == 256) for (x = i0 + 1; x < i1; x++) p[x] = c;
    else for (x = i0 + 1; x < i1; x++) p[x] = mix(p[x], c, t);
    if (i1 < W && x1 > i1) p[i1] = mix(p[i1], c, (int)(t * (x1 - i1)));
}
static void rect(float x, float y, float w, float h, u32 c, float a)
{
    int y0 = fli(y), y1 = fli(y + h), j;
    if (h <= 0 || w <= 0) return;
    if (y0 == y1) { span(y0, x, x + w, c, a * h); return; }
    span(y0, x, x + w, c, a * (1 - (y - y0)));
    for (j = y0 + 1 < 0 ? 0 : y0 + 1; j < y1 && j < H; j++) span(j, x, x + w, c, a);
    span(y1, x, x + w, c, a * (y + h - y1));
}
static void ell(float cx, float cy, float rx, float ry, u32 c, float a)
{
    int y, y0 = fli(cy - ry), y1 = fli(cy + ry);
    if (rx <= 0 || ry <= 0 || cx + rx < 0 || cx - rx > W) return;
    if (y0 < 0) y0 = 0;
    if (y1 >= H) y1 = H - 1;
    for (y = y0; y <= y1; y++) {
        float a0 = maxf((float)y, cy - ry), a1 = minf(y + 1.f, cy + ry), cov = a1 - a0, d, h;
        if (cov <= 0) continue;
        d = ((a0 + a1) * .5f - cy) / ry; h = 1 - d * d; if (h <= 0) continue;
        h = sqrtf(h) * rx; span(y, cx - h, cx + h, c, a * cov);
    }
}
#define disc(x, y, r, c, a) ell(x, y, r, r, c, a)
static void half(float cx, float cy, float rx, float ry, u32 c, float a)      /* upper half of an ellipse */
{
    int y, y0 = fli(cy - ry), y1 = fli(cy);
    if (y0 < 0) y0 = 0;
    if (y1 >= H) y1 = H - 1;
    for (y = y0; y <= y1; y++) { float d = (y + .5f - cy) / ry, h = 1 - d * d; if (h > 0 && y + .5f < cy) { h = sqrtf(h) * rx; span(y, cx - h, cx + h, c, a); } }
}
static void tri(float x0, float y0, float x1, float y1, float x2, float y2, u32 c, float a)
{
    float t; int y, ya, yb;
#define SW(p, q) (t = p, p = q, q = t)
    if (y0 > y1) { SW(x0, x1); SW(y0, y1); }
    if (y1 > y2) { SW(x1, x2); SW(y1, y2); }
    if (y0 > y1) { SW(x0, x1); SW(y0, y1); }
    ya = fli(y0); yb = fli(y2);
    if (ya < 0) ya = 0;
    if (yb >= H) yb = H - 1;
    for (y = ya; y <= yb; y++) {
        float m = clf(y + .5f, y0, y2), xa, xb;
        if (y2 - y0 < .01f) return;
        xa = x0 + (x2 - x0) * (m - y0) / (y2 - y0);
        if (m < y1) xb = x0 + (x1 - x0) * (m - y0) / (y1 - y0 + 1e-6f); else xb = x1 + (x2 - x1) * (m - y1) / (y2 - y1 + 1e-6f);
        if (xa > xb) SW(xa, xb);
        span(y, xa, xb, c, a);
    }
}
static void cap(float x0, float y0, float r0, float x1, float y1, float r1, u32 c, float a)   /* tapered round line */
{
    float dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy, il = l2 > 1e-4f ? 1 / l2 : 0, rm = maxf(r0, r1) + 1;
    int xa = fli(minf(x0, x1) - rm), xb = fli(maxf(x0, x1) + rm) + 1, ya = fli(minf(y0, y1) - rm), yb = fli(maxf(y0, y1) + rm) + 1, x, y;
    if (xa < 0) xa = 0;
    if (ya < 0) ya = 0;
    if (xb > W) xb = W;
    if (yb > H) yb = H;
    if (xa >= xb || a <= 0) return;
    for (y = ya; y < yb; y++) {
        float py = y + .5f - y0; int xs = xa, xe = xb;
        if (dy > 2 || dy < -2) {                      /* only the part of the row near the line */
            float t0 = (py - rm) / dy, t1 = (py + rm) / dy, q; if (t0 > t1) { q = t0; t0 = t1; t1 = q; }
            t0 = cl01(t0); t1 = cl01(t1);
            { float u = x0 + dx * t0, v = x0 + dx * t1; if (u > v) { q = u; u = v; v = q; }
              if (fli(u - rm) > xs) xs = fli(u - rm);
              if (fli(v + rm) + 1 < xe) xe = fli(v + rm) + 1; }
        }
        for (x = xs; x < xe; x++) {
            float pxx = x + .5f - x0, t = cl01((pxx * dx + py * dy) * il), ex = pxx - dx * t, ey = py - dy * t, r = r0 + (r1 - r0) * t + .5f, d2 = ex * ex + ey * ey;
            if (d2 < r * r) { float cv = r - sqrtf(d2); px(x, y, c, cv > 1 ? a : a * cv); }
        }
    }
}
static void ring(float cx, float cy, float r, float w, u32 c, float a)
{
    int y, x, y0 = fli(cy - r - w), y1 = fli(cy + r + w) + 1;
    if (y0 < 0) y0 = 0;
    if (y1 > H) y1 = H;
    for (y = y0; y < y1; y++) {
        float dy = y + .5f - cy, o = (r + w) * (r + w) - dy * dy, in = (r - w) * (r - w) - dy * dy, hx, hi; int s;
        if (o <= 0) continue;
        hx = sqrtf(o); hi = in > 0 && r > w ? sqrtf(in) : 0;
        for (s = -1; s <= 1; s += 2) {
            int xa = fli(s < 0 ? cx - hx : cx + hi), xb = fli(s < 0 ? cx - hi : cx + hx) + 1;
            if (xa < 0) xa = 0;
            if (xb > W) xb = W;
            for (x = xa; x < xb; x++) { float dx = x + .5f - cx, d = absf(sqrtf(dx * dx + dy * dy) - r); if (d < w) px(x, y, c, a * (1 - d / w)); }
        }
    }
}

static void to565(uint16_t *o)                          /* ordered dither, so skies don't band */
{
    static const uint8_t B[4][4] = { { 0, 4, 1, 5 }, { 6, 2, 7, 3 }, { 1, 5, 0, 4 }, { 7, 3, 6, 2 } }; int x, y;
    for (y = 0; y < H; y++) { const u32 *p = fb + y * W; uint16_t *q = o + y * W; const uint8_t *b = B[y & 3];
        for (x = 0; x < W; x++) { u32 c = p[x]; int d = b[x & 3], r = ((c >> 16) & 255) + d, g = ((c >> 8) & 255) + (d >> 1), l = (c & 255) + d;
            r = r > 255 ? 255 : r; g = g > 255 ? 255 : g; l = l > 255 ? 255 : l; q[x] = (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (l >> 3)); } }
}

/* ---- text ---- */
#include "fonts.h"
#include "fonts2.h"
static int fnt_;                                       /* 0 the house fonts, 1 text mode, 2 XP, 3 glass and Mac */
static int glyph(int f, int x, int y, int c, u32 col, float a)
{
    const uint8_t *d; int w, h, i, j, adv;
    c &= 255; if (c < 32 || c > 130) c = '?';
    c -= 32;
#define FT(n) { d = n##_d + n##_i[c].o; w = n##_i[c].w; adv = n##_i[c].a; h = n##_H; }
    if (f == 1) FT(fb) else if (!fnt_) { if (f == 0) FT(fs) else FT(fc) } else if (fnt_ == 1) { if (f == 0) FT(fdb) else FT(fda) } else if (fnt_ == 2) { if (f == 0) FT(fxb) else FT(fxa) } else { if (f == 0) FT(fvb) else FT(fva) }
    if (c == 0) return f == 1 ? 9 : fnt_ == 1 ? adv : 4;
    if (a > 0) for (j = 0; j < h; j++) for (i = 0; i < w; i++) if (d[j * w + i]) px(x + i - 1, y + j, col, a * d[j * w + i] * (1.12f / 255));
    return adv;
}
static int tw(int f, const char *s, int sp) { int n = 0; for (; *s; s++) n += glyph(f, 0, 0, *s, 0, 0) + sp; return n - sp; }
static int text(int f, int x, int y, const char *s, u32 c, float a, int sp)
{
    int x0 = x; const char *p;
    for (p = s; *p; p++) x += glyph(f, x + 1, y + 1, *p, C(0x0c0610), a * .75f) + sp;
    for (x = x0, p = s; *p; p++) x += glyph(f, x, y, *p, c, a) + sp;
    return x;
}
static void textc(int f, int y, const char *s, u32 c, float a, int sp) { text(f, W / 2 - tw(f, s, sp) / 2, y, s, c, a, sp); }
#endif
