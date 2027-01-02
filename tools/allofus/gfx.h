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
static u32 fbA[W * H], *fb = fbA;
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
    i0 = (int)x0; i1 = (int)x1; if ((unsigned)i0 >= W || (unsigned)i1 > W) return; p = fb + y * W;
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

/* ---- any outline: even-odd, two sub-rows, soft ends.  Points in short pairs, placed and scaled when drawn ---- */
static void poly(const short *q, int n, float ox, float oy, float sx, float sy, u32 c, float a)
{
    static uint16_t cov[W + 2]; float X[164], Y[164], y0 = 1e9f, y1 = -1e9f; int i, y, s, A = (int)(clf(a, 0, 1) * 256);
    if (n > 164) n = 164;
    for (i = 0; i < n; i++) { X[i] = ox + q[i * 2] * sx; Y[i] = oy + q[i * 2 + 1] * sy; if (Y[i] < y0) y0 = Y[i]; if (Y[i] > y1) y1 = Y[i]; }
    if (y1 < 0 || y0 > H || A <= 0) return;
    for (y = fli(y0) < 0 ? 0 : fli(y0); y <= fli(y1) && y < H; y++) {
        int lo = W, hi = 0; u32 *p = fb + y * W;
        for (s = 0; s < 2; s++) {
            float sy_ = y + .25f + s * .5f, h[24]; int k = 0, j, m;
            for (i = 0; i < n && k < 24; i++) { int e = i + 1 == n ? 0 : i + 1; if ((Y[i] <= sy_) != (Y[e] <= sy_)) h[k++] = X[i] + (X[e] - X[i]) * (sy_ - Y[i]) / (Y[e] - Y[i]); }
            for (j = 1; j < k; j++) { float t = h[j]; for (m = j; m > 0 && h[m - 1] > t; m--) h[m] = h[m - 1]; h[m] = t; }
            for (j = 0; j + 1 < k; j += 2) {
                float x0 = clf(h[j], 0, W), x1 = clf(h[j + 1], 0, W); int i0 = (int)x0, i1 = (int)x1; if (x1 <= x0) continue;
                if (i0 < lo) lo = i0;
                if (i1 + 1 > hi) hi = i1 + 1;
                if (i0 == i1) { cov[i0] += (int)((x1 - x0) * 128); continue; }
                cov[i0] += (int)((1 - (x0 - i0)) * 128); for (i = i0 + 1; i < i1; i++) cov[i] += 128; cov[i1] += (int)((x1 - i1) * 128);
            }
        }
        if (hi > W) hi = W;
        for (i = lo; i < hi; i++) { int t = cov[i]; cov[i] = 0; if (t > 256) t = 256; t = (t * A) >> 8; if (t > 250) p[i] = c; else if (t > 0) p[i] = mix(p[i], c, t); }
        cov[W] = 0;
    }
}
/* the same outline with its corners rounded: four points for each one, on a Catmull-Rom curve (in tenths, so that it stays smooth) */
static void polyS(const short *q, int n, float ox, float oy, float sx, float sy, u32 c, float a)
{
    static short o[328]; int i, k, m = 0; if (n > 41) n = 41;
    for (i = 0; i < n; i++) { const short *p0 = q + ((i + n - 1) % n) * 2, *p1 = q + i * 2, *p2 = q + ((i + 1) % n) * 2, *p3 = q + ((i + 2) % n) * 2; for (k = 0; k < 4; k++) { float t = k * .25f, t2 = t * t, t3 = t2 * t; int d; for (d = 0; d < 2; d++) o[m * 2 + d] = (short)(5.f * (2 * p1[d] + (p2[d] - p0[d]) * t + (2 * p0[d] - 5 * p1[d] + 4 * p2[d] - p3[d]) * t2 + (3 * p1[d] - p0[d] - 3 * p2[d] + p3[d]) * t3)); m++; } }
    poly(o, m, ox, oy, sx * .1f, sy * .1f, c, a);
}
#define POLYS(P, ox, oy, sx, sy, c, a) polyS(P, sizeof(P) / sizeof(short) / 2, ox, oy, sx, sy, c, a)
#define POLY(P, ox, oy, sx, sy, c, a) poly(P, sizeof(P) / sizeof(short) / 2, ox, oy, sx, sy, c, a)

