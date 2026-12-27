/* saver.h - nobody presses anything: a screensaver.  Fifteen of them (seven and up are his own versions of the ones Vista came with), and he comments once.
   Any button wakes him, and he does not like it.  Sometimes one button is not enough: then he has to be shaken awake with all of them. */
static int said; static float st; static u32 sv[W * H]; static int pp[4][5], plk[14][2], pln; static float pst;     /* savt_: which waiting time (real settings) */
#define NSAV 15
static int deep, shb; static float shk, shq, shx;                                   /* deep: 0 light sleep, 1 deep sleep, 2 being shaken */
static const int SAVS[6] = { 0, 15, 30, 60, 120, 300 }; static const char *SAVN[6] = { "UIT", "15 SEC", "30 SEC", "1 MIN", "2 MIN", "5 MIN" };
static void sav_go(int k) { int i; deep = rn() % 5 < 2; shk = shq = shx = 0; shb = -1; if (!k) { int n = 0; do k = 1 + rn() % NSAV; while (++n < 60 && ((!cyc && !(ESAV[era] >> (k - 1) & 1)) || k == sav)); } sav = k; st = 0; said = 0; pst = 0; pln = 0; for (i = 0; i < W * H; i++) sv[i] = C(0x05060a); for (i = 0; i < 4; i++) { pp[i][0] = 1 + rn() % 10; pp[i][1] = 1 + rn() % 10; pp[i][2] = rn() % 4; pp[i][3] = 0; pp[i][4] = i; } }
static float tri_(float a, float lo, float hi) { float w = hi - lo, q = a / (2 * w); q -= fli(q); q *= 2; return lo + w * (q < 1 ? q : 2 - q); }
static void tube(float x0, float y0, float x1, float y1, u32 c) { u32 *k = sv; int i; (void)k; (void)i; cap(x0, y0, 6, x1, y1, 6, scl(c, .35f), 1); cap(x0 - .6f, y0 - .6f, 4.6f, x1 - .6f, y1 - .6f, 4.6f, scl(c, .75f), 1); cap(x0 - 1.5f, y0 - 1.5f, 2.6f, x1 - 1.5f, y1 - 1.5f, 2.6f, c, 1); cap(x0 - 2.4f, y0 - 2.4f, .9f, x1 - 2.4f, y1 - 2.4f, .9f, mixc(c, C(0xffffff), .75f), 1); }
static void fish(float x, float y, float s, int dir, u32 c, float t, int henk, char ch)
{
    float w = sn(t * 9) * 4 * s; tri(x - dir * 11 * s, y, x - dir * 24 * s, y - 9 * s + w, x - dir * 24 * s, y + 9 * s + w, scl(c, .8f), 1); tri(x - 5 * s, y - 7 * s, x + 6 * s, y - 7 * s, x - dir * 5 * s, y - 15 * s, scl(c, .8f), 1);
    ell(x, y + 1, 15 * s, 10 * s, scl(c, .6f), 1); ell(x, y, 15 * s, 9 * s, c, 1); ell(x - dir * 2 * s, y - 3 * s, 9 * s, 3.4f * s, mixc(c, C(0xffffff), .45f), 1);
    if (henk) { disc(x + dir * 8 * s, y - 1.5f * s, 4.6f * s, C(0xb8bcc4), 1); disc(x + dir * 8 * s, y - 1.5f * s, 3.4f * s, C(0x8a0c08), 1); disc(x + dir * 8 * s, y - 1.5f * s, 1.5f * s, C(0xffc060), 1); cap(x + dir * 10 * s, y + 5 * s, .9f, x + dir * 14 * s, y + 4 * s, .9f, C(0x5a2008), 1); }
    else { disc(x + dir * 9 * s, y - 2 * s, 2.4f * s, C(0xffffff), 1); disc(x + dir * 9.6f * s, y - 2 * s, 1.2f * s, C(0), 1); if (ch) glyph(0, (int)x - 5, (int)y - 11, ch, C(0x101010), 1); }
}
static void frikandel(float x, float y, float t, int i)
{
    float f = sn(t * 11 + i), a; int s; for (s = -1; s <= 1; s += 2) { a = f * 9; tri(x - 4, y - 3, x + 7, y - 3, x + 3 + s * 13, y - 17 - a * (s > 0 ? 1 : .7f), s > 0 ? C(0xf4f4f8) : C(0xc4c8d4), 1); }
    cap(x - 15, y + 5, 6.4f, x + 15, y - 5, 6.4f, C(0x4a2410), 1); cap(x - 15, y + 4, 5.2f, x + 15, y - 6, 5.2f, C(0x8c4a20), 1); cap(x - 14, y + 1.6f, 1.5f, x + 13, y - 8, 1.5f, C(0xc47a3c), 1);
    if (i % 3 == 0) for (s = 0; s < 6; s++) cap(x - 13 + s * 4.6f, y + 3 - s * 1.6f - (s & 1) * 4, 1.3f, x - 8.4f + s * 4.6f, y + 1.4f - s * 1.6f - (!(s & 1)) * 4, 1.3f, C(0xfff0b8), 1);
}
static void sheep(float x, float y, float t, int k)
{
    int i; u32 w = C(0xe8e6dc); if (k % 4 == 3) {                                       /* the fourth one is somebody who presses buttons */
        for (i = 0; i < 2; i++) cap(x - 5 + i * 10, y + 8, 2, x - 7 + i * 14 + sn(t * 12 + i * 3) * 3, y + 19, 2, C(0x202428), 1); disc(x, y, 13, C(0x701010), 1); disc(x, y - 2, 12, C(0xe03028), 1); disc(x - 4, y - 6, 4, C(0xff9a88), 1); disc(x - 3, y - 2, 1.4f, C(0), 1); disc(x + 5, y - 2, 1.4f, C(0), 1); cap(x - 2, y + 4, 1, x + 4, y + 4, 1, C(0), 1); return; }
    for (i = 0; i < 4; i++) cap(x - 9 + i * 6, y + 7, 1.8f, x - 10 + i * 6.5f + sn(t * 12 + i * 2) * 3, y + 18, 1.8f, C(0x202428), 1);
    for (i = 0; i < 8; i++) disc(x + cs(i * .785f) * 11, y + sn(i * .785f) * 6, 6, C(0xb8b4b0), 1); for (i = 0; i < 8; i++) disc(x - 1 + cs(i * .785f) * 10, y - 1.5f + sn(i * .785f) * 5.4f, 5.4f, w, 1); ell(x, y, 11, 7, w, 1);
    ell(x + 17, y - 5, 6, 7, C(0x2a2c34), 1); ell(x + 13, y - 9, 3.6f, 2, C(0x2a2c34), 1); disc(x + 19, y - 7, 1.5f, C(0xffffff), 1); disc(x + 15, y - 11, 4, w, 1);
}
static void box_(float x, float y, int glasses, int arms)                           /* Sjaak himself, seen from outside */
{
    rect(x - 24, y - 15, 48, 32, C(0x24262c), 1); rect(x - 23, y - 14, 46, 30, C(0x5a5e68), 1); rect(x - 23, y - 14, 46, 2, C(0x9aa0ac), 1); disc(x - 9, y, 9, C(0xa8acb4), 1); disc(x - 9, y, 7, C(0x701008), 1); disc(x - 9, y, 3, C(0xff9040), 1); rect(x + 4, y - 8, 15, 13, C(0x0a2a18), 1); cap(x + 5, y - 1, .7f, x + 18, y - 3, .7f, C(0x5dff8a), 1);
    if (glasses) { rect(x - 19, y - 5, 20, 7, C(0x080808), 1); rect(x - 17, y - 4, 6, 2, C(0x50607a), 1); } if (arms) { cap(x - 24, y + 4, 1.6f, x - 34, y - 6, 1.6f, C(0x24262c), 1); cap(x + 24, y + 4, 1.6f, x + 34, y - 8, 1.6f, C(0x24262c), 1); }
}
static void hush(void); static void shift(int dx, int dy);
static void sav_draw(float dt)
{
    int i, j; char b[40]; st += dt;
    switch (sav) {
    case 1: { float x = tri_((st - 6 + 361.7f + 3.617f) * 47, 40, 200) , y = tri_((st - 6.35f + 443.4f + 4.4338f) * 36.09f, 40, 200), hit = st - 24.085f; Face q_ = F; u32 c; x = tri_((st - 6) * 44.24f + 160 + 3200, 40, 200); y = tri_((st - 6.35f) * 36.09f + 160 + 3200, 40, 200);
        for (i = 0; i < W * H; i++) fb[i] = C(0x05060a); j = fli((st - 6) / 3.617f) + fli((st - 6.35f) / 4.4338f) * 3; c = hsv(((j * 37 + 740) % 100) / 100.f, .75f, 1); q_.open = 1; q_.lid = 0; q_.hue = -1; q_.glow = 1; q_.px = x < 120 ? -8 : 8; q_.py = y < 120 ? -8 : 8;
        disc(x, y, 39, c, 1); disc(x, y, 36, C(0x15161a), 1); lox = (int)x - EX; loy = (int)y - EY; lylim = H; lens(&q_, 0); lox = loy = 0; lylim = 200;
        if (hit > 0 && hit < 5) { for (i = 0; i < 90; i++) { float a = rnd(i, 1) * 6.283f, v = 40 + rnd(i, 2) * 130; rect(200 + cs(a) * v * hit, 200 + sn(a) * v * hit + hit * hit * 40, 4, 3, hsv(rnd(i, 3), .8f, 1), 1); } tc(1, 120, 60, "DE HOEK!!!", (int)(hit * 8) & 1 ? C(0xffffff) : c); if (hit < dt * 1.5f) for (i = 0; i < 4; i++) blip(0, 440 * (1 + i * .25f), .12f, .5f, 0); }
        break; }
    case 2: { static const char *Q[] = { "SUKKEL", "LUL", "EIKEL", "OEN", "KNOP", "MUTS", "KWAL", "PRUTSER", "KLOOJO", "ZAK HOOI" }; for (i = 0; i < W * H; i++) fb[i] = C(0x020208);
        for (i = 0; i < 110; i++) { float z = rnd(i, 1) - st * .16f, x, y, z2; z -= fli(z); z = z * .97f + .03f; x = 120 + (rnd(i, 2) - .5f) * 60 / z; y = 120 + (rnd(i, 3) - .5f) * 60 / z; z2 = 1 - z; cap(120 + (x - 120) * .96f, 120 + (y - 120) * .96f, .4f + z2, x, y, .4f + z2 * 1.1f, C(0xffffff), .25f + z2 * .7f); }
        for (i = 0; i < 6; i++) { float z = i / 6.f - st * .1f, cyc; int f, k; cyc = fli(z); z -= cyc; k = (i * 3 + (int)(cyc < 0 ? -cyc : cyc) * 7) % 10; f = z > .55f ? 2 : z > .2f ? 0 : 1; { float s = 34 / (z + .1f), a = i * 2.1f + cyc; tc(f, (int)(120 + cs(a) * s), (int)(116 + sn(a) * s * .8f), Q[k], scl(hsv(i / 6.f, .6f, 1), .35f + .65f * (1 - z))); } }
        break; }
    case 3: { static const int DX[4] = { 1, 0, -1, 0 }, DY[4] = { 0, 1, 0, -1 }; static const u32 K[4] = { C(0xe04a3a), C(0x3aa0e8), C(0x58c04a), C(0xe8b030) }; float lvl = maxf(0, st - 6) * 2.4f;
        memcpy(fb, sv, sizeof fb); pst += dt; while (pst > .11f) { pst -= .11f; for (i = 0; i < 4; i++) { int *p = pp[i], nx, ny, t = 0, d; float x0 = p[0] * 20 + 10, y0 = p[1] * 20 + 10; if (rn() % 3 == 0) { p[2] = (p[2] + (rn() & 1 ? 1 : 3)) & 3; disc(x0, y0, 8.6f, scl(K[p[4]], .35f), 1); disc(x0 - 1, y0 - 1, 7, K[p[4]], 1); disc(x0 - 3, y0 - 3, 2, C(0xffffff), .8f); if (pln < 14 && rn() % 3 == 0) { plk[pln][0] = (int)x0; plk[pln][1] = (int)y0 + 8; pln++; } }
                do { d = (p[2] + t) & 3; nx = p[0] + DX[d]; ny = p[1] + DY[d]; t++; } while ((nx < 0 || ny < 0 || nx > 11 || ny > 11) && t < 4); p[2] = d; tube(x0, y0, nx * 20 + 10, ny * 20 + 10, K[p[4]]); p[0] = nx; p[1] = ny; if (rn() % 40 == 0) { p[0] = rn() % 12; p[1] = rn() % 12; } } }
        memcpy(sv, fb, sizeof fb);
        for (i = 0; i < pln; i++) for (j = 0; j < 2; j++) { float u = st * .9f + i * .37f + j * .5f, y; u -= fli(u); y = plk[i][1] + u * u * 230; if (y < 240 - lvl) { ell(plk[i][0], y, 2.4f, 4, C(0x9fdcff), 1); } }
        for (i = 0; i < W; i++) { float y = 240 - minf(lvl, 150) + sn(i * .07f + st * 4) * 2.5f; int Y = (int)y; for (j = Y < 0 ? 0 : Y; j < H; j++) fb[j * W + i] = mix(fb[j * W + i], j < Y + 2 ? C(0xe0f8ff) : C(0x2a7ec8), 120); }
        break; }
    case 4: for (j = 0; j < H; j++) { u32 c = mixc(C(0x2a9ad0), C(0x06203c), j / 215.f); for (i = 0; i < W; i++) fb[j * W + i] = c; } for (i = 0; i < 5; i++) { float x = 20 + i * 52 + sn(st * .4f + i) * 14; tri(x, 0, x + 22, 0, x - 20, 200, C(0xbfeaff), .09f); }
        ell(120, 246, 170, 34, C(0xc8a868), 1); ell(60, 238, 60, 12, C(0xdcc084), 1); for (i = 0; i < 9; i++) { float x0 = 14 + i * 27, y0 = 226, x1; int k; for (k = 0; k < 7 + i % 4; k++) { x1 = 14 + i * 27 + sn(st * 1.4f + k * .6f + i) * (2 + k * .9f); cap(x0, y0, 3.4f - k * .25f, x1, y0 - 9, 3.2f - k * .25f, i & 1 ? C(0x2c8a4a) : C(0x1e6a3a), 1); x0 = x1; y0 -= 9; } }
        rect(178, 204, 34, 24, C(0x4a4e58), 1); rect(178, 204, 34, 2, C(0x8a909c), 1); disc(189, 216, 6, C(0xa8acb4), 1); disc(189, 216, 4.6f, C(0x701008), 1); disc(189, 216, 2, C(0xff9040), .6f + .4f * sn(st * 2)); rect(198, 211, 11, 10, C(0x0a2a18), 1); cap(199, 216, .7f, 208, 216, .7f, C(0x5dff8a), 1);
        for (i = 0; i < 4; i++) { float u = st * (14 + i * 5) + i * 97; int d = i & 1 ? 1 : -1; u = u - fli(u / 300) * 300 - 30; fish(d > 0 ? u : 240 - u, 44 + i * 36 + sn(st * 1.3f + i * 2) * 6, .85f, d, hsv(i * .21f + .3f - (i > 2), .6f, .95f), st + i, 0, "ABXY"[i]); }
        { float u = tri_(st * 26 + 40, 44, 196); int d = tri_(st * 26 + 41, 44, 196) > u ? 1 : -1; fish(u, 128 + sn(st * 1.1f) * 18, 1.7f, d, C(0xff8a20), st, 1, 0); if (st < 12) { tc(2, (int)u, (int)(94 + sn(st * 1.1f) * 18), "HENK", C(0xffffff)); } }
        for (i = 0; i < 14; i++) { float u = st * (.12f + rnd(i, 1) * .15f) + rnd(i, 2); u -= fli(u); ring(8 + rnd(i, 3) * 224 + sn(st * 2 + i) * 4, 235 - u * 235, 1.6f + rnd(i, 4) * 3, 1, C(0xe8faff), .8f); }
        break;
    case 5: for (i = 0; i < W * H; i++) fb[i] = C(0x080818); for (i = 0; i < 60; i++) rect(hsh(i, 1) % 240, hsh(i, 2) % 240, 1, 1, C(0xffffff), .35f + .6f * absf(sn(st + i))); for (i = 0; i < 9; i++) { float v = 30 + (i % 3) * 14, u = st * v + i * 71, x, y; u = u - fli(u / 330) * 330; x = 285 - u; y = -40 + u * .62f + (i * 53) % 200 - 60; if (i == 7) { rect(x - 9, y - 4, 18, 17, C(0xd02030), 1); for (j = 0; j < 5; j++) rect(x - 8 + j * 3.4f, y - 12 + (j * 5) % 4, 2.6f, 10, C(0xffd860), 1); tri(x - 9, y + 2, x - 22, y - 9 - sn(st * 11) * 6, x - 9, y - 4, C(0xf4f4f8), 1); tri(x + 9, y + 2, x + 22, y - 9 - sn(st * 11) * 6, x + 9, y - 4, C(0xf4f4f8), 1); } else frikandel(x, y, st, i); }
        break;
    case 6: { int n = (int)(st / 1.7f); for (j = 0; j < H; j++) { u32 c = mixc(C(0x0a0e2c), C(0x2a3a6a), j / 170.f); for (i = 0; i < W; i++) fb[j * W + i] = c; } for (i = 0; i < 40; i++) rect(hsh(i, 5) % 240, hsh(i, 6) % 120, 1 + (i % 7 == 0), 1, C(0xffffff), .5f + .5f * absf(sn(st * .7f + i))); disc(196, 40, 19, C(0xf4ecc8), 1); disc(188, 35, 17, mixc(C(0x0a0e2c), C(0x2a3a6a), .22f), 1);
        ell(60, 214, 150, 44, C(0x1c4a34), 1); ell(200, 224, 140, 46, C(0x235a3c), 1); rect(0, 212, W, 28, C(0x235a3c), 1);
        for (i = 0; i < 2; i++) { float u = st / 1.7f - (n - i) + 0, x = 20 + u * 100, a = clf((x - 82) / 76, 0, 1), y = 186 - (x > 82 && x < 158 ? sn(a * 3.1416f) * 52 : absf(sn(st * 9)) * 3); if (n - i >= 0 && x < 280) sheep(x - 30, y, st, n - i); }
        for (i = 0; i < 3; i++) { rect(74 + i * 22, 168, 5, 40, C(0xd8d4c8), 1); rect(74 + i * 22, 168, 1.5f, 40, C(0xffffff), 1); } rect(66, 176, 62, 5, C(0xe8e4d8), 1); rect(66, 190, 62, 5, C(0xe8e4d8), 1);
        sprintf(b, "%d", n + 1); tx(1, 14, 10, b, C(0xffffff)); tx(2, 14, 48, n % 4 == 3 ? "KNOPPENDRUKKER" : "SCHAPEN", n % 4 == 3 ? C(0xff7a68) : C(0xb8c4e8)); break; }
    case 7: for (i = 0; i < W; i++) { float a = 74 + sn(i * .021f + st * .35f) * 26 + sn(i * .053f - st * .5f) * 11, k = .55f + .3f * sn(i * .11f + st * 1.3f) + .15f * sn(i * .37f - st * 2), l2 = 62 + sn(i * .03f + st * .2f) * 26; for (j = 0; j < H; j++) { u32 c = mixc(C(0x03060f), C(0x0c1a30), j / 240.f); float d = a + 26 - j; if (d > -8 && d < l2) { float v = d < 0 ? 1 + d / 8 : 1 - d / l2; v = v * k; if (v > 0) c = mixc(c, mixc(C(0x38ff9a), C(0xa040ff), cl01(d / l2 * 1.25f)), minf(.95f, v)); } fb[j * W + i] = c; } }
        for (i = 0; i < 50; i++) rect(hsh(i, 1) % 240, hsh(i, 2) % 150, 1, 1, C(0xffffff), .3f + .5f * absf(sn(st * 1.2f + i))); for (i = 0; i < 7; i++) tri(i * 44 - 30, 200, i * 44 + 6, 158 + (i * 13) % 20, i * 44 + 42, 200, C(0x060a12), 1); rect(0, 190, W, 50, C(0x060a12), 1);
        box_(52, 170, 0, 1); if (st > 9) { for (i = 0; i < 70; i++) { float u = st * 2.4f + rnd(i, 1); u -= fli(u); cap(rnd(i, 2) * 250, u * 240, .5f, rnd(i, 2) * 250 - 3, u * 240 + 9, .5f, C(0xa8c8e8), .7f); } half(52, 148, 30, 17, C(0xc02820), 1); rect(51, 146, 2, 26, C(0xb0b4bc), 1); }
        break;
    case 8: { extern u32 *hb_; memcpy(fb, hb_, sizeof fb); } for (i = 0; i < 9; i++) { float r = 17 + (i * 7) % 15, v = 21 + i * 4, x = tri_(st * v + i * 83, r, 240 - r), y = tri_(st * (v * .77f + 5) + i * 131, r, 240 - r), c0 = st * .16f + i * .137f, life; life = c0 - fli(c0);
            if (life > .955f) { float q = (life - .955f) / .045f; for (j = 0; j < 9; j++) disc(x + cs(j * .698f) * r * (1 + q * .5f), y + sn(j * .698f) * r * (1 + q * .5f), 2.2f * (1 - q), C(0xe0f4ff), 1); tc(2, (int)x, (int)y - 5, "PLOP", C(0xffffff)); if (life - dt * .16f <= .955f) blip(0, 900, .25f, .07f, 6); continue; } if (life < .06f) r *= life / .06f;
            disc(x, y, r, hsv(i * .11f + st * .05f, .5f, 1), .20f); ring(x, y, r, 2.2f, hsv(i * .11f + .3f + st * .05f, .45f, 1), .75f); ring(x, y, r - 2.5f, 1.5f, hsv(i * .11f + .6f, .5f, 1), .35f); ell(x - r * .38f, y - r * .45f, r * .28f, r * .16f, C(0xffffff), .9f); disc(x + r * .45f, y + r * .5f, r * .08f, C(0xffffff), .8f); }
        break;
    case 9: for (i = 0; i < W * H; i++) fb[i] = C(0x020204); for (i = 0; i < 4; i++) { u32 c = hsv(i * .27f + st * .02f, .75f, 1); float px_ = 0, py_ = 0; for (j = 0; j < 58; j++) { float u = st * .55f - (57 - j) * .021f + i * 9.3f, x = 120 + sn(u * 1.3f + i) * 82 + sn(u * 2.9f) * 40, y = 120 + cs(u * 1.7f + i * 2) * 76 + sn(u * 3.7f) * 34, w = sn(u * 7 + i), aw = absf(w) * 8 + 1; if (j) cap(px_, py_, aw, x, y, aw, scl(w > 0 ? c : mixc(c, C(0xffffff), .3f), (.25f + absf(w) * .75f) * (.15f + j / 68.f)), 1); px_ = x; py_ = y; } }
        break;
    case 10: for (i = 0; i < W * H; i++) fb[i] = C(0x000000); for (i = 0; i < 2; i++) for (j = 0; j < 9; j++) { float t = st - j * .085f, x[4], y[4]; int k; u32 c = scl(hsv(i * .45f + st * .06f, .8f, 1), 1 - j * .1f); for (k = 0; k < 4; k++) { x[k] = tri_(t * (46 + k * 13 + i * 9) + 500 + k * 77 + i * 141, 4, 236); y[k] = tri_(t * (39 + k * 17 - i * 6) + 500 + k * 113 + i * 59, 4, 236); } for (k = 0; k < 4; k++) cap(x[k], y[k], .7f, x[(k + 1) & 3], y[(k + 1) & 3], .7f, c, 1); }
        break;
    case 11: for (i = 0; i < W * H; i++) fb[i] = C(0x01060c); for (i = 0; i < 7; i++) { float x0 = 0, y0 = 0; u32 c = hsv(.48f + i * .03f + .05f * sn(st * .3f), .7f, 1); for (j = 0; j < 46; j++) { float u = j * .14f, r = 58 + 26 * sn(u * 2 + st * .9f + i * .5f) + i * 3, x = 120 + cs(u + st * .25f + i * .12f) * r * 1.15f, y = 120 + sn(u + st * .25f + i * .12f) * r * .8f; if (j) { cap(x0, y0, 3.4f, x, y, 3.4f, c, .10f); cap(x0, y0, .9f, x, y, .9f, mixc(c, C(0xffffff), .3f), .5f); } x0 = x; y0 = y; } }
        for (i = 26; i > 0; i -= 3) disc(120, 120, i, C(0x60ffe0), .07f); bevel(96, 108, 44, 22, C(0x10181c), 1); rect(141, 114, 4, 10, C(0x9aa4a8), 1); rect(98, 110, 3, 18, ((int)(st * 2) & 1) ? C(0xff3020) : C(0x300806), 1); tc(2, 121, 114, "1%", C(0xffffff)); if (st > 7) tc(2, 120, 206, "ENERGIE: OP", C(0x70d8c8));
        break;
    case 12: { static const char *Q[] = { "SJAAK", "EIKEL", "3D HE", "VISTA", "DUIZELIG", "LUL" }; static uint8_t mk[24][100]; static int lw, lq = -1; int q = (int)(st / 5) % 6, l, x, y; float a = st * 1.35f, c = cs(a), s = sn(a), k; if (q != lq) { int w = tw(0, Q[q], 0); lq = q; lw = w; rect(0, 0, 100, 24, C(0), 1); tx(0, 0, 0, Q[q], C(0xffffff)); for (y = 0; y < 24; y++) for (x = 0; x < 100; x++) mk[y][x] = x < w && (fb[y * W + x] & 255) > 110; }
        for (y = 0; y < H; y++) { u32 v = mixc(C(0x000010), C(0x10204a), y / 240.f); for (x = 0; x < W; x++) fb[y * W + x] = v; } k = minf(3.6f, 190.f / lw); for (l = 0; l < 11; l++) { int d = c > 0 ? l - 5 : 5 - l; u32 col = l == 10 ? mixc(hsv(st * .05f, .7f, 1), C(0xffffff), .25f * absf(s)) : scl(hsv(st * .05f, .85f, .85f), .35f + l * .03f); for (y = 0; y < 24; y++) for (x = 0; x < lw; x++) if (mk[y][x]) { float X = (x - lw * .5f) * k, Z = d * 2.6f, zz = 260 / (260 + X * s - Z * c); if (Z * c < -99) continue; rect(120 + (X * c + Z * s) * zz, 118 + sn(st * .8f) * 26 + (y - 12) * k * zz, absf(c) * k * zz + 1.2f, k * zz + .9f, col, 1); } } break; }
    case 13: { static const char *N[] = { "DEN HELDER, 1991", "DEN HELDER, 1992", "MIJN DUIM, 1993", "DEN HELDER, 1994" }; int q = (int)(st / 5.2f) & 3; float u = st / 5.2f, z; u -= fli(u); z = u * 14; for (i = 0; i < W * H; i++) fb[i] = C(0x16181c); rect(16, 14, 208, 194, C(0xf4f0e6), 1);
        for (j = 24; j < 174; j++) for (i = 26; i < 214; i++) fb[j * W + i] = j < 110 ? mixc(q == 1 ? C(0x6a7480) : q == 3 ? C(0x201c40) : C(0x4aa0e0), q == 3 ? C(0xe87840) : C(0xd8ecf4), (j - 24) / 86.f) : j < 132 ? mixc(C(0x2a6a94), C(0x5a9ab0), (j - 110) / 22.f) : C(0xdcc48c);
        if (q != 2) { float x = 168 - z; disc(q == 3 ? 60 : 56, q == 3 ? 98 : 46, 11, q == 1 ? C(0x9aa4ae) : C(0xffe078), 1); rect(x, 54, 14, 78, C(0xc02a20), 1); for (i = 0; i < 6; i++) rect(x, 60 + i * 13, 14, 1, C(0x801810), 1); rect(x + 9, 54, 5, 78, C(0x8a1c14), 1); rect(x - 2, 48, 18, 7, C(0xf0f0f0), 1); half(x + 7, 48, 8, 8, C(0x9a1c14), 1); if (q == 3) tri(x + 7, 50, 26, 30, 26, 52, C(0xfff0a0), .5f); box_(88 + z, 146, 1, q == 0); if (q == 1) for (i = 0; i < 40; i++) cap(28 + (i * 47) % 180, 26 + (i * 31 + (int)(st * 160)) % 138, .5f, 26 + (i * 47) % 180, 34 + (i * 31 + (int)(st * 160)) % 138, .5f, C(0xc0ccd8), .8f); }
        else { ell(150, 110, 74 , 90, C(0xe89880), 1); ell(140, 96, 58, 66, C(0xf4b09a), 1); for (i = 0; i < 5; i++) ring(136, 90, 12 + i * 9, 1.6f, C(0xd88870), .5f); rect(214, 14, 10, 194, C(0xf4f0e6), 1); rect(224, 0, 16, 240, C(0x16181c), 1); rect(26, 174, 198, 34, C(0xf4f0e6), 1); rect(16, 208, 224, 32, C(0x16181c), 1); rect(26, 14, 188, 10, C(0xf4f0e6), 1); }
        tc(0, 120, 180, N[q], C(0x303440)); if (u < .06f) rect(0, 0, W, H, C(0xffffff), 1 - u / .06f); break; }
    case 14: for (i = 0; i < W * H; i++) fb[i] = C(0x000000); if (st > 14 && st < 18) tc(2, 120, 116, "NOG STEEDS LEEG", C(0x3a4048)); if (st > 24 && st < 28) tc(2, 120, 116, "WAT VERWACHT JE NOU?", C(0x3a4048)); if (st > 33) { disc(20 + (st - 33) * 30, 180 + sn(st * 9) * 2, 2, C(0x30343a), 1); }
        break;
    case 15: { float q = sst(1, 3, st); for (j = 0; j < H; j++) for (i = 0; i < W; i++) { float d = ((i - 120) * (i - 120) * .4f + (j - 96) * (j - 96)) * .00011f; fb[j * W + i] = mixc(C(0x1a6a7a), C(0x02080e), cl01(d + .25f * (1 - q))); } for (i = 0; i < 3; i++) { float a = st * .3f + i * 1.1f; cap(-20, 150 + sn(a) * 40, 9, 260, 70 + cs(a * 1.3f) * 50, 2, C(0x60e8d0), .10f); }
        for (i = 60; i > 40; i -= 3) disc(120, 92, i, C(0x9af0ff), .05f * q); disc(120, 92, 41, C(0x0a2c3a), 1); { Face f_ = F; f_.open = q; f_.lid = 0; f_.hue = -1; f_.glow = 1; f_.px = sn(st) * 7; f_.py = cs(st * .7f) * 5; lox = 120 - EX; loy = 92 - EY; lylim = H; lens(&f_, .2f); lox = loy = 0; lylim = 200; } ell(120, 68, 28, 13, C(0xffffff), .28f);
        tc(0, 120, 144, "SJAAK VISTA", mixc(C(0x103844), C(0xffffff), q)); if (st > 4) { bevel(70, 170, 100, 10, C(0x081418), 1); { float u = st * .5f; u -= fli(u); rect(72 + u * 78, 172, 18, 6, C(0x58e8a8), 1); } sprintf(b, "BEZIG... NOG %d JAAR", 3 + (int)(st / 3)); tc(2, 120, 186, b, C(0x9ac8d0)); } break; }
    }
    if (deep == 2) { float s = shk; if (s > 0.02f) shift((int)(shx * 16 + (rnd((int)(T * 40), 1) - .5f) * 18 * s), (int)((rnd((int)(T * 40), 2) - .5f) * 14 * s)); rect(0, 0, W, 26, C(0x0a0b0e), 1); tx(2, 8, 2, "SCHUD SJAAK WAKKER", C(0xffffff)); tx(2, 150, 2, ((int)(T * 6) & 1) ? "< > < > < >" : "> < > < > <", C(0xffc040)); bevel(8, 13, 224, 11, C(0x202428), 1); rect(10, 15, 219 * cl01(shk), 7, shk > .7f ? C(0xff5030) : C(0x50d070), 1); }
}
static int sav_press(int b)                                                          /* 1: he sleeps on */
{
    if (!deep) return 0;
    if (deep == 1) { deep = 2; shk = .1f; shq = 0; shb = b; shx = b == B_LEFT ? -1 : 1; if (cur >= 0) hush(); start_(pick(P_NAPNO)); return 1; }
    shk += b == shb ? .05f : .115f; shx = b == B_LEFT || b == B_L ? -1 : b == B_RIGHT || b == B_R ? 1 : shx > 0 ? -1 : 1; shb = b; shq = 0; blip(1, 90 + shk * 160, .5f, .09f, -4);
    if (shk > .5f && (cur < 0 || VO[cur].pool == P_NAPNO)) start_(pick(P_SHAKE)); return shk < 1;
}
static void sav_think(float dt)
{
    shx -= shx * minf(1, dt * 7);
    if (deep == 2) { shk = maxf(0, shk - dt * .2f); if (shk <= 0 && cur < 0) { shq += dt; if (shq > 4) { deep = 1; said = 1; st = 3.1f; start_(V_dz1); } } return; }
    if (!said && st > (sav == 6 ? .3f : 3) && cur < 0) { said = 1; say(V_sv1 + sav - 1); return; }
    if (st > 40 && cur < 0) sav_go(0);
}
