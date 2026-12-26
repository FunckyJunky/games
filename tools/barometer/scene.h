/* scene.h - draws the hotel, the lift, the weather indoors, and the hotel from outside */
#define EYE 88                 /* the camera's height on the screen */
#define FLY 140                /* the floor line of the lift's floor */
typedef struct { int ver, ev, st, at[NG], lf, coins, met, finds, upg, six, spring, done, seen_trailer, guide, vol, voice, over; uint32_t said[NG]; int stars[8]; float time; } Save;
static Save G;
static float T;                                                   /* running time */
static float ly, lv, cam, shake, door, rw[NF][NG], gx[NG], gfl, thT, thFl, swayT, dark_, sixglow;    /* lift height and speed in px, camera, ... */
static int talker = -1, cat_f = -1, tray;
static const u32 SNOWC = 0xe0f0f4ff;
static int fr4(int ch) { int q; if (ch == talker) return ((int)(T * 9) & 1) ? 2 : 0; q = (int)(T * 2 + ch * 1.7f); if ((hsh(q, ch) & 15) == 1) return 3; return ((int)(T * 1.6f + ch * .37f)) & 1; }
static u32 sky(float v, float spring)             /* v 0 top .. 1 horizon */
{
    u32 a = v < .5f ? mixc(C(0x141038), C(0x2c2c68), v * 2) : mixc(C(0x2c2c68), C(0x7a5a92), v * 2 - 1), b = v < .5f ? mixc(C(0x4a9ae0), C(0x9ad4f0), v * 2) : mixc(C(0x9ad4f0), C(0xffe6b0), v * 2 - 1); return mixc(a, b, spring); }
