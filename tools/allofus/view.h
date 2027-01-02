/* view.h - ink and watercolour on paper: a sky that is one big wash, hills that fade into the paper, a sea that is a mirror, one red.
 * The picture is made in planes, from far to near; each plane has its own tone and its own share of fog.  All light is counted on a 60x60 grid. */
typedef struct { u32 top, mid, low, cloud, r1, r2, r3, ink, sea, sun, fog; float sx, sy, sr, ray, cl; } Pal;
enum { LAND, SEA };
static const Pal PAL[14] = {
    { C(0xd9b48c), C(0xf3dcb4), C(0xf9b583), C(0xd58a70), C(0xd0a08c), C(0xab7c7c), C(0x6b5266), C(0x251c2e), C(0xdda07c), C(0xe2402a), C(0xf6c9a0), 168, 112, 21, .75f, .62f },      /* 0 the pier */
    { C(0xbfcbd0), C(0xd9e1e1), C(0xeceee6), C(0xa9b9c0), C(0xc0ccce), C(0xb2c0c5), C(0x93a6ae), C(0x22303a), C(0xb3c4c8), C(0xf7ecd0), C(0xdde4e2), 70, 66, 17, .5f, .55f },         /* 1 fog */
    { C(0x86a8ae), C(0xe6d8a4), C(0xf5bd58), C(0xc78f46), C(0xcfa75c), C(0x9c7838), C(0x5c4826), C(0x241a12), C(0xc9a050), C(0xe04a24), C(0xf0cf86), 60, 104, 19, .8f, .5f },           /* 2 the falcon */
    { C(0x544682), C(0xb56c98), C(0xf6ac8c), C(0x85548e), C(0xa4688e), C(0x6c4678), C(0x3c2a54), C(0x150e28), C(0x8a5a8a), C(0xf2583c), C(0xe0909a), 196, 132, 17, .55f, .6f },         /* 3 the roof */
    { C(0x1f2d4c), C(0x476088), C(0xa6bad0), C(0x6d84a8), C(0x8a9fbc), C(0x6a81a4), C(0xdfe8f2), C(0x0b1322), C(0x9ab0c8), C(0xfaf4d8), C(0xb4c4d6), 182, 52, 13, .35f, .6f },         /* 4 snow */
    { C(0x274e5c), C(0x6ba09a), C(0xeed79a), C(0x35626c), C(0x80a69a), C(0x4f7f80), C(0x2b525a), C(0x0b1a22), C(0x5c9690), C(0xf07830), C(0xc8cf9e), 52, 128, 18, .7f, .7f },          /* 5 the boat */
    { C(0x2c3050), C(0x5c6288), C(0x9a9eb8), C(0x14162a), C(0x5c6080), C(0x40445f), C(0x24263c), C(0x04040a), C(0x343850), C(0x9ea2bc), C(0x6c7090), 120, -60, 1, 0, .85f },             /* 6 the storm */
    { C(0x9aa4ae), C(0xbcc4c8), C(0xd4d8d6), C(0x8a949e), C(0xaab4ba), C(0x98a4ac), C(0x7c8a94), C(0x1c222c), C(0x9aa8ae), C(0xe8e4d4), C(0xc8cecf), 120, -60, 1, 0, .6f },             /* 7 one */
    { C(0x8fb4cc), C(0xf6e2bc), C(0xffc67c), C(0xffeed2), C(0xf4c8a0), C(0xe0a890), C(0xc88c84), C(0x241c30), C(0xf0c090), C(0xf0482c), C(0xffe2b8), 120, 112, 26, .95f, .7f },         /* 8 above the clouds */
    { C(0xe6d6b8), C(0xf4ead2), C(0xf6ecd6), C(0xddc8a4), C(0xe0d0b4), C(0xcdbb9e), C(0xa89880), C(0x221c28), C(0xd8c8aa), C(0xdc3e28), C(0xf2e8d0), 120, 92, 40, .25f, .35f },
    { C(0x43345c), C(0x9a6274), C(0xf09a62), C(0x322848), C(0x9a5e6c), C(0x6a4460), C(0x3a2a48), C(0x140d22), C(0x6a4a60), C(0xffd890), C(0xd88a70), 60, -60, 1, .2f, .7f },            /* 10 the city, all lamps on */
    { C(0x3c4260), C(0x7c8098), C(0xe2a878), C(0x2c3048), C(0x8c8698), C(0x646480), C(0x3a3c58), C(0x10101e), C(0x6c7890), C(0xf0784a), C(0xc8a898), 176, 138, 15, .5f, .8f },            /* 11 the bell */
    { C(0x14204a), C(0x34568c), C(0x86a8c4), C(0x22386a), C(0x5a7aa4), C(0x3c5684), C(0x22304e), C(0x070b18), C(0x4a6a90), C(0xf4f0d8), C(0x8aa4c0), 60, -60, 1, 0, .35f },             /* 12 the city, dark at last */
    { C(0xa8ccc4), C(0xf0e2c6), C(0xf8b49c), C(0xe4c0a8), C(0xb4b8a8), C(0x86988c), C(0x566c66), C(0x1a2424), C(0xa8b8a8), C(0xee5a3c), C(0xe8d4bc), 120, 118, 17, .8f, .5f } };            /* 13 the others */        /* 9 bare paper: title, cards */
