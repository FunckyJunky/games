/* art.h - pixel figures on the beach.  One art pixel is one screen pixel (or a whole number of them in the close shots); they move in held poses,
 * twelve a second, get a light edge on the side of the sun and a shadow the colour of the sky. */
static u32 sprlight, sprrim; static float sprrimk = .5f;
static void art_theme(void) { const Pal *P = &PL[curth]; sprlight = mixc(C(P->light), C(0xffffff), .55f); if (curth == TH_STORM) sprlight = C(0xa0acc0); if (curth == TH_DUSK) sprlight = C(0xdcb8c8); sprrim = C(P->sun); }
static u32 pal_(char c)
{
    switch (c) {
    case 'h': return C(0xf2d078); case 'H': return C(0xc49448); case 'b': return C(0x2f7fb8); case 'B': return C(0x215a8c); case 'k': return C(0x5a3226); case 'K': return C(0x3c2020);
    case 's': return C(0xf0b48c); case 'S': return C(0xcc8468); case 'e': return C(0x2a1a22); case 'm': return C(0xa83a40); case 'r': return C(0xe8503c); case 'R': return C(0xb03038); case 'w': return C(0xfff6e6); case 'W': return C(0xc8bcc4);
    case 'y': return C(0xf4c034); case 'Y': return C(0xc4882c); case 'g': return C(0x6c7486); case 'G': return C(0x444c60); case 'l': return C(0xa4acb8); case 'n': return C(0x9c6438); case 'N': return C(0x6c3e28); case 't': return C(0x3cb0a4); case 'T': return C(0x24787c);
    case 'o': return C(0xf08c3c); case 'O': return C(0xb85c28); case 'p': return C(0xf0a0b0); case 'P': return C(0xb86888); case 'v': return C(0x8a6cc0); case 'x': return C(0x20283c); case 'a': return C(0x8cc060); case 'A': return C(0x4c8048); default: return 0; }
}
static void spx(int x, int y, int sc, int z, u32 c, float a) { int i, j; for (j = 0; j < sc; j++) for (i = 0; i < sc; i++) { int X = x + i, Y = y + j; if ((unsigned)X < W && (unsigned)Y < H && (z < 0 || zb[Y * W + X] >= z)) { if (a >= 1) fb[Y * W + X] = c; else px(X, Y, c, a); } } }
/* rows separated by '/', '.' = nothing.  x = middle, y = the row under the feet */
static void spr(const char *m, int x, int y, int sc, int z, int flip, float a)
{
    int w = 0, h = 1, i, j; const char *p; for (p = m; *p && *p != '/'; p++) w++; for (; *p; p++) h += *p == '/'; x -= w * sc / 2; y -= h * sc;
    for (j = 0; j < h; j++) for (i = 0; i < w; i++) { char c = m[j * (w + 1) + (flip ? w - 1 - i : i)]; u32 q; if (c == '.' || c == '/' || !c) continue; q = mulc(pal_(c), sprlight); { int li = flip ? w - i : i - 1; char lf = li >= 0 && li < w ? m[j * (w + 1) + li] : '.'; if (lf == '.') q = mixc(q, sprrim, .34f * sprrimk); } spx(x + i * sc, y + j * sc, sc, z, q, a); }
}
static void sline(float x0, float y0, float x1, float y1, int sc, int z, char c, int thick) { int n = (int)(absf(x1 - x0) > absf(y1 - y0) ? absf(x1 - x0) : absf(y1 - y0)) + 1, k, t; u32 q = mulc(pal_(c), sprlight); for (k = 0; k <= n; k++) for (t = 0; t < thick; t++) spx((int)(x0 + (x1 - x0) * k / n) * 1 + t * sc, (int)(y0 + (y1 - y0) * k / n), sc, z, q, 1); }
static void shadow_at(float x, float y, float rx, int z) { int i, j; for (j = -2; j <= 2; j++) for (i = -(int)rx; i <= (int)(rx * 1.8f); i++) { float u = (i - rx * .4f) / (rx * 1.4f), v = j / 2.6f; if (u * u + v * v < 1) { int X = (int)x + i, Y = (int)y + j; if ((unsigned)X < W && (unsigned)Y < H && zb[Y * W + X] >= z - 3 && zb[Y * W + X] != 200) fb[Y * W + X] = mixc(fb[Y * W + X], C(PL[curth].shade), .5f); } } }

