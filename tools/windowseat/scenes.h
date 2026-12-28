/* scenes.h - the story between the races: the cabin, the envelope, the summer car, the mirror, the platform; the title and the chapter cards */
static void advance(void); static void enter_title(void); static void go_stage(void); static void go_stage_resume(void); static void resume_keep(void); static void trailer_start(void); static void go_race(int l, int y); static void save_state(void);
/* idle drops: they slide, wipe the breath, and join */
static struct { float x, y, v, r; } id_[14]; static int idn;
static void title_drops(void) { int i; idn = 12; for (i = 0; i < idn; i++) { id_[i].x = 10 + 220 * rnd(i, 401); id_[i].y = 230 * rnd(i, 402); id_[i].r = 2.5f + 5 * rnd(i, 403); id_[i].v = 0; } }
static void idle_drops(float dt, float ymax)
{
    int i; for (i = 0; i < idn; i++) { float go = sn(rt * (.3f + .1f * rnd(i, 5)) + i * 2.1f); id_[i].v += ((go > .55f ? 34 + id_[i].r * 5 : 0) - id_[i].v) * minf(1, dt * 3); id_[i].y += id_[i].v * dt; id_[i].x += sn(id_[i].y * .08f + i) * id_[i].v * dt * .2f; if (id_[i].y > ymax) { id_[i].y = -10; id_[i].x = 8 + 224 * rnd((int)(rt * 9), i); } if (id_[i].v > 4 && id_[i].y > 0) wet(id_[i].x, id_[i].y - 2, id_[i].r * .8f, 8); }
}
static void idle_draw(void) { int i; for (i = 0; i < idn; i++) { if (id_[i].r > 4) caustic(id_[i].x, id_[i].y, id_[i].r, C(0xffffff), .6f, rt); lens_draw((int)id_[i].x, (int)id_[i].y, id_[i].r, (int)(id_[i].v / 24), C(0xe8f4ff), 1.25f); } }
static void beads_still(int n, int seed, float ymax) { int i; for (i = 0; i < n; i++) { float r = 1 + 2.2f * rnd(i, seed) * rnd(i, seed + 1); lens_draw((int)(240 * rnd(i, seed + 2)), (int)(ymax * rnd(i, seed + 3)), r, 0, C(0xffffff), 1.15f); } }
static void big_drop(float x, float y, float r, int st, int who, int day) { u32 c = who ? AMBER : TEAL; caustic(x, y, r, mixc(c, C(0xffffff), .3f), 1.1f, rt); glow(x, y + r, r * 3.4f, c, day ? .09f : .4f); lens_t = who ? C(0xff9020) : C(0x30b8e8); lens_m = 74; lens_draw((int)(x + .5f), (int)(y + .5f), r, st, c, day ? .95f : 1.32f); lens_m = 0; }
/* wet glass in front of a place, for cards, title and results */
static void wetglass(float dt, int th, float bl) { world_tick(th, dt, th == TH_SUMMER || th == TH_DAWN || th == TH_ARRIVE || th == TH_TUNNEL ? 0 : 1, 2); glass_base(bl); if (bl < .3f) bokeh(PL[th].spec); { static int rf; rf = (rf + 5) % 240; refog(rf, rf + 5, 3); } glass_fog(0, mixc(C(PL[th].tint), C(0xffffff), .22f), 1.f, 1.f + .3f * lampk); }
static void end_glow(int th) { bloom_th = th >= TH_SUMMER ? 250 : 222; if (lampk > 0) glow(lampx, 70, 150, C(PL[th].acc), .24f * lampk); light_apply(0); }
static void title_view(float dt)
{
    int k; idle_drops(dt, 250); finger("WINDOW", 20, 24, 4.55f, 3.6f, mt < .2f && G.seen_trailer ? 999 : 999, maxf(0, mt - 1)); finger("SEAT", 48, 74, 4.55f, 3.6f, 999, maxf(0, mt - 1.5f)); (void)k;
    wetglass(dt, TH_CITY, 0); beads_still(34, 500, 240); idle_draw(); end_glow(TH_CITY);
}
static void card_bg(float dt, int th) { static int l = -1; if (l != th || mt < .05f) { glass_fill(120); title_drops(); l = th; } spd = 90; idle_drops(dt, 250); wetglass(dt, th, 0); idle_draw(); end_glow(th); }
static void win_view(float dt)
{
    const char *w = leg == L_CAR ? "SHE WON" : leg == L_DAWN || kitwon ? "KIT WON" : "YOU WON"; float s = 200 / fingerw(w, 1); if (mt < .1f) { glass_fill(205); title_drops(); } idle_drops(dt, 250); finger(w, 20, 40, s, 3.4f, mt * 60, maxf(0, mt - 2));
    wetglass(dt, LEG[leg].th, 0); beads_still(26, 520, 240); idle_draw(); end_glow(LEG[leg].th);
}
static void how_view(float dt, int p)
{
    static float ph; ph += dt; if (mt < .05f) { glass_fill(150); idn = 0; } wetglass(dt, TH_CITY, 0);
    if (p == 0) { refl_draw(-10, 20, .8f, 0, C(0xffe0c0)); beads_still(20, 531, 118); end_glow(TH_CITY); return; }
    { float u = ph * .34f - fli(ph * .34f), y1 = 42 + 56 * u, y2 = 42 + 56 * maxf(0, u * .93f - .02f), x1 = 78 + 9 * sn(y1 * .09f), x2 = 160 + 9 * sn(y2 * .08f + 2); int i; for (i = 0; i < 6; i++) { float by = 50 + i * 9, bx = 78 + 9 * sn(by * .09f); if (by > y1) lens_draw((int)bx, (int)by, 3, 0, C(0xffffff), 1.2f); } if (p == 1) { rect(30, 108, 180, 4, C(0x15161e), 1); rect(30, 112, 180, 6, C(0x5a3626), 1); }
        if (p == 1) { wet(x1, y1, 7, 6); wet(x2, y2, 7, 6); big_drop(x1, y1, 9 + 3 * u, 2, 0, 0); big_drop(x2, y2, 9, 2, 1, 0); }
        else { float x = 120 + 46 * sn(ph * 1.3f), d = cs(ph * 1.3f); big_drop(x, 62, 12, 1, 0, 0); arrow(x + (d > 0 ? 24 : -24), 62, d > 0 ? 3 : 2, 8, CREAM, .5f + .5f * absf(d)); wet(x, 60, 8, 6); } }
    end_glow(TH_CITY);
}