static float ramp_spring(void) { return cl01(G.spring * .01f); }
static void flakes(int n, float x0, float y0, float w, float h, float sp, float wind, int seed, int big)
{
    int i; for (i = 0; i < n; i++) { float a = rnd(i, seed), b = rnd(i, seed + 1), v = .6f + rnd(i, seed + 2) * .8f, y = b + T * sp * v / h, x = a + sn(T * v + i) * 3 / w + T * wind * v / w; x -= fli(x); y -= fli(y); { int X = (int)(x0 + x * w), Y = (int)(y0 + y * h); if (G.spring > 50) { u32 c = i & 1 ? 0xe0ffc0d8 : 0xe0ffe8f0; dot(X, Y, c, 1); if (big && (i & 1)) dot(X + 1, Y, c, 1); } else { dot(X, Y, SNOWC, 1); if (big && i % 3 == 0) { dot(X + 1, Y, SNOWC, 1); dot(X, Y + 1, SNOWC, 1); dot(X + 1, Y + 1, SNOWC, 1); } } } }
}
static void window_view(const Win *w, int x, int y, int f)
{
    int i, j; float sp = ramp_spring(); for (j = 0; j < w->h; j++) { u32 c = sky(.35f + .65f * j / w->h, sp); int yy = y + j; if (yy < clY0 || yy >= clY1) continue; for (i = 0; i < w->w; i++) { int xx = x + i, hill, q = 0; u32 cc = c; if (w->k == 1 && j < 6) { float d = (i - w->w * .5f + .5f) / (w->w * .5f), e = (6 - j) / 6.f; if (d * d + e * e > 1) continue; } hill = (int)(n1((xx + f * 31) * .11f, 5) * 7 + 3); if (f < 7 && w->h - j < hill + (f < 3 ? 5 : 0)) { cc = mixc(C(0xb8c0e8), C(0x7ac060), sp); q = 1; } if (!q && ((xx * 7 + j * 13 + f * 5) % 97) == 0 && j < w->h / 2 && sp < .5f) cc = C(0xffffff); if (xx < W) { fb[yy * W + xx] = (cc & 0xffffff) | 0xd0000000u; nb[yy * W + xx] = N0; } } }
    { int a = clY0, b = clY1; if (y > clY0) clY0 = y; if (y + w->h < clY1) clY1 = y + w->h; flakes(sp > .5f ? 3 : 7, x, y, w->w, w->h, 9, 2, f * 9 + 3, 0); clY0 = a; clY1 = b; }
}
static float caust(float x, float y) { float a = sn(x * .21f + T * 1.3f) + sn(y * .27f - T * 1.1f + sn(x * .1f + T) * 1.4f) + sn((x + y) * .16f + T * .9f); a = absf(a); return a < .34f ? 1 - a * 2.9f : 0; }
static int yB_of(int f) { return (int)(FLY + cam - f * FH + .5f + 1000) - 1000; }
static void room_draw(int f)
{
    Room *r = &RM[f]; int yB = yB_of(f), yT = yB - RH, x, y, i, m = 0, sealed = f == SIX && !G.six; float b0 = EYE + (yT - EYE) * BK, b1 = EYE + (yB - EYE) * BK; int yb0 = fli(b0 + .5f), yb1 = fli(b1 + .5f); const float *w = rw[f]; float fl[4], wet = w[RAIN], sun = w[SUN], ice = w[FROST], dk;
    static const Win none = { 0 }; (void)none;
    if (yB + 10 <= 0 || yT >= VH) return;
    clY0 = yT < 0 ? 0 : yT; clY1 = yB > VH ? VH : yB; for (i = 0; i < NG; i++) if (G.at[i] == f) m |= 1 << i;
    /* ceiling */
    for (y = clY0; y < clY1 && y < yb0; y++) { float s = (y - EYE) / (float)(yT - EYE); u32 *p = fb + y * W + VX; int xe = 198 + 42 * (yb0 - y) / (yb0 - yT > 0 ? yb0 - yT : 1); if (s < .1f) s = .1f; for (x = VX; x < xe && x < W; x++, p++) { int X = (int)((x - VX) / s); *p = (X % 28 < 4) ? (scl(r->ceil, .7f) & 0xffffff) : r->ceil; nb[y * W + x] = NR(X % 28 == 4 ? -4 : 0, -7); } }
    /* back wall */
    if (yb1 > yb0) for (y = maxf(clY0, yb0); y < clY1 && y < yb1; y++) { int sy = (y - yb0) * WHH / (yb1 - yb0); const u32 *c = r->c + sy * WW; const uint8_t *n = r->n + sy * WW; int o = y * W + VX;
        for (x = 0; x < WW + 2; x++, o++) { int sx = x < WW ? x : WW - 1; u32 q = c[sx]; if (ice > .02f && ntex[((y - yB) & 255) * 256 + x] < ice * (150 + (sy < 14 ? 60 : 0)) - 40) q = mix(q, SH_(0xd4f2ff, 110), 170); fb[o] = q; nb[o] = n[sx]; } }
    for (i = 0; i < r->nw; i++) window_view(&r->w[i], VX + r->w[i].x, yb0 + r->w[i].y, f);
    if ((f == BATHS || wet > .05f || (f == CELLAR && m & (1 << RAIN)))) { float k = f == BATHS ? .55f + .3f * wet : wet * .5f; for (y = maxf(clY0, yb0); y < clY1 && y < yb1; y++) for (x = VX; x < 198; x++) { float c = caust(x, y - yB); if (c > 0) { int o = y * W + x; fb[o] = mix(fb[o], 0x90bff8f0, (int)(c * k * 190)); } } }
    /* side wall */
    for (x = 198; x < W; x++) { float t = (x - 198) / 42.f; int a = fli(b0 + (yT - b0) * t), b = fli(b1 + (yB - b1) * t), md = fli(a + (b - a) * .62f), e = ((x - 198) * (x + 60)) % 1100 < 90; for (y = a < clY0 ? clY0 : a; y < b && y < clY1; y++) { int o = y * W + x; u32 c = y < md ? r->side : r->side2; if (y == md || y == md + 1) c = SH_(0xc09a58, 90); else if (e && y > md) c = scl(c, .8f) & 0xffffff; if (ice > .02f && ntex[((y - yB) & 255) * 256 + ((x * 3) & 255)] < ice * 150 - 40) c = mix(c, SH_(0xd4f2ff, 110), 150); fb[o] = c; nb[o] = NR(-6, y == md ? 3 : 0); } }
    /* floor: every row knows how deep it lies; it mirrors the wall */
    for (y = maxf(clY0, yb1); y < clY1; y++) { float s = (y - EYE) / (float)(yB - EYE), is, zc; int xe, zz, gl = r->gloss + (int)(wet * 110); if (s < .5f) s = .5f; is = 1 / s; zc = (is - 1) * 190; zz = (int)zc; xe = 200 + (yB - yb1 ? 42 * (y - yb1) / (yB - yb1) : 0); if (gl > 127) gl = 127;
        { int sy = yb1 - 1 - (int)((y - yb1) * 1.7f), refl = gl * 150 / 127; if (sy < clY0) refl = 0; for (x = VX; x < xe && x < W; x++) { int X = (int)((x - VX) * is), o = y * W + x; u32 c; int nx = 0, ny = 6, wob = wet > .05f ? (int)(sn(y * 1.7f + x * .11f + T * 4) * 2 * wet) : 0;
            switch (r->fk) { case 1: c = ((X / 13 + zz / 15) & 1) ? r->fa : r->fb; break; case 2: c = ((X + (zz / 8 & 1) * 11) % 22 == 0 || zz % 8 == 0) ? (scl(r->fb, .7f) & 0xffffff) : ((X / 22 + zz / 8) & 1) ? r->fa : r->fb; break; case 3: c = zz < 6 || zz > 50 ? 0x5a3422 : (zz < 12 || zz > 44 || X < 12) ? 0xd8a860 : ((X / 9 + zz / 9) & 1) ? r->fa : r->fb; break; case 4: c = ntex[(zz * 3 & 255) * 256 + (X * 2 & 255)] > 128 ? r->fa : r->fb; break; default: c = jit(r->fa, X / 20, zz / 16, .14f) & 0xffffff; break; }
            if (ice > .02f && ntex[(zz * 4 & 255) * 256 + (X & 255)] < ice * 190 - 30) c = 0xcfeaf6;
            if (r->nw && f != KITCHEN && sun < .5f) { int k, L = X - zz / 2 + 6; for (k = 0; k < r->nw; k++) if (L > r->w[k].x + 5 && L < r->w[k].x + r->w[k].w + 5 && (L - r->w[k].x - 5) % 12 != 0) { c = mix(c, G.spring > 50 ? 0xfff0c8 : 0x9ab4ff, 70); break; } }                 /* the window's light lies on the floor */
            c |= (u32)gl << 24; if (refl) c = mix(c, fb[sy * W + (int)clf(x + wob, VX, 197)], refl / 2); fb[o] = c; nb[o] = NR(nx, ny); } } }
    if (sealed) {                                                                                         /* floor six is boarded up */
        for (y = clY0; y < clY1; y++) for (x = VX; x < W; x++) { int o = y * W + x, q = (y - yT) + (x * 3 / 40) + (int)(rnd((y - yT) / 12, 9) * 3), pl = q / 12, e = q % 12; u32 c = jit(0x6a4a3a, pl, 3, .2f); float g = n1(x * .2f + pl * 17, pl); if (e == 11) { if (sixglow > 0) { fb[o] = mixc(C(0x201018), EM(0xffe8b0), sixglow); nb[o] = N0; continue; } c = 0x1a1018; } else if (g > .66f) c = scl(c, .8f) & 0xffffff; fb[o] = c; nb[o] = NR(0, e == 0 ? 6 : e == 10 ? -6 : 0); }
        for (i = 0; i < 5; i++) { rectc(84 + i * 36, yT + 8, 3, 3, SH_(0x9a9aa4, 120), NR(-2, 4)); rectc(86 + i * 36, yT + 56, 3, 3, SH_(0x9a9aa4, 120), NR(-2, 4)); } rectc(130, yT + 22, 60, 26, SH_(0xc8a050, 90), NR(0, 2)); rectc(132, yT + 24, 56, 22, 0x2a1420, N0); for (i = 0; i < 26; i++) for (x = 0; x < 60; x++) { }
        lclip(VX, yT, W, yB); plight(120, yT + 10, 90, 0x90a0ff, .35f); if (sixglow > 0) plight(160, yT + 40, 130, 0xffd8a0, sixglow * .8f); goto end; }
    /* furniture, far to near, each with its mirror image and its shadow */
    for (i = 0; i < r->no; i++) { Obj *o = &r->o[i]; float s = 1 - (1 - BK) * (1 - o->z); int ox = (int)(VX + (o->x - VX) * s), oy = (int)(EYE + (yB - EYE) * s); if (oy - o->s.h > clY1) continue; if (f == BALL && i == 1) { blit(&o->s, ox + (int)(sn(T * 1.2f) * w[WIND] * 2), oy - 19, 0, 1, 0, 0, T); continue; } if (oy > yb1 - 2 && yB > EYE) { shade_ell(ox + 4, oy, o->s.w * .5f, 3.4f, .7f); if (r->gloss > 40 || wet > .3f) blit(&o->s, ox, oy, 0, (r->gloss + wet * 60) / 420.f, 1, wet, T); } blit(&o->s, ox, oy, 0, 1, 0, 0, T); }
    if (f == BATHS) { float s = .78f; int ox = (int)(VX + (156 - VX) * s), oy = (int)(EYE + (yB - EYE) * s); for (i = 0; i < 5; i++) { float q = T * .35f + i * .2f; q -= fli(q); lclip(VX, yT, W, yB); fogput(ox - 22 + i * 11 + sn(T + i) * 4, oy - 24 - q * 26, 12, 8, 70 * (1 - q) * q * 4); } }
    if (f == KITCHEN) { lclip(VX, yT, W, yB); for (i = 0; i < 3; i++) { float q = T * .5f + i * .33f; q -= fli(q); fogput(113 + sn(T * 2 + i) * 3, yb1 - 34 - q * 18, 9, 6, 80 * (1 - q)); } }
    /* staff */
    { static const int st[NF] = { CAT, VANE, COOK, FELIX, -1, PAGE, BO, -1 }; static const uint8_t sx[NF] = { 160, 214, 206, 214, 0, 216, 218, 0 }; int c = st[f]; if (cat_f >= 0) { if (f == CELLAR && cat_f != CELLAR) c = -1; if (f == cat_f && f != CELLAR) { int X = 150 + (int)(sn(T * 9) * 2); shade_ell(X, yB - 4, 8, 2.4f, .7f); blit(&WS[CAT][fr4(CAT)], X, yB - 4, 0, 1, 0, 0, T); rectc(X - 9, yB - 14, 7, 5, 0xf4ecd8, NR(0, 4)); } } if (c >= 0) { int X = sx[f], Y = yB - 5, fr = fr4(c); if (yB > EYE) { shade_ell(X, Y, 9, 2.6f, .7f); if (r->gloss > 40 || wet > .3f) blit(&WS[c][fr], X, Y, 1, r->gloss / 380.f, 1, wet, T); } blit(&WS[c][fr], X, Y, 1, 1, 0, 0, T); } }
    /* guests */
    for (i = 0; i < NG; i++) if (m >> i & 1) { int X = (int)gx[i], Y = yB - 3, fr = fr4(i), hop = 0; float tx = gx[i]; if (X < VX - 4) continue; (void)tx; if (absf(gfl) > 9) hop = 0; if (yB > EYE) { shade_ell(X, Y, i == THUNDER ? 13 : 9, 3, .75f); if (r->gloss > 40 || wet > .3f) blit(&WS[i][fr], X, Y, 0, r->gloss / 360.f + wet * .1f, 1, wet, T); } if (i == SUN) hop = (int)(sn(T * 2) * 1.4f + 1.4f); if (i == WIND) hop = (int)(sn(T * 5) * 2 + 2); blit(&WS[i][fr], X, Y - hop, 0, i == FOG ? .92f : 1, 0, 0, T); }
    /* weather indoors */
    if (wet > .05f) { int n = (int)(wet * 26); for (i = 0; i < n; i++) { float q = rnd(i, 71) + T * (1.5f + rnd(i, 72)); int X = VX + 4 + (int)(rnd(i, 73 + (int)q) * 168), Y; q -= fli(q); Y = yT + 4 + (int)(q * 64); dot(X, Y, 0xb0a8d0ff, .8f); dot(X, Y + 1, 0xb0a8d0ff, .8f); dot(X, Y + 2, 0xb0a8d0ff, .5f); if (q > .93f) { dot(X - 2, yB - 3, 0xc0d8f0ff, 1); dot(X + 2, yB - 3, 0xc0d8f0ff, 1); dot(X - 1, yB - 5, 0xc0d8f0ff, 1); } } }
    if (ice > .3f) for (i = 0; i < 9; i++) { float q = rnd(i, 81) + T * .22f; q -= fli(q); dot(VX + 6 + (int)(rnd(i, 82) * 164 + sn(T + i) * 5), yT + (int)(q * 66), 0xf0ffffff, 1); }
    if (w[WIND] > .3f) for (i = 0; i < 7; i++) { float q = rnd(i, 91) + T * (.4f + .2f * rnd(i, 92)); int X, Y; q -= fli(q); X = VX + (int)(q * 176); Y = yT + 14 + (int)(rnd(i, 93) * 40 + sn(q * 12 + i) * 7); if (((int)(T * 7) + i) & 1) rectc(X, Y, 4, 2, 0xf4ecd8, NR(0, 5)); else rectc(X + 1, Y - 1, 2, 4, 0xd8ccb8, NR(4, 0)); }
    if (sun > .3f) for (i = 0; i < 8; i++) { float q = rnd(i, 61) + T * .12f; q -= fli(q); dot(VX + 8 + (int)(rnd(i, 62) * 158 + sn(T * .7f + i) * 6), yB - 6 - (int)(q * 58), 0xf0ffe8a0, .9f); }     /* gold dust */
    /* light */
    lclip(VX, yT, W, yB); dk = (1 - .25f * wet) * (1 - .3f * w[FOG]) * (1 - .3f * w[THUNDER]) * (1 - dark_ * (f == CELLAR ? .3f : .8f));
    fl[0] = 1; fl[1] = .95f + .05f * n1(T * 7, 1); fl[2] = .8f + .3f * n1(T * 8, f + 2); fl[3] = .85f + .15f * sn(T * 2);
    for (i = 0; i < r->nl; i++) { Lamp *l = &r->l[i]; plight(l->x, yT + l->y, l->r, l->c, l->k * fl[l->fl] * (l->fl == 2 ? 1 : dk)); }
    for (i = 0; i < r->nw; i++) plight(VX + r->w[i].x + r->w[i].w / 2, yb0 + r->w[i].y + 14, 62, G.spring > 50 ? 0xffe8b0 : 0x86a4ff, .36f + .3f * ramp_spring());
    if (sun > .02f) { float X = G.at[SUN] == f ? gx[SUN] : 110; plight(X, yB - 22, 150, 0xffc860, sun * 1.15f); }
    if (ice > .02f) plight(G.at[FROST] == f ? gx[FROST] : 110, yB - 30, 110, 0x70b8ff, ice * .5f);
    if (w[THUNDER] > .02f) plight(G.at[THUNDER] == f ? gx[THUNDER] : 110, yB - 26, 110, 0xa088ff, w[THUNDER] * (.35f + thFl * 1.3f));
    if (w[FOG] > .02f) { for (i = 0; i < 6; i++) fogput(VX + 20 + i * 30 + sn(T * .3f + i * 2) * 14, yB - 12 - (i % 3) * 13 + sn(T * .4f + i) * 5, 46, 19, w[FOG] * 105); }
    else for (i = 0; i < 3; i++) fogput(VX + 40 + i * 60, yB - 2, 50, 8, 16);
end:
    /* the edge of the next floor */
    clY0 = 0; clY1 = VH; for (y = yB; y < yB + FH - RH; y++) if (y >= 0 && y < VH) for (x = VX; x < W; x++) { int e = y - yB; u32 c = e == 0 ? SH_(0xf0c878, 120) : e == 1 ? SH_(0xb8883c, 100) : e < 8 ? ((x + 3) % 20 < 2 ? 0x3a1c28 : 0x542838) : SH_(0xa87c38, 90); fb[y * W + x] = c; nb[y * W + x] = NR(0, e == 0 ? 7 : e == 2 ? -3 : e == 8 ? 4 : 0); }
    lclip(VX, yB, W, yB + 10); plight(150, yB - 4, 120, 0xffd0a0, .5f);
}

