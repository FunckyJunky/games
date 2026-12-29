/* story.h - the film shots: the open sea painted row by row, low cameras over the same beach, her face, her book, the ship */
/* ---- looking out to sea ---- */
static void paint_sea(int th, float t, float hor, float shore, float sunx, float wall, float rough)
{
    const Pal *P; int x, y, k; float sy, rr = 0; theme(th); art_theme(); P = &PL[th]; cam.hor = hor; for (x = 0; x < W * H; x++) zb[x] = 255; sky_paint((int)hor + 2, t * .6f); sy = hor - (th == TH_NOON || th == TH_CLEAR ? 70 : th == TH_STORM ? 300 : 20);
    if (th != TH_STORM && th != TH_GREY && wall < .5f) { { float gk = th == TH_NOON || th == TH_CLEAR ? .45f : 1; bloom_th = 246; glow(sunx, sy, 80, C(P->sun), .26f * gk); glow(sunx, sy, 30, C(P->sun), .30f * gk); } disc(sunx, sy, 10, mixc(C(P->sun), C(0xffffff), .35f), 1); }
    for (y = (int)hor; y < (int)shore + 14 && y < H; y++) { float d = y - hor + 1.5f, p = 420.f / d, u = cl01(d / (shore - hor)); u32 base = mixc(mixc(C(P->low), C(P->deep), .62f + .3f * minf(1, u * 3)), C(P->shal), sst(.45f, 1.05f, u) * .75f), dk = mixc(base, C(P->deep), .5f), lt = mixc(base, C(P->sky), .55f); u32 *q = fb + y * W; int r1, r2; rr += 26 / d + .75f; r1 = (int)(rr * 1.6f + 300 - t * 7), r2 = (int)(rr * 2.7f + 300 + t * 5); float sc = 22.f / d + .22f, hb = sn(p * .55f + t * 1.1f) * .5f + sn(p * .23f - t * .7f) * .5f, edge;
        for (x = 0; x < W; x++) { float X = (x - 120) * sc; int a = ntex[(r1 & 255) * 256 + ((int)(X + 512 + t * 3) & 255)], b = ntex[(r2 & 255) * 256 + ((int)(X * 1.7f + 700 - t * 4) & 255)], v = a + b - 256 + (int)(hb * 60 * (.5f + rough)); u32 c = v > 0 ? mix(base, lt, minf(230, v * 2)) : mix(base, dk, minf(220, -v * 2)); if (P->glint > .4f && wall < .5f) { float gx = absf(x - sunx) / (9 + d * .42f); if (gx < 1 && (ntex[((y * 31) & 255) * 256 + (((x >> (d > 40 ? 2 : 1)) * 17 + (int)(t * 7) * 23 + (y >> 1) * 5) & 255)]) > (int)(118 + 110 * gx)) c = mixc(c, C(P->sun), .80f * minf(1, P->glint) * (1 - gx * .5f)); }          /* the road of light under the sun, in short dashes */
            if (rough > .5f && v > 150) c = mixc(c, cfoam, .7f);
            if (y > shore - 26) { edge = shore + 5 * sn(x * .035f + t * .5f) + 3 * sn(x * .09f - t * .3f) + 5 * sn(t * .9f); if (y > edge) continue; for (k = 0; k < 3; k++) { float ey = edge - k * 9 - 3 * sn(x * .05f + k * 2 + t * .8f), dd = absf(y - ey); if (dd < 2.6f - k * .6f && (a > 90 || k == 0)) c = mixc(c, y > ey ? cfoam : cfoamS, .95f - dd * .2f); } }
            q[x] = c; } }
    if (shore < H) for (y = (int)shore - 14; y < H; y++) if (y >= 0) { u32 *q = fb + y * W; for (x = 0; x < W; x++) { float edge = shore + 5 * sn(x * .035f + t * .5f) + 3 * sn(x * .09f - t * .3f) + 5 * sn(t * .9f), we = 1 - cl01((y - shore - 10) / 14.f); int n = ntex[((y * 6) & 255) * 256 + ((x * 3) & 255)], v; u32 c; if (y <= edge) continue; v = 176 + ((n - 128) >> 2) + (y - (int)shore) / 3; v = v > 255 ? 255 : v; c = mixc(ramp[0][v >> 2], mixc(ramp[2][(v * 3 / 4) >> 2], csky_, .30f), we); q[x] = c; } }
    if (wall > 0) {                                                /* the wave: light comes through the top, the lip is white and torn */
        for (x = 0; x < W; x++) { float cr = hor + 26 - wall * (150 + 13 * sn(x * .021f + t * .5f + 1) + 5 * sn(x * .07f - t)), c0 = cr, bt = hor + 34 * wall + 4; int y1 = (int)minf(bt, H); for (y = (int)maxf(0, cr); y < y1; y++) { float u = (y - c0) / (bt - c0), bend = u * u * 60; int s1 = ntex[((int)(y * .55f + bend - t * 46) & 255) * 256 + ((int)(x * 1.6f + bend * .7f * sn(x * .02f)) & 255)], s2 = ntex[((int)(y * 1.4f - t * 70) & 255) * 256 + ((int)(x * 3.f) & 255)]; u32 c = mixc(mixc(C(P->shal), C(0xc8ffe0), .30f), C(P->deep), sst(.02f, .62f, u)); c = scl(c, .68f + s1 * .0032f); { int ce = s1 - s2, lm = 5 + (int)(u < .3f ? (.3f - u) * 190 : 0); ce = ce < 0 ? -ce : ce; if (ce < lm) c = mixc(c, mixc(cfoamS, cfoam, cl01(1.2f - u * 1.6f)), u < .12f ? 1 : .72f - u * .4f); } if (u > .8f) c = mixc(c, C(P->deep), (u - .8f) * 3); fb[y * W + x] = c; }
            for (k = 0; k < 7; k++) { float hh = 10 * rnd(x >> 1, k) * absf(sn(t * 1.7f + x * .3f + k)); px(x, (int)(cr - hh), cfoam, .8f - k * .08f); px(x, (int)(cr - hh * .5f), cfoam, .9f); } }
    }
}
static void boat(float x, float y, float s, float tilt) { u32 c = mulc(C(0xb8483c), sprlight), w = mulc(C(0xfff4e4), sprlight); float a = tilt; tri(x - 9 * s, y - 4 * s - a * 5 * s, x + 11 * s, y - 4 * s + a * 5 * s, x + 7 * s, y + 1 * s + a * 3 * s, c, 1); tri(x - 9 * s, y - 4 * s - a * 5 * s, x + 7 * s, y + 1 * s + a * 3 * s, x - 6 * s, y + 1 * s - a * 3 * s, c, 1); cap(x + a * 1 * s, y - 4 * s, .6f * s, x + a * 14 * s, y - 20 * s, .4f * s, w, 1); tri(x + a * 13 * s + 1, y - 19 * s, x + a * 2 * s + 1, y - 6 * s, x + 9 * s + a * 5 * s, y - 6 * s + a * 5 * s, w, 1); }
/* ---- cameras over the beach ---- */
typedef struct { float x, h, d, f, hor; } Cam_;
enum { CA_GAME, CA_LOW, CA_LOW2, CA_NEAR, CA_LINE, CA_DUNE, CA_HOUSE, CA_WIDE, CA_STORM, NCAM };
static const Cam_ CAM[NCAM] = { { 80, 200, 200, 540, -278 }, { 80, 24, 66, 290, 92 }, { 96, 30, 46, 300, 84 }, { 104, 44, 30, 420, 6 }, { 60, 46, 40, 300, 40 }, { 96, 34, 60, 320, 96 }, { 104, 36, 20, 440, 104 }, { 80, 78, 90, 330, 20 }, { 80, 200, 200, 540, -238 } };
static void cam_mix(int a, int b, float u) { const Cam_ *p = &CAM[a], *q = &CAM[b]; u = sst(0, 1, u); cam.x = mixf(p->x, q->x, u); cam.h = mixf(p->h, q->h, u); cam.d = mixf(p->d, q->d, u); cam.f = mixf(p->f, q->f, u); cam.hor = mixf(p->hor, q->hor, u); }
static float house_big = 1; static int spr_scale(float z) { int s = (int)(prjs(z) * .5f + .35f); return s < 1 ? 1 : s > 5 ? 5 : s; }
static void film_beach(float t, int showhouse, float lights)
{
    int k; view_step(); render_beach(t, 1);
    if (showhouse) { float z = GD + 78, x = 104, s = prjs(z) * 1.5f * house_big; house(prjx(x, z), prjy(33.5f, z), s, lights, 0); }
    for (k = 0; k < S.nfl; k++) if (S.fon[k] && DAY[S.day].gm == GM_FLAGS) flag((int)prjx(S.fx[k], S.fz[k]), (int)prjy(gs(S.fx[k], S.fz[k]), S.fz[k]), spr_scale(S.fz[k]), (int)S.fz[k], t + k, C(k == 0 ? 0xf05a48 : k == 1 ? 0xf4b83c : 0x40b0c0), 0);
    if (S.day < 6) parasol((int)prjx(130, 114), (int)prjy(gh(130, 114), 114), spr_scale(114), 114);
    if (M.st != MI_NONE) { int sc = spr_scale(M.z), X = (int)prjx(M.x, M.z), Y = (int)prjy(gs(M.x, M.z), M.z); shadow_at(X, Y, 5 * sc, (int)M.z); mila(X, Y, sc, (int)M.z - 2, M.pose, (int)(t * 5), M.flip); }
}
/* ---- a soft picture behind her face ---- */
static void film_face(int th, float t, int m, int mood, int coat, float zoom) { paint_sea(th, t, 96, 300, 196, 0, .2f); { int x, y; for (y = 0; y < H; y += 3) for (x = 0; x < W; x += 3) { int X = x + 1 < W ? x + 1 : x, i, j; u32 a = mix(fb[y * W + X], fb[minf(y + 2, H - 1) * W + x], 128); for (j = 0; j < 3 && y + j < H; j++) for (i = 0; i < 3 && x + i < W; i++) fb[(y + j) * W + x + i] = a; } } face(120 + 2 * sn(t * .7f), 92 + 1.4f * sn(t * 1.3f), zoom, m, mood, t, coat); }
/* ---- the book ---- */
static void book_page(int pg, float t, float x0, float y0)
{
    static const char *TX[3][6] = { { "HOW TO STOP THE SEA", "a line: no", "a moat: no", "stones: a little", "a big wall: no", "high up: no" }, { "WHERE THE SEA WAS", "I was born: 40 steps", "I was 3: 31 steps", "I was 5: 22 steps", "last year: 15 steps", "now: 9 steps" }, { "THE HOUSE IS HERE", "", "", "", "I must learn faster", "than the winter." } }; u32 pp = C(0xfff4dc), ln = C(0xa8c4d4), ink = C(0x2c4a7c), red = C(0xd04a3c); int i; (void)t;
    rect(x0 + 5, y0 + 6, 172, 132, C(0x1a1420), .4f); rect(x0 - 3, y0 - 3, 178, 136, C(0xa84838), 1); rect(x0, y0, 172, 130, pp, 1); rect(x0 + 168, y0, 4, 130, C(0xd8c8a8), 1); for (i = 0; i < 6; i++) rect(x0 + 6, y0 + 23 + i * 20, 160, 1, ln, .8f); for (i = 0; i < 8; i++) { disc(x0 + 1, y0 + 9 + i * 16, 2.5f, C(0x5a2820), 1); }
    for (i = 0; i < 6; i++) if (TX[pg][i][0]) text(i ? 0 : 2, (int)x0 + 13, (int)y0 + 3 + i * 20, TX[pg][i], i == 0 ? red : ink, 1, 0);
    if (pg == 1) for (i = 0; i < 5; i++) { static const int ST[5] = { 40, 31, 22, 15, 9 }; rect(x0 + 13, y0 + 40 + i * 20, ST[i] * 3.3f, 3, i == 4 ? red : C(0x68a0c0), .8f); }
    if (pg == 2) { float x = x0 + 92, y = y0 + 80; cap(x - 20, y, 1, x + 20, y, 1, ink, 1); cap(x - 18, y, 1, x - 18, y - 22, 1, ink, 1); cap(x + 18, y, 1, x + 18, y - 22, 1, ink, 1); cap(x - 22, y - 21, 1, x, y - 40, 1, red, 1); cap(x + 22, y - 21, 1, x, y - 40, 1, red, 1); cap(x + 9, y - 33, 1, x + 9, y - 44, 1, red, 1); cap(x + 14, y - 28, 1, x + 14, y - 44, 1, red, 1); cap(x + 9, y - 44, 1, x + 14, y - 44, 1, red, 1); rect(x - 4, y - 14, 8, 14, ink, .7f); for (i = 0; i < 3; i++) { float X = x + (i == 0 ? -13 : i == 1 ? 8 : -3); rect(X, y - (i == 2 ? 30 : 16), 6, 6, C(0x68a0c0), 1); } for (i = 0; i < 9; i++) cap(x - 78 + i * 6, y + 2 * sn(i * 2.f), 1, x - 72 + i * 6, y + 2 * sn(i * 2.f + 2), 1, C(0x3a88b8), 1); }
}
/* ---- the scenes ---- */
enum { SC_SEA, SC_BEACH, SC_FACE, SC_BOOK, SC_SHIP, SC_BACK, SC_HOUSE };
typedef struct { int8_t when, sc, v, a, b, c; } Beat;                /* when = day * 2 + (0 before, 1 after) */
static const Beat BT[] = {
    { 0, SC_SEA, V_i1, TH_MORN, 0, 0 }, { 0, SC_BEACH, V_i2, CA_LOW, CA_WIDE, 0 }, { 0, SC_FACE, V_i3, TH_MORN, 2, 1 }, { 0, SC_BEACH, V_i4, CA_LINE, CA_GAME, P_SHOUT },
    { 1, SC_FACE, V_a1, TH_MORN, 2, 1 }, { 1, SC_SEA, V_a1b, TH_GOLD, 0, 0 },
    { 2, SC_BEACH, V_b2, CA_LOW, CA_GAME, P_CHEER }, { 3, SC_FACE, V_a2, TH_NOON, 1, 0 },
    { 4, SC_BEACH, V_b3, CA_LOW2, CA_GAME, P_STAND }, { 5, SC_FACE, V_a3, TH_GREY, 2, 1 }, { 5, SC_SEA, V_a3b, TH_GREY, 0, 0 },
    { 6, SC_BEACH, V_b4, CA_LOW, CA_GAME, P_CHEER }, { 7, SC_BEACH, V_a4, CA_WIDE, CA_NEAR, P_WRITE },
    { 8, SC_BEACH, V_b5, CA_LOW, CA_GAME, P_STAND }, { 9, SC_FACE, V_a5, TH_ROSE, 1, 1 }, { 9, SC_SEA, V_a5b, TH_ROSE, 0, 1 },
    { 10, SC_BEACH, V_b6, CA_LOW, CA_GAME, P_STAND }, { 11, SC_FACE, V_a6, TH_DUSK, 1, 2 }, { 11, SC_HOUSE, V_a6b, CA_NEAR, CA_DUNE, P_LOOK }, { 11, SC_HOUSE, V_a6c, CA_DUNE, CA_HOUSE, P_LOOK },
    { 12, SC_BEACH, V_b7, CA_LOW, CA_GAME, 0 }, { 13, SC_BOOK, V_a7, 0, 0, 0 },
    { 14, SC_SEA, V_b8, TH_STORM, 1, 0 }, { 14, SC_HOUSE, V_b8b, CA_LOW, CA_DUNE, P_LOOK }, { 15, SC_HOUSE, V_a8, CA_HOUSE, CA_DUNE, P_STAND }, { 15, SC_FACE, V_a8b, TH_MORN, 1, 0 }, { 15, SC_SEA, V_a8c, TH_MORN, 0, 0 },
    { 16, SC_SHIP, V_b9, TH_CLEAR, 0, 0 }, { 16, SC_BACK, V_w1, TH_CLEAR, 1, 0 }, { 16, SC_SHIP, V_w2, TH_CLEAR, 1, 0 },
    { 17, SC_HOUSE, V_a9, CA_LOW, CA_WIDE, 0 }, { 17, SC_BACK, V_w3, TH_GOLD, 1, 0 }, { 17, SC_SEA, V_a9b, TH_GOLD, 0, 0 } };