/* Mila: hat, face, dress as pictures; arms and legs are drawn to where the hands and feet are */
enum { P_STAND, P_RUN, P_DIG, P_SHOUT, P_HOP, P_LOOK, P_SIT, P_WRITE, P_SAD, P_CHEER };
static const char *HEADF = "....hhhhh..../...hhhhhhH.../...bbbbbbB.../.hhhhhhhhhhH./..kHHHHHHHk../..ksssssssk../..ksesssesk../..kssssssSk../..k.sssSS.k..";
static const char *HEADO = "....hhhhh..../...hhhhhhH.../...bbbbbbB.../.hhhhhhhhhhH./..kHHHHHHHk../..kseseSesk../..ksssmmssk../..kssmmmmSk../..k.smmSS.k..";
static const char *HEADB = "....hhhhh..../...hhhhhhH.../...bbbbbbB.../.hhhhhhhhhhH./..HHHHHHHHH../..kkkkkkkKK../..kkkkkkkKK../..kkkkkkkKK../..k.kkkKK.K..";
static const char *HOODF = "....yyyyy..../...yyyyyyY.../..yyyyyyyyY../..yyksssskY../..yksssssSY../..ysesssesY../..ysssssssY../..yysssSSYY../...yyyyYYY...";
static const char *DRESS = "...rrrrrrR.../...rrrrrrR.../...rrwrrwR.../...rrrrrRR.../..rrrrrrrRR../..rrrrrrRRR..";
static const char *COAT = "...yyyyyyY.../..yyyyyyyYY../..yyyYyyyYY../..yyyYyyyYY../..yyyYyyYYY../..yyyyyyYYY..";
static int milacoat;
static void mila(int x, int y, int sc, int z, int pose, int fr, int flip)
{
    static const signed char HA[10][4][4] = {      /* hands: left x, y, right x, y from the shoulders */
        { { -2, 5, 2, 5 }, { -2, 5, 2, 5 }, { -2, 5, 2, 5 }, { -2, 5, 2, 5 } }, { { -4, 2, 3, 4 }, { -3, 4, 4, 2 }, { -4, 2, 3, 4 }, { -3, 4, 4, 2 } }, { { 2, 6, 5, 5 }, { 1, 4, 4, 3 }, { 3, 7, 6, 6 }, { 2, 6, 5, 5 } }, { { -3, -3, 3, -3 }, { -3, -2, 3, -2 }, { -3, -3, 3, -3 }, { -3, -2, 3, -2 } },
        { { -5, -1, 5, -1 }, { -5, 0, 5, 0 }, { -5, -1, 5, -1 }, { -5, 0, 5, 0 } }, { { -2, 5, 1, -3 }, { -2, 5, 1, -3 }, { -2, 5, 1, -3 }, { -2, 5, 1, -3 } }, { { 2, 4, 0, 4 }, { 2, 4, 0, 4 }, { 2, 4, 0, 4 }, { 2, 4, 0, 4 } }, { { 3, 3, 0, 3 }, { 3, 3, 1, 3 }, { 3, 3, 0, 3 }, { 3, 3, -1, 3 } }, { { 0, 5, 0, 5 }, { 0, 5, 0, 5 }, { 0, 5, 0, 5 }, { 0, 5, 0, 5 } }, { { -4, -7, 4, -7 }, { -4, -6, 4, -6 }, { -4, -7, 4, -7 }, { -4, -6, 4, -6 } } };
    static const signed char FE[4][4] = { { -3, -1, 2, 0 }, { -1, 0, 1, 0 }, { -2, 0, 3, -1 }, { -1, 0, 1, 0 } };
    int f = fr & 3, dy = pose == P_RUN ? (f & 1) : pose == P_HOP ? 2 + (f & 1) * 2 : pose == P_DIG ? (f & 1) ? 0 : -1 : pose == P_SIT ? -4 : pose == P_CHEER ? (f & 1) * 2 : 0, top, lx, i; char sk = milacoat ? 'y' : 's', sh = milacoat ? 'Y' : 'S';
    y -= dy * sc; top = y - 19 * sc; (void)i;
    if (pose != P_SIT) { int l0 = -2, r0 = 1, a = pose == P_RUN ? FE[f][0] : pose == P_HOP ? -3 : l0, b = pose == P_RUN ? FE[f][2] : pose == P_HOP ? 3 : r0, ay = pose == P_RUN ? FE[f][1] : 0, by = pose == P_RUN ? FE[f][3] : 0; if (flip) { int t = a; a = -b - 1; b = -t - 1; t = ay; ay = by; by = t; } sline(x + l0 * sc, y - 5 * sc, x + a * sc, y - sc + ay * sc * 2, sc, z, milacoat ? 'b' : 's', 2); sline(x + r0 * sc, y - 5 * sc, x + b * sc, y - sc + by * sc * 2, sc, z, milacoat ? 'B' : 'S', 2); }
    else { sline(x - 4 * sc, y - 5 * sc, x + 5 * sc, y - 5 * sc, sc, z, 's', 1); sline(x - 4 * sc, y - 4 * sc, x + 6 * sc, y - 4 * sc, sc, z, 'S', 1); }
    spr(milacoat ? COAT : DRESS, x, top + 15 * sc, sc, z, flip, 1);
    for (lx = 0; lx < 2; lx++) { const signed char *h = HA[pose][f]; int hx = h[lx * 2], hy = h[lx * 2 + 1], sx = lx ? 3 : -4; if (flip) { hx = -h[(1 - lx) * 2]; hy = h[(1 - lx) * 2 + 1]; } sline(x + sx * sc, top + 10 * sc, x + (sx + hx) * sc, top + (10 + hy) * sc, sc, z, lx ? sh : sk, 2); if (milacoat) spx(x + (sx + hx) * sc, top + (10 + hy) * sc, sc, z, mulc(pal_('s'), sprlight), 1); }
    spr(milacoat ? HOODF : pose == P_LOOK || pose == P_SIT ? HEADB : pose == P_SHOUT || pose == P_CHEER ? HEADO : HEADF, x, top + (pose == P_DIG || pose == P_WRITE || pose == P_SAD ? 10 : 9) * sc, sc, z, flip, 1);
    if (pose == P_DIG) { int hx = x + (flip ? -1 : 1) * (f == 1 ? 3 : 5) * sc, hy = top + (f == 1 ? 13 : 16) * sc; sline(hx, hy - 4 * sc, hx + (flip ? -2 : 2) * sc, hy + sc, sc, z, 'n', 1); spr("bbb/bbb/.B.", hx + (flip ? -2 : 3) * sc, hy + 4 * sc, sc, z, 0, 1); }
    if (pose == P_WRITE) spr("wwww/wWWw/wwww", x + (flip ? 1 : -1) * sc, top + 15 * sc, sc, z, 0, 1);
    if (pose == P_RUN && !milacoat) spr("l..l/bbbB/bbbB/.bB.", x + (flip ? -7 : 7) * sc, top + (16 + (f & 1)) * sc, sc, z, 0, 1);
}
static void gull(int x, int y, int sc, int z, int fr, int fly) { static const char *G[4] = { ".www...../wewww..../owwwwll../..wwwwlg./...o.o...", "..www..../.wewww.../.owwwwll./...wwwwlg/....o.o..", "l......l/.lw..wl./..wwww../...ww...", "......../..wwww../llwwwwll/l..ww..l" }; spr(G[(fly ? 2 : 0) + (fr & 1)], x, y, sc, z, 0, 1); }
static void crab(int x, int y, int sc, int z, int fr) { static const char *G[2] = { "o.......o/oo.x.x.oo/..ooooo../.oooooOO./o.o...o.o", "oo.....oo/.o.x.x.o./..ooooo../.oooooOO./.o.o.o.o." }; spr(G[fr & 1], x, y, sc, z, 0, 1); }
static void flag(int x, int y, int sc, int z, float t, u32 col, float lean)
{
    int i, k, f = (int)(t * 8); float tx = x + lean * 14 * sc; sline(x, y, tx, y - 15 * sc * (1 - lean * .4f), sc, z, 'w', 1);
    for (i = 0; i < 10; i++) { int off = (int)(1.4f * sn(i * .8f - f * .9f) * i * .16f), h = 6 - i / 2; for (k = 0; k < h; k++) { u32 q = mixc(col, k > h / 2 ? C(PL[curth].shade) : C(0xffffff), k > h / 2 ? .28f : .10f + (i == 0) * .2f); if (((i + f) & 7) == 3) q = mixc(q, C(0xffffff), .25f); spx((int)tx + (1 + i) * sc, y - (int)(15 * sc * (1 - lean * .4f)) + (off + k + i / 4) * sc, sc, z, mulc(q, sprlight), 1); } }
}
static void parasol(int x, int y, int sc, int z)
{
    int i, j; sline(x, y - 24 * sc, x + 2 * sc, y, sc, z, 'w', 1); for (j = 0; j < 9; j++) { int hw = (int)(sqrtf(1 - (8.5f - j) * (8.5f - j) / 81.f) * 17); for (i = -hw; i <= hw; i++) { float u = (float)i / (hw + 1); int st = (int)((u + 1) * 3.5f); u32 q = st & 1 ? C(0xfff4e0) : C(0x2f9aa8); q = mixc(q, C(PL[curth].shade), cl01(.05f + u * .35f + j * .02f)); if (j == 8 && ((i + 40) & 3) == 0) continue; spx(x + i * sc, y - (33 - j) * sc, sc, z, mulc(q, sprlight), 1); } }
    spr("..................wwww/ssSsssrrrrrrrrssssswwww/SsSssSRRRRRRRRsssSSWWWW/tttwwtttwwtttwwtttwwtt/TTTWWTTTWWTTTWWTTTWWTT", x - 2 * sc, y + 5 * sc, sc, z - 9, 0, 1);    /* Dad sleeps under a newspaper */
}
/* the house on the dune, at any size: s = pixels for one cell */
static void house(float x, float y, float s, float lights, int z)
{
    u32 wl = mulc(C(0xf4ece0), sprlight), wd = mixc(wl, C(PL[curth].shade), .42f), rf = mulc(C(0xd05a3c), sprlight), rd = mixc(rf, C(PL[curth].shade), .45f), gl = lights > 0 ? mixc(C(0x5a7a90), C(0xffd070), lights) : mulc(C(0x5a7a90), sprlight); float w = 17 * s, h = 9 * s, r = 8 * s; int i; (void)z;
    ell(x + w * .3f, y, w * 1.2f, 1.6f * s, C(PL[curth].shade), .35f);
    rect(x - w * .5f, y - h, w, h, wl, 1); rect(x + w * .5f, y - h, w * .34f, h, wd, 1); for (i = 1; i < 4; i++) rect(x - w * .5f, y - h * i / 4, w, maxf(.5f, .22f * s), wd, .22f);
    tri(x + w * .5f, y - h, x + w * .84f, y - h, x + w * .67f, y - h - r * .95f, wd, 1);
    rect(x + w * .20f, y - h - r * 1.25f, 2.2f * s, r * .9f, mulc(C(0xb86a50), sprlight), 1); rect(x + w * .20f - .3f * s, y - h - r * 1.32f, 2.8f * s, 1.0f * s, wd, 1);
    { int k, n = (int)r + 1; for (k = 0; k < n; k++) { float u = (float)k / n; span((int)(y - h - r + k) + 1, x - w * .58f + (1 - u) * w * .25f, x + w * .56f + (1 - u) * w * .13f, (k * 10 / (int)(maxf(10, n * 1.3f))) & 1 ? mixc(rf, rd, .24f) : rf, 1); } }
    rect(x - w * .06f, y - h * .68f, w * .15f, h * .68f, mulc(C(0x2f7fb8), sprlight), 1); disc(x + w * .065f, y - h * .32f, .35f * s, C(0xffe0a0), 1);
    for (i = 0; i < 3; i++) { float X = x + w * (i == 0 ? -.40f : i == 1 ? -.22f : .24f); rect(X - .3f * s, y - h * .74f, w * .15f + .6f * s, h * .40f, mixc(wl, C(0xffffff), .5f), 1); rect(X, y - h * .70f, w * .15f, h * .32f, gl, 1); rect(X + w * .065f, y - h * .70f, maxf(.6f, .3f * s), h * .32f, wl, 1); if (lights > 0) glow(X + w * .07f, y - h * .55f, 9 * s, C(0xffa040), .42f * lights); }
}
/* big Mila for the title and the close shots: from behind, looking at the sea; s = 1 is about 74 pixels high */
static void bigmila(float x, float y, float s, float wind, float t, int grown)
{
    u32 st = mulc(C(0xf2d078), sprlight), sd = mixc(st, C(0x8a5030), .42f), dr = mulc(grown ? C(0xf0b83c) : C(0xe8503c), sprlight), dd = mixc(dr, C(PL[curth].shade), .5f), sk = mulc(C(0xe8a880), sprlight), sk2 = mixc(sk, C(PL[curth].shade), .45f), hr = mulc(C(0x6a3c2c), sprlight), hd_ = mixc(hr, C(0x201020), .4f), rm = sprrim; float w = wind * sn(t * 2.2f), w2 = wind * sn(t * 2.9f + 1); int k;
    ell(x + 14 * s, y, 26 * s, 3.5f * s, C(PL[curth].shade), .5f);
    if (grown) { cap(x - 4 * s, y - 26 * s, 3.6f * s, x - 5 * s, y - 2 * s, 2.6f * s, mulc(C(0x34466c), sprlight), 1); cap(x + 4 * s, y - 26 * s, 3.6f * s, x + 5 * s, y - 2 * s, 2.6f * s, mulc(C(0x243052), sprlight), 1); }
    else { cap(x - 5 * s, y - 20 * s, 2.7f * s, x - 5.5f * s, y - 2 * s, 2.f * s, sk, 1); cap(x + 5 * s, y - 20 * s, 2.7f * s, x + 5 * s, y - 2 * s, 2.f * s, sk2, 1); ell(x - 6 * s, y - 1 * s, 3.4f * s, 1.6f * s, sk, 1); ell(x + 6 * s, y - 1 * s, 3.4f * s, 1.6f * s, sk2, 1); }
    /* the dress, blown a little to one side */
    for (k = 0; k < (int)(30 * s); k++) { float u = k / (30 * s), hw = (8 + 7 * u * u + (grown ? 0 : 2 * u)) * s, o = (2.5f + w) * u * u * 3 * s, yy = y - 46 * s + k; int L_ = (int)(x + o + hw * .25f); span((int)yy, x - hw + o * .6f, x + hw + o, dr, 1); span((int)yy, L_ + 2 * s * sn(u * 9 + t), x + hw + o, dd, .85f); span((int)yy, x - hw + o * .6f, x - hw + o * .6f + 1.3f, rm, .7f); }
    cap(x - 8 * s, y - 43 * s, 2.6f * s, x - 14 * s, y - 26 * s, 2.0f * s, grown ? dr : sk, 1); cap(x - 9 * s, y - 43 * s, .7f, x - 15.4f * s, y - 27 * s, .7f, rm, .6f);
    cap(x + 8 * s, y - 43 * s, 2.6f * s, x + 14 * s, y - 27 * s, 2.0f * s, grown ? dd : sk2, 1);
    if (!grown) { float bx = x + 15 * s, by = y - 24 * s; ring(bx, by + 1 * s, 5 * s, .8f, C(0xd8dce4), .8f); for (k = 0; k < (int)(11 * s); k++) { float u = k / (11 * s), hw = (6.5f - 1.6f * u) * s; span((int)(by + k), bx - hw, bx + hw, mulc(C(0x2f7fb8), sprlight), 1); span((int)(by + k), bx + hw * .2f, bx + hw, mulc(C(0x1f5080), sprlight), .9f); span((int)(by + k), bx - hw, bx - hw + 1.2f, rm, .6f); } cap(bx - 2 * s, by, .9f * s, bx - 5 * s, by - 13 * s, .9f * s, mulc(C(0xb87840), sprlight), 1); }
    else { rect(x + 11 * s, y - 28 * s, 7 * s, 9 * s, mulc(C(0xa84838), sprlight), 1); rect(x + 12 * s, y - 28 * s, 1 * s, 9 * s, C(0xfff0d8), .7f); }
    /* hair in the wind, and the straw hat */
    for (k = -3; k <= 3; k++) { float o = (6 + w2 * 3) * s; cap(x + k * 2.4f * s, y - 56 * s, 2.4f * s, x + k * 2.6f * s + o * .7f, y - 40 * s + absf(k) * .8f * s, 1.2f * s, k > 0 ? hd_ : hr, 1); }
    ell(x, y - 56 * s, 8 * s, 7.5f * s, hr, 1); ell(x, y - 60 * s, 17 * s, 4.6f * s, sd, 1); ell(x - 1 * s, y - 61.2f * s, 16.4f * s, 3.8f * s, st, 1); half(x, y - 61 * s, 9 * s, 11 * s, st, 1); half(x + 3 * s, y - 61 * s, 6 * s, 10 * s, sd, .55f); rect(x - 9 * s, y - 64.5f * s, 18 * s, 3.4f * s, mulc(C(0x2f7fb8), sprlight), 1); cap(x + 7 * s, y - 62 * s, 1.4f * s, x + (15 + w * 3) * s, y - (57 + w2 * 2) * s, .8f * s, mulc(C(0x2f7fb8), sprlight), 1);
    cap(x - 16 * s, y - 61 * s, .7f, x - 9 * s, y - 64 * s, .7f, rm, .7f); cap(x - 8.6f * s, y - 64 * s, .7f, x - 4 * s, y - 71 * s, .7f, rm, .7f);
}
/* her face, for when she speaks.  m: 0 closed, 1 talking, 2 shouting; mood: 0 bright, 1 cross, 2 sad */
static void face(float x, float y, float s, int m, int mood, float t, int coat)
{
    u32 st = C(0xf4d480), sd = C(0xb8803c), sk = C(0xf6bc94), sk2 = C(0xd08a70), hr = C(0x6a3c2c), ink = C(0x2a1a22); int bl = (t - fli(t / 3.1f) * 3.1f) < .13f, k; float mo = m == 0 ? 0 : (fli(t * 9) & 1) ? 1 : .45f, br = mood == 1 ? 1 : mood == 2 ? -1 : 0;
    { u32 d1 = coat ? C(0xf4c034) : C(0xe8503c), d2 = coat ? C(0xc4882c) : C(0xb03038); cap(x - 13 * s, y + 31 * s, 7 * s, x - 18 * s, y + 60 * s, 6 * s, coat ? d1 : sk, 1); cap(x + 13 * s, y + 31 * s, 7 * s, x + 18 * s, y + 60 * s, 6 * s, coat ? d2 : sk2, 1); cap(x, y + 32 * s, 14 * s, x, y + 62 * s, 17 * s, d1, 1); cap(x + 8 * s, y + 33 * s, 6 * s, x + 10 * s, y + 62 * s, 8 * s, d2, .75f); if (!coat) for (k = 0; k < 3; k++) disc(x - 6 * s + k * 6 * s, y + 40 * s, 1.1f * s, C(0xfff6e6), 1); } if (coat) { ell(x, y, 23 * s, 24 * s, C(0xf4c034), 1); ell(x + 5 * s, y + 2 * s, 18 * s, 22 * s, C(0xc4882c), .6f); }
    cap(x, y + 8 * s, 4.5f * s, x, y + 19 * s, 4.5f * s, sk2, 1); if (!coat) ell(x, y + 19.5f * s, 7 * s, 3.4f * s, sk2, 1); for (k = -1; k <= 1; k += 2) { if (!coat) cap(x + k * 14 * s, y - 2 * s, 5 * s, x + k * 16 * s, y + 18 * s, 3 * s, hr, 1); if (!coat) disc(x + k * 16 * s, y + 19 * s, 2.4f * s, C(0x2f7fb8), 1); if (!coat) cap(x + k * 16 * s, y + 21 * s, 2.6f * s, x + k * 17 * s, y + 27 * s, 1 * s, hr, 1); }
    ell(x, y + 2 * s, 14.5f * s, 15 * s, sk, 1); ell(x + 7 * s, y + 5 * s, 7 * s, 11 * s, sk2, .35f); ell(x, y - 9 * s, 14 * s, 6 * s, hr, 1); ell(x - 3 * s, y - 4.5f * s, 9 * s, 3 * s, sk, .9f);
    for (k = -1; k <= 1; k += 2) { float X = x + k * 6 * s; if (bl) cap(X - 2 * s, y + 1 * s, .8f * s, X + 2 * s, y + 1 * s, .8f * s, ink, 1); else { ell(X, y + 1 * s, 2.5f * s, 3.2f * s, C(0xffffff), 1); ell(X + .3f * s, y + 1.2f * s, 1.9f * s, 2.7f * s, C(0x3a6a7c), 1); disc(X + .3f * s, y + 1.4f * s, 1.2f * s, ink, 1); disc(X - .5f * s, y + .2f * s, .8f * s, C(0xffffff), 1); } cap(X - 2.6f * s, y - (4.6f - k * br * 1.2f) * s, .8f * s, X + 2.6f * s, y - (4.6f + k * br * 1.2f) * s, .8f * s, hr, 1); ell(x + k * 9.5f * s, y + 7 * s, 3 * s, 1.8f * s, C(0xf08070), .5f); }
    disc(x + .6f * s, y + 5.4f * s, 1.2f * s, sk2, .9f); for (k = 0; k < 5; k++) disc(x + (k - 2) * 2.6f * s, y + (4.2f + (k & 1) * 1.4f) * s, .45f * s, C(0xb8704c), .7f);
    if (m) { ell(x, y + 10 * s, (m == 2 ? 5.4f : 3.6f) * s, (1 + (m == 2 ? 4 : 2.4f) * mo) * s, C(0x7c2430), 1); if (mo > .7f) { ell(x, y + (m == 2 ? 13 : 11.6f) * s, 2.6f * s, 1.3f * s, C(0xf07a78), 1); rect(x - 2.4f * s, y + (m == 2 ? 6.4f : 8) * s, 4.8f * s, 1.3f * s, C(0xffffff), 1); } }
    else if (mood == 2) { cap(x - 3 * s, y + 11 * s, .8f * s, x, y + 9.6f * s, .8f * s, C(0x9c3a40), 1); cap(x, y + 9.6f * s, .8f * s, x + 3 * s, y + 11 * s, .8f * s, C(0x9c3a40), 1); } else { cap(x - 3 * s, y + 9.4f * s, .8f * s, x, y + 10.6f * s, .8f * s, C(0x9c3a40), 1); cap(x, y + 10.6f * s, .8f * s, x + 3 * s, y + 9.4f * s, .8f * s, C(0x9c3a40), 1); }
    if (!coat) { ell(x, y - 11 * s, 26 * s, 6.5f * s, sd, 1); ell(x - 1 * s, y - 12.4f * s, 25 * s, 5.4f * s, st, 1); half(x, y - 12 * s, 14 * s, 16 * s, st, 1); half(x + 5 * s, y - 12 * s, 9 * s, 15 * s, sd, .45f); rect(x - 14 * s, y - 17 * s, 28 * s, 5 * s, C(0x2f7fb8), 1); rect(x + 4 * s, y - 17 * s, 10 * s, 5 * s, C(0x215a8c), 1); for (k = 0; k < 6; k++) cap(x + (k * 8 - 20) * s, y - (10.5f - absf(k - 2.5f) * .7f) * s, .4f, x + (k * 8 - 17) * s, y - (13 - absf(k - 2.5f) * .5f) * s, .4f, sd, .6f); }
}