/* ---- the lift ---- */
static Sp CAB, CAGE, BOWL; static int cab_upg = -1;
static void cabin_bake(void)
{
    int i; pn = 0; bx(-31, -68, 62, 68, 0, SH_(0x6a3a24, 50)); for (i = 0; i < 4; i++) bx(-29 + i * 15, -24, 13, 19, 1, SH_(0x8a5030, 60)); bx(-31, -27, 62, 2, 2, SH_(0xe0b058, 120)); bx(-20, -60, 40, 28, 1, SH_(0xe0b058, 110)); bx(-18, -58, 36, 24, 2, SH_(0x7a8aa8, 127)); for (i = 0; i < 9; i++) bx(-14 + i, -38 - i * 2, 3, 2, 3, SH_(0xb8c8e0, 127));
    bx(-31, -68, 62, 4, 3, SH_(0xe0b058, 110)); if (G.upg & 1) { bx(-31, -5, 62, 5, 4, 0xb02a40); bx(-31, -5, 62, 1, 5, SH_(0xf0c878, 110)); } else bx(-31, -4, 62, 4, 4, 0x4a2c22);
    tz(0, -66, 8, -60, 16, 5, SH_(0xf0c060, 110)); el(0, -60, 6, 5, 3, EM(0xfff0b8)); if (G.upg & 2) { for (i = 0; i < 9; i++) el(-28 + i * 7, -62 + (i & 1), 5, 1.6f, 1.6f, i % 3 == 0 ? EM(0xff8a6a) : i % 3 == 1 ? EM(0xffe070) : EM(0x7ae0ff)); }
    if (G.upg & 4) { bx(18, -36, 11, 9, 4, SH_(0x8a4a2a, 60)); el(23.5f, -32, 6, 3.4f, 3.4f, 0xe8d0a0); bx(19, -29.6f, 9, 1, 8, EM(0xffd060)); }
    cp(-28, -14, 1.2f, -24, -20, 1, 5, SH_(0xe0b058, 120)); el(-24, -21, 6, 2, 2, 0xd23434); CAB = bake(64, 70, 32, 69, 1, 0);
    pn = 0; bx(-32, -69, 3, 69, 5, SH_(0xf0c878, 120)); bx(29, -69, 3, 69, 5, SH_(0xf0c878, 120)); bx(-32, -70, 64, 5, 6, SH_(0xf0c878, 120)); bx(-32, -2, 64, 4, 6, SH_(0xc89448, 120)); el(0, -68, 7, 6, 3, SH_(0xffe098, 120)); CAGE = bake(66, 74, 33, 71, 1, 1); pn = 0; tz(0, -7, 14, 0, 8, 3, SH_(0xf4f0ea, 100)); bx(-6, -8, 12, 2, 4, 0xf08a3a); tz(0, -1, 18, 1, 18, 5, SH_(0xd8b060, 120)); BOWL = bake(24, 14, 12, 11, 1, 1); cab_upg = G.upg;
}
static int lift_n(void) { int i, n = 0; for (i = 0; i < NG; i++) n += G.at[i] == -1; return n; }
static int lift_mask(void) { int i, n = 0; for (i = 0; i < NG; i++) if (G.at[i] == -1) n |= 1 << i; return n; }
static int fx_on; static float fx_k;                     /* what the guests make together, 0..1 */
static void mix_fx(int id, float x, float y, float w, float h, float k);
static void shaft_draw(void)
{
    int x, y, i, cw, yl = (int)(FLY + cam - ly + 1000.5f) - 1000, m = lift_mask(), n = lift_n(), j; float cs_ = cam; int yr = yB_of(NF - 1) - RH - 16;
    if (cab_upg != G.upg) { cabin_bake(); }
    if (yr < 0) yr = 0; for (y = yr; y < VH; y++) { int wy = (int)(cs_ + FLY - y + 4000), row = wy / 7, br; for (x = 0; x < VX; x++) { int o = y * W + x, e = (x + (row & 1) * 8) % 16; br = e == 15 || wy % 7 == 0; fb[o] = br ? 0x241a2c : jit(0x54424e, (x + (row & 1) * 8) / 16, row, .15f); nb[o] = br ? N0 : NR(e == 0 ? -4 : e == 14 ? 4 : 0, wy % 7 == 6 ? 5 : wy % 7 == 1 ? -4 : 0); } }
    rectc(3, yr, 3, VH, SH_(0x8a94a8, 120), NR(-3, 0)); rectc(60, yr, 3, VH, SH_(0x8a94a8, 120), NR(3, 0));
    cw = (int)(FLY + cam - (7 * FH - ly) + 1000) - 1000; rectc(48, yr, 1, cw - 60 > yr ? cw - 60 - yr : 0, 0x20182a, N0); rectc(42, cw - 60, 14, 34, SH_(0x5a6474, 90), NR(0, 2)); rectc(42, cw - 60, 14, 2, SH_(0x9aa4b4, 90), NR(0, 6));
    rectc(31, yr, 1, yl - 68 > yr ? yl - 68 - yr : 0, SH_(0xb0b8c8, 120), NR(-4, 0)); rectc(34, yr, 1, yl - 68 > yr ? yl - 68 - yr : 0, SH_(0x808898, 120), NR(3, 0));
    if (yr > 0) rectc(0, yr, VX, 3, SH_(0xd8a850, 100), NR(0, 6)); lclip(0, yr, VX, VH); for (i = 0; i < NF; i++) { int yf = yB_of(i); if (yf < -20 || yf > VH + 80) continue; plight(62, yf - 40, 56, i == SIX && !G.six ? 0x8090ff : 0xffc070, .5f * (1 - dark_ * .7f)); }
    /* the cabin */
    { int X = 33 + (int)(sn(swayT) * shake), hot = m >> SUN & 1, k = 0, sp = n > 3 ? 8 : n == 3 ? 14 : 16, bob = absf(lv) > 60 ? ((int)(T * 11) & 1) : 0; blit(&CAB, X, yl, 0, 1, 0, 0, T); blit(&WS[YOU][fr4(YOU)], X - 22, yl - 3, 0, 1, 0, 0, T);
      for (j = 0; j < 2; j++) { k = 0; for (i = 0; i < NG; i++) if (m >> i & 1) { float tx = X - (n > 3 ? 14 : 5) + k * sp; k++; gx[i] += (tx - gx[i]) * .18f; if ((j == 0) != (n > 3 ? (k & 1) : i == THUNDER || i == FOG)) continue; blit(&WS[i][fr4(i)], (int)gx[i], yl - 3 - (i == SUN ? 1 : 0) - bob * (i & 1) - (n > 3 && (k & 1) ? 7 : 0), 0, i == FOG ? .92f : 1, 0, 0, T); } }
      if (tray) { blit(&BOWL, X + 17, yl - 4, 0, 1, 0, 0, T); lclip(4, yl - 66, 63, yl); for (i = 0; i < 2; i++) { float q = T * .7f + i * .5f; q -= fli(q); fogput(X + 17 + sn(T * 3 + i) * 3, yl - 14 - q * 18, 8, 6, 110 * (1 - q)); } }
      if (door < .95f) { int wd = (int)(29 * (1 - door)); for (y = yl - 64; y < yl - 2; y++) if (y >= 0 && y < VH) for (x = 0; x < wd * 2; x++) { int q = (int)(x / (1 - door * .8f)), xx = X + 29 - x; if (((q + (y - yl + 200)) % 12 == 0 || (q - (y - yl) + 400) % 12 == 0) && xx >= 0 && xx < VX) { fb[y * W + xx] = SH_(0xd8a850, 120); nb[y * W + xx] = NR(-2, 3); } } }
      blit(&CAGE, X, yl, 0, 1, 0, 0, T);
      if (fx_on >= 0 && fx_k > 0) { lclip(4, yl - 66, 63, yl); mix_fx(fx_on, 5, yl - 64, 57, 60, fx_k); }
      lclip(2, yl - 70, VX - 1, yl + 2); plight(X, yl - 56, 78, 0xffd49a, (.95f + (G.upg & 2 ? .2f : 0)) * (1 - dark_ * .75f) * (1 - .3f * (m >> FOG & 1)) * (.96f + .04f * n1(T * 6, 4)));
      if (hot) plight(gx[SUN], yl - 20, 90, 0xffc860, .8f);
      if (m >> FROST & 1) plight(gx[FROST], yl - 30, 60, 0x80d0ff, .6f);
      if (m >> THUNDER & 1) plight(gx[THUNDER], yl - 26, 70, 0xa088ff, .25f + thFl);
      if (m >> FOG & 1) { fogput(X - 10 + sn(T) * 6, yl - 14, 34, 18, 95); fogput(X + 14 - sn(T * .8f) * 6, yl - 34, 30, 16, 80); }
      if (m >> RAIN & 1) for (i = 0; i < 7; i++) { float q = rnd(i, 31) + T * 1.8f; int xx = (int)gx[RAIN] - 7 + (int)(rnd(i, 32 + (int)q) * 15); q -= fli(q); dot(xx, yl - 34 + (int)(q * 30), 0xc0b8dcff, .9f); dot(xx, yl - 33 + (int)(q * 30), 0xc0b8dcff, .9f); }
      /* light falls out of the lift into the room */
      for (i = 0; i < NF; i++) { int yf = yB_of(i); if (absf(yf - yl) < 60) { lclip(VX, yf - RH, 150, yf); plight(60, yl - 34, 84, hot ? 0xffd070 : 0xffcc90, .55f * (.35f + .65f * door)); } } }
}
static void (*actor_hook)(void);
static void hotel_draw(void)
{
    int f, y, x; lights_clear(); clY0 = 0; clY1 = VH;
    { int yr = yB_of(NF - 1) - RH, yg = yB_of(0) + 10; if (yr > 0) { float sp = ramp_spring(); for (y = 0; y < yr && y < VH; y++) { u32 c = (sky(cl01(1 - (yr - y) / 260.f), sp) & 0xffffff) | 0xd8000000u; for (x = 0; x < W; x++) { fb[y * W + x] = c; nb[y * W + x] = N0; } } for (x = 0; x < W; x += 3) { int s = 3 + (int)(n1(x * .05f, 8) * 7 * (1 - sp)); rectc(x, yr - s, 3, s + 1, sp > .5f ? 0x9a5a48 : 0xe4ecff, NR(0, 7)); } if (yr < VH) flakes(24, 0, yr - 240, W, 240, 26, 8, 4, 1); lclip(0, 0, W, yr); plight(180, 0, 200, sp > .5f ? 0xffe0a0 : 0x90a8ff, .7f); }
      if (yg < VH) for (y = yg < 0 ? 0 : yg; y < VH; y++) for (x = VX; x < W; x++) { fb[y * W + x] = ntex[((y - yg) * 3 & 255) * 256 + x] > 150 ? 0x4a3440 : 0x3a2834; nb[y * W + x] = NR(0, (y - yg) < 2 ? 5 : 0); } }
    for (f = 0; f < NF; f++) room_draw(f);
    shaft_draw(); if (actor_hook) actor_hook(); resolve(0, VH, 0xb8b0d0);
}