/* ---- the places of the story ---- */
static void ink_text(const char *s, float x, float y, float sc, float r, u32 c) { for (; *s; s++) { const char *q = STK[(*s - 32) % 96]; float a = 0, b = 0; int up = 1; for (; q && *q;) { float nx, ny; if (*q == ' ') { q++; continue; } if (*q == '/') { up = 1; q++; continue; } nx = x + (q[0] - '0') * sc - (*s == 'I' ? 2.2f * sc : 0); ny = y + (q[1] - '0') * sc; q += 2; if (!up) cap(a, b, r, nx, ny, r, c, 1); a = nx; b = ny; up = 0; } x += (*s == ' ' ? 5 : *s == 'I' ? 4.4f : 8.6f) * sc; } }
/* shot 0: beside her.  1: close, the window out of focus.  2: the whole compartment, and the empty seat */
static void cabin(float dt, int th, int mood, int shot, float t)
{
    float push = minf(t * .9f, 9), bl = (rt - fli(rt / 3.7f) * 3.7f) < .15f, br = sn(rt * 1.5f) * .7f; u32 acc = C(PL[th].acc), wc = mixc(C(PL[th].tint), C(0xffffff), .25f); int k, x, y, day = th >= TH_SUMMER; spd = th == TH_STATION || th == TH_ARRIVE ? 0 : 150;
    world_tick(th, dt, day || th == TH_TUNNEL ? 0 : 1, shot == 1 ? 2 : 1); bloom_th = day ? 250 : 222;
    if (shot == 1) {
        glass_base(.12f); bokeh(day ? .4f : .9f); glass_fog(0, C(PL[th].tint), .8f, .8f + .4f * lampk); beads_still(26, 550 + th, 200); for (k = 0; k < 3; k++) { float yy = rt * (9 + k * 6) + k * 90; yy = yy - fli(yy / 270) * 270 - 15; caustic(20 + k * 24 + 4 * sn(yy * .05f), yy, 7 + k, C(0xffffff), .7f, rt); lens_draw((int)(20 + k * 24 + 4 * sn(yy * .05f)), (int)yy, 7.5f + k * 1.5f, 1, C(0xffffff), day ? 1 : 1.3f); }
        for (k = 0; k < 4; k++) rect(214 + k * 7 - push, 0, 8, H, mixc(C(0x5a1c28), C(0x2a0e18), k & 1 ? .2f : .75f), 1);
        nora(46 - push * 1.4f, -22 - push * .8f + br, 1.92f + push * .012f, mood, bl, C(0xffc070), .8f, wc, .6f + .4f * lampk, 1); glow(236, 10, 150, C(0xffb060), day ? .12f : .5f); if (lampk > 0) glow(lampx, 80, 130, acc, (day ? .05f : .3f) * lampk); light_apply(0); bloom_th = 222; return;
    }
    if (shot >= 2) {
        u32 wl = C(0x4a2c26), wd = C(0x2c1814), st = C(0x2a4a50), sd = C(0x16282e); float wx = 46, wy = 34, ww = 124, wh = 92; for (y = 0; y < H; y++) span(y, 0, W, mixc(wl, wd, .3f + y / 340.f), 1);
        for (y = 0; y < (int)wh; y++) for (x = 0; x < (int)ww; x++) fb[(y + (int)wy) * W + x + (int)wx] = scn[(int)(y * 2.1f + 14) * W + (int)(x * 1.6f + 20)];
        for (k = 0; k < 26; k++) { int bx = (int)(wx + 4 + (ww - 8) * rnd(k, 651)), by = (int)(wy + 3 + (wh - 6) * rnd(k, 652)); lens_draw(bx, by, 1 + 1.6f * rnd(k, 653), 0, C(0xffffff), 1.2f); }
        rect(wx - 6, wy - 6, ww + 12, 6, C(0x7a4a34), 1); rect(wx - 6, wy + wh, ww + 12, 7, C(0x8a5a40), 1); rect(wx - 6, wy, 6, wh, C(0x7a4a34), 1); rect(wx + ww, wy, 6, wh, C(0x5a3426), 1); rect(wx, wy, ww, 2, C(0x0c0808), .6f); rect(wx + ww / 2 - 1, wy, 3, wh, C(0x5a3426), 1);
        for (k = 0; k < 4; k++) { rect(wx - 6 + k * 5, wy - 4, 5, wh + 2 - k * 3, k & 1 ? C(0x5a1c28) : C(0x7a2834), 1); rect(wx + ww - 14 + k * 5, wy - 4, 5, wh - 7 + k * 3, k & 1 ? C(0x5a1c28) : C(0x7a2834), 1); }
        rect(0, 10, W, 3, C(0xc89858), 1); for (k = 0; k < 9; k++) rect(k * 30 + 6, 10, 1.4f, 12, C(0xc89858), .8f); rect(0, 20, W, 2, C(0xa87840), 1); rect(146, -2, 46, 13, C(0x6a4a30), 1); rect(150, 1, 38, 2, C(0xa88050), 1); ell(60, 8, 22, 8, C(0x3a5a4a), 1);
        rect(-4, 104, 40, 100, sd, 1); rect(0, 96, 34, 60, st, 1); disc(17, 96, 17, st, 1); rect(0, 156, 62, 18, st, 1); rect(0, 156, 62, 3, C(0x4a7a80), .8f); rect(0, 174, 62, 40, sd, 1); for (k = 0; k < 3; k++) disc(9 + k * 9, 124, 1.4f, C(0x8ab0b0), .8f);
        rect(204, 90, 40, 120, sd, 1); rect(208, 96, 34, 64, st, 1); disc(224, 96, 17, st, 1); rect(180, 158, 62, 18, st, 1); rect(180, 158, 62, 3, C(0x4a7a80), .8f); rect(180, 176, 62, 40, sd, 1); rect(0, 212, W, 28, C(0x140c0c), 1);
        tri(wx, 212, wx + ww, 212, wx + ww * .5f + (lampx - 120) * .4f, 126, C(PL[th].s2), .07f + .1f * lampk);
        { u32 cu = C(0x34587c); cap(214, 150, 15, 196, 162, 12, cu, 1); cap(196, 163, 9, 172, 164, 8, C(0x2a2438), 1); cap(172, 164, 7, 170, 200, 5.4f, C(0x2a2438), 1); cap(168, 204, 5, 160, 206, 4, C(0x5a2c20), 1); nora(158, 70 + br * .5f, .52f, mood, bl, C(0xffc070), .9f, wc, .6f + .4f * lampk, 1); cap(206, 134, 7, 190, 152, 5.4f, cu, 1); cap(190, 152, 5, 178, 148, 4, cu, 1); disc(176, 147, 4, C(0xe0a080), 1); }
        if (shot == 3) {                                        /* and somebody sits there now */
            u32 cu = C(0x3a3a60), lg = C(0x242038), sk = C(0xd89a78), hr_ = C(0x5a3020); float b2 = sn(rt * 1.3f + 1) * .6f; cap(30, 150, 16, 46, 163, 12, cu, 1); cap(48, 164, 9, 74, 165, 8, lg, 1); cap(74, 165, 7, 76, 201, 5.4f, lg, 1); cap(78, 205, 5, 86, 206, 4, C(0x5a2c20), 1);
            ell(33, 116 + b2, 17, 27, cu, 1); rect(30, 82 + b2, 9, 12, sk, 1); ell(38, 72 + b2, 12, 14, sk, 1); disc(50, 74 + b2, 2.6f, sk, 1); ell(42, 82 + b2, 9, 6.6f, hr_, 1); half(36, 71 + b2, 14.5f, 16, C(0x4a2a34), 1); rect(21, 68 + b2, 29, 4, C(0x6a3c44), 1); disc(35, 55 + b2, 3.6f, C(0x6a3c44), 1); disc(45, 73 + b2, 1.5f, C(0x1a1020), 1); cap(43, 81 + b2, .8f, 49, 79.4f + b2, .8f, C(0xffe8d8), 1); cap(24, 93 + b2, 4.4f, 44, 94 + b2, 4.4f, C(0xf0b040), 1); cap(41, 96 + b2, 3.8f, 43, 118 + b2, 3.4f, C(0xf0b040), 1); cap(36, 108 + b2, 6, 58, 126, 5, cu, 1); { float r_ = sn(rt * .8f) * 2; cap(58, 126, 4.6f, 72, 108 + r_, 3.6f, cu, 1); disc(74, 104 + r_, 3.6f, sk, 1); cap(75, 102 + r_, 1.5f, 80, 96 + r_, 1.3f, sk, 1); } glow(40, 90, 70, C(0xffb868), .35f); }
        rect(92, 134, 66, 4, C(0xa87048), 1); rect(92, 138, 66, 2, C(0x4a2c1c), 1); rect(120, 140, 5, 60, C(0x4a2c1c), 1); rect(104, 123, 9, 11, C(0xe8dcc8), 1); ring(114, 128, 3, 1.2f, C(0xe8dcc8), 1); rect(126, 131, 22, 3, C(0x8ec0b0), 1);
        rect(226, 52, 5, 8, C(0xc89858), 1); tri(216, 72, 240, 72, 228, 54, C(0xffd890), 1); beam(228, 72, 10, 58, 200, C(0xffd890), .10f); glow(226, 78, 110, C(0xffb868), .9f); glow(108, 78, 90, mixc(C(PL[th].s1), C(PL[th].tint), .5f), .45f); if (lampk > 0) glow(46 + lampx * .5f, 90, 90, acc, .5f * lampk); light_apply(0); bloom_th = 222; return;
    }
    glass_base(.78f); glass_fog(0, C(PL[th].tint), .8f, .75f + .4f * lampk); refl_draw(-96 + (int)(push * .5f), 14, day ? .10f : th == TH_TUNNEL ? .62f : .26f, 1, C(0xffe0c0));
    beads_still(30, 540 + th, 168); for (k = 0; k < 4; k++) { float yy = rt * (11 + k * 7) + k * 60, xx = 22 + k * 37; yy = yy - fli(yy / 190) * 190 - 10; lens_draw((int)(xx + 4 * sn(yy * .06f)), (int)yy, 4.5f + k * .7f, 1, C(0xffffff), day ? 1 : 1.3f); }
    /* the frame, the curtain, the table; one lamp above her */
    rect(0, 0, W, 9, C(0x1c1418), 1); rect(0, 9, W, 2, mixc(C(0x1c1418), acc, .5f), .8f); for (k = 0; k < 7; k++) { float xx = 206 + k * 6 + 2 * sn(k * 2.f); rect(xx, 0, 7, 176, mixc(C(0x5a1c28), C(0x2a0e18), (k & 1) ? .2f : .75f), 1); }
    rect(0, 170, W, 70, C(0x2a1a16), 1); rect(0, 170, W, 3, C(0xb87848), .9f); for (k = 0; k < 8; k++) rect(0, 176 + k * 8, W, 1, C(0x1c100e), .7f); ell(60, 184, 90, 14, acc, .10f);
    { float a = lampk * .28f; tri(lampx - 60, 170, lampx + 50, 170, lampx + 120, 240, acc, a * .5f); }                                                             /* the lamp outside slides over the table */
    ell(40, 176, 17, 4, C(0x0a0606), .5f); rect(28, 154, 22, 20, C(0xe8dcc8), 1); ell(39, 174, 11, 3, C(0xe8dcc8), 1); ell(39, 154, 11, 3, C(0xfff6e4), 1); ell(39, 154, 9, 2.2f, C(0x5a2c18), 1); ring(52, 163, 6, 1.8f, C(0xe8dcc8), 1); rect(28, 156, 5, 17, C(0xb8a894), .7f); for (k = 0; k < 7; k++) { float u = k / 7.f + rt * .25f; u -= fli(u); disc(39 + 5 * sn(u * 7 + rt), 150 - u * 40, 3 + 6 * u, C(0xffffff), .11f * (1 - u)); }
    nora(112 - push, 26 - push * .6f + br, 1.22f + push * .006f, mood, bl, C(0xffc070), .8f, wc, .55f + .4f * lampk, 1); glow(236, 4, 130, C(0xffb060), day ? .12f : .55f); if (lampk > 0) glow(lampx, 80, 120, acc, (day ? .05f : .3f) * lampk);
    light_apply(0); bloom_th = 222;
}
static void envelope(float t)
{
    int k, y; float s = 1 + minf(t * .012f, .07f); for (y = 0; y < H; y++) span(y, 0, W, mixc(C(0x6a4028), C(0x3a2018), y / 240.f + .2f * n1(y * .4f, 3)), 1); for (k = 0; k < 9; k++) { rect(0, k * 27 + 4, W, 1.4f, C(0x2a140e), .8f); rect(0, k * 27 + 6, W, 1, C(0x8a5a3a), .5f); }
    { static const short E_1[] = { -72,-38, 66,-52, 76,34, -62,48 }, E_2[] = { -72,-38, 66,-52, 6,12 }, SH_[] = { -68,-30, 72,-44, 82,44, -56,58 }, T1[] = { -40,-24, 74,-10, 68,34, -46,20 }, T2[] = { -36,-16, 78,-2, 72,42, -42,28 }; POLY(SH_, 104, 88, s, s, C(0x100806), .5f); POLY(E_1, 104, 88, s, s, C(0xe8d8b8), 1); POLY(E_2, 104, 88, s, s, C(0xd8c4a0), 1); cap(104 - 72 * s, 88 - 38 * s, .8f, 104 + 6 * s, 88 + 12 * s, .8f, C(0xa89070), 1); cap(104 + 66 * s, 88 - 52 * s, .8f, 104 + 6 * s, 88 + 12 * s, .8f, C(0xa89070), 1);
      { float x = 136 + maxf(0, 1 - t * .8f) * 60, y_ = 116 + maxf(0, 1 - t * .8f) * 50; POLY(T2, x, y_, s, s, C(0x100806), .45f); POLY(T1, x, y_, s, s, C(0x8ec0b0), 1); cap(x - 38 * s, y_ - 17 * s, 1.2f, x + 73 * s, y_ - 3 * s, 1.2f, C(0x2a5a50), 1); text(2, (int)x - 28, (int)y_ - 9, "NIGHT TRAIN", C(0x183830), 1, 1); text(0, (int)x - 30, (int)y_ + 5, "SEAT 14", C(0x183830), 1, 0); disc(x + 52 * s, y_ + 14 * s, 9, C(0x2a5a50), 1); star(x + 52 * s, y_ + 15 * s, 5, 1); } }
    if (t > 1.8f) { float a = sst(1.8f, 2.6f, t); rect(36, 26 - 6 * (1 - a), 116, 44, C(0x100806), .35f * a); rect(32, 20 - 6 * (1 - a), 116, 44, C(0xfff8e4), a); if (a > .9f) { ink_text("WINDOW", 38, 27, 1.5f, .8f, C(0x24406a)); ink_text("SEAT", 110, 27, 1.02f, .8f, C(0x24406a)); ink_text("K.", 118, 45, 1.6f, .9f, C(0xc05a20)); } }
    /* the window throws its drops onto the table: small dancing lights */
    for (k = 0; k < 13; k++) { float yy = rt * (9 + 11 * rnd(k, 5)) + 240 * rnd(k, 6), x = 240 * rnd(k, 7), r = 5 + 6 * rnd(k, 8); yy = yy - fli(yy / 260) * 260 - 10; ell(x + yy * .15f, yy, r, r * .7f, C(0xffe4b0), .10f); ell(x + yy * .15f, yy + r * .4f, r * .5f, r * .25f, C(0xfff4d8), .22f); }
    glow(200, 20, 200, C(0xffb868), .75f); glow(60, 220, 120, C(0x5070b0), .25f); light_apply(0);
}
static void kid_back(float x, float y, float s, u32 hair, u32 coat, int tuft) { ell(x, y + 58 * s, 36 * s, 34 * s, coat, 1); rect(x - 6 * s, y + 18 * s, 12 * s, 12 * s, C(0xb87858), 1); ell(x - 21 * s, y + 4 * s, 4 * s, 6 * s, C(0xd89a78), 1); ell(x + 21 * s, y + 4 * s, 4 * s, 6 * s, C(0xd89a78), 1); ell(x, y, 21 * s, 24 * s, hair, 1); if (tuft) { cap(x - 2, y - 22 * s, 3 * s, x + 5 * s, y - 32 * s, 1 * s, hair, 1); cap(x - 4, y - 22 * s, 2.4f * s, x - 7 * s, y - 30 * s, .8f * s, hair, 1); } else { cap(x - 17 * s, y + 8 * s, 6 * s, x - 21 * s, y + 38 * s, 3 * s, hair, 1); cap(x + 17 * s, y + 8 * s, 6 * s, x + 21 * s, y + 38 * s, 3 * s, hair, 1); disc(x - 20 * s, y + 26 * s, 3 * s, C(0xe85848), 1); disc(x + 20 * s, y + 26 * s, 3 * s, C(0xe85848), 1); } { int k; for (k = 0; k < 5; k++) cap(x + (k - 2) * 3 * s, y - 20 * s, .6f, x + (k - 2) * 8 * s, y + 12 * s, .5f, mixc(hair, C(0xffd890), .4f), .5f); } half(x, y - 4 * s, 20 * s, 20 * s, C(0xffe8a8), .16f); }
static void kid_side(float x, float y, float s, u32 hair, u32 coat) /* Kit, small, looking to the right */
{
    ell(x - 2 * s, y + 58 * s, 34 * s, 34 * s, coat, 1); rect(x - 8 * s, y + 16 * s, 13 * s, 14 * s, C(0xc88868), 1); ell(x, y, 20 * s, 22 * s, C(0xe8b088), 1); disc(x + 20 * s, y + 5 * s, 3.4f * s, C(0xe8b088), 1); ell(x + 9 * s, y + 9 * s, 5 * s, 3.4f * s, C(0xe88868), .6f);
    ell(x + 11 * s, y - 1 * s, 3.6f * s, 4.4f * s, C(0xfffaf0), 1); disc(x + 13 * s, y - .5f * s, 2.1f * s, C(0x1a1020), 1); disc(x + 13.6f * s, y - 1.4f * s, .8f * s, C(0xffffff), 1); cap(x + 6 * s, y - 8 * s, 1, x + 15 * s, y - 7 * s, .8f, hair, 1); cap(x + 9 * s, y + 13 * s, .9f, x + 16 * s, y + 10.5f * s, .7f, C(0x9a3c38), 1);
    { static const short HR[] = { -21,8, -23,-6, -18,-20, -6,-27, 8,-25, 18,-16, 19,-8, 10,-12, 0,-11, -4,-4, -8,2, -10,14 }; POLY(HR, x, y, s, s, hair, 1); } cap(x - 2 * s, y - 24 * s, 3 * s, x + 6 * s, y - 34 * s, 1 * s, hair, 1); ell(x - 6 * s, y + 4 * s, 4 * s, 5.4f * s, C(0xd89a78), 1);
}
static void car(float dt, float t, int kind)                    /* the back seat, long ago.  1: he looks at her */
{
    float a, y1, y2; int i; spd = 110; world_tick(TH_SUMMER, dt, 0, 1); glass_base(.55f); glass_fog(0, C(PL[TH_SUMMER].tint), .7f, .9f); a = t * .16f; if (a > .92f) a = .92f; y1 = 34 + 92 * a; y2 = 38 + 78 * minf(a * 1.15f, .9f);
    wet(136 + 5 * sn(y1 * .1f), y1, 7, 5); wet(96 + 5 * sn(y2 * .1f), y2, 7, 5); beads_still(26, 580, 150); big_drop(96 + 5 * sn(y2 * .1f), y2, 9, 2, 1, 1); big_drop(136 + 5 * sn(y1 * .1f), y1, 9, 2, 0, 1);
    for (i = 0; i < 22; i++) { float h = 22 - i, w = sqrtf(22 * 22 - h * h); span(i, 0, 22 + 22 - w, C(0x3a4a44), 1); span(i, W - 44 + w, W, C(0x3a4a44), 1); } rect(0, 0, W, 12, C(0x3a4a44), 1); rect(0, 0, 14, H, C(0x3a4a44), 1); rect(226, 0, 14, H, C(0x3a4a44), 1); rect(0, 12, W, 2, C(0x8aa090), .8f); rect(0, 152, W, 90, C(0x5a7060), 1); rect(0, 152, W, 4, C(0x9ab8a0), 1); rect(150, 166, 40, 6, C(0xc8d0c8), 1); disc(152, 169, 6, C(0xe0e8e0), 1);
    if (kind) kid_side(82, 136, 1.02f, C(0x8a5428), C(0xe89038)); else kid_back(82, 136, .92f, C(0x8a5428), C(0xe89038), 1); kid_back(162, 128, 1.08f, C(0x6a3020), C(0x3a78a0), 0);
    for (i = 0; i < 3; i++) { int y; for (y = 0; y < H; y++) span(y, 240 - i * 56 - y * .6f, 262 - i * 56 - y * .6f, C(0xfff0b0), .07f); } bloom_th = 252; glow(190, 40, 160, C(0xffe0a0), .10f); light_apply(0); bloom_th = 222;
}
static void macro(float dt, float t)                            /* two drops, very close */
{
    float s = sst(0, 3, t); spd = 110; if (t < .06f) glass_fill(130); world_tick(TH_CITY, dt, 1, 2); glass_base(0); bokeh(1); wet(88, 92, 17, 8); wet(156, 92, 17, 8); glass_fog(0, C(PL[TH_CITY].tint), .8f, .85f); beads_still(40, 560, 240);
    big_drop(88, 92, 15.4f, 0, 0, 0); big_drop(156, 92 + 3 * sn(rt * 3), 14, 0, 1, 0); end_glow(TH_CITY); text(1, 88 - tw(1, "NORA", 0) / 2, 48, "NORA", TEAL, s, 0); text(1, 156 - tw(1, "KIT", 0) / 2, 48, "KIT", AMBER, s, 0);
}
static void mirror_scene(float dt, float t) { spd = 150; world_tick(TH_TUNNEL, dt, 0, 1); glass_base(.4f); refl_draw(-2, 6 - (int)minf(t * 2, 10), .62f + .4f * lampk, 1, C(0xffe0c0)); glass_fog(0, C(PL[TH_TUNNEL].tint), .5f, .7f); beads_still(34, 590, 240); end_glow(TH_TUNNEL); }
static float endy;
static void platform(float dt, float t, int kind)               /* 0 he waits, 1 he is at the glass, 2 the finger, 3 both */
{
    int k; spd = 0; dist = 2000 + 60; ktw = kind == 0 && t > 1.4f; if (kind == 0) { ktx = 168; kty = 206; } else { ktx = 164; kty = 318; } kts = kind ? 2.05f : 1.12f;
    { static int lk = -1; if (lk != kind) { bgth = -1; lk = kind; } } world_tick(TH_ARRIVE, dt, 0, 1); glass_base(.86f); glass_fog(0, C(PL[TH_ARRIVE].tint), .5f, .95f); beads_still(18, 600, 200);
    rect(0, 206, W, 40, C(0x4a2c22), 1); rect(0, 206, W, 4, C(0xb87850), 1); rect(0, 201, W, 6, C(0x15161e), 1);
    if (kind) { float fy = endy, x = 92 + 3 * sn(fy * .12f); big_drop(60, 192, 12, 0, 1, 1); for (k = 60; k < (int)fy; k += 7) disc(92 + 3 * sn(k * .12f), k, 1.6f, C(0xffffff), .25f); { float r = 6.6f + .5f * sn(rt * 4); big_drop(x, fy, r, kind == 2 && endy > 62 ? 1 : 0, 0, 1); } if (kind < 3) { float gy = minf(fy + 19, 190); cap(x + 26, gy - 52, 9, x + 3, gy - 3, 6, C(0xa06850), .95f); cap(x + 26, gy - 52, 7.6f, x + 3, gy - 3, 4.8f, C(0xd89a78), 1); ell(x + 2, gy, 5.6f, 4.6f, C(0xf0b898), 1); ring(x + 2, gy, 9 + 2 * sn(rt * 5), 1.4f, C(0xffffff), .5f); } }
    bloom_th = 252; glow(120, 122, 170, C(0xffd890), .06f); light_apply(0); bloom_th = 222;
}

