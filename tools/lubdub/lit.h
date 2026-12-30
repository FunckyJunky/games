/* lit.h - the look of the game.  Everything outside is painted as MATERIAL + DIRECTION (which way each pixel faces), never as a colour.
 * Two lights then make the picture: a cold one (the world: moon, sky, lamps) and a warm one that comes only from beating hearts.
 * Tones are stepped (six cold, sixteen warm) and mixed from a table, so it stays pixel art; each beat sends a ring of warm light over everything it meets. */
typedef uint16_t u16;
#define GP(m, n) (u16)((m) | ((n) << 6))
#define SHINE 0x1000                                  /* wet, glass, snow: a tight highlight */
#define GLOWP 0x2000                                  /* thin skin and cloth near a heart: light goes through */
static u16 Gb[W * H]; static uint8_t K[W * H], Hh[W * H]; static u32 sky[W * H];
typedef struct { u16 *p; int w, h; } Surf;
static Surf T = { Gb, W, H };
static int8_t NX[64], NY[64], NZ[64];
static u32 LUT[64][8][16]; static uint8_t KT[2][64];
static struct { u32 c; float fog; } MAT[64];
static inline int enc(float nx, float ny) { int a = (int)((nx + 1) * 3.99f), b = (int)((ny + 1) * 3.99f); a = a < 0 ? 0 : a > 7 ? 7 : a; b = b < 0 ? 0 : b > 7 ? 7 : b; return b * 8 + a; }
#define FLATN enc(.05f, .05f)
#define UPN enc(0, -.8f)
static void lit_init(void)
{
    int i; for (i = 0; i < 64; i++) { float x = ((i & 7) - 3.5f) / 3.9f, y = ((i >> 3) - 3.5f) / 3.9f, z = 1 - x * x - y * y; z = z > .02f ? sqrtf(z) : .14f; { float l = 1 / sqrtf(x * x + y * y + z * z); NX[i] = (int8_t)(x * l * 127); NY[i] = (int8_t)(y * l * 127); NZ[i] = (int8_t)(z * l * 127); } }
}
/* the cold light: direction, colours of light and shade, the air that far things fade into */
static struct { float x, y, z, amb, pow; u32 lit, shade, fog; float warm; } LG;
static void light_set(float x, float y, float z, float amb, float pow_, u32 lit, u32 shade, u32 fog, float warm)
{
    int i, k, h, c; float l = 1 / sqrtf(x * x + y * y + z * z); LG.x = x * l; LG.y = y * l; LG.z = z * l; LG.amb = amb; LG.pow = pow_; LG.lit = lit; LG.shade = shade; LG.fog = fog; LG.warm = warm;
    for (i = 0; i < 64; i++) { float d = (NX[i] * LG.x + NY[i] * LG.y + NZ[i] * LG.z) / 127.f, s; d = maxf(0, d * .82f + .18f); KT[0][i] = (uint8_t)clf(d * 255, 0, 255); s = d > .80f ? 1 : d * .75f; KT[1][i] = (uint8_t)clf(s * 255, 0, 255); }
    for (i = 0; i < 64; i++) for (k = 0; k < 8; k++) {
        float t = k / 7.f; u32 m = MAT[i].c; float b[3], w[3], f = MAT[i].fog; static const float WC[3] = { 1.0f, .50f, .24f };
        for (c = 0; c < 3; c++) { int sh = 16 - c * 8; float a = ((m >> sh) & 255) / 255.f, L_ = ((lit >> sh) & 255) / 255.f, S = ((shade >> sh) & 255) / 255.f; b[c] = a * (S * amb * 2.0f + (L_ * pow_ * 1.35f - S * amb * .6f) * t * (t * .45f + .55f)); if (b[c] < 0) b[c] = 0; w[c] = a * .85f + .13f; }
        for (h = 0; h < 16; h++) { float q = h / 15.f, o[3]; q = q * (.35f + .65f * q) * warm; for (c = 0; c < 3; c++) { int sh = 16 - c * 8; float F = ((LG.fog >> sh) & 255) / 255.f, WW = c == 0 ? 1 : mixf(WC[c], c == 1 ? .82f : .62f, q); o[c] = b[c] * (1 - q * .35f) + w[c] * WW * q * 1.25f; o[c] = mixf(o[c], F, f * (1 - q * .55f)); o[c] = o[c] / (1 + maxf(0, o[c] - .75f)) ; }
            LUT[i][k][h] = RGB((int)(cl01(o[0]) * 255), (int)(cl01(o[1]) * 255), (int)(cl01(o[2]) * 255)); } }
}
/* ---- a warm light: radius, strength, and the ring of the last beat (0..1 of the radius, <0: none) ---- */
static void warm_light(float cx, float cy, float z, float R, float pw, float ring_, float rp)
{
    static int16_t at[258]; int x, y, x0 = fli(cx - R), x1 = fli(cx + R) + 1, y0 = fli(cy - R), y1 = fli(cy + R) + 1, i, R2; float iR2; if (pw <= .01f || R < 4) return;
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > W) x1 = W; if (y1 > H) y1 = H;
    for (i = 0; i < 258; i++) { float u = i / 256.f, r = sqrtf(u), a = (1 - u) * (1 - u) / (1 + 5.f * u), iv; if (ring_ >= 0) { float d = (r - ring_) * 7; d = 1 - d * d; if (d > 0) a += d * d * rp * (1 - ring_); } a *= pw * (1 - u) + 0; iv = 1 / sqrtf(u * R * R + z * z); at[i] = (int16_t)(minf(a, 1.6f) * iv * 24000); }
    R2 = (int)(R * R); iR2 = 256.f / R2; { int k2 = (int)(iR2 * 65536); int icx = (int)cx, icy = (int)cy, iz = (int)z;
    for (y = y0; y < y1; y++) { int dy = icy - y, dy2 = dy * dy; const u16 *g = Gb + y * W; uint8_t *h = Hh + y * W;
        for (x = x0; x < x1; x++) { int dx = icx - x, d2 = dx * dx + dy2, n, v, a; u16 q = g[x]; if (d2 >= R2 || !(q & 63)) continue; n = (q >> 6) & 63; a = at[(uint32_t)(((uint64_t)d2 * k2) >> 16) & 255];
            v = NX[n] * dx + NY[n] * dy + NZ[n] * iz; if (q & GLOWP) v = (v < 0 ? 0 : v >> 1) + iz * 34; v = v < 0 ? 0 : v; v = ((v >> 4) * a) >> 10; v += (a * iz) >> 9; v += h[x]; h[x] = v > 255 ? 255 : v; } } }
}
static void lit_begin(void) { memset(Hh, 0, sizeof Hh); memset(K, 255, sizeof K); }
static void lit_resolve(void)
{
    static const uint8_t D[4] = { 2, 9, 13, 6 }; int x, y;
    for (y = 0; y < H; y++) { const u16 *g = Gb + y * W; const uint8_t *k = K + y * W, *h = Hh + y * W; const u32 *s = sky + y * W; u32 *o = fb + y * W;
        for (x = 0; x < W; x++) { int q = g[x], m = q & 63, t, w; if (!m) { o[x] = s[x]; continue; } t = (KT[(q >> 12) & 1][(q >> 6) & 63] * k[x]) >> 13; w = (h[x] + D[(x & 1) + (y & 1) * 2]) >> 4; o[x] = LUT[m][t][w > 15 ? 15 : w]; } }
}
/* ---- painting into T ---- */
static inline void gp(int x, int y, u16 v) { if ((unsigned)x < (unsigned)T.w && (unsigned)y < (unsigned)T.h) T.p[y * T.w + x] = v; }
static void g_ball(float cx, float cy, float rx, float ry, int m, int fl)
{
    int x, y, y0 = fli(cy - ry), y1 = fli(cy + ry), x0 = fli(cx - rx), x1 = fli(cx + rx); float ix = 1 / rx, iy = 1 / ry; if (y0 < 0) y0 = 0; if (y1 >= T.h) y1 = T.h - 1; if (x0 < 0) x0 = 0; if (x1 >= T.w) x1 = T.w - 1;
    for (y = y0; y <= y1; y++) { float v = (y + .5f - cy) * iy, v2 = v * v; for (x = x0; x <= x1; x++) { float u = (x + .5f - cx) * ix; if (u * u + v2 < 1) T.p[y * T.w + x] = GP(m, enc(u * .95f, v * .95f)) | fl; } }
}
static void g_cap(float x0, float y0, float r0, float x1, float y1, float r1, int m, int fl)
{
    float dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy, il = l2 > 1e-4f ? 1 / l2 : 0, rm = maxf(r0, r1); int x, y, xa = fli(minf(x0, x1) - rm), xb = fli(maxf(x0, x1) + rm) + 1, ya = fli(minf(y0, y1) - rm), yb = fli(maxf(y0, y1) + rm) + 1;
    if (xa < 0) xa = 0; if (ya < 0) ya = 0; if (xb > T.w) xb = T.w; if (yb > T.h) yb = T.h;
    for (y = ya; y < yb; y++) for (x = xa; x < xb; x++) { float px_ = x + .5f - x0, py = y + .5f - y0, t = cl01((px_ * dx + py * dy) * il), ex = px_ - dx * t, ey = py - dy * t, r = r0 + (r1 - r0) * t; if (ex * ex + ey * ey < r * r) { float ir = .95f / r; T.p[y * T.w + x] = GP(m, enc(ex * ir, ey * ir)) | fl; } }
}
static void g_rect(int x, int y, int w, int h, int m, int n) { int i, j; for (j = y; j < y + h; j++) for (i = x; i < x + w; i++) gp(i, j, GP(m, n & 63) | (n & 0xf000)); }
static void g_box(int x, int y, int w, int h, int m) { int L_ = enc(-.7f, 0), R_ = enc(.7f, 0), U_ = enc(0, -.7f), B_ = enc(0, .7f); g_rect(x, y, w, h, m, FLATN); g_rect(x, y, 1, h, m, L_); g_rect(x + w - 1, y, 1, h, m, R_); g_rect(x, y, w, 1, m, U_); g_rect(x, y + h - 1, w, 1, m, B_); }     /* a slab with bevels */
static void g_poly(const float *q, int n, int m, int nr)
{
    float lo = 1e9f, hi = -1e9f; int i, y; for (i = 0; i < n; i++) { lo = minf(lo, q[i * 2 + 1]); hi = maxf(hi, q[i * 2 + 1]); }
    for (y = fli(lo) < 0 ? 0 : fli(lo); y <= fli(hi) && y < T.h; y++) { float X[12], s = y + .5f; int k = 0, j, p; for (i = 0; i < n && k < 12; i++) { const float *a = q + i * 2, *b = q + ((i + 1) % n) * 2; if ((a[1] <= s) != (b[1] <= s)) X[k++] = a[0] + (b[0] - a[0]) * (s - a[1]) / (b[1] - a[1]); } for (j = 1; j < k; j++) for (p = j; p > 0 && X[p - 1] > X[p]; p--) { float t = X[p]; X[p] = X[p - 1]; X[p - 1] = t; } for (j = 0; j + 1 < k; j += 2) for (i = fli(X[j] + .5f); i < fli(X[j + 1] + .5f); i++) gp(i, y, GP(m, nr & 63) | (nr & 0xf000)); }
}
/* relief: push the direction of what is already there by a bit of noise, in clusters of two pixels */
static float n2(float x, float y) { int ix = fli(x), iy = fli(y); float u = x - ix, v = y - iy; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v); return mixf(mixf(rnd(ix, iy * 57 + 3), rnd(ix + 1, iy * 57 + 3), u), mixf(rnd(ix, iy * 57 + 60), rnd(ix + 1, iy * 57 + 60), u), v); }
static void g_rough(int x0, int y0, int w, int h, int m, float s, float k, int m2, float th) { int x, y; for (y = y0; y < y0 + h; y++) for (x = x0; x < x0 + w; x++) if ((unsigned)x < (unsigned)T.w && (unsigned)y < (unsigned)T.h) { u16 *p = &T.p[y * T.w + x]; if ((*p & 63) == m) { int bx = x >> 1, by = y >> 1, n = (*p >> 6) & 63; float a = n2(bx * s, by * s), dx = n2(bx * s + .5f, by * s) - a, dy = n2(bx * s, by * s + .5f) - a; *p = GP(m2 && a > th ? m2 : m, enc(NX[n] / 127.f + dx * k, NY[n] / 127.f + dy * k)) | (*p & 0xf000); } } }
/* a hill: everything under a line */
static void g_ground(float (*f)(float), float x0, int m, int lip) { int x, y; for (x = 0; x < T.w; x++) { float a = f(x0 + x), b = f(x0 + x + 2), d = (a - b) * .5f; int t = fli(a); for (y = t < 0 ? 0 : t; y < T.h; y++) T.p[y * T.w + x] = GP(m, enc(d * .5f, y < t + lip ? -.75f : -.25f)); } }
/* ---- layers: wide pictures that repeat sideways ---- */
typedef struct { u16 *p; int w, y0, y1; } Layer;
static Layer LA[5]; static u16 lbuf[5][512 * H];
static void layer_begin(int i) { LA[i].p = lbuf[i]; LA[i].w = 512; LA[i].y0 = 0; LA[i].y1 = H; memset(lbuf[i], 0, sizeof lbuf[i]); T.p = lbuf[i]; T.w = 512; T.h = H; }
static void layer_end(int i) { int x, y, a = H, b = 0; for (y = 0; y < H; y++) for (x = 0; x < 512; x++) if (lbuf[i][y * 512 + x]) { if (y < a) a = y; b = y + 1; break; } LA[i].y0 = a; LA[i].y1 = b; T.p = Gb; T.w = W; T.h = H; }
static void layer_draw(int i, float ox, int oy, int solid)
{
    const Layer *l = &LA[i]; int y, x, o = fli(ox) & 511; for (y = l->y0; y < l->y1; y++) { const u16 *s = l->p + y * 512; u16 *d; int Y = y + oy, n1 = 512 - o; if ((unsigned)Y >= H) continue; d = Gb + Y * W; if (n1 > W) n1 = W;
        if (solid) { memcpy(d, s + o, n1 * 2); if (n1 < W) memcpy(d + n1, s, (W - n1) * 2); }
        else { const u16 *q = s + o; for (x = 0; x < n1; x++) d[x] = q[x] ? q[x] : d[x]; q = s - n1; for (; x < W; x++) d[x] = q[x] ? q[x] : d[x]; } }
}
static void shadow(float cx, float cy, float rx, float ry, int k) { int x, y; for (y = fli(cy - ry); y <= fli(cy + ry); y++) for (x = fli(cx - rx); x <= fli(cx + rx); x++) if ((unsigned)x < W && (unsigned)y < H) { float u = (x - cx) / rx, v = (y - cy) / ry; if (u * u + v * v < 1) K[y * W + x] = (K[y * W + x] * k) >> 8; } }
/* still or moving water, ice, a polished floor: the picture above the line again, upside down, darker, broken by small waves */
static void mirror(int y0, int y1, int m, float t, float amp) { int x, y; for (y = y0; y < y1 && y < H; y++) { int sy = y0 - 1 - (y - y0) * 5 / 4, o = (int)(amp * sn(y * .55f + t * 2.2f) + amp * .7f * sn(y * .23f - t * 1.3f)); if (sy < 0) sy = 0; for (x = 0; x < W; x++) { int sx = x + o, q; if (sx < 0) sx = 0; if (sx >= W) sx = W - 1; q = Gb[sy * W + sx]; if ((y ^ (x >> 3)) % 7 == 0 || !(q & 63)) q = GP(m, enc(0, -.6f + .3f * sn(x * .09f + y * .6f + t * 2))) | SHINE; Gb[y * W + x] = q; K[y * W + x] = (K[sy * W + sx] * 170) >> 8; } } }