#define NBT ((int)(sizeof BT / sizeof BT[0]))
static int bi, bwhen; static float bt_t, bdur;
static void beat_start(int i)
{
    const Beat *b = &BT[i]; int d = b->when >> 1, after = b->when & 1; bi = i; bt_t = 0; bdur = VO[b->v].len / 16000.f; vox(b->v); fade = maxf(fade, .5f);
    if (b->sc == SC_BEACH || b->sc == SC_HOUSE) {
        if (!after || i == 0 || BT[i - 1].when != b->when || S.day != d) { if (S.day != d || !after) day_build(d); }
        S.day = d; theme(b->when == 15 ? TH_MORN : b->when == 17 ? TH_GOLD : DAY[d].th); art_theme(); dune_make(d == 7 ? .8f : d == 8 ? 0 : .35f); dune_light(); M.pose = b->c; M.flip = 0; if (after) { M.x = d == 3 ? 88 : 104; M.z = 114; M.st = MI_IDLE; } house_big = b->when == 17 ? .8f : 1;
        if (d == 7 || b->sc == SC_HOUSE) { int x; day_build(d == 8 ? 0 : 0); S.day = d == 5 ? 5 : d; for (x = 0; x < NC; x++) { bh[x] = beach_h(x % GW, x / GW) + (d == 8 ? 1.6f * sst(44, 60, x / GW) : 0); hd[x] = 0; orig[x] = -99; wh[x] = maxf(0, tide - bh[x]); } S.nfl = 0; theme(b->when == 15 ? TH_MORN : b->when == 17 ? TH_GOLD : DAY[d].th); art_theme(); dune_light(); milacoat = d == 7; M.st = d == 8 ? MI_NONE : MI_IDLE; M.x = 104; M.z = 112; M.pose = b->c; } }
}
static void advance(void);
static void story_start(int when) { int i; bwhen = when; mode = M_STORY; mt = 0; fade = 1; for (i = 0; i < NBT; i++) if (BT[i].when == when) { beat_start(i); return; } bi = -1; }
static void subtitle(int v, float a)
{
    static const char *WHO[3] = { "THE SEA", "MILA", "MILA" }; const u32 col[3] = { C(0x7ce0dc), C(0xff9a7c), C(0xffc860) }; int l, y; if (v < 0) return; l = wrap(0, VO[v].t, 0, 0, 218, 17, 0, 0, 0); y = 240 - 26 - l * 17; soft_box(y - 2, 240, .76f * a); { int who = VO[v].who, w = tw(2, WHO[who], 1) + 10; rect(9, y - 9, w, 14, col[who], a); text(2, 14, y - 12, WHO[who], INK, a, 1); } wrap(0, VO[v].t, 12, y + 5, 218, 17, CREAM, a, 1);
}
static void seagull_cry(void) { sweep(1180, 820, .22f, .045f, 1); }
static void story_draw(float dt)
{
    const Beat *b = &BT[bi]; float u = bt_t / (bdur + 1.2f), t = rt; int ta = VX_.on || (!A.voice && bt_t < bdur);
    switch (b->sc) {
    case SC_SEA: paint_sea(b->a, t, 88 - 10 * u, 214, 170, b->b ? .25f + .30f * sst(0, 1, u) : 0, b->b ? 1 : .2f); if (b->c) boat(80, 118, 1.6f, sst(.25f, .5f, u) * 1.2f + .06f * sn(t * 2)); if (b->when == 0) { boat(196 - 20 * u, 90 - 10 * u, .5f, .05f * sn(t * 2)); gull((int)(40 + 60 * u), 60, 1, -1, (int)(t * 4) % 5 < 2, 1); } if (b->when == 1) bigmila(-100, 0, 1, 0, 0, 0); if (b->when == 17) { gull((int)(150 - 60 * u), 50, 1, -1, (int)(t * 4) % 5 < 2, 1); } break;
    case SC_BEACH: world_step(dt); S.t += dt; cam_mix(b->a, b->b, u * 1.1f); film_beach(t, 0, 0); break;
    case SC_HOUSE: world_step(dt); S.t += dt; cam_mix(b->a, b->b, u * 1.15f); if (S.day == 7 && b->when == 14 && fli(t * 1.2f) % 3 == 0 && dt > 0) wave_add(40 + 80 * rnd((int)(t * 3), 1), .12f); film_beach(t, 1, S.day == 5 || S.day == 7 ? .9f : S.day == 8 ? .5f : 0); break;
    case SC_FACE: film_face(b->a, t, ta ? b->b : 0, b->c, b->when == 15, 1.72f + .12f * u); break;
    case SC_BOOK: { int pg = (int)(u * 3.2f); if (pg > 2) pg = 2; paint_sea(TH_MORN, t, 50, 120, 190, 0, .1f); light_apply(0); book_page(pg, t, 34, 6 + 2 * sn(t * .8f)); return; } break;
    case SC_SHIP: paint_sea(b->a, t, 92, 236, 60, 0, .2f); ship_draw(b->b ? 96 : 268 - 170 * sst(0, 1, u), 134, b->b ? 1.5f : 1.25f, t, b->b); break;
    default: paint_sea(b->a, t, 70, 134, 176, 0, .2f); if (b->b) ship_draw(172, 78, .34f, t, 0); bigmila(92, 160, 1.45f, .8f, t, b->b); break; }
    light_apply(0);
}
static void story_skip(void) { vox_stop(); advance(); }
static void story_frame(float dt)
{
    int done; if (bi < 0) { advance(); return; } if (pressed[B_MENU] || pressed[B_START]) { open_pause(); return; } bt_t += dt; story_draw(dt); subtitle(BT[bi].v, cl01(bt_t * 4)); if (bt_t > .8f) text(2, 232 - tw(2, "A: next", 0), 222, "A: next", C(0xb8c8d0), .9f, 0);
    { static float gt; gt -= dt; if (gt < 0) { gt = 5 + 5 * rnd((int)(rt * 5), 2); if (BT[bi].sc != SC_BOOK && curth != TH_STORM) seagull_cry(); } }
    done = bt_t > bdur + 1.0f && !VX_.on; if ((pressed[B_A] && bt_t > .25f) || done) { vox_stop(); if (bi + 1 < NBT && BT[bi + 1].when == bwhen) beat_start(bi + 1); else advance(); } else if (pressed[B_B] && bi > 0 && BT[bi - 1].when == bwhen) beat_start(bi - 1);
}
/* ---- the end ---- */
static void credits_frame(float dt)
{
    static const char *T_[] = { "This is real.", "In 2011, engineers in", "the Netherlands put a", "mountain of sand in the sea.", "Its name: the Sand Motor.", "The wind and the sea", "did the rest.", "", "Thank you for being the sea.", "", "Made for Oleksiy", "in one night, by Claude.", "29 December 2026", "Voices: ElevenLabs", "", "The beach is open now:", "new castles, without end." }; int i, n = sizeof T_ / sizeof T_[0]; float y0 = 250 - mt * 15; paint_sea(TH_GOLD, rt, 84, 196, 176, 0, .1f); bigmila(60, 230, 1.0f, .7f, rt, 1); light_apply(0); shade_box(0, 240, INK, .42f * sst(1, 3, mt)); if (y0 < -n * 21 - 10) y0 = -n * 21 - 10;
    for (i = 0; i < n; i++) { float y = y0 + i * 21; if (y > -20 && y < 240 && T_[i][0]) textc(i == 0 ? 1 : 0, (int)y, T_[i], i == 0 ? C(0xffd070) : CREAM, 1, 0); }
    if (y0 <= -n * 21 + 40) { logo(96, 1, 1); } if (mt > 2) text(2, 232 - tw(2, "A: title", 0), 222, "A: title", CREAM, .8f, 0); if (mt > 2 && (pressed[B_A] || pressed[B_MENU] || pressed[B_START])) { G.stage = 27; enter_title(); }
    (void)dt;
}
