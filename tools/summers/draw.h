/* draw.h - painting the valley */
static float camx, camt;                 /* world x of column 0, altitude of row 0 */
static float gh[W + 2];                  /* ground height per column (altitude) */
static float still = 1;                  /* 1 when the wheel rests, 0 while years fly */
#define SX(x) ((x) - camx)
#define SY(y) (camt - (y))
#define INV(x, r) (SX(x) + (r) < 0 || SX(x) - (r) > W)
enum { S_FERN, S_SHROOM, S_PINE, S_OAK, S_WILLOW, S_SNAG, S_ROCK, NSP };
static Spr sp[NSP][3];
#define SH(v) RGB(v, v, v)
static void branch(float x, float y, float a, float len, float w, int d, int sd, int leaf)
{
    float x1 = x + cs(a) * len, y1 = y - sn(a) * len;
    cap(x, y, w, x1, y1, w * .68f, SH(90 + (int)(40 * cs(a))), 1);
    if (d == 0) {
        if (leaf == 1) { float r = 7 + 5 * rnd(sd, 1); disc(x1, y1, r, SH(70), 1); disc(x1 - 1.5f, y1 - 2.f, r * .74f, SH(150), 1); disc(x1 - 2.5f, y1 - 3.5f, r * .4f, SH(225), 1); }
        if (leaf == 2) { int i, k; for (k = -1; k < 2; k++) for (i = 0; i < 12; i++) disc(x1 + k * 5 + 2 * sn(i * .4f + sd), y1 + i * 2.6f, 2.2f - i * .1f, SH(100 + i * 12), .9f); }
        return;
    }
    branch(x1, y1, a + .28f + .3f * rnd(sd, 2), len * (.68f + .14f * rnd(sd, 3)), w * .66f, d - 1, sd * 2 + 1, leaf);
    branch(x1, y1, a - .28f - .3f * rnd(sd, 4), len * (.68f + .14f * rnd(sd, 5)), w * .66f, d - 1, sd * 2 + 2, leaf);
}
static void sprites_init(void)
{
    int v, i, k;
    for (v = 0; v < 3; v++) {
        int sd = v * 91 + 3;
        memset(fb, 0, sizeof fb);                                                       /* tree fern */
        for (i = 0; i < 14; i++) cap(48 + sn(i * .12f + v) * 4, 95 - i * 4, 3.4f - i * .09f, 48 + sn((i + 1) * .12f + v) * 4, 91 - i * 4, 3.3f - i * .09f, SH(60 + (i & 1) * 50), 1);
        for (k = 0; k < 11; k++) { float a = 3.3f - k * .345f + rnd(k, sd) * .2f, x = 48 + sn(14 * .12f + v) * 4, y = 40, dx = cs(a) * 4.3f, dy = -sn(a) * 3.6f - .6f; int c = 90 + (k * 53) % 120;
            for (i = 0; i < 10; i++) { float q = (1 - absf(i - 3.5f) / 8) * 5; cap(x, y, .9f, x + dx, y + dy, .7f, SH(c), 1); cap(x, y, .8f, x - dy * .5f, y + q + 1, .4f, SH(c), .9f); cap(x, y, .8f, x + dy * .5f + dx * .4f, y - q * .6f, .4f, SH(c + 25 > 255 ? 255 : c + 25), .9f); x += dx; y += dy; dy += .75f; dx *= .97f; } }
        sp[S_FERN][v] = spr_grab(96, 96); memset(fb, 0, sizeof fb);                     /* giant mushroom */
        { float hx = 32 + v * 3, top = 26 + v * 8; for (i = 0; i < 20; i++) { float t = i / 20.f; cap(32 + (hx - 32) * t * t, 63 - (63 - top) * t, 4.5f - 1.8f * t, 32 + (hx - 32) * (t + .05f) * (t + .05f), 63 - (63 - top) * (t + .05f), 4.4f - 1.8f * t, SH(120 + i * 4), 1); }
          half(hx, top + 3, 25 - v * 2, 20, SH(110), 1); half(hx - 3, top + 1, 19 - v * 2, 16, SH(170), 1); half(hx - 6, top - 3, 10, 9, SH(230), 1); for (i = -5; i < 6; i++) cap(hx + i * 4, top + 3, .6f, hx + i * .8f, top + 7, .4f, SH(60), 1); }
        sp[S_SHROOM][v] = spr_grab(64, 64); memset(fb, 0, sizeof fb);                   /* pine */
        cap(28, 95, 2.4f, 28, 10, .6f, SH(60), 1);
        for (i = 0; i < 15; i++) { float y = 8 + i * 5.2f, r = 3 + i * 1.45f + rnd(i, sd) * 3; tri(28, y - 6, 28 - r, y + 5, 28 + r * .9f, y + 4, SH(70 + (i % 3) * 14), 1); tri(28, y - 6, 28 - r, y + 4.6f, 28 - r * .1f, y + 2, SH(170 + (i & 1) * 40), .9f); }
        sp[S_PINE][v] = spr_grab(56, 96); memset(fb, 0, sizeof fb);
        branch(48, 95, 1.57f + (v - 1) * .1f, 25, 4.2f, 4, sd, 1); sp[S_OAK][v] = spr_grab(96, 96); memset(fb, 0, sizeof fb);
        branch(48, 95, 1.57f + (v - 1) * .14f, 30, 3.8f, 3, sd + 5, 2); sp[S_WILLOW][v] = spr_grab(96, 96); memset(fb, 0, sizeof fb);
        branch(48, 95, 1.57f + (v - 1) * .2f, 25, 3.6f, 4, sd + 9, 0); sp[S_SNAG][v] = spr_grab(96, 96); memset(fb, 0, sizeof fb);
        for (i = 0; i < 5; i++) { float x = 14 + rnd(i, sd) * 36, r = 6 + rnd(i, sd + 1) * 9; half(x, 40, r, r * 1.3f, SH(70), 1); half(x - r * .2f, 40, r * .7f, r * 1.1f, SH(150), 1); tri(x - r * .6f, 40, x - r * .2f, 40 - r * 1.15f, x, 40, SH(210), .8f); }
        sp[S_ROCK][v] = spr_grab(64, 40);
    }
    memset(fb, 0, sizeof fb);
}
/* what grows when: species, how thick */
static float veg_dens(float T, int *s0, int *s1)
{
    static const struct { float t, d; int a, b; } K[] = { { 0, 0, 0, 0 }, { 950, 0, S_FERN, S_SHROOM }, { 1250, .9f, S_FERN, S_SHROOM }, { 2080, .85f, S_FERN, S_SHROOM }, { 2200, .4f, S_SNAG, S_SNAG }, { 2600, .25f, S_SNAG, S_PINE }, { 3400, .4f, S_PINE, S_PINE }, { 3700, .8f, S_PINE, S_OAK },
        { 4300, .55f, S_OAK, S_OAK }, { 5100, .3f, S_OAK, S_PINE }, { 5500, .04f, S_SNAG, S_OAK }, { 6500, .04f, S_SNAG, S_SNAG }, { 6900, .3f, S_WILLOW, S_OAK }, { 7300, .85f, S_WILLOW, S_OAK }, { 8300, .8f, S_WILLOW, S_OAK }, { 8700, .4f, S_OAK, S_SNAG }, { 9000, .3f, S_SNAG, S_ROCK }, { 10000, .16f, S_ROCK, S_SNAG }, { 10050, .16f, S_OAK, S_PINE }, { 10300, .9f, S_OAK, S_WILLOW } };
    int n = 20, i; for (i = 0; i < n - 2 && K[i + 1].t < T; i++) { }
    *s0 = K[i].a; *s1 = K[i].b; return mixf(K[i].d, K[i + 1].d, cl01((T - K[i].t) / (K[i + 1].t - K[i].t)));
}
static int keepout(float x) { return flat_at(x) > .3f || (x > 545 && x < 775) || (x > 1160 && x < 1240) || (x > 2380 && x < 2460) || (x > 1520 && x < 1880) || (x > 2880 && x < 3060) || (x > 2050 && x < 2190); }
static void forest(float T, float par, float sc, float dim, int seed, float step)
{
    float cx = camx * par, base = camt; int i0 = fli(cx / step) - 1, i1 = fli((cx + W) / step) + 2, i;
    for (i = i0; i <= i1; i++) {
        float wx = (i + rnd(i, seed)) * step, Lf = 420 + 260 * rnd(i, seed + 1), q = T / Lf + rnd(i, seed + 2), p = q - fli(q), d, g, sx = wx - cx, sy, h = 0; int gen = fli(q), s0, s1, s; u32 dk, lt;
        d = veg_dens(T - p * Lf * .8f, &s0, &s1); if (rnd(i * 7 + gen, seed + 3) > d) continue;
        if (veg_dens(T, &s0, &s1) < .02f) continue;
        veg_dens(T - p * Lf * .8f, &s0, &s1); s = rnd(i * 3 + gen, seed + 4) < .55f ? s0 : s1;
        if (s == S_FERN && T > 2150 && T < 6000) s = S_SNAG;
        g = minf(1, p * 3.2f); g = g * (2 - g); if (p > .93f) g *= 1 - (p - .93f) * 9;
        if (par == 1.f) { if (keepout(wx) || absf(wx - G.treeX) < 26) continue; h = ground(wx, T); if (h < sea(T) - 10) continue; sy = SY(h) + 3; }
        else sy = base - (118 + 26 * n1(wx * .012f, seed)) * (par * .6f + .4f) + 8;
        dk = mixc(lit(E.c[K_VD]), E.c[K_FOG], dim); lt = mixc(lit(E.c[K_VL]), E.c[K_FOG], dim);
        spr(&sp[s][hsh(i, seed + 5) % 3], sx + sn(rt * .8f + i) * .8f, sy, g * sc * (.65f + .55f * rnd(i * 5 + gen, seed + 6)) * (s == S_ROCK ? .8f : 1), hsh(i, gen) & 1, dk, lt, 1);
        if ((s == S_WILLOW || s == S_SHROOM) && E.night > .3f && par == 1.f) glow(sx, sy - 40 * g * sc, 34, E.c[K_VL], .22f * E.night);
    }
}
/* ---- sky ---- */
static void sky(float T)
{
    int y, x, i; float hy = 168 + (camt - 330) * .10f, v = G.vel; u32 *p; float spd = cl01(absf(v) / 900);
    for (y = 0; y < H; y++) { float t = y / hy; u32 c = t < .55f ? mixc(E.c[K_ST], E.c[K_SM], t / .55f) : mixc(E.c[K_SM], E.c[K_SB], (t - .55f) / .45f); p = fb + y * W; for (x = 0; x < W; x++) p[x] = c; }
    if (E.stars > .03f) for (i = 0; i < 130; i++) {
        float sx = rnd(i, 200) * 300 + T * (.12f + .0f), sy = rnd(i, 201) * 165, a = E.stars * (.35f + .65f * rnd(i, 202)) * (.75f + .25f * sn(rt * (1 + rnd(i, 203) * 2) + i)) * (1 - sy / 185); sx -= fli(sx / 260) * 260; sx -= 10;
        if (spd > .05f) { float n = spd * 26; span((int)sy, sx - n, sx + 1, C(0xe8f0ff), a * .5f); } else { px((int)sx, (int)sy, C(0xf4f8ff), a); if (i % 13 == 0) { px((int)sx + 1, (int)sy, C(0xf4f8ff), a * .5f); px((int)sx - 1, (int)sy, C(0xf4f8ff), a * .5f); px((int)sx, (int)sy + 1, C(0xf4f8ff), a * .5f); px((int)sx, (int)sy - 1, C(0xf4f8ff), a * .5f); } } }
    /* the moon, and what became of it */
    { float a = .22f + .78f * maxf(E.stars, E.night * .7f), mx = 58, my = 52, r = 17, br = sst(7146, 7400, T) * (1 - .0f); u32 m = mixc(C(0xe8ecf4), E.c[K_SM], .25f), md = mixc(C(0x98a4bc), E.c[K_SM], .35f);
      if (T > 700 || E.stars > .05f) {
        if (T < 7148) { disc(mx, my, r, m, a); disc(mx + 5, my - 4, 4.5f, md, a * .6f); disc(mx - 6, my + 3, 3.4f, md, a * .55f); disc(mx + 2, my + 8, 2.6f, md, a * .5f); disc(mx - 4, my - 8, 2.f, md, a * .5f); glow(mx, my, 60, m, .25f * a * E.night); }
        else {
            for (i = 0; i < 90; i++) { float an = rnd(i, 210) * 6.283f + T * .0006f + rt * .01f, rr = (30 + 22 * rnd(i, 211)) * br + 6, ex = mx + cs(an) * rr * 2.3f, ey = my + sn(an) * rr * .42f + cs(an) * rr * -.5f; px((int)ex, (int)ey, m, a * (.3f + .7f * rnd(i, 212))); }
            { float s = br * 9; tri(mx - 15 - s, my - 6, mx - 2 - s, my - 15, mx - 5 - s, my + 13, m, a); tri(mx - 15 - s, my - 6, mx - 14 - s, my + 6, mx - 5 - s, my + 13, m, a); tri(mx + 1, my - 16 - s * .5f, mx + 15 + s, my - 7, mx + 3, my + 2, m, a); tri(mx + 15 + s, my - 3, mx + 13 + s, my + 9, mx + s * .4f, my + 16 + s * .6f, md, a); tri(mx + 1 + s * .3f, my + 3, mx + 15 + s, my - 3, mx + s * .4f, my + 16 + s * .6f, m, a); }
            glow(mx, my, 60, m, .2f * a * E.night); }
        if (T > 7122 && T < 7170 && still > .4f) { float c = rt * .16f; c -= fli(c); if (c < .5f) { float q = c * 2, bx = 250 - (250 - mx) * q, by = -10 + (my + 10) * q; cap(bx + 46, by - 15, .2f, bx, by, 2.6f, C(0xfff0c0), .9f); glow(bx, by, 40, C(0xffd890), 1); } else { float q = (c - .5f) * 2; ring(mx, my, 6 + q * 90, 7, C(0xfff4d8), .8f * (1 - q)); glow(mx, my, 80 + 60 * q, C(0xffe8c0), 1.6f * (1 - q) * (1 - q)); } }
      } }
    /* the sun: a disc at rest, a burning arc when the years fly */
    { float sx = E.sx, sy = E.sy + (hy - 168), r = E.sr; u32 c = E.c[K_SUN];
      if (spd > .03f) for (i = 0; i < 22; i++) { float u = i / 21.f, a = (u - .5f) * 3.1f, ax = 120 + sn(a) * 150, ay = hy - cs(a) * (120 + 22 * sn(T * .02f)); disc(ax, ay, 7 + r * .25f, c, spd * .16f); glow(ax, ay, 40, c, spd * .10f); }
      if (sy - r < hy + 30) { float a = 1 - spd * .7f; glow(sx, sy, r * 2.4f + 40, c, (.16f + .30f * E.night) * a); disc(sx, sy, r + 1.5f, c, .4f * a); disc(sx, sy, r, c, a);
        if (T > 9000 && T < 10150) { u32 dkk = mixc(c, E.c[K_SM], .55f); float al = sst(9000, 9600, T) * a * (1 - sst(10020, 10150, T)); for (i = 0; i < 7; i++) ell(sx + (rnd(i, 220) - .5f) * r * 1.2f + sn(rt * .1f + i) * 2, sy + (rnd(i, 221) - .5f) * r * 1.3f, 3 + 7 * rnd(i, 222), 1.5f + 2 * rnd(i, 223), dkk, .4f * al); } } }
    if (T > 2560 && T < 3320) {                                               /* aurora */
        float a = sst(2560, 2850, T) * (1 - sst(3130, 3320, T)); int k;
        for (k = 0; k < 3; k++) for (x = 0; x < W; x += 2) {
            float b = 40 + k * 20 + 24 * sn(x * .017f + rt * .13f + k * 2 + T * .003f) + 9 * sn(x * .05f - rt * .3f + k), h = 26 + 20 * sn(x * .09f + rt * .5f + k), s = a * (.13f + .17f * n1(x * .11f + rt * .7f, 30 + k)); u32 c0 = k == 1 ? C(0x70e0ff) : C(0x60ffb0), c1 = C(0xb060ff);
            for (i = 0; i < 9; i++) { float q = i / 8.f; int yy; for (yy = 0; yy < 5; yy++) { int Y = (int)(b - q * h * 1.6f) - yy; float aa = s * (1 - q) * (q < .15f ? q * 6.6f : 1); u32 cc = mixc(c0, c1, q); px(x, Y, cc, aa); px(x + 1, Y, cc, aa); } } }
        glow(120, 60, 130, C(0x50ffb0), .22f * a);
    }
    /* clouds */
    if (E.cloud > .02f) { int o1 = fli(rt * 1.5f + T * .9f + camx * .06f), o2 = fli(rt * 2.6f + T * 1.3f + camx * .09f), thr = (int)(400 - E.cloud * 165), ym = (int)hy + 20; u32 cc = E.c[K_CL];
        if (ym > H) ym = H;
        for (y = 0; y < ym; y++) { const uint8_t *a = ntex + ((y * 2 + 40) & 255) * 256, *b = ntex + ((y * 3 + 130) & 255) * 256; int fade = y < 40 ? 100 + y * 2 : 180; p = fb + y * W;
            for (x = 0; x < W; x++) { int n = a[(x + o1) & 255] + b[((x >> 1) + o2) & 255] - thr; if (n > 0) { n = (n * fade) >> 7; if (n > 190) n = 190; p[x] = mix(p[x], cc, n); } } } }
}
/* ---- far ridges and the far city ---- */
static void ridges(float T)
{
    int l, x, y; float hy = 168 + (camt - 330) * .10f; static int h[W];
    for (l = 0; l < 3; l++) {
        float par = .06f + l * .11f, amp = (l == 0 ? 62 : l == 1 ? 46 : 34) * (1 - .45f * sst(8600, 9300, T) * (1 - sst(10000, 10300, T))) * (.55f + .45f * mount(T + 400)) , by = hy + 12 + l * 20 + (camt - 330) * (.05f + l * .10f); u32 body = mixc(E.c[K_FOG], mixc(E.c[K_BODY], E.c[K_VD], .5f), .22f + l * .22f), fog = E.c[K_FOG]; int mn = H, ice = iceT(T) > .3f || (T > 3600 && T < 5000 && l == 0);
        for (x = 0; x < W; x++) { float wx = (x + camx * par) * (.010f + l * .004f); float n = n1(wx, 40 + l) * .6f + n1(wx * 2.7f, 43 + l) * .27f + n1(wx * 8.1f, 46 + l) * .10f + n1(wx * 21, 49 + l) * .03f; h[x] = (int)(by - n * amp * 1.5f); if (h[x] < mn) mn = h[x]; }
        if (l == 2 && T > 5000 && T < 9800) {                                    /* skyline */
            float g = sst(5000, 5800, T), d = sst(6700, 9300, T), off = camx * .26f; int i, i0 = fli(off / 13) - 1; u32 c = mixc(E.c[K_FOG], E.c[K_BODY], .45f);
            for (i = i0; i < i0 + 22; i++) { float hh = (18 + 74 * rnd(i, 60) * rnd(i, 61)) * minf(1, maxf(0, g * 1.6f - rnd(i, 62) * .6f)) * (1 - d * (.5f + .5f * rnd(i, 63))), w = 8 + 6 * rnd(i, 64), sx = i * 13 - off, top = by - 18 - hh; int wy, wx;
                rect(sx, top, w, by - top + 30, c, .92f); if (hh > 50 && d < .1f) cap(sx + w / 2, top - 9, .4f, sx + w / 2, top, .5f, c, 1);
                if (E.night > .3f && T < 6690) for (wy = 2; wy < hh - 2; wy += 3) for (wx = 1; wx < w - 1; wx += 2) if (rnd(i * 31 + wy, wx + 65) < .30f * (1 - d * 2.6f)) px((int)(sx + wx), (int)(top + wy), rnd(i, 66) < .3f ? C(0x80f0ff) : rnd(i, 66) < .5f ? C(0xff80c0) : C(0xffd890), .75f * E.night); } }
        for (y = mn < 0 ? 0 : mn; y < H; y++) { u32 c = mixc(body, fog, cl01((y - by + amp * .5f) / 62.f)), sn_ = mixc(E.c[K_TOP], fog, .35f + l * .05f), *p = fb + y * W;
            if (ice) for (x = 0; x < W; x++) { int d = y - h[x]; if (d >= 0) p[x] = d < 9 + ((x * 7 + l) & 5) ? sn_ : c; }
            else for (x = 0; x < W; x++) if (y >= h[x]) p[x] = c; }
    }
}
/* water between you and what is behind it */
static void water(float T, int front)
{
    float S = sea(T), sy = SY(S); int y, x, y0 = fli(sy); u32 a = E.c[K_WA], b = E.c[K_WB]; static u32 tmp[W];
    if (sy >= H) return;
    for (y = y0 < 0 ? 0 : y0; y < H; y++) {
        float d = y - sy; int t = (int)(front ? 40 + minf(70, d * .32f) : 150 + minf(80, d * .5f)), r; u32 c = mixc(a, b, d / 240.f), *p = fb + y * W;
        if (front) { int o = (int)(sn(y * .21f + rt * 1.7f) * 1.6f + 2); memcpy(tmp, p, sizeof tmp); for (x = 0; x < W; x++) { int q = x + o - 2; if (gh[x] < S && y < SY(gh[x]) + 4) p[x] = mix(tmp[q < 0 ? 0 : q >= W ? W - 1 : q], c, t); } }
        else for (x = 0; x < W; x++) { r = (ntex[(((x + (y >> 1) + (int)(camx * .3f) + (int)(rt * 5)) & 255)) + 256 * 90] - 120); r = r > 0 ? (int)(r * (1 - d / 260.f)) >> 1 : 0; p[x] = mix(p[x], c, t - (r > 50 ? 50 : r)); if (r > 6) p[x] = mix(p[x], C(0xd8fff0), r > 60 ? 60 : r); }
    }
    if (front && y0 > -4) for (x = 0; x < W; x++) { float wv = sn((x + camx) * .09f + rt * 2) * 1.2f + sn((x + camx) * .037f - rt * 1.3f) * 1.4f; int Y = fli(sy + wv); if (gh[x] < S) { px(x, Y, C(0xffffff), .55f); px(x, Y + 1, mixc(a, C(0xffffff), .4f), .5f); px(x, Y - 1, C(0xffffff), .12f);
        if (E.sx - x < 40 && E.sx - x > -40) { int k; for (k = 3; k < 30; k += 3) if (hsh((x + k * 5) / 5, k + (int)(rt * 3 + k * .37f)) % 100 < 46 - k && Y + k < SY(gh[x])) px(x, Y + k, E.c[K_SUN], .5f - k * .012f); } } }
}
/* ---- ground, cut open: every age left a layer ---- */
static void land(float T)
{
    static u32 strat[260]; int x, y, i, mn = H; static int top[W]; static uint8_t wob[W]; u32 cap_ = lit(E.c[K_TOP]), capd = mixc(lit(E.c[K_BODY]), cap_, .45f);
    for (i = 0; i < 260; i++) { float t = T - i * 46.f; int e; u32 c; Key k; if (!(i & 3)) k = pal(t < 0 ? 0 : t); else k = pal(t < 0 ? 0 : t); e = era_of(t < 0 ? 0 : t); c = t < 0 ? C(0x201824) : mixc(k.c[K_BODY], k.c[K_TOP], .16f); if (t > 0 && e != era_of(maxf(0, t - 60))) c = scl(c, 1.5f); if (t > 5200 && t < 6500 && (i & 1)) c = scl(c, 1.25f); strat[i] = scl(lit(c), 1.02f - minf(i, 150) * .0043f); }
    for (x = 0; x < W; x++) { top[x] = fli(SY(gh[x])); if (top[x] < mn) mn = top[x]; wob[x] = (uint8_t)(n1((x + camx) * .02f, 70) * 20 + n1((x + camx) * .1f, 71) * 5); }
    for (y = mn < 0 ? 0 : mn; y < H; y++) {
        u32 *p = fb + y * W; int ay = (int)(camt)-y;
        for (x = 0; x < W; x++) { int d = y - top[x], n; u32 c; if (d < 0) continue;
            n = ntex[((ay * 2) & 255) * 256 + ((x + (int)camx) * 2 & 255)];
            if (d < 4 + (n >> 6)) c = d < 2 ? cap_ : mix(cap_, capd, 60 + d * 30); else { int q = d + wob[x]; c = strat[q > 259 ? 259 : q]; if (n > 176) c = mix(c, C(0xffffff), 14); else if (n < 74) c = mix(c, C(0x000000), 34); }
            p[x] = c; }
    }
    /* things people and seas forgot, sinking a hand's width a century */
    for (i = fli(camx / 46); i < fli((camx + W) / 46) + 1; i++) { float bt = 200 + rnd(i, 300) * 9000, d = (T - bt) / 46, wx = i * 46 + rnd(i, 301) * 30, sx = SX(wx), sy; int k; u32 c;
        if (d < 9 || d > 190 || sx < 4 || sx > W - 4) continue; sy = SY(gh[(int)sx]) + d; if (sy > H + 8) continue; c = mixc(lit(C(0xf0e4cc)), strat[(int)minf(d, 250)], .35f);
        if (bt < 1000) { for (k = 0; k < 12; k++) { float a = k * .7f, r = 1 + k * .42f; disc(sx + cs(a) * r, sy + sn(a) * r, .9f + k * .05f, c, .9f); } }
        else if (bt < 2300) { for (k = -3; k < 4; k++) { cap(sx + k * 3, sy, .9f, sx + k * 3 + 3, sy, .9f, c, .9f); cap(sx + k * 3, sy, .6f, sx + k * 3 - 1, sy + 5 - absf(k), .4f, c, .9f); } disc(sx + 12, sy - 1, 2.6f, c, .9f); }
        else if (bt < 3600) { cap(sx - 5, sy, 1.2f, sx + 5, sy - 2, 1.2f, c, .9f); disc(sx - 6, sy - 1, 1.9f, c, .9f); disc(sx - 6, sy + 1, 1.9f, c, .9f); disc(sx + 6, sy - 3, 1.9f, c, .9f); }
        else if (bt < 5000) { half(sx, sy + 4, 5, 9, c, .85f); rect(sx - 2, sy - 7, 4, 3, c, .85f); }
        else if (bt < 6500) { if (i & 1) { rect(sx - 4, sy - 6, 8, 12, c, .8f); rect(sx - 3, sy - 5, 6, 8, strat[20], .9f); } else { ring(sx, sy, 6, 1.6f, c, .9f); disc(sx, sy, 2, c, .7f); } }
        else { disc(sx, sy, 3.4f, c, .8f); rect(sx - 2, sy + 2, 4, 3, c, .8f); } }
    /* grass */
    if (E.grass > .2f) for (x = 0; x < W; x++) { int w = x + fli(camx), k; float hh = E.grass * (.35f + rnd(w, 80)) * (rnd(w, 81) < .7f), ln = sn(rt * 1.6f + w * .05f) * 1.3f; u32 c = mixc(cap_, lit(E.c[K_VL]), rnd(w, 82) * .8f); if (keepout((float)w) && !(w > 1520 && w < 1880)) hh *= .35f; if (gh[x] < sea(T) - 40) hh *= .4f;
        for (k = 0; k < hh; k++) px(x + (int)(ln * k / 6), top[x] - k, c, 1 - k / (hh + 2)); if (E.grass > 5 && rnd(w, 83) < .022f && hh > 2) disc(x + ln * hh / 6, top[x] - hh, 1.2f, T > 7000 && T < 8200 ? C(0x90ffe0) : lit(rnd(w, 84) < .5f ? C(0xffd8f0) : C(0xffe878)), 1); }
}
/* ---- buildings ---- */
static void bld_draw(const Bld *b, float T)
{
    float g, d, gy, hh, top; int x, x0, x1, y, night = E.night > .25f; u32 wall, roof, win, dkw; float sx = SX(b->x);
    if (T < b->t0 || T > b->t2 || sx > W || sx + b->w < 0) return;
    g = minf(1, (T - b->t0) / 70); d = sst(b->t1, b->t2, T); gy = SY(ground(b->x + b->w / 2, T)) + 4; hh = b->h * g; top = gy - hh;
    if (b->st < 2) {
        if (d > .5f) return;
        wall = lit(b->st ? mixc(C(0xe8d8b8), C(0xc89878), rnd(b->sd, 1)) : C(0x9a7850)); roof = lit(b->st ? (rnd(b->sd, 2) < .5f ? C(0xa84838) : C(0x5a6478)) : C(0xc8a458)); { float bh = hh * (b->st ? .6f : .45f), a = 1 - d * 2; 
        rect(sx + 2, gy - bh, b->w - 4, bh, wall, a); rect(sx + b->w * .6f, gy - bh, b->w * .4f - 2, bh, scl(wall, .8f), a); if (b->st) { int k; for (k = 0; k < 4; k++) rect(sx + 2 + k * (b->w - 5) / 3, gy - bh, 1.3f, bh, scl(wall, .5f), a * .8f); }
        tri(sx - 2, gy - bh + 1, sx + b->w / 2, top, sx + b->w + 2, gy - bh + 1, roof, a); tri(sx + b->w / 2, top, sx + b->w + 2, gy - bh + 1, sx + b->w * .62f, gy - bh + 1, scl(roof, .72f), a);
        rect(sx + b->w * .42f, gy - 10, 6, 10, scl(wall, .35f), a); if (b->st && g >= 1) { win = C(0xffc860); rect(sx + 7, gy - bh * .75f, 4, 4, win, a); rect(sx + b->w - 11, gy - bh * .75f, 4, 4, win, a); glow(sx + 9, gy - bh * .7f, 18, win, .14f + E.night * .4f);
            rect(sx + b->w * .72f, top + 2, 4, 9, scl(wall, .6f), a); if (still > .5f) for (x = 0; x < 5; x++) { float q = rt * .25f + x * .2f + rnd(b->sd, 9); q -= fli(q); disc(sx + b->w * .72f + 2 + q * 12 + sn(q * 5) * 2, top - q * 30, 1.5f + q * 4, E.c[K_CL], .30f * (1 - q)); } } }
        return; }
    wall = mixc(lit(mixc(C(0x8088a0), C(0xa08878), rnd(b->sd, 3))), E.c[K_FOG], .12f); if (b->st == 3) wall = lit(C(0xa8b0b8)); wall = mixc(wall, lit(C(0x9a6a4a)), sst(8300, 9200, T) * .7f); dkw = scl(wall, .62f);
    x0 = fli(sx) < 0 ? 0 : fli(sx); x1 = fli(sx + b->w) > W ? W : fli(sx + b->w);
    for (x = x0; x < x1; x++) {
        int lx = x - fli(sx), col = lx / 6, inx = lx % 6, t0; float cut = d * (.35f + .65f * n1(lx * .13f, b->sd)) + (g < 1 ? 0 : 0), tp = gy - hh * (1 - cut); u32 side = lx > b->w * .68f ? dkw : wall; float vine = sst(6900, 7500, T) * (1 - sst(8400, 8800, T)) * hh * (.2f + .9f * n1(lx * .22f, b->sd + 1)); t0 = fli(tp);
        for (y = t0 < 0 ? 0 : t0; y < gy && y < H; y++) { int fy = (int)(gy - y), row = fy / 8, iny = fy % 8; u32 c = side;
            if (y - tp < 1.5f && d < .02f) c = scl(side, 1.35f);
            else if (inx > 1 && inx < 5 && iny > 2 && iny < 7 && fy > 8 && lx < b->w - 2) { int on = night && T < 6690 && rnd(b->sd * 13 + col * 7 + row, fli(rt * .13f + rnd(col, row) * 9) & 3) < .42f; c = on ? (rnd(b->sd + row, 5) < .15f ? C(0x90f0ff) : rnd(b->sd + col, 6) < .16f ? C(0xff90d0) : C(0xffd488)) : scl(side, .42f); if (on && inx == 3 && iny == 5) glow((float)x, (float)y, 9, c, .10f); }
            if (d > 0 && y - tp < 5 && ((lx * 5 + y * 3) & 7) < 2) continue;
            if (gy - y < vine && ntex[((y * 3) & 255) * 256 + ((lx * 5 + b->sd * 9) & 255)] > 105) c = mixc(lit(E.c[K_VL]), lit(E.c[K_VD]), ntex[((y * 7) & 255) * 256 + ((lx * 9 + b->sd) & 255)] * (1.1f / 255));
            fb[y * W + x] = c; } }
    if (b->st == 2 && d < .05f && g >= 1) { int k; if (rnd(b->sd, 7) < .5f) { u32 nc = rnd(b->sd, 8) < .33f ? C(0xff3898) : rnd(b->sd, 8) < .66f ? C(0x30e8ff) : C(0xffb020); float nx = sx + b->w * .8f, ny = top + 12, nh = minf(hh * .5f, 46), fl = E.night * (sn(rt * 13 + b->sd) > -.95f ? 1 : .3f); rect(nx - 4, ny - 2, 9, nh + 4, C(0x181020), .85f);
            for (k = 0; k < nh / 8; k++) { int gl = hsh(b->sd, k) & 511, q; for (q = 0; q < 9; q++) if (gl >> q & 1) rect(nx - 3 + (q % 3) * 2.3f, ny + k * 8 + (q / 3) * 2.2f, 1.9f, 1.7f, nc, .35f + .65f * fl); } glow(nx, ny + nh / 2, 40, nc, .55f * fl); }
        if (rnd(b->sd, 10) < .4f) { cap(sx + b->w / 2, top - 14, .5f, sx + b->w / 2, top, .7f, dkw, 1); if (sn(rt * 2 + b->sd) > 0) { disc(sx + b->w / 2, top - 15, 1.3f, C(0xff4040), 1); glow(sx + b->w / 2, top - 15, 14, C(0xff3030), .6f); } } }
}
static void bellshape(float x, float y, float r, u32 c, u32 hi, float a)      /* hangs from x,y */
{
    int i; for (i = 0; i < r * 1.9f; i++) { float q = i / (r * 1.9f), w = q < .14f ? r * (.25f + q * 2.2f) : r * (.55f + .13f * q + (q > .72f ? (q - .72f) * .95f : 0)); span(fli(y) + i, x - w, x + w, mixc(c, C(0), (q > .74f && q < .8f) || (q > .2f && q < .235f) ? .35f : 0), a); span(fli(y) + i, x - w * .72f, x - w * .36f, hi, a * .75f); span(fli(y) + i, x + w * .5f, x + w, C(0), a * .28f); }
}
/* ---- creatures and people ---- */
static void man(float x, float y, float s, int dir, float ph, u32 robe, u32 skin, float a, int hat)
{
    float st = sn(ph), h = 13 * s; u32 dk = scl(robe, .55f);
    if (a <= 0) return;
    cap(x, y - h * .42f, 1.1f * s, x + st * 2.6f * s, y - .5f, .9f * s, dk, a); cap(x, y - h * .42f, 1.1f * s, x - st * 2.6f * s, y - .5f, .9f * s, dk, a);
    cap(x, y - h * .82f, 1.7f * s, x, y - h * .36f, 2.7f * s, robe, a); cap(x + dir, y - h * .72f, .8f * s, x + dir * (2.4f + st) * s, y - h * .42f, .7f * s, dk, a);
    disc(x + dir * .5f, y - h * 1.02f, 2.1f * s, skin, a); if (hat == 1) half(x + dir * .3f, y - h * 1.05f, 2.7f * s, 2.6f * s, dk, a); if (hat == 2) { half(x, y - h * 1.18f, 7 * s, 4 * s, robe, a); cap(x, y - h * 1.2f, .4f, x, y - h * .6f, .4f, dk, a); } if (hat == 3) disc(x - dir * 1.4f, y - h * 1.08f, 1.8f * s, C(0x302018), a);
}
static void jelly(float x, float y, float s, u32 c, float ph)
{
    int k, i; float p = 1 + .16f * sn(ph); glow(x, y, 26 * s, c, .5f);
    for (k = -2; k < 3; k++) { float lx = x + k * 3 * s, ly = y; for (i = 0; i < 7; i++) { float nx = x + k * 3 * s + sn(ph * .7f + i * .7f + k) * 2 * s, ny = ly + 3.6f * s; cap(lx, ly, .5f, nx, ny, .4f, c, .55f - i * .06f); lx = nx; ly = ny; } }
    half(x, y + 1, 8 * s * p, 8 * s / p, c, .6f); half(x - 1.5f * s, y - 1, 5 * s * p, 5.5f * s / p, C(0xffffff), .35f);
}
static void singer(float x, float y, int dir, float ph)         /* the great whale, 170 long */
{
    int i; u32 c = lit(C(0x1c4a68)), b = lit(C(0x78b0b8)), g = C(0x90ffe8);
    for (i = 0; i < 44; i++) { float q = i / 43.f, r = q < .3f ? 11 + 13 * sst(0, .3f, q) : 24 * (1 - sst(.3f, 1.05f, q)) + 1.8f, yy = y + sn(ph - q * 2.6f) * 9 * q, xx = x - dir * (q * 150 - 40); disc(xx, yy, r, c, 1); if (q < .55f) ell(xx, yy + r * .55f, r * .7f, r * .42f, b, .5f); }
    { float ty = y + sn(ph - 2.6f) * 9, tx = x - dir * 110; tri(tx, ty, tx - dir * 24, ty - 15 + sn(ph - 3.4f) * 6, tx - dir * 13, ty, c, 1); tri(tx, ty, tx - dir * 24, ty + 9 + sn(ph - 3.4f) * 6, tx - dir * 13, ty, c, 1); }
    tri(x + dir * 14, y + 13, x - dir * 26, y + 38 + sn(ph) * 9, x - dir * 8, y + 13, scl(c, .8f), 1); cap(x + dir * 50, y + 6, .8f, x + dir * 20, y + 9, .6f, scl(c, .5f), .9f);
    disc(x + dir * 27, y + 1, 2.2f, C(0x081018), 1); px((int)(x + dir * 27.6f), (int)y, C(0xffffff), .9f);
    for (i = 0; i < 14; i++) { float q = .12f + i * .06f, yy = y + sn(ph - q * 2.6f) * 9 * q - 6 * (1 - q), xx = x - dir * (q * 150 - 40), k = .5f + .5f * sn(rt * 2.4f - i * .5f); disc(xx, yy, 1.5f, g, .4f + .6f * k); glow(xx, yy, 16, g, .35f * k); }
}
static void bones(float x, float y, float a)
{
    int i; u32 c = lit(C(0xf0e6d0)), d = scl(c, .6f);
    for (i = 0; i < 12; i++) { float q = i / 11.f, xx = x - 66 + i * 12, h = 46 * (sn(.5f + q * 2.3f)), b = 9; cap(xx + 5, y - 5, 1.6f, xx + 5 + b, y - h * .55f, 1.4f, d, a * .8f); cap(xx + 5 + b, y - h * .55f, 1.4f, xx + 10, y - h, 1.f, d, a * .8f); }
    for (i = 0; i < 20; i++) disc(x - 72 + i * 9, y - 4 - 2 * sn(i * .3f), 3.3f - i * .1f, c, a);
    for (i = 0; i < 12; i++) { float q = i / 11.f, xx = x - 66 + i * 12, h = 52 * (sn(.5f + q * 2.3f)); cap(xx, y - 4, 2.1f, xx - 9, y - h * .55f, 1.8f, c, a); cap(xx - 9, y - h * .55f, 1.8f, xx - 1, y - h, 1.1f, c, a); }
    ell(x - 90, y - 10, 20, 11, c, a); cap(x - 104, y - 7, 5, x - 126, y - 1, 2, c, a); cap(x - 88, y - 1, 2.4f, x - 124, y + 3, 1.6f, c, a); disc(x - 87, y - 11, 4, C(0x181018), a);
}
static void longneck(float x, float y, float s, float ph, u32 c)
{
    int i; float bob = sn(ph) * 1.5f; for (i = 0; i < 4; i++) { float lx = x + (i < 2 ? -20 : 17) * s + (i & 1) * 6 * s; cap(lx, y - 36 * s + bob, 6 * s, lx + sn(ph + i * 1.7f) * 5 * s, y, 4.4f * s, i & 1 ? c : scl(c, .82f), 1); }
    ell(x, y - 46 * s + bob, 34 * s, 17 * s, c, 1); cap(x - 28 * s, y - 48 * s + bob, 9 * s, x - 72 * s, y - 28 * s + sn(ph * .5f) * 5, 1.6f, c, 1);
    { float px_ = x + 26 * s, py = y - 52 * s + bob; for (i = 0; i < 12; i++) { float q = i / 11.f, nx = px_ + (5 - q * 2 + sn(ph * .4f) * 1.2f) * s, ny = py - 6.2f * s; cap(px_, py, (9 - 6 * q) * s, nx, ny, (8.5f - 6 * q) * s, c, 1); px_ = nx; py = ny; } ell(px_ + 5 * s, py, 8 * s, 4 * s, c, 1); px((int)(px_ + 6 * s), (int)(py - 1), C(0xffffff), .8f); }
    for (i = 0; i < 6; i++) spr(&sp[i & 1 ? S_FERN : S_OAK][i % 3], x + (-24 + i * 9.6f) * s, y - (57 - absf(i - 2.5f) * 2.4f) * s + bob, .26f * s, i & 1, mixc(c, E.c[K_VD], .4f), mixc(c, E.c[K_VL], .7f), 1);
}
static void mammoth(float x, float y, float s, int dir, float ph)
{
    int i; u32 c = lit(C(0x7a5238)), d = scl(c, .7f), t = lit(C(0xfff4e0)); for (i = 0; i < 4; i++) { float lx = x + (i < 2 ? -11 : 9) * s + (i & 1) * 4 * s; cap(lx, y - 15 * s, 3.6f * s, lx + sn(ph + i * 1.6f) * 3 * s, y - 1, 2.7f * s, i & 1 ? c : d, 1); }
    ell(x, y - 21 * s, 18 * s, 12 * s, c, 1); ell(x + dir * 7 * s, y - 28 * s, 9 * s, 8 * s, c, 1); for (i = -5; i < 6; i++) cap(x + i * 3 * s, y - 13 * s, 1.6f * s, x + (i * 3 + sn(ph + i) * .6f) * s, y - 6.5f * s, .6f, d, 1);
    disc(x + dir * 20 * s, y - 26 * s, 7.6f * s, c, 1); half(x + dir * 19 * s, y - 29 * s, 6 * s, 8 * s, d, 1); { float a = x + dir * 26 * s, b = y - 23 * s; for (i = 0; i < 6; i++) { float na = a + dir * (1.4f - i * .4f + sn(ph * .5f) * .4f) * s, nb = b + 3.3f * s; cap(a, b, (2.7f - i * .25f) * s, na, nb, (2.5f - i * .25f) * s, c, 1); a = na; b = nb; } }
    { float a = x + dir * 24 * s, b = y - 20 * s; for (i = 0; i < 6; i++) { float an = -.9f + i * .42f, na = a + dir * cs(an) * 3.6f * s, nb = b - sn(an) * 3.6f * s; cap(a, b, 1.4f * s, na, nb, 1.2f * s, t, 1); a = na; b = nb; } } disc(x + dir * 21 * s, y - 27 * s, .9f, C(0x100808), 1);
}
static void deer(float x, float y, float s, int dir, float ph, u32 c)
{
    int i; for (i = 0; i < 4; i++) { float lx = x + (i < 2 ? -5 : 5) * s; cap(lx, y - 9 * s, 1.1f * s, lx + sn(ph + i * 1.7f) * 2.6f * s, y, .7f * s, i & 1 ? c : scl(c, .7f), 1); } ell(x, y - 11 * s, 7.4f * s, 3.9f * s, c, 1); cap(x + dir * 5 * s, y - 12 * s, 2.2f * s, x + dir * 9 * s, y - 20 * s, 1.5f * s, c, 1); ell(x + dir * 11 * s, y - 21 * s, 3.2f * s, 1.8f * s, c, 1);
    for (i = -1; i < 2; i += 2) { cap(x + dir * 9 * s, y - 22 * s, .6f, x + (dir * 9 + i * 4) * s, y - 28 * s, .5f, scl(c, 1.4f), 1); cap(x + (dir * 9 + i * 4) * s, y - 28 * s, .5f, x + (dir * 9 + i * 3) * s, y - 33 * s, .4f, scl(c, 1.4f), 1); cap(x + (dir * 9 + i * 4) * s, y - 28 * s, .5f, x + (dir * 9 + i * 7) * s, y - 31 * s, .4f, scl(c, 1.4f), 1); }
}
static void moonbird(float x, float y)
{
    int i; float b = sn(rt * 1.3f) * .8f; u32 c = mixc(C(0xc4d4f0), E.c[K_AMB], .2f), d = scl(c, .62f); float px_ = x + 7, py = y - 12, a; glow(x + 4, y - 20, 44, C(0xc8e0ff), .12f);
    ell(x + 2, y - 2, 8, 4, C(0xe8dcc0), 1); ell(x, y - 9 + b, 13, 8, c, 1); for (i = 0; i < 5; i++) cap(x - 4 - i, y - 11 + i * 1.7f + b, 1.8f, x - 21 - i, y - 6 + i * 2.2f + b, .5f, i & 1 ? c : d, 1);
    for (i = 0; i < 10; i++) { float nx, ny; a = 1.1f + sn(i * .62f) * .75f; nx = px_ + cs(a) * 3.2f; ny = py - sn(a) * 3.2f; cap(px_, py + b * (1 - i * .1f), 2.8f - i * .14f, nx, ny, 2.6f - i * .14f, c, 1); px_ = nx; py = ny; }
    disc(px_ + 1, py - 1, 2.9f, c, 1); tri(px_ + 3, py - 2.5f, px_ + 3, py + .8f, px_ + 13, py + 1, C(0xffb060), 1); for (i = 0; i < 4; i++) cap(px_ - 1, py - 2, .7f, px_ - 12 - i, py - 9 + i * 3 + sn(rt * 2 + i), .3f, C(0x90b8ff), 1); px((int)px_ + 2, (int)py - 2, C(0x101830), 1);
}
/* you, and the one like you */
static int patina;
static void keeper(float x, float y, int dir, float walk, float air, float spin, int item, float sleepy, float sq)
{
    float b = absf(sn(walk)) * 1.6f, r = 8.8f, top = y - 23 - b + sq * 3; u32 bz = patina ? C(0x68b098) : C(0xd89848), c = mixc(lit(bz), bz, .45f), hi = mixc(c, C(0xffecb0), .7f), dk = scl(c, .42f); float l = sn(walk) * 3.4f; int i;
    glow(x + dir * 2, y - 12, 42 + 20 * E.night, C(0xffd890), (.05f + .22f * E.night) * (1 - sleepy));
    cap(x - 2.4f, y - 6 - b, 1.2f, x - 2.4f + l * (1 - air) - air * 1.5f, y - 1 + air * 1.5f - (l > 0 ? l * .4f : 0), 1.f, dk, 1); cap(x + 2.4f, y - 6 - b, 1.2f, x + 2.4f - l * (1 - air) + air * 1.5f, y - 1 + air * 1.5f - (l < 0 ? -l * .4f : 0), 1.f, dk, 1);
    cap(x - 3.4f + l * (1 - air), y - .7f, .9f, x - 1.4f + l * (1 - air) + dir, y - .7f, .9f, dk, 1); cap(x + 1.4f - l * (1 - air), y - .7f, .9f, x + 3.4f - l * (1 - air) + dir, y - .7f, .9f, dk, 1);
    bellshape(x, top - 1, r + 1.1f, C(0x2a1814), C(0x2a1814), .75f); ring(x, top - 1.6f, 2.2f, 1.3f, c, 1); bellshape(x, top, r, c, hi, 1);
    { float ex = x + dir * 2.4f, ey = top + 7; float bl = sn(rt * .9f) > .985f || sleepy > .5f ? .25f : 1; ell(ex - 2.2f, ey, 1.5f, 2.1f * bl, C(0x1c0e10), 1); ell(ex + 2.2f, ey, 1.5f, 2.1f * bl, C(0x1c0e10), 1); if (bl > .5f) { px((int)(ex - 2.2f + dir * .6f), (int)ey - 1, C(0xffffff), 1); px((int)(ex + 2.2f + dir * .6f), (int)ey - 1, C(0xffffff), 1); } }
    for (i = 0; i < 6; i++) { float a = spin + i * 1.0472f; px((int)(x - dir * 3.4f + cs(a) * 2.1f), (int)(top + 12.5f + sn(a) * 2.1f), hi, .9f); }
    if (item) { float ix = x + dir * 9, iy = y - 11 + sn(rt * 3) * 1.2f; if (item == IT_SEED) { ell(ix, iy, 2.4f, 3.3f, C(0x8fe07a), 1); px((int)ix, (int)iy - 4, C(0xe0ffc0), 1); glow(ix, iy, 16, C(0x90ff80), .5f); } if (item == IT_EMBER) { float k = 1 - G.itemT / 500; disc(ix, iy, 1.4f + 1.6f * k, C(0xff7020), 1); disc(ix, iy, 1.6f * k, C(0xfff0a0), 1); glow(ix, iy, 34, C(0xff7020), .3f + .9f * k + .1f * sn(rt * 17)); } if (item == IT_STAR) { for (i = 0; i < 4; i++) { float a = rt + i * 1.57f; tri(ix + cs(a) * 5, iy + sn(a) * 5, ix + cs(a + 1.57f) * 1.6f, iy + sn(a + 1.57f) * 1.6f, ix - cs(a + 1.57f) * 1.6f, iy - sn(a + 1.57f) * 1.6f, C(0xe0f4ff), 1); } glow(ix, iy, 30, C(0xa0d8ff), .3f); } if (item == IT_BLOSSOM) { for (i = 0; i < 5; i++) disc(ix + cs(i * 1.257f + rt * .3f) * 2.1f, iy + sn(i * 1.257f + rt * .3f) * 2.1f, 1.7f, C(0xffc0e0), 1); disc(ix, iy, 1.1f, C(0xfff0a0), 1); glow(ix, iy, 20, C(0xffb0e0), .5f); } }
}
static void yeartree(float T)
{
    float g = tree_grow(T), x, y, h; int i, k, dead = tree_dead(T), bl = tree_blossom(T); u32 bk, bh, l0, l1, l2;
    if (g <= 0 || INV(G.treeX, 70)) return;
    x = SX(G.treeX); y = SY(ground(G.treeX, T)) + 4; h = TREE_H * g + 6; bk = lit(C(0x5a4038)); bh = lit(C(0xa07858));
    l0 = lit(bl ? C(0xa84878) : C(0x2a6a48)); l1 = lit(bl ? C(0xff90c0) : C(0x5ab868)); l2 = lit(bl ? C(0xffe0f0) : C(0xb8f090));
    for (i = 0; i < 16; i++) { float q = i / 16.f, q1 = (i + 1) / 16.f, w = (1 + 9 * g) * (1 - q * .72f), w1 = (1 + 9 * g) * (1 - q1 * .72f), a = sn(q * 5) * 7 * g, b = sn(q1 * 5) * 7 * g; cap(x + a, y - q * h * .86f, w, x + b, y - q1 * h * .86f, w1, bk, 1); cap(x + a - w * .4f, y - q * h * .86f, w * .22f, x + b - w1 * .4f, y - q1 * h * .86f, w1 * .22f, bh, .8f); }
    for (k = -1; k < 2; k += 2) cap(x + k * 4 * g, y - 8 * g, 4 * g, x + k * 17 * g, y, 1.5f * g, bk, 1);
    for (i = 0; i < 13; i++) { float u = (i - 6) / 6.f, s = .42f + .4f * rnd(i, 401), bx = x + sn(s * 5) * 7 * g, by = y - s * h, ex = x + u * 40 * g + 1, ey = y - h + 6 * g + absf(u) * 13 * g + 3 * rnd(i, 402); cap(bx, by, 3.f * g, (bx + ex) / 2 + u * 9 * g, (by + ey) / 2 + 4 * g, 2.f * g, bk, 1); cap((bx + ex) / 2 + u * 9 * g, (by + ey) / 2 + 4 * g, 2.f * g, ex, ey, 1.f * g, bk, 1); }
    if (!dead) { for (k = 0; k < 3; k++) for (i = 0; i < 15; i++) { float u = (i - 7) / 7.f, r = (10.5f - absf(u) * 3 - k * 2.6f) * (g < .1f ? g * 6 + .3f : 1) * (.45f + .55f * g), ex = x + u * 39 * g + sn(rt * .9f + i) * .8f - k * 1.5f, ey = y - h + 7 * g + u * u * 17 * g + (rnd(i, 403) - .5f) * 7 * g - k * 2.6f * g; disc(ex, ey, r, k == 0 ? l0 : k == 1 ? l1 : l2, k == 2 ? .85f : 1); }
        if (bl) { glow(x, y - h + 6, 80, C(0xff90d0), .2f + .35f * E.night); if (still > .3f) for (i = 0; i < 16; i++) { float q = rt * .05f + rnd(i, 404); q -= fli(q); px((int)(x + (rnd(i, 405) - .5f) * 90 + sn(q * 20 + i) * 7 + q * 20), (int)(y - h + q * h), C(0xffd0e8), .9f); } } }
}
static void adv_text(float x, float y, const char *s) { disc(x, y, 6, C(0x181420), .8f); ring(x, y, 6.2f, 1, C(0xffe8b0), .9f); text(2, (int)x - tw(2, s, 0) / 2, (int)y - 8, s, C(0xffe8b0), 1, 0); }