/* ---- what two weathers make ---- */
enum { MX_RAINBOW, MX_SNOW, MX_DRIZZLE, MX_BROLLY, MX_STORM, MX_MELT, MX_GOLD, MX_SUMMER, MX_HEAT, MX_ICEFL, MX_BLIZ, MX_HAIL, MX_BLOWN, MX_LULL, MX_DRUM, NMX };
static const uint8_t MXA[NMX] = { RAIN, RAIN, RAIN, RAIN, RAIN, SUN, SUN, SUN, SUN, FROST, FROST, FROST, FOG, FOG, WIND }, MXB[NMX] = { SUN, FROST, FOG, WIND, THUNDER, FROST, FOG, WIND, THUNDER, FOG, WIND, THUNDER, WIND, THUNDER, THUNDER };
static int mix_of(int m) { int i; for (i = 0; i < NMX; i++) if (m == ((1 << MXA[i]) | (1 << MXB[i]))) return i; return -1; }
static void mix_fx(int id, float x, float y, float w, float h, float k)
{
    int i, j; float cx = x + w * .5f, by = y + h;
    switch (id) {
    case MX_RAINBOW: { static const u32 RC[6] = { 0xe0ff5a5a, 0xe0ffa040, 0xe0ffe860, 0xe060e080, 0xe058b0ff, 0xe0a878ff }; float R = w * .62f; for (j = 0; j < 6; j++) { int n = (int)(R * 5); for (i = 0; i <= n * k; i++) { float a = -1.45f + 2.9f * i / n, r = R - j * maxf(1.6f, w * .028f); int yy = (int)(by - h * .22f - cs(a) * r * .95f), xx = (int)(cx + sn(a) * r); if (xx >= x && xx < x + w && yy >= y) { dot(xx, yy, RC[j], .85f); if (w > 100) { dot(xx + 1, yy, RC[j], .85f); dot(xx, yy + 1, RC[j], .85f); dot(xx + 1, yy + 1, RC[j], .85f); } } } } plight(cx, y + h * .4f, w, 0xffe0f0, .5f * k); break; }
    case MX_SNOW: case MX_BLIZ: flakes((int)((id == MX_BLIZ ? 34 : 24) * k * (w > 100 ? 2 : 1)), x, y, w, h, id == MX_BLIZ ? 40 : 16, id == MX_BLIZ ? 70 : 3, 200, w > 100); plight(cx, y + h * .4f, w, 0xb0d8ff, .5f * k); break;
    case MX_DRIZZLE: fogput(cx, by - 10, w * .6f, h * .3f, 100 * k); for (i = 0; i < 16 * k; i++) { float q = rnd(i, 210) + T * .8f; q -= fli(q); dot((int)(x + rnd(i, 211) * w), (int)(y + q * h), 0xc0c0d8ff, .8f); } break;
    case MX_BROLLY: for (i = 0; i < 18 * k; i++) { float q = rnd(i, 220) + T * 1.7f, X; q -= fli(q); X = rnd(i, 221) + q; X -= fli(X); for (j = 0; j < 3; j++) dot((int)(x + X * w + j), (int)(y + q * h + (j >> 1)), 0xc0a8d0ff, .8f); } break;
    case MX_STORM: for (i = 0; i < 22 * k; i++) { float q = rnd(i, 230) + T * 2.2f; q -= fli(q); for (j = 0; j < 3; j++) dot((int)(x + rnd(i, 231) * w), (int)(y + q * h + j), 0xb0a0b8ff, .8f); } if (thFl > .15f) { float X = cx + (rnd((int)thT, 5) - .5f) * w * .5f; for (j = 0; j < h * .7f; j++) { X += (rnd(j / 4, (int)thT + 40) - .5f) * 3; dot((int)X, (int)y + j, 0xfffff0b0, 1); dot((int)X + 1, (int)y + j, 0xffffe070, 1); } } plight(cx, y + 12, w * 1.6f, 0xb0a0ff, .3f + thFl * k); break;
    case MX_MELT: for (i = 0; i < 20 * k; i++) { float q = rnd(i, 240) + T * 1.2f; q -= fli(q); dot((int)(cx - 9 + rnd(i, 241) * 18), (int)(by - 30 + q * 28), 0xd090e0ff, 1); } for (i = 0; i < 3; i++) fogput(cx + sn(T * 2 + i * 2) * 14, y + 20 + i * 8, 16, 9, 90 * k); break;
    case MX_GOLD: for (i = 0; i < 3; i++) fogput(cx + sn(T * .7f + i * 2) * w * .2f, y + h * (.35f + .2f * i), w * .5f, h * .16f, 80 * k); for (i = 0; i < 5; i++) for (j = 0; j < h; j++) { int xx = (int)(x + w * .1f + i * w * .2f + (h - j) * .3f); if (((j + i) & 1) && xx >= x && xx < x + w) dot(xx, (int)y + j, 0xc0ffd880, .45f * k); } plight(cx, y, w * 1.8f, 0xffc040, .9f * k); break;
    case MX_SUMMER: for (i = 0; i < 14 * k; i++) { float q = rnd(i, 250) + T * .5f; int X, Y; q -= fli(q); X = (int)(x + q * w); Y = (int)(y + rnd(i, 251) * h * .8f + sn(q * 9 + i) * 5); dot(X, Y, i & 1 ? 0xe0ffd060 : 0xe0ff90a0, 1); dot(X + 1, Y, i & 1 ? 0xe0fff0a0 : 0xe0ffc0c8, 1); } plight(cx, y + h * .4f, w * 1.4f, 0xffb060, .7f * k); break;
    case MX_HEAT: plight(cx, y + 14, w * 1.4f, 0xff9050, (.3f + thFl) * k); break;
    case MX_ICEFL: for (i = 0; i < 7 * k; i++) { float X = x + w * (.08f + .14f * i), Y = y + h * (.15f + .5f * rnd(i, 260)), R = (3 + rnd(i, 261) * 4) * (w > 100 ? 1.8f : 1); for (j = 0; j < 6; j++) { int q; for (q = 0; q < R; q++) dot((int)(X + sn(j * 1.047f) * q), (int)(Y + cs(j * 1.047f) * q), 0xe8d8f8ff, 1); } } plight(cx, y + 20, w * 1.2f, 0x90e0ff, .7f * k); break;
    case MX_HAIL: for (i = 0; i < 16 * k; i++) { float q = rnd(i, 270) + T * 2; int X, Y; q -= fli(q); X = (int)(x + rnd(i, 271) * w); Y = (int)(y + (q < .8f ? q * 1.25f : 1 - sn((q - .8f) * 15.7f) * .1f) * (h - 4)); dot(X, Y, 0xe0f0f8ff, 1); dot(X + 1, Y, 0xe0f0f8ff, 1); dot(X, Y + 1, 0xe0c0d8f0, 1); dot(X + 1, Y + 1, 0xe0c0d8f0, 1); } break;
    case MX_BLOWN: for (i = 0; i < 4; i++) { float q = T * 2 + i * .25f; q -= fli(q); fogput(x + q * w, y + 14 + i * 12, 16, 9, 120 * (1 - q) * k); } break;
    case MX_LULL: for (i = 0; i < 3; i++) fogput(cx + sn(T * .5f + i * 2) * w * .25f, by - 10 - i * 12, w * .5f, 12, 90 * k); for (i = 0; i < 4; i++) { float q = T * .3f + i * .25f; int X, Y; q -= fli(q); X = (int)(cx - w * .3f + i * w * .2f + sn(q * 8) * 3); Y = (int)(by - 20 - q * h * .6f); for (j = 0; j < 4; j++) { dot(X + j, Y, 0xe0e0d0ff, 1 - q); dot(X + 3 - j, Y + j, 0xe0e0d0ff, 1 - q); dot(X + j, Y + 3, 0xe0e0d0ff, 1 - q); } } plight(cx, by - 20, w, 0x9080ff, (.4f + thFl * .4f) * k); break;
    case MX_DRUM: for (i = 0; i < 3; i++) { float q = T * 1.6f + i * .33f; q -= fli(q); for (j = 0; j < 40; j++) { float a = j * .157f; int X = (int)(cx + sn(a) * q * w * .6f), Y = (int)(y + h * .5f + cs(a) * q * h * .5f); if (X >= x && X < x + w) dot(X, Y, 0xe0ffe0a0, (1 - q) * k); } } plight(cx, y + 20, w * 1.4f, 0xb090ff, (.3f + thFl) * k); break;
    }
}

