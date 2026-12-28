/* outside.h - what goes past the window.  Flat gouache shapes in planes: sky, far, middle, near; each plane has its own speed and share of haze.
 * One cold colour family and one warm accent per leg.  Painted into scn, twelve times a second, like drawings. */
enum { TH_CITY, TH_FIELD, TH_YARD, TH_TUNNEL, TH_STATION, TH_MOUNT, TH_SEA, TH_SUMMER, TH_DAWN, TH_ARRIVE, NTH };
typedef struct { u32 s0, s1, s2, far, mid, near, acc, tint; float breath, spec; } Pal;
static const Pal PL[NTH] = {
    { 0x0a1030, 0x33285e, 0xd8624e, 0x3c2c62, 0x1c1a40, 0x0a0c20, 0xffb84e, 0x4a5a94, .80f, 1.0f },     /* city: plum and amber */
    { 0x07132c, 0x17385a, 0x5a8a8c, 0x1e4458, 0x0e2838, 0x061420, 0xffc860, 0x5c86a4, .92f, .95f },     /* fields: petrol and candle */
    { 0x0c0e1c, 0x2a2c3e, 0x6a4a4a, 0x2c2c3c, 0x1a1a28, 0x0a0a12, 0xff5a3c, 0x625a70, .80f, 1.0f },     /* yard: iron and signal red */
    { 0x050608, 0x0c0e12, 0x14161a, 0x181a20, 0x101216, 0x040506, 0xffa030, 0x30343e, .74f, .9f },      /* tunnel: soot and sodium */
    { 0x14322e, 0x2c5a4c, 0x88a070, 0x24483e, 0x18342e, 0x081814, 0xfff0a0, 0x7ea490, .70f, 1.0f },     /* station: bottle green and cream */
    { 0x071034, 0x1c3a80, 0x8ab4e0, 0x5078b8, 0x1c3468, 0x0a1430, 0xffd8a0, 0x98b8e0, .85f, 1.0f },     /* mountains: cobalt and snow */
    { 0x06161c, 0x123a40, 0x4a7a70, 0x164048, 0x0c2a30, 0x04100f, 0xffe0a0, 0x4e8480, .72f, .95f },     /* sea: deep teal */
    { 0x4aa0c0, 0xa8d8c8, 0xfff0b8, 0x7ab0a0, 0xe0a838, 0x6a7a28, 0xfff6d0, 0xffe8b0, .60f, 1.1f },     /* summer: wheat and sky */
    { 0x5a5a9a, 0xe88a8a, 0xffd890, 0x9a6a90, 0x5a4470, 0x2a2440, 0xfff0c0, 0xffb8a0, .66f, 1.1f },     /* dawn: rose and gold */
    { 0x7a8ac0, 0xffb090, 0xffe8b0, 0xb08098, 0x6a4c70, 0x302840, 0xfff4d0, 0xffd0b0, .55f, 1.1f } };