/* ---- what the sea finds in the sand ---- */
#define NFIND 24
static const struct { const char *n, *t, *m; } FIND[NFIND] = {
    { "A left shoe", "I have 4,011 left shoes. I do not have one right shoe.", "......nnn/.....nNn./...nnnnn./.nnnnnnn./nnnnnnnN./NNNNNNNN./w.w.w.ww." },
    { "A small spade", "It says MILA on it. I pretend that I did not see that.", "....nn.../....nn.../....nn.../..bbbbb../..bbbbB../..bbbbB../...bbB..." },
    { "Sunglasses", "I tried them on. The sun was still there.", "........./gg.....gg/xxxxxxxxx/xlx.x.xlx/xxx...xxx/.x.....x." },
    { "A coin", "Two hundred years old. In my shop, everything is free.", "..yyyyy../.yhhhhyY./yhyyyyhYY/yhyyyyhYY/yhyyyyhYY/.yhhhhYY./..YYYYY.." },
    { "A shark tooth", "His name was Gerald. He was a dentist.", "..www..../..wwww.../.wwwwWw../.wwwwWW../..wwWW.../..wWW..../...W....." },
    { "A message", "It says: hello, who is there? I never dare to answer.", "...nn..../...tt..../..tttt.../.twwwtT../.twWwtT../.twwwtT../..tttT..." },
    { "A key", "Somewhere on land there is a very sad door.", "..yyy..../.y...y.../.y...y.../..yyy..../...y...../...yy..../...y...../...yy...." },
    { "A toy boat", "I was careful with this one. It was so proud.", "....w..../....ww.../....www../....wwww./....N..../rrrrrrrrr/.rrrrrrR./..RRRRR.." },
    { "A mussel", "It asked me for a room with a view.", "....xx.../..xxvvx../.xvvvvvx./xvvvlvvx./xvvlvvx../.xxxxx..." },
    { "A clock", "It stopped at ten past four. So did the ship.", "..yyyyy../.ywwwwwY./ywwxwwwwY/ywwxxxwwY/ywwwwwwwY/.ywwwwwY./..YYYYY.." },
    { "A sandwich", "Cheese. Even I will not eat it.", "..OOOOO../.OhhhhhO./yyyyyyyyy/aAaaAaaAa/.ohhhhhO./..OOOOO.." },
    { "A button", "From a captain's coat. He waved. I waved back.", "..yyyyy../.yYYYYYy./yYyYyYYYy/yYYYYYYYy/yYyYyYYYy/.yYYYYYy./..yyyyy.." },
    { "A teacup", "The ship went down. The tea was still warm.", ".wwwwww../.wbwwbwWW/.wwbbwwW.W/.wbwwbwWW/..wwwwW../...wwW.../.wwwwwww." },
    { "A starfish", "She is not lost. She lives here. Sorry.", "....o..../...ooo.../oooooooOO/.oooooOO./..ooooO../..oo.oO../.oo...OO." },
    { "A phone", "It rang for three days. It was somebody's mother.", "..gggggg./..gxxxxg./..gxtxxg./..gxxxxg./..gxxxxg./..gggggg./..gglggg." },
    { "Amber", "A tree cried here, forty million years ago.", "...ooo.../..oyyoo../.oyyxooO./.oyoooOO./..oooOO../...OOO..." },
    { "A chess piece", "The white queen. I am still looking for the board.", "..w.w.w../..wwwww../...www.../....w..../...www.../...wwW.../..wwwWW../.wwwwWWW." },
    { "A paddle", "The rest of the boat went home without it.", "nnn....../nnnn...../nnnnn..../.nnnn..../...nnn.../.....nn../......nn./.......nn" },
    { "A teddy bear", "He is dry now. We do not talk about it.", ".nn...nn./.nnnnnnn./.nxnnnxn./.nnnxnnn./..nnnnN../.nnhhhnN./.nnhhhnN./..nn.nN.." },
    { "A whistle", "One small tone, and two hundred dogs in my water.", "....yy.../....yy.../rrrrrrrr./rrrxxrrrr/.rrrrrR../..RRRR..." },
    { "Gold", "Only a little. The rest is my secret.", "........./..yyyyy../.yhhhhyY./yyyyyyYYY/yyyyyYYYY" },
    { "A lighthouse lamp", "It looked at me every night. I miss it a little.", "...ggg.../..ggggg../..lhhhl../..lhwhl../..lhhhl../..ggggg../.ggggggg." },
    { "A right shoe", "At last!", ".nnn....../.nNn....../.nnnnn..../.nnnnnnn../.Nnnnnnnn./.NNNNNNNN./.ww.w.w.w." },
    { "A flag", "From the very first castle. I kept it. Do not tell her.", ".w......./.wrrrr.../.wrrrrrr./.wrrrrR../.wrrR..../.w......./.w......./.w......." } };