/* ---- light map, one cell per 4x4 pixels ---- */
#define LW 62
static int16_t L[3][LW * LW], Lt[LW * LW];
static void glow(float x, float y, float r, u32 c, float k)
{
    float gx = x * .25f, gy = y * .25f, gr = r * .25f, i2; int x0 = fli(gx - gr), x1 = fli(gx + gr) + 1, y0 = fli(gy - gr), y1 = fli(gy + gr) + 1, i, j;
    float cr = ((c >> 16) & 255) * k, cg = ((c >> 8) & 255) * k, cb = (c & 255) * k;
    if (k <= 0) return;
    if (gr < 1.2f) gr = 1.2f;
    i2 = 1 / (gr * gr);
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= LW) x1 = LW - 1;
    if (y1 >= LW) y1 = LW - 1;
    for (j = y0; j <= y1; j++) for (i = x0; i <= x1; i++) {
        float d = 1 - ((i - gx) * (i - gx) + (j - gy) * (j - gy)) * i2;
        if (d > 0) { int n = j * LW + i; d *= d; L[0][n] += (int)(cr * d); L[1][n] += (int)(cg * d); L[2][n] += (int)(cb * d); }
    }
}
static uint8_t vig[W * H];
static void vig_init(void)
{
    int x, y;
    for (y = 0; y < H; y++) for (x = 0; x < W; x++) { float dx = (x - 119.5f) / 120, dy = (y - 119.5f) / 120, d = dx * dx + dy * dy; vig[y * W + x] = (uint8_t)(255 - clf((d - .55f) * 62, 0, 90)); }
}
static int bloom_th = 222;
static void light_apply(float flash)                    /* bloom + lights + vignette, into fb */
{
    int c, x, y, n, k, F = (int)(flash * 255);
    for (y = 0; y < 60; y++) for (x = 0; x < 60; x++) {
        u32 p = fb[(y * 4 + 1) * W + x * 4 + 1], q = fb[(y * 4 + 3) * W + x * 4 + 3]; int r, g, b, m; n = y * LW + x;
        r = (((p >> 16) & 255) + ((q >> 16) & 255)) >> 1; g = (((p >> 8) & 255) + ((q >> 8) & 255)) >> 1; b = ((p & 255) + (q & 255)) >> 1;
        m = r > g ? r : g; if (b > m) m = b;
        if (m > bloom_th) { m = m - bloom_th; L[0][n] += (r * m) >> 8; L[1][n] += (g * m) >> 8; L[2][n] += (b * m) >> 8; }
    }
    for (c = 0; c < 3; c++) {
        int16_t *l = L[c];
        for (y = 0; y < LW; y++) { l[y * LW + 60] = l[y * LW + 59]; l[y * LW + 61] = l[y * LW + 59]; }
        memcpy(l + 60 * LW, l + 59 * LW, LW * 2); memcpy(l + 61 * LW, l + 59 * LW, LW * 2);
        for (k = 0; k < 2; k++) {
            for (y = 0; y < LW; y++) { int16_t *r = l + y * LW, *o = Lt + y * LW; o[0] = r[0]; o[LW - 1] = r[LW - 1]; for (x = 1; x < LW - 1; x++) o[x] = (r[x - 1] + 2 * r[x] + r[x + 1]) >> 2; }
            for (y = 1; y < LW - 1; y++) { int16_t *o = l + y * LW, *a = Lt + (y - 1) * LW, *b = Lt + y * LW, *d = Lt + (y + 1) * LW; for (x = 0; x < LW; x++) o[x] = (a[x] + 2 * b[x] + d[x]) >> 2; }
        }
    }
    for (y = 0; y < H; y++) {
        int gy = y >> 2, f = y & 3; int16_t row[3][W]; u32 *p = fb + y * W; const uint8_t *v = vig + y * W;
        for (c = 0; c < 3; c++) {
            const int16_t *a = L[c] + gy * LW, *b = a + LW; int prev = a[0] * (4 - f) + b[0] * f;
            for (x = 0; x < 60; x++) { int nx = a[x + 1] * (4 - f) + b[x + 1] * f, d = nx - prev; row[c][x * 4] = prev >> 2; row[c][x * 4 + 1] = (prev + (d >> 2)) >> 2; row[c][x * 4 + 2] = (prev + (d >> 1)) >> 2; row[c][x * 4 + 3] = (prev + d - (d >> 2)) >> 2; prev = nx; }
        }
        for (x = 0; x < W; x++) {
            u32 q = p[x]; int r = (q >> 16) & 255, g = (q >> 8) & 255, b = q & 255, m = v[x], lr = row[0][x], lg = row[1][x], lb = row[2][x];
            lr = lr > 200 ? 200 + ((lr - 200) >> 3) : lr; lg = lg > 200 ? 200 + ((lg - 200) >> 3) : lg; lb = lb > 200 ? 200 + ((lb - 200) >> 3) : lb;
            r = (((r + ((r * lr) >> 7) + (lr >> 2)) * m) >> 8) + F; g = (((g + ((g * lg) >> 7) + (lg >> 2)) * m) >> 8) + F; b = (((b + ((b * lb) >> 7) + (lb >> 2)) * m) >> 8) + F;
            r = r > 255 ? 255 : r < 0 ? 0 : r; g = g > 255 ? 255 : g < 0 ? 0 : g; b = b > 255 ? 255 : b < 0 ? 0 : b; p[x] = RGB(r, g, b);
        }
    }
    memset(L, 0, sizeof L); bloom_th = 222;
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
static int glyph(int f, int x, int y, int c, u32 col, float a)
{
    const uint8_t *d; int w, h, i, j, adv;
    if (c < 32 || c > 126) c = '?';
    c -= 32;
    if (f == 0) { d = fs_d + fs_i[c].o; w = fs_i[c].w; adv = fs_i[c].a; h = fs_H; }
    else if (f == 1) { d = fb_d + fb_i[c].o; w = fb_i[c].w; adv = fb_i[c].a; h = fb_H; }
    else if (f == 2) { d = fc_d + fc_i[c].o; w = fc_i[c].w; adv = fc_i[c].a; h = fc_H; }
    else { d = fh_d + fh_i[c].o; w = fh_i[c].w; adv = fh_i[c].a; h = fh_H; }
    if (c == 0) return adv + (f != 3);
    if (a > 0) for (j = 0; j < h; j++) for (i = 0; i < w; i++) if (d[j * w + i]) px(x + i - 1, y + j, col, a * d[j * w + i] * (1.12f / 255));
    return adv;
}
static int tw(int f, const char *s, int sp) { int n = 0; for (; *s; s++) n += glyph(f, 0, 0, *s, 0, 0) + sp; return n - sp; }
static int text(int f, int x, int y, const char *s, u32 c, float a, int sp)
{
    int x0 = x; const char *p;
    if (((c >> 8) & 255) > 132) for (p = s; *p; p++) x += glyph(f, x + 1, y + 1, *p, C(0), a * .6f) + sp;      /* a shadow only under light letters */
    for (x = x0, p = s; *p; p++) x += glyph(f, x, y, *p, c, a) + sp;
    return x;
}
static void textc(int f, int y, const char *s, u32 c, float a, int sp) { text(f, 120 - tw(f, s, sp) / 2, y, s, c, a, sp); }
#endif