/* ---- outside: the hotel on its hill ---- */
static void outside(float px_, float py_, int lit, float spr, int noname)       /* py_: how far the camera has climbed, 0 street .. 1 sky; lit: how many floors have light */
{
    int x, y, f, i, base = 176 + (int)(py_ * 130), ho = (int)(px_ * 10); G.spring = (int)(spr * 100); lights_clear(); clY0 = 0; clY1 = H;
    for (y = 0; y < H; y++) { u32 c = (sky(cl01((y + (1 - py_) * 90) / 260.f), spr) & 0xffffff) | 0xe0000000u; for (x = 0; x < W; x++) { fb[y * W + x] = c; nb[y * W + x] = N0; } }
    if (spr < .5f) for (i = 0; i < 40; i++) { int X = (int)(rnd(i, 1) * W), Y = (int)(rnd(i, 2) * 130 + py_ * 20); if (((int)(T * 2) + i) % 9) dot(X, Y, 0xffc8c8f0, .8f); }
    { float mx = 196 - px_ * 4, my = 34 + py_ * 24; ell(mx, my, 15, 15, EM(spr > .5f ? 0xfff0a0 : 0xf4ecd8), 1); if (spr < .5f) ell(mx + 5, my - 3, 13, 13, sky(.25f, 0) | 0xe0000000u, 1); }
    for (i = 0; i < 3; i++) for (x = 0; x < W; x++) { static const float SPD[3] = { 4, 9, 18 }; float q = x + px_ * SPD[i] + i * 300; int h = (int)((i == 0 ? n1(q * .025f, 11) * 70 + 26 : i == 1 ? n1(q * .035f, 12) * 46 + 12 : n1(q * .05f, 13) * 22) + (i == 0 ? 0 : 0)), yy = base - h - (2 - i) * 6 + (int)(py_ * (i - 2) * 14); u32 far_ = mixc(C(0x5a5088), C(0x9ac8d8), spr), nr = mixc(C(0x9aa4d8), C(0x6ab060), spr), c = (mixc(far_, nr, i * .5f) & 0xffffff) | (i == 0 ? 0xb0000000u : i == 1 ? 0x98000000u : 0x40000000u); for (y = yy < 0 ? 0 : yy; y < H; y++) { int sn_ = y - yy < 5 + (int)(rnd(x >> 1, i) * (i == 0 ? 14 : 4)); fb[y * W + x] = sn_ && spr < .9f ? mixc(c, 0xb8d8e0ff, .55f * (1 - spr)) : c; nb[y * W + x] = NR(0, y - yy < 3 ? 6 : 1); } }
    /* the building: wings and tower */
    { int bx0 = 58 - ho, bw = 118, top = base - 150; 
      rectc(bx0 - 22, base - 84, bw + 44, 90, 0x7a4a5a, N0); rectc(bx0, top, bw, 156, 0x8e5262, N0);
      for (y = top; y < base + 6 && y < H; y++) if (y >= 0) for (x = bx0 - 22; x < bx0 + bw + 22; x++) if ((unsigned)x < W && (y >= base - 84 || (x >= bx0 && x < bx0 + bw))) { int q = (y - top) % 5 == 0 || ((x + ((y - top) / 5 & 1) * 5) % 10 == 0); if (q) { fb[y * W + x] = 0x74404e; nb[y * W + x] = NR(0, 3); } }
      for (i = 0; i < 5; i++) { rectc(bx0 + i * 29 - 1, top, 3, 156, 0xc89a78, NR(-3, 0)); }
      for (y = 0; y < 26; y++) { int w = bw + 10 - y * 2; rectc(bx0 + bw / 2 - w / 2, top - y, w, 1, y < 4 ? SH_(0xd8a850, 90) : (y % 5 == 0) ? 0x2a3a5a : 0x3a4c74, NR(0, 5)); } rectc(bx0 - 24, base - 88, 26, 5, SH_(0xd8a850, 90), NR(0, 5)); rectc(bx0 + bw - 2, base - 88, 26, 5, SH_(0xd8a850, 90), NR(0, 5));
      if (spr < .8f) { for (x = bx0 - 4; x < bx0 + bw + 4; x++) { int s = 3 + (int)(n1(x * .15f, 21) * 4); rectc(x, top - 25 - s + (absf(x - bx0 - bw / 2) > 34 ? (int)(absf(x - bx0 - bw / 2) - 34) : 0), 1, s, 0xe8f0ff, NR(0, 7)); } for (i = 0; i < 2; i++) for (x = 0; x < 28; x++) rectc((i ? bx0 + bw - 3 : bx0 - 25) + x, base - 91 - (int)(n1(x * .2f + i * 40, 22) * 3), 1, 4, 0xe8f0ff, NR(0, 7)); }
      rectc(bx0 + bw / 2 - 1, top - 58, 2, 34, SH_(0xd8a850, 110), NR(-3, 0)); { float a = sn(T * .8f) * 7; int cx = bx0 + bw / 2; cap(cx - a, top - 56, 1, cx + a, top - 56, 1, SH_(0xf0c060, 110), 1); tri(cx + a, top - 60, cx + a, top - 52, cx + a * 1.7f, top - 56, SH_(0xf0c060, 110), 1); ell(cx - a * .8f, top - 60, 3, 3, SH_(0xf0c060, 110), 1); ell(cx, top - 28, 3, 3, SH_(0xf0c060, 110), 1); }
      for (f = 0; f < 7; f++) { int wy = base - 18 - f * 19; for (i = 0; i < 4; i++) { int wx = bx0 + 9 + i * 29, on = f < lit && !(f == 6 && lit < 8) && (rnd(f, i + 7) > .2f || f == 6 || lit > 7); u32 g = f == 6 && spr < .5f ? 0xfff0c0 : 0xffc868; if (f == 0 && (i == 1 || i == 2)) continue; rectc(wx - 1, wy - 1, 13, 14, SH_(0xd8b080, 60), NR(0, 2)); rectc(wx, wy, 11, 12, on ? EM(g) : SH_(0x2a2a50, 110), N0); rectc(wx + 5, wy, 1, 12, 0x6a3a3a, N0); rectc(wx, wy + 5, 11, 1, 0x6a3a3a, N0); if (on && (hsh(f, i) & 3) == 1) rectc(wx + 3 + ((int)(T * .7f + f) & 3), wy + 4, 3, 8, 0x4a2a30, N0); if (on) { lclip(0, 0, W, H); plight(wx + 5, wy + 6, 24, g, .6f); } if (spr < .8f) rectc(wx - 2, wy + 12, 15, 2, 0xe8f0ff, NR(0, 7)); } }
      { int dx = bx0 + bw / 2; rectc(dx - 16, base - 20, 32, 26, SH_(0xd8a850, 100), NR(0, 2)); rectc(dx - 13, base - 17, 26, 23, lit ? EM(0xffb050) : 0x3a2030, N0); rectc(dx - 1, base - 17, 2, 23, 0x6a3a2a, N0); rectc(dx - 24, base - 25, 48, 6, 0xb02a40, NR(0, 5)); if (lit) { plight(dx, base - 6, 80, 0xffb060, 1.1f); } } 
      if (!noname) { int w = tw(1, "BAROMETER", 0); (void)w; } }
    for (x = 0; x < W; x++) { int g = base + 4 + (int)(n1((x + px_ * 26) * .04f, 31) * 9), y2; for (y2 = g < 0 ? 0 : g; y2 < H; y2++) { fb[y2 * W + x] = spr > .5f ? ((x * 7 + y2 * 3) % 31 == 0 ? 0xffd0e0 : 0x5a9a4a) : 0xc8d2f0; nb[y2 * W + x] = NR(0, y2 - g < 2 ? 7 : 4); } }
    for (i = 0; i < 6; i++) { static const uint8_t TX[6] = { 6, 22, 40, 196, 214, 232 }; int X = TX[i] - (int)(px_ * 26), g = base + 12 + (i % 3) * 5, k, hh_ = 34 + (i * 7) % 16; for (k = 0; k < hh_; k++) { int w = 2 + (k % 11) + k / 5; rectc(X - w / 2, g - hh_ + k, w, 1, (k % 11) < 4 && spr < .8f ? 0xe0eaff : spr > .5f ? 0x3a8a4a : 0x2c4a5a, NR(k % 2 ? -2 : 2, (k % 11) < 4 ? 6 : 1)); } rectc(X - 1, g, 3, 4, 0x4a3030, N0); }
    lclip(0, 0, W, H); plight(200, 20 + py_ * 20, 300, spr > .5f ? 0xffe8b8 : 0x90a4ff, spr > .5f ? 1.25f : .62f); for (i = 0; i < 4; i++) fogput(30 + i * 66 + sn(T * .1f + i) * 20, base - 4, 70, 15, 60 * (1 - spr * .7f));
    flakes(26, 0, 0, W, H, 20, 5, 61, 0); flakes(18, 0, 0, W, H, 40, 9, 62, 1); resolve(0, H, spr > .5f ? 0xfff0d8 : 0xb8b8e8);
}