/* ---- the running order ---- */
enum { SC_CARD, SC_CABIN, SC_ENV, SC_CAR, SC_CAR2, SC_MACRO, SC_MIRROR, SC_PLAT, SC_GLASS, SC_FINGER, SC_BOTH, SC_AGAIN, SC_HOME };
typedef struct { int8_t v; uint8_t sc, md; } Beat; static Beat bt[14]; static int nbt, bi, sleg, skind; static float bt_t;
static void bt_add(int v, int sc, int md) { bt[nbt].v = v; bt[nbt].sc = sc; bt[nbt++].md = md; }
static void beat_start(int i) { static int lsc = -1; bi = i; bt_t = 0; if (i == 0 || bt[i].sc != lsc) { fade = maxf(fade, .8f); if (bt[i].sc == SC_CARD || bt[i].sc == SC_AGAIN) { glass_fill(212); title_drops(); } else glass_fill(26); bgth = -1; } lsc = bt[i].sc; if (bt[i].v >= 0) vox(bt[i].v); else vox_stop(); }
static void story_start(int l, int kind)
{
    static const int8_t CV[9] = { V_c1, V_c2, V_c3, V_c4, V_c5, V_c6, V_c7, V_c8, V_c9 }, EV[9] = { V_e1, V_e2, V_e3, V_e4, V_e5, V_e6, V_e7, V_e8, V_e9 }; static const uint8_t CM[9] = { 1, 0, 32, 2, 3, 0, 32, 0, 17 }, EM_[9] = { 17, 32, 18, 2, 33, 16, 19, 2, 1 };
    nbt = 0; sleg = l; skind = kind; mode = M_STORY; mt = 0; toastT = 0; whyon = 0; gustk = 0; cleaner_on = 0; storm_glow = 0; A.roll = 0; ktx = -999;
    if (kind == 8) { bt_add(V_i1, SC_CABIN, 32); bt_add(V_i2, SC_ENV, 0); bt_add(V_i3, SC_CABIN, 18); bt_add(V_i4, SC_CAR, 0); bt_add(V_i5, SC_MACRO, 0); }
    else if (kind == 0) { bt_add(-1, SC_CARD, 0); if (l == L_SPONGE) bt_add(V_g5, SC_CABIN, 32); bt_add(CV[l], l == L_CAR ? SC_CAR : l == L_TUNNEL ? SC_MIRROR : SC_CABIN, CM[l]); }
    else if (kind == 1) { bt_add(EV[l], l == L_CAR ? SC_CAR2 : l == L_TUNNEL ? SC_MIRROR : SC_CABIN, EM_[l]); }
    else { endy = 62; bt_add(V_g9, SC_CABIN, 35); bt_add(-1, SC_PLAT, 0); bt_add(V_k1, SC_GLASS, 1); bt_add(-1, SC_FINGER, 2); bt_add(V_k2, SC_BOTH, 3); bt_add(V_n1, SC_CABIN, 17); bt_add(V_k3, SC_BOTH, 3); bt_add(V_n2, SC_AGAIN, 0); bt_add(V_k4, SC_AGAIN, 1); bt_add(-1, SC_HOME, 49); }
    { int s = kind == 9 || l == L_DAWN ? SG_DAWN : l == L_CAR && kind != 8 ? SG_SUMMER : l == L_TUNNEL ? SG_TUNNEL : SG_NIGHT; set_song(s, s == SG_SUMMER ? 84 : 70, .72f); ambience(kind == 9 || l >= L_CAR ? 0 : .3f, .04f, kind == 9 ? 0 : l == L_SPONGE ? 0 : .26f, 1); }
    if (kind == 8) { sleg = 0; } fade = 1; beat_start(0);
}
static int scene_th(void) { return skind == 9 ? TH_ARRIVE : LEG[sleg].th; }
static void story_end(void) { vox_stop(); if (skind == 8) { G.stage = 0; go_stage(); } else if (skind == 9) { mode = M_CREDITS; mt = 0; fade = 1; glass_fill(60); G.finished = 1; G.stage = 37; save_state(); } else advance(); }
static void story_skip(void) { if (skind == 9 && bi < 3) { beat_start(3); return; } story_end(); }
static void story_draw(float dt)
{
    const Beat *b = &bt[bi]; int sc = b->sc;
    switch (sc) {
    case SC_CARD: case SC_AGAIN: { const char *w = sc == SC_AGAIN ? "AGAIN?" : LEG[sleg].name; float s = minf(5.2f, 206 / fingerw(w, 1)), x = 120 - fingerw(w, s) / 2, e; int th = scene_th(); static float again; if (sc == SC_AGAIN && b->md == 0) again = bt_t; else again += dt; spd = th == TH_STATION || th == TH_ARRIVE ? 0 : 120; ktx = -999; idle_drops(dt, 250); e = finger(w, x, 66, s, 3.8f, (sc == SC_AGAIN ? again : bt_t - .4f) * 34, maxf(0, bt_t - 2)); (void)e;
        { float px_ = pen_x, py = pen_y; int on = pen_on; wetglass(dt, th, 0); beads_still(28, 610, 240); idle_draw(); if (on) fingertip(px_, py, mixc(SKIN, C(PL[th].s1), .18f), 1); } end_glow(th); if (sc == SC_CARD) { float a = sst(1.0f, 1.6f, bt_t); shade_box(146, 190, INK, .5f * a); textc(1, 146, LEG[sleg].place, CREAM, a, 0); textc(0, 169, LEG[sleg].time, C(0xc8d4e8), a, 1); } } break;
    case SC_CABIN: cleaner_on = b->v == V_c5; cleaner_y = 44 + 30 * (1 - sst(.2f, 1.4f, bt_t)); cabin(dt, scene_th(), b->md & 7, b->md >> 4, bt_t); break; case SC_ENV: envelope(bt_t); break; case SC_CAR: car(dt, bt_t, 0); break; case SC_CAR2: car(dt, bt_t + 3, 1); break; case SC_MACRO: macro(dt, bt_t); break; case SC_MIRROR: mirror_scene(dt, bt_t); break;
    case SC_HOME: cabin(dt, TH_FIELD, 1, 3, bt_t); break;
    default: platform(dt, bt_t, b->md); break; }
}
static void subtitle(int v, float a) { int l = wrap(0, VO[v].t, 0, 0, 226, 18, 0, 0, 0), y = 238 - l * 18, w = VO[v].who; soft_box(y - 7, 240, .80f * a); wrap(0, VO[v].t, 8, y - 1, 226, 18, w == 0 ? CREAM : w == 1 ? C(0xb8e0c8) : AMBER, a, 1); if (w) { const char *n = w == 1 ? "CONDUCTOR" : "KIT"; soft_box(y - 20, y - 6, .5f * a); text(2, 8, y - 21, n, w == 1 ? C(0xb8e0c8) : AMBER, a, 1); } }
static void story_frame(float dt)
{
    const Beat *b = &bt[bi]; int go = pressed[B_A] || pressed[B_B] || pressed[B_START]; bt_t += dt; if (pressed[B_MENU]) { pmode = M_STORY; mode = M_PAUSE; menu_i = 0; confirm = 0; return; }
    story_draw(dt); if (b->v >= 0) subtitle(b->v, minf(1, bt_t * 3));
    if (b->sc == SC_FINGER) { int h = btn[B_DOWN] || btn[B_A]; soft_box(214, 240, .8f); textc(0, 217, "Hold DOWN. Follow Kit's finger.", CREAM, 1, 0); arrow(92, endy + 44 > 194 ? 194 : endy + 44, 1, 6 + sn(rt * 7), CREAM, .9f); if (h) { float o = endy; endy += 26 * dt; if ((int)(endy / 14) != (int)(o / 14)) drop_note((int)(endy / 14) - 3, .13f); } if (endy >= 193) { endy = 193; hiss(.12f, .3f, .4f, .2f); beat_start(bi + 1); } return; }
    if (b->sc == SC_PLAT) { if (bt_t > 1.f) { soft_box(214, 240, .7f); textc(0, 217, "Somebody is there.", CREAM, sst(1, 1.6f, bt_t), 0); } }
    if (b->sc == SC_HOME) { soft_box(214, 240, .7f); textc(0, 217, "One week later. It rains again.", CREAM, sst(.8f, 1.4f, bt_t), 0); }
    if (bt_t > (b->sc == SC_CARD ? 2.8f : 1.2f)) { float a = .6f + .4f * sn(rt * 5); button(219, 3, "A", a > .5f ? TEAL : C(0x5aa8b4)); }
    if ((go && bt_t > .25f) || (b->sc == SC_CARD && bt_t > 5.5f)) { sfx(880, .08f, .25f, 2, .6f); if (bi + 1 < nbt) beat_start(bi + 1); else story_end(); }
}
static void credits_frame(float dt)
{
    static const char *CR[] = { "WINDOW SEAT", "", "Nora and Kit talked", "until the tea was cold.", "Then they missed the bus.", "", "A game for Oleksiy,", "28 December 2026", "", "Drawn, played and rained", "by the game itself", "", "Voices: ElevenLabs", "Letters: Nunito (OFL)", "", "Thank you for leaning.", 0 }; int i; float y1, y2; spd = 0; dist = 2060; ktx = -999;
    world_tick(TH_ARRIVE, dt, 0, 2); glass_base(0); bokeh(1); y1 = 20 + 9 * mt; y2 = 14 + 9.25f * mt; if (y1 > 226) y1 = 226; if (y2 > 226) y2 = 226; wet(28 + 6 * sn(y1 * .05f), y1, 8, 5); wet(212 + 6 * sn(y2 * .05f + 2), y2, 8, 5); glass_fog(0, C(PL[TH_ARRIVE].tint), .7f, .9f); beads_still(30, 640, 240); big_drop(28 + 6 * sn(y1 * .05f), y1, 10, 2, 0, 1); big_drop(212 + 6 * sn(y2 * .05f + 2), y2, 10, 2, 1, 1); end_glow(TH_ARRIVE);
    for (i = 0; CR[i]; i++) { float y = 236 + i * 22 - mt * 17; if (i && mt * 17 > 330 + 22 * 10) y = 236 + i * 22 - 550; if (y > -24 && y < 240) { int f = i == 0, w = tw(f, CR[i], 0); if (*CR[i]) rect(116 - w / 2, y, w + 8, 21, INK, .5f); textc(f, (int)y, CR[i], i == 0 ? TEAL : CREAM, 1, 0); } }
    if (mt > 34) textc(2, 222, "A: title", CREAM, 1, 0);
    if ((mt > 1.5f && (pressed[B_A] || pressed[B_START])) || pressed[B_MENU] || mt > 90) { has_save = 1; enter_title(); }
}