static float lampk; static int lampx;                          /* a near lamp goes past: how strong, and where */
#define LAY(f, sp) { float d_ = dist * (f); int i_ = fli(d_ / (sp)) - 1, e_ = i_ + (int)(W / (sp)) + 3; for (; i_ <= e_; i_++) { float x = i_ * (float)(sp) - d_; int i = i_; (void)i;
#define END }}
static void sky(u32 a, u32 b, u32 c, int yh)
{
    int y, x; for (y = 0; y < H; y++) { float t = y / (float)yh; u32 q = t < .55f ? mixc(C(a), C(b), t / .55f) : mixc(C(b), C(c), (t - .55f) / .45f), *p = fb + y * W; for (x = 0; x < W; x++) p[x] = q; }
}
static void hills(float off, float base, float amp, float wl, int seed, u32 c) { int x, y; for (x = 0; x < W; x++) { float u = (x + off) / wl; int y0 = (int)(base - amp * (n1(u, seed) * .7f + n1(u * 2.7f, seed + 1) * .3f)); if (y0 < 0) y0 = 0; for (y = y0; y < H; y++) fb[y * W + x] = c; } }
static void haze(int y0, int y1, u32 c, float a) { int y; for (y = y0; y < y1; y++) { float t = (y - y0) / (float)(y1 - y0); t = 4 * t * (1 - t); span(y, 0, W, c, a * t); } }
static void mirror(int yw, float sq, u32 c, float a, float t)   /* flat water: the picture again, upside down and trembling */
{
    int x, y, A = (int)(a * 256); for (y = yw; y < H; y++) { int s = yw - 1 - (int)((y - yw) * sq), dx = (int)(sn(y * .7f + t * 2.2f) * (1 + (y - yw) * .06f)); const u32 *q; u32 *p = fb + y * W; if (s < 0) s = 0; q = fb + s * W; for (x = 0; x < W; x++) { int k = x + dx; p[x] = mix(q[k < 0 ? 0 : k > 239 ? 239 : k], c, A); } }
}
static void beam(float x, float y, float w0, float w1, float y1, u32 c, float a) { int j; for (j = (int)y; j < (int)y1; j++) { float t = (j - y) / (y1 - y), w = mixf(w0, w1, t); span(j, x - w, x + w, c, a * (1 - t)); span(j, x - w * .5f, x + w * .5f, c, a * (1 - t)); } }
static void tree(float x, float by, float s, u32 c, int i) { rect(x - s * .06f, by - s * .4f, s * .12f, s * .4f, c, 1); disc(x, by - s * .62f, s * .34f, c, 1); disc(x - s * .22f, by - s * .48f, s * .24f, c, 1); disc(x + s * (.2f + .06f * rnd(i, 3)), by - s * .5f, s * .22f, c, 1); }
static void pine(float x, float by, float s, u32 c, u32 sn_) { int k; for (k = 0; k < 3; k++) { float w = s * (.34f - k * .08f), y = by - s * k * .27f; tri(x - w, y, x + w, y, x, y - s * .46f, c, 1); tri(x - w * .4f, y - s * .26f, x + w * .1f, y - s * .30f, x, y - s * .46f, sn_, .9f); } }
static void house(float x, float by, float w, u32 c, u32 roof, u32 win, int i) { float h = w * .5f; rect(x, by - h, w, h, c, 1); tri(x - 2, by - h, x + w + 2, by - h, x + w * .5f, by - h - w * .34f, roof, 1); rect(x + w * .7f, by - h - w * .32f, w * .1f, w * .24f, roof, 1); if (rnd(i, 5) > .3f) { rect(x + w * .2f, by - h * .72f, w * .16f, h * .36f, win, 1); lite(x + w * .28f, by - h * .55f, 6 + w * .09f, win); } if (rnd(i, 6) > .5f) { rect(x + w * .58f, by - h * .72f, w * .16f, h * .36f, win, 1); lite(x + w * .66f, by - h * .55f, 5 + w * .08f, win); } }
static void nearlamp(float dist, float f, float sp, float y, u32 c, float r)
{
    lampk = 0; LAY(f, sp) float k = 1 - absf(x - 120) / 150; if (x > -40 && x < 280) { lite(x, y, r, c); if (k > lampk) { lampk = k; lampx = (int)x; } } END
}
static float storm_glow;                                       /* far lightning: a slow glow, never a flash */
static float ktx = -999, kty, ktw, kts = 1;                            /* Kit on the platform (TH_ARRIVE) */
static void kit_figure(float x, float by, float s, float t, int wave);
static void outside(int th, float dist, float t)
{
    const Pal *P = &PL[th]; u32 acc = C(P->acc), far = C(P->far), mid = C(P->mid), near = C(P->near); u32 *save = fb; int j, k; fb = scn; nbk = 0; lampk = 0;
    switch (th) {
    case TH_CITY:
        sky(P->s0, P->s1, P->s2, 172); disc(186, 40, 13, C(0xf4d8b0), .9f); disc(181, 37, 12, C(0x1a1a44), 1);
        LAY(.05f, 26) float h = 34 + 66 * rnd(i, 1); rect(x, 172 - h, 19 + 8 * rnd(i, 2), h, mixc(far, C(P->s2), .22f), 1); END
        LAY(.14f, 44) float h = 50 + 92 * rnd(i, 7), w = 26 + 14 * rnd(i, 8); rect(x, 172 - h, w, h, mid, 1); rect(x + w - 2, 172 - h, 2, h, C(P->s2), .35f); if (rnd(i, 9) > .5f) rect(x + w * .4f, 172 - h - 13, 2, 13, mid, 1);
            for (j = 0; j < (int)(h / 9) - 1; j++) for (k = 0; k < 4; k++) if (rnd(i * 31 + j, k + 50) > .56f) { u32 c = rnd(i * 7 + j, k) > .82f ? C(0x9ad8ff) : acc; rect(x + 3 + k * (w - 6) / 4, 172 - h + 5 + j * 9, 3, 4, c, .95f); if (rnd(i * 13 + j, k + 3) > .80f) lite(x + 4 + k * (w - 6) / 4, 174 - h + 5 + j * 9, 6 + 4 * rnd(j, i), c); }
            if (rnd(i, 21) > .62f) { static const u32 N[3] = { 0xff4a7a, 0x40d8d0, 0xff8a3a }; u32 c = C(N[(unsigned)i % 3]); rect(x + 4, 172 - h * .6f, 7, 26, c, 1); lite(x + 7, 180 - h * .6f, 13, c); lite(x + 7, 196 - h * .6f, 12, c); } END
        haze(140, 186, C(P->s2), .34f); mirror(174, 1.6f, C(0x0a0c20), .34f, t);
        LAY(.5f, 190) rect(x, 150, 5, 90, near, 1); rect(x - 14, 150, 32, 4, near, 1); END rect(0, 214, W, 4, near, 1); rect(0, 226, W, 14, near, 1); LAY(.5f, 24) rect(x, 214, 2, 14, near, 1); END
        nearlamp(dist, .5f, 190, 156, C(0xffc878), 17); break;
    case TH_FIELD:
        sky(P->s0, P->s1, P->s2, 160); for (k = 0; k < 26; k++) px((int)(rnd(k, 1) * 240), (int)(rnd(k, 2) * 80), C(0xe8f0ff), .3f + .6f * rnd(k, 3)); disc(62, 52, 17, C(0xf8f0d0), 1); disc(56, 48, 4, C(0xdcd4b4), .6f); disc(67, 58, 3, C(0xdcd4b4), .6f); lite(62, 52, 21, C(0xd8d8b8));
        hills(dist * .06f, 158, 34, 70, 5, mixc(far, C(P->s2), .3f)); haze(130, 170, C(P->s2), .4f); hills(dist * .14f, 172, 22, 46, 9, far);
        LAY(.24f, 74) if (rnd(i, 4) > .34f) house(x + 20 * rnd(i, 2), 180, 24 + 12 * rnd(i, 3), mid, near, acc, i); else tree(x + 24, 182, 34 + 16 * rnd(i, 7), mid, i); END
        rect(0, 178, W, 62, mid, 1); haze(168, 196, C(P->s2), .30f); LAY(.42f, 58) tree(x + 30 * rnd(i, 12), 204, 26 + 26 * rnd(i, 13), mixc(mid, near, .6f), i); END rect(0, 202, W, 38, near, 1);
        for (k = 0; k < 7; k++) rect(0, 206 + k * 5, W, 1, mixc(near, far, .4f), .6f); LAY(1.f, 210) float a = x, b = x + 210; rect(x, 40, 5, 200, near, 1); rect(x - 17, 52, 39, 3, near, 1); for (j = 0; j < 10; j++) { float u = j * .1f, v = u + .1f; cap(a + (b - a) * u, 53 + 64 * u * (1 - u), .4f, a + (b - a) * v, 53 + 64 * v * (1 - v), .4f, near, .9f); } END
        nearlamp(dist, 1.f, 840, 120, C(0xffd890), 20); break;
    case TH_YARD:
        sky(P->s0, P->s1, P->s2, 160); LAY(.08f, 60) float h = 30 + 30 * rnd(i, 1); rect(x, 160 - h, 44, h, far, 1); rect(x + 30, 130 - h, 5, 30, far, 1); disc(x + 34 + 5 * sn(t * .3f), 122 - h, 7, mixc(far, C(P->s2), .4f), .5f); END haze(120, 175, C(P->s2), .3f);
        LAY(.25f, 96) static const u32 N[4] = { 0x5a3030, 0x2c4450, 0x504428, 0x38304a }; rect(x, 138, 86, 38, C(N[(unsigned)i & 3]), 1); rect(x, 138, 86, 3, C(0x8a7a78), .5f); for (j = 0; j < 7; j++) rect(x + 6 + j * 12, 142, 1, 32, near, .5f); disc(x + 16, 178, 5, near, 1); disc(x + 70, 178, 5, near, 1); END
        rect(0, 180, W, 60, near, 1); for (k = 0; k < 4; k++) { rect(0, 186 + k * 13, W, 2, C(0x8a7470), .55f - k * .06f); rect(0, 189 + k * 13, W, 1, C(0x40343c), .8f); }
        LAY(.42f, 130) float g = rnd(i, 3) > .5f; u32 c = g ? C(0x40e090) : acc; rect(x, 92, 4, 100, near, 1); rect(x - 5, 80, 14, 25, near, 1); disc(x + 2, g ? 98 : 87, 4, c, 1); lite(x + 2, g ? 98 : 87, 12, c); END
        LAY(.6f, 320) rect(x, 26, 5, 214, near, 1); rect(x - 20, 24, 45, 6, near, 1); beam(x + 2, 30, 20, 92, 200, C(0xffe0b0), .13f); lite(x - 12, 28, 14, C(0xffe8c0)); lite(x + 16, 28, 14, C(0xffe8c0)); END nearlamp(dist, .6f, 320, 28, C(0xffe8c0), 5); break;
    case TH_TUNNEL:
        sky(P->s0, P->s1, P->s2, 200); LAY(.9f, 60) rect(x, 0, 9, H, C(0x0a0b0e), 1); rect(x + 9, 0, 1, H, C(0x24262c), 1); END for (k = 0; k < 3; k++) { int x; for (x = 0; x < W; x += 6) { float u = x + dist * .9f; rect(x, 62 + k * 9 + 5 * sn(u * .0523f) * sn(u * .0523f), 6, 2, C(0x22242a), 1); } } rect(0, 186, W, 54, C(0x08090b), 1); rect(0, 186, W, 2, C(0x2a2c32), 1);
        LAY(.9f, 420) for (j = 0; j < 9; j++) ell(x, 118, 104 - j * 11, 96 - j * 10, C(0xd87818), .085f); rect(x - 13, 108, 26, 9, C(0xffe0a0), 1); END nearlamp(dist, .9f, 420, 112, C(0xffa838), 24); break;
    case TH_STATION:
        sky(P->s0, P->s1, P->s2, 190); for (k = 0; k < 6; k++) { float x = k * 52 - 20; cap(x, 20, 2, x + 52, 44, 2, C(0x18382f), 1); cap(x + 52, 20, 2, x, 44, 2, C(0x18382f), 1); } rect(0, 14, W, 8, C(0x102a24), 1); rect(0, 42, W, 5, C(0x102a24), 1);
        { LAY(1, 240) (void)i; rect(x + 14, 86, 44, 56, C(0xb8a878), 1); rect(x + 17, 89, 38, 50, C(0x9c4a3a), 1); disc(x + 36, 108, 11, C(0xf0d8a0), 1); tri(x + 18, 138, x + 54, 138, x + 40, 116, C(0x2a4a5a), 1); rect(x + 80, 92, 62, 50, C(0x20403a), 1); rect(x + 84, 96, 54, 30, C(0xffeeb0), 1); rect(x + 110, 96, 2, 30, C(0x20403a), 1); lite(x + 98, 110, 16, C(0xffeeb0)); lite(x + 124, 110, 16, C(0xffeeb0)); disc(x + 186, 74, 17, C(0x102a24), 1); disc(x + 186, 74, 14, C(0xfff6d8), 1); cap(x + 186, 74, 1, x + 186 + 8, 74 - 3, .8f, C(0x102a24), 1); cap(x + 186, 74, .7f, x + 186 - 6, 74 + 10, .5f, C(0x102a24), 1); lite(x + 186, 74, 17, C(0xf0ecc0)); rect(x + 160, 158, 60, 5, C(0x5a3a28), 1); rect(x + 160, 148, 60, 4, C(0x5a3a28), 1); rect(x + 166, 152, 3, 24, C(0x102a24), 1); rect(x + 211, 152, 3, 24, C(0x102a24), 1); END }
        rect(0, 176, W, 64, C(0x607860), 1); for (k = 0; k < 6; k++) rect(0, 176 + k * k * 2, W, 1, C(0x48604c), 1); rect(0, 212, W, 5, C(0xf0d870), .9f); LAY(1, 240) (void)i; rect(x + 66, 44, 8, 136, C(0x0c221c), 1); rect(x + 226, 44, 8, 136, C(0x0c221c), 1); ell(x + 98, 200, 70, 9, C(0xfff0b8), .22f); lite(x + 70, 58, 13, C(0xfff0b0)); lite(x + 230, 58, 13, C(0xfff0b0)); rect(x + 60, 54, 20, 5, C(0xfff4c8), 1); rect(x + 220, 54, 20, 5, C(0xfff4c8), 1); END lampk = .7f; lampx = 70; break;
    case TH_MOUNT:
        sky(P->s0, P->s1, P->s2, 176); for (k = 0; k < 40; k++) px((int)(rnd(k, 11) * 240), (int)(rnd(k, 12) * 90), C(0xf0f6ff), .3f + .7f * rnd(k, 13)); disc(176, 44, 12, C(0xf4f8ff), 1); lite(176, 44, 17, C(0xc8d8f0));
        LAY(.05f, 96) float h = 70 + 46 * rnd(i, 3), w = 80, q = x + 50; tri(q - w, 178, q + w, 178, q, 178 - h, mixc(far, C(P->s2), .35f), 1); tri(q, 178 - h, q + w, 178, q + 12, 178, C(0x3c5c9c), .75f); tri(q - w * .34f, 178 - h * .66f, q + w * .28f, 178 - h * .72f, q, 178 - h, C(0xe8f2ff), 1); tri(q, 178 - h, q + w * .28f, 178 - h * .72f, q + 5, 178 - h * .62f, C(0x9ab8e4), 1); tri(q - w * .2f, 178 - h * .7f, q - w * .06f, 178 - h * .68f, q - w * .14f, 178 - h * .5f, C(0xe8f2ff), 1); END
        haze(140, 190, C(0xc8dcf4), .42f); hills(dist * .16f, 190, 34, 60, 21, C(0x3a5a98)); LAY(.2f, 30) pine(x + 16 * rnd(i, 1), 192, 26 + 16 * rnd(i, 2), mid, C(0xa8c4ec)); END
        LAY(.2f, 230) house(x, 190, 26, near, C(0xd8e6fa), acc, i * 2); lite(x + 9, 182, 9, acc); END rect(0, 188, W, 52, C(0xb8cef0), 1); haze(184, 214, C(0x5a7ab8), .5f); LAY(.62f, 120) pine(x + 40 * rnd(i, 5), 238, 84 + 40 * rnd(i, 6), near, C(0x86a8dc)); END
        for (k = 0; k < 60; k++) { float x = rnd(k, 31) * 280 - t * (14 + 22 * rnd(k, 32)) - dist * .3f, y = rnd(k, 33) * 240 + t * (22 + 20 * rnd(k, 34)); int xi = (((int)x % 240) + 240) % 240, yi = ((int)y) % 240; px(xi, yi, C(0xffffff), .85f); px(xi + 1, yi, C(0xffffff), .5f); } nearlamp(dist, .62f, 520, 100, C(0xffe0b0), 15); break;
    case TH_SEA:
        sky(P->s0, P->s1, P->s2, 132); for (k = 0; k < 9; k++) { float x = (((int)(rnd(k, 1) * 340 - dist * .02f - t * 3) % 340) + 340) % 340 - 50; ell(x, 24 + 52 * rnd(k, 2), 60 + 40 * rnd(k, 3), 11 + 9 * rnd(k, 4), mixc(C(0x0a2024), C(P->s2), .10f + .16f * rnd(k, 5) + storm_glow * .5f), .8f); }
        haze(96, 140, C(0xa8c8b0), .30f + storm_glow * .4f); rect(0, 130, W, 110, C(P->mid), 1);
        for (k = 0; k < 15; k++) { float y = 131 + k * k * .48f + k; int m; for (m = 0; m < 16; m++) { float w = 6 + k * 2.4f, x = m * 17 + rnd(k, m) * 14 - dist * (.03f + k * .02f), u; x = x - fli(x / 270) * 270 - 15; u = sn(t * 1.3f + m * 2 + k); rect(x, y + u * (1 + k * .12f), w, 1 + k * .12f, mixc(C(0x2a6a68), C(0xd0e8d0), .16f + .3f * rnd(m, k) + (absf(x - 150) < 34 ? .4f : 0)), .75f); } }
        LAY(.04f, 170) rect(x + 30, 125, 24, 4, near, 1); rect(x + 36, 119, 9, 6, near, 1); disc(x + 34, 122, 1.4f, acc, 1); lite(x + 34, 121, 8, acc); lite(x + 48, 119, 6, C(0xff6a50)); END
        LAY(1.1f, 150) rect(x, 0, 9, H, near, 1); cap(x + 4, 0, 3, x + 154, 150, 3, near, 1); cap(x + 154, 0, 3, x + 4, 150, 3, near, 1); END rect(0, 0, W, 9, near, 1); rect(0, 150, W, 7, near, 1); nearlamp(dist, 1.1f, 600, 90, C(0xffe8b8), 16); break;
    case TH_SUMMER:
        sky(P->s0, P->s1, P->s2, 146); disc(182, 46, 19, C(0xfffbe0), 1); disc(182, 46, 27, C(0xfff4c0), .35f); lite(182, 46, 26, C(0xfff0b0)); for (k = 0; k < 4; k++) { float x = k * 86 - dist * .015f; x = x - fli(x / 330) * 330 - 50; ell(x, 40 + k * 13, 34, 7, C(0xffffff), .75f); disc(x - 8, 36 + k * 13, 10, C(0xffffff), .75f); disc(x + 8, 34 + k * 13, 8, C(0xffffff), .75f); }
        hills(dist * .04f, 146, 30, 80, 31, C(0x7ab4b0)); hills(dist * .09f, 154, 20, 60, 33, C(0x9ab878)); haze(120, 160, C(0xfff4cc), .4f); rect(0, 150, W, 90, mid, 1); for (k = 0; k < 9; k++) rect(0, 152 + k * k, W, 1 + k * .2f, k & 1 ? C(0xc88c28) : C(0xf4cc60), .7f);
        LAY(.22f, 92) disc(x + 40, 168, 9, C(0xb87c20), 1); disc(x + 38, 166, 7.5f, C(0xf0c050), 1); ell(x + 42, 178, 12, 2.4f, C(0x8a5c18), .5f); if ((i & 3) == 1) tree(x + 74, 158, 44, C(0x4a7040), i); END
        LAY(.6f, 34) float h = 34 + 18 * rnd(i, 4), sw = 2 * sn(t * 1.4f + i); cap(x, 242, 1.5f, x + sw, 240 - h, 1.2f, C(0x4c6a20), 1); for (j = 0; j < 8; j++) disc(x + sw + 8 * cs(j * .785f), 236 - h + 8 * sn(j * .785f), 4.4f, C(0xffc818), 1); disc(x + sw, 236 - h, 5.4f, C(0x5a3410), 1); disc(x + 14, 232 - 14 * rnd(i, 8), 7, C(0x5c7c28), 1); END rect(0, 230, W, 10, C(0x54701f), 1); lampk = .35f; lampx = 182; break;
    case TH_DAWN: case TH_ARRIVE:
        sky(P->s0, P->s1, P->s2, 134); disc(120, 122, 21, C(0xfff8d8), 1); disc(120, 122, 34, C(0xffe8a8), .35f); lite(120, 122, 30, C(0xffe0a0)); for (k = 0; k < 6; k++) { float x = k * 60 - dist * .02f; x = x - fli(x / 340) * 340 - 60; ell(x, 40 + 9 * k, 50, 4.4f, mixc(C(P->s1), C(0xffffff), .45f), .7f); ell(x + 20, 43 + 9 * k, 30, 3, C(0xb06a90), .4f); }
        hills(dist * .03f, 138, 22, 90, 41, mixc(far, C(P->s2), .35f)); rect(0, 136, W, 104, C(0xe89a90), 1); mirror(136, 1.2f, C(0x7a5a90), .30f, t); for (k = 0; k < 24; k++) { float y = 138 + k * 2.3f, w = 5 + k * 1.5f; rect(120 - w * .5f + 7 * sn(k * 2.4f + t * 1.6f), y, w * (.5f + .5f * rnd(k, 2)), 1.4f, C(0xfff4c8), .8f); }
        if (th == TH_DAWN) { LAY(.12f, 64) cap(x + 20, 158, 1, x + 20, 112 + 10 * rnd(i, 1), .8f, near, 1); tri(x + 22, 154, x + 22, 118 + 10 * rnd(i, 1), x + 40, 154, rnd(i, 3) > .5f ? C(0xfff0e0) : C(0xc85a50), .95f); tri(x + 4, 156, x + 46, 156, x + 40, 165, mid, 1); rect(x + 4, 155, 42, 2, C(0xf0c8a8), 1); END
            LAY(.3f, 70) static const u32 N[4] = { 0xc86a5a, 0xe8c8a0, 0x7a88a8, 0xd89a60 }; float w = 40 + 14 * rnd(i, 2); rect(x, 196 - w * .66f, w, 60, mixc(C(N[(unsigned)i & 3]), C(0x6a4470), .34f), 1); tri(x - 3, 196 - w * .66f, x + w + 3, 196 - w * .66f, x + w * .5f, 192 - w, C(0x5a3450), 1); rect(x + 8, 180, 7, 9, C(0xffe0a0), .9f); rect(x + w - 16, 180, 7, 9, C(0x4a3458), 1); END rect(0, 206, W, 34, near, 1); LAY(1.f, 180) rect(x, 120, 6, 120, near, 1); rect(x - 5, 116, 16, 5, near, 1); END nearlamp(dist, 1.f, 180, 112, C(0xffe8c0), 12); }
        else { rect(0, 178, W, 62, C(0x8a7088), 1); for (k = 0; k < 6; k++) rect(0, 178 + k * k * 2, W, 1, C(0x6a5070), .8f); rect(0, 216, W, 5, C(0xffe8a0), .9f); LAY(1.f, 200) (void)i; rect(x + 6, 30, 7, 152, near, 1); cap(x + 9, 62, 2, x + 50, 34, 2, near, 1); cap(x + 9, 62, 2, x - 32, 34, 2, near, 1); lite(x + 10, 52, 12, C(0xffe8b8)); END rect(0, 24, W, 9, near, 1); rect(0, 0, W, 24, C(0x5a4468), 1); LAY(1.f, 200) (void)i; rect(x + 92, 58, 66, 17, C(0x2a4a6a), 1); rect(x + 94, 60, 62, 13, C(0xf4ecd8), 1); rect(x + 99, 65, 52, 3, C(0x2a4a6a), 1); rect(x + 98, 33, 2, 25, near, 1); rect(x + 150, 33, 2, 25, near, 1); END if (ktx > -400) kit_figure(ktx, kty, kts, t, ktw > 0); lampk = .4f; lampx = 120; }
        break;
    }
    fb = save;
}
/* rain on the far side of the air: thin slanted lines on the sharp picture */
static void rain_far(float t, float slant, int n, u32 c, float a) { u32 *s = fb; int k; fb = scn; for (k = 0; k < n; k++) { float y = rnd(k, 71) * 280 + t * (330 + 160 * rnd(k, 72)), x = rnd(k, 73) * 300 - 30 - t * slant * 200; y = y - fli(y / 270) * 270 - 20; x = x - fli(x / 270) * 270 - 15; cap(x, y, .3f, x - slant * 9, y + 13, .3f, c, a); } fb = s; }
/* the other train: a wall of warm windows that rushes by.  k 0..1 */
static void other_train(float k, float t) { u32 *s = fb; int j, i; if (k <= 0) return; fb = scn; rect(0, 60, W, 150, C(0x141018), k); rect(0, 60, W, 5, C(0x503840), k); for (j = 0; j < 4; j++) { float x = j * 84 - (t * 620 - fli(t * 620 / 84) * 84); rect(x + 6, 84, 66, 58, C(0xffc868), k); rect(x + 6, 84, 66, 9, C(0xfff0c0), k); i = (fli(t * 620 / 84) + j) % 5; if (i == 1 || i == 3) { disc(x + 38, 116, 9, C(0x4a2828), k); ell(x + 38, 142, 16, 18, C(0x4a2828), k); } if (nbk < 40) { lite(x + 26, 112, 22, C(0xc88838)); lite(x + 56, 112, 18, C(0xc88838)); } } rect(0, 142, W, 68, C(0x1c1420), k); rect(0, 160, W, 4, C(0xa83a30), k); fb = s; }