static Pal P_; static int ground = SEA;
static struct { float x, a, z, tx, ta, tz, sh; } cam = { 0, 90, 1, 0, 90, 1, 0 };
static inline float X_(float x) { return 120 + (x - cam.x) * cam.z; }
static inline float Y_(float a) { return 128 + (cam.a - a) * cam.z; }
static uint8_t wash[256 * 256], dens[60 * 60], paper[128 * 128];
static float sunx, suny, hor;
static Pal pal_mix(const Pal *a, const Pal *b, float t) { Pal o = *a; int i; u32 *p = &o.top; const u32 *q = &b->top; float *f = &o.sx; const float *g = &b->sx; for (i = 0; i < 11; i++) p[i] = mixc(p[i], q[i], t) | 0xff000000u; for (i = 0; i < 5; i++) f[i] = mixf(f[i], g[i], t); return o; }
static void view_init(void)                                         /* the wash: noise bent by noise, with the dark rim that wet paint leaves where it dries */
{
    int x, y; for (y = 0; y < 256; y++) for (x = 0; x < 256; x++) { int a = ntex[y * 256 + x], b = ntex[((y * 2 + 77) & 255) * 256 + ((x + 31) & 255)], v = ntex[((y * 2 + (a >> 2)) & 255) * 256 + ((x + (b >> 2)) & 255)]; float f = v / 255.f, e = sst(.44f, .60f, f), rim = sst(.42f, .48f, f) * (1 - sst(.50f, .62f, f)); wash[y * 256 + x] = (uint8_t)clf(e * 168 + rim * 62 + (b - 128) * .16f, 0, 255); }
    for (y = 0; y < 128; y++) for (x = 0; x < 128; x++) { int g = ntex[((y * 6) & 255) * 256 + ((x * 6) & 255)], h = ntex[((y * 6 + 7) & 255) * 256 + ((x * 6 + 5) & 255)]; paper[y * 128 + x] = (uint8_t)clf(245 + (g - h) * .11f + ((hsh(x, y) & 7) - 4), 222, 255); }
}
static u32 rowc[H];
static float hor_off;
static void sky_draw(float par)
{
    int x, y, sh = fli(cam.x * par * 65536.f * .0009765625f) , K; static uint8_t lev[256]; hor = 150 + (cam.a - 90) * cam.z * .32f + hor_off; (void)sh;
    for (y = 0; y < H; y++) { float t = y / maxf(hor, 40); rowc[y] = t < .55f ? mixc(P_.top, P_.mid, t / .55f) : mixc(P_.mid, P_.low, (t - .55f) / .45f); }
    K = (int)(P_.cl * 256); for (x = 0; x < 256; x++) lev[x] = (uint8_t)((x * K) >> 8);
    for (y = 0; y < H && y < hor + 2; y++) { u32 *p = fb + y * W, c = rowc[y]; const uint8_t *w = wash + ((int)(y * 1.0f - cam.a * .15f + 512) & 255) * 256; int o = fli(cam.x * par + rt * 2.2f), fd = (int)(256 * (1 - .72f * sst(.45f, 1, y / maxf(hor, 1)))); for (x = 0; x < W; x++) { int k = (lev[w[(x + o) & 255]] * fd) >> 8; p[x] = mix(c, P_.cloud, k); } }
    for (; y < H; y++) { u32 c = mixc(P_.low, P_.sea, .5f); for (x = 0; x < W; x++) fb[y * W + x] = c; }
}
static void sun_draw(void)
{
    int y; sunx = P_.sx; suny = P_.sy + (cam.a - 90) * .25f; if (P_.sr < 2) return;
    for (y = (int)(suny - P_.sr); y <= suny + P_.sr; y++) { float d = (y + .5f - suny) / P_.sr, h = 1 - d * d; if (h <= 0 || y >= hor + 3) continue; h = sqrtf(h) * P_.sr + (n1(y * .6f, 3) - .5f) * 1.6f; span(y, sunx - h, sunx + h, P_.sun, .93f - .25f * sst(.2f, 1, d) + .07f * n1(y * .3f, 9)); }
    glow(sunx, suny, P_.sr * 4.2f, P_.sun, .13f);
}
/* one row of hills: height from noise, the paint is thick at the edge and runs out downwards */
static void ridge(float par, float base, float amp, float freq, int seed, u32 c, int depth, int trees)
{
    static u32 lut[96]; int x, y, yt, i, d = depth > 95 ? 95 : depth, yb = (int)(hor + base + (cam.a - 90) * cam.z * par * .6f); float ox = cam.x * par; u32 e = scl(c, .78f);
    for (i = 0; i <= d; i++) { float t = i / (float)d; lut[i] = mixc(c, P_.fog, t * t * .9f); } yt = yb - (int)(amp * 1.1f);
    for (x = 0; x < W; x++) { float u = (x - 120) / (.7f + .3f * cam.z) + ox, h = n1(u * freq, seed) * amp + n1(u * freq * 2.7f, seed + 1) * amp * .38f + n1(u * freq * 9, seed + 2) * amp * .07f; int top; if (trees) { float q = n1(u * .23f, seed + 5); h += q * q * trees + (hsh(fli(u * .5f), seed) & 3) * .5f; } top = yb - (int)h; if (top < 0) top = 0; for (y = top; y < H && y < yb + 30; y++) { int q = y - yt; q = q < 0 ? 0 : q > d ? d : q; fb[y * W + x] = y < top + 2 ? e : y < top + 4 ? mix(e, lut[q], 128) : lut[q]; } }
}
/* planar reflection: the rows above the line, upside down, bent by the waves.  k0 k1: how much is water colour, near the line and at the bottom */
static void mirror(float y0, float y1, float k0, float k1, float amp, float sq)
{
    int y, x, a = (int)y0, b = (int)minf(y1, H); if (a < 2) a = 2; for (y = a; y < b; y++) {
        float t = (y - a) / maxf(1.f, y1 - y0), w = amp * (.25f + t) * (sn(y * .55f * (1.3f - t * .7f) + rt * 2.3f) + .6f * sn(y * .23f - rt * 1.7f)); int s = a - 1 - (int)((y - a) * sq + .6f * w), o = (int)w, k = (int)(256 * mixf(k0, k1, t)); const u32 *q; u32 *p = fb + y * W; if (s < 0) s = -s; if (s >= a) s = a - 1; q = fb + s * W;
        for (x = 0; x < W; x++) { int u = x + o; u = u < 0 ? -u : u >= W ? 2 * W - 2 - u : u; p[x] = mix(q[u], P_.sea, k); } }
}
static void glitter(float y0, float y1)                             /* the sun in the water: short strokes, more and wider to the front */
{
    int i; if (P_.sr < 2) return; for (i = 0; i < 46; i++) { float t = (i + .5f) / 46, y = mixf(y0, y1, t * t), w = (3 + 16 * t) * n1(rt * 1.7f + i * 7.3f, 21), x = sunx + (n1(rt * .8f + i * 3.1f, 22) - .5f) * (16 + 58 * t); if (y < H && w > 2) span((int)y, x - w, x + w, mixc(P_.sun, C(0xfff2d8), .45f), .62f * (1 - .5f * t)); }
}
/* light beams from the sun, stopped by the birds: a march over the small grid */
static void rays(void)
{
    int i, j, k; float s = P_.ray; u32 c = mixc(P_.sun, C(0xfff0d0), .55f); int cr = (c >> 16) & 255, cg = (c >> 8) & 255, cb = c & 255; static uint8_t occ[62 * 62]; if (s <= 0) return;
    for (j = 0; j < 60; j++) for (i = 0; i < 60; i++) { int d = dens[j * 60 + i] * 46; u32 q = fb[(j * 4 + 2) * W + i * 4 + 2]; int l = (((q >> 16) & 255) * 2 + ((q >> 8) & 255) * 2) >> 2; l = l > 110 ? 255 : l * 2; l -= d; occ[j * 62 + i] = (uint8_t)(l < 0 ? 0 : l); }
    for (j = 0; j < 60; j++) for (i = 0; i < 60; i++) { float dx = (sunx * .25f - i) * .085f, dy = (suny * .25f - j) * .085f, x = i, y = j, far = 1 - ((i - sunx * .25f) * (i - sunx * .25f) + (j - suny * .25f) * (j - suny * .25f)) * (1.f / 3000); int a = 0, n; if (far <= 0) continue; for (k = 0; k < 11; k++) { int u = (int)x, v = (int)y; if ((unsigned)u < 60 && (unsigned)v < 60) a += occ[v * 62 + u]; else a += 120; x += dx; y += dy; } n = (int)((a - 1500) * far * s * .024f); if (n > 0) { int m = j * LW + i; L[0][m] += (cr * n) >> 8; L[1][m] += (cg * n) >> 8; L[2][m] += (cb * n) >> 8; } else { int m = j * LW + i; L[0][m] += n >> 2; L[1][m] += n >> 2; L[2][m] += n >> 3; } }
}
/* a flat piece of paint: grain from the paper, dried edge, thinner to the bottom */
static void paint(float x0, float y0, float x1, float y1, u32 c, float fog)
{
    int x, y, xa = fli(x0), xb = fli(x1), ya = fli(y0), yb = fli(y1), X0 = xa < 0 ? 0 : xa, X1 = xb > W ? W : xb; u32 e = scl(c, .72f); float ih = 1 / maxf(1, y1 - y0); if (X0 >= X1) return;
    for (y = ya < 0 ? 0 : ya; y < yb && y < H; y++) { u32 *p = fb + y * W, q = mixc(c, P_.fog, fog * (y - y0) * ih); const uint8_t *w = wash + ((y * 2 + xa * 3) & 255) * 256; int ey = y < ya + 2; for (x = X0; x < X1; x++) p[x] = ey || x < xa + 1 || x >= xb - 1 ? e : mix(q, e, w[(x * 2 + ya) & 255] >> 2); }
}
static void grade(void)                                             /* light grid, paper, a soft dark border, 16 bits */
{
    int x, y; bloom_th = 300; light_apply(0); for (y = 0; y < H; y++) { u32 *p = fb + y * W; const uint8_t *q = paper + (y & 127) * 128; for (x = 0; x < W; x++) { int k = q[x & 127]; u32 c = p[x]; p[x] = ((((c & 0xff00ff) * k) >> 8) & 0xff00ff) | ((((c & 0xff00) * k) >> 8) & 0xff00) | 0xff000000u; } }
}
static void cam_step(float dt) { float k = minf(1, dt * 2.6f); cam.x += (cam.tx - cam.x) * k; cam.a += (cam.ta - cam.a) * k; cam.z += (cam.tz - cam.z) * minf(1, dt * 1.8f); }
