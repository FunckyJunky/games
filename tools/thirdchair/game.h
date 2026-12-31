/* game.h - what happens at every step of script.h: the pictures, the puzzles, the storm, the cellar */
static struct { int step, vol, voice, guide, seen_trailer, finished, na, nb, choice, best, done; u32 kn[2]; u32 t2[2]; int chairs, half; int mk[6]; } G;
static int known(int c, int l) { if (c < 0 || c >= NC) return 0; return l == L_BOTH ? 1 : G.kn[l] >> nrm(c, l) & 1; }
static void learn(int c, int l) { if (l == L_BOTH) { learn(c, 0); learn(c, 1); return; } G.kn[l] |= 1u << nrm(c, l); }
/* ---- what the scene looks like now ---- */
static struct { int vis, mood, cam, th[9], nth, bub, bside, who, act, pick, cell; float bk, face[2]; } SC;
static Actor AO, AK, AP; static float pt; static int pose_n; static float tgt_mood[2];
static int bask(int a) { return SC.vis & a; }
static float cam_[3], camv;
static void cam_set(int c, float *o)
{
    static const float P[9][3] = { { 0, -14, .8f }, { -56, -62, 1.22f }, { 56, -66, 1.22f }, { 0, -16, 1.9f }, { -24, -22, .92f }, { 24, -22, .92f }, { 0, -25, .94f }, { 0, -46, .76f }, { 0, -54, .90f } }; memcpy(o, P[c], 12); if (c == CM_P) o[0] = AP.x;
}
static void cam_jump(void) { float t[3]; cam_set(SC.cam, t); memcpy(cam_, t, 12); }
static float lerp_(float a, float b, float k) { return a + (b - a) * k; }
static void hands(Actor *a, float ux, float lx, float ly, float rx, float ry) { a->up = lerp_(a->up, ux, .35f); a->ax[0] = lerp_(a->ax[0], lx, .4f); a->ay[0] = lerp_(a->ay[0], ly, .4f); a->ax[1] = lerp_(a->ax[1], rx, .4f); a->ay[1] = lerp_(a->ay[1], ry, .4f); }
static void pose_actor(Actor *a, int isk, int act, float open)        /* once per pose: twelve times a second, like a puppet film */
{
    float t = pt, dir = isk ? -1 : 1, lx = .35f * sn(t * .5f + isk * 2) + dir * .25f, ly = .15f, bl = 0, tb = t * .31f + isk * .37f, mood = tgt_mood[isk], bob = 0, turn = 0, m = open; float hx[4] = { -54, 10, 54, 10 }, up = 0; int in = isk ? 0 : 1; tb -= fli(tb); if (tb < .045f) bl = 1;
    switch (act) {
    case AC_OPEN: up = 1; hx[in * 2] = dir * 74; hx[in * 2 + 1] = -2 + 2 * sn(t * 4); lx = dir * .3f; ly = .7f; break;
    case AC_PUSH: up = 1; hx[in * 2] = dir * (66 + 8 * sn(t * 3)); hx[in * 2 + 1] = 12; ly = .7f; lx = dir * .4f; break;
    case AC_NO: up = 1; hx[0] = -62; hx[1] = -34; hx[2] = 62; hx[3] = -34; turn = 1.3f * sn(t * 7); mood = minf(mood, -.25f); lx = sn(t * 7) * .6f; break;
    case AC_HAPPY: mood = 1; bob = -3 * absf(sn(t * 5)); up = .5f; hx[0] = -50; hx[1] = -40; hx[2] = 50; hx[3] = -40; break;
    case AC_SLEEP: bl = 1; bob = 3 + 3 * sn(t * 1.6f); m = maxf(m, .45f + .45f * sn(t * 1.6f)); ly = .8f; break;
    case AC_BIG: up = 1; hx[0] = -92; hx[1] = -62 + 4 * sn(t * 3); hx[2] = 92; hx[3] = -62 + 4 * sn(t * 3 + 1); mood = .6f; break;
    case AC_SELF: up = 1; hx[in * 2] = 4 * dir; hx[in * 2 + 1] = -24 + 2 * sn(t * 5); lx = 0; ly = .1f; mood = maxf(mood, .3f); break;
    case AC_YOU: up = 1; hx[in * 2] = dir * 82; hx[in * 2 + 1] = -46; lx = dir * .9f; ly = 0; turn = dir * .5f; break;
    case AC_WAVE: up = 1; hx[in * 2] = dir * (58 + 10 * sn(t * 8)); hx[in * 2 + 1] = -84; lx = dir * .7f; mood = maxf(mood, .4f); break;
    case AC_AWAY: bob = -13; turn = -dir * 1.2f; lx = -dir * .9f; mood = -.6f; break;
    case AC_ANGRY: mood = -1; up = 1; hx[0] = -58; hx[1] = 2 - 12 * absf(sn(t * 6)); hx[2] = 58; hx[3] = 2 - 12 * absf(sn(t * 6 + 1)); bob = 1.5f * sn(t * 13); lx = dir * .8f; break;
    case AC_SAD: mood = -.1f; bl = maxf(bl, .5f); bob = 7; ly = .9f; lx = 0; break;
    case AC_DRINK: up = 1; hx[in * 2] = dir * 14; hx[in * 2 + 1] = -44 + 4 * sn(t * 3); mood = .8f; break;
    default: break; }
    if (mood < -.5f && bl < .3f) bl = .22f; if (SC.pick >= 0) { ly = .8f; }
    hands(a, up, hx[0], hx[1], hx[2], hx[3]); a->lx = lerp_(a->lx, lx, .5f); a->ly = lerp_(a->ly, ly, .5f); a->blink = act == AC_SLEEP ? lerp_(a->blink, 1, .4f) : bl; a->mood = lerp_(a->mood, mood, .4f); a->bob = lerp_(a->bob, bob, .5f); a->turn = lerp_(a->turn, turn, .4f); a->mouth = lerp_(a->mouth, m, .7f); a->t = t;
}
static float lift_, okT; static int si;
static void th_pos(int i, float *x, float *y) { float c = SC.cam == CM_KIDS || (SC.vis & (A_O | A_K)) == (A_O | A_K) || !(SC.vis & (A_O | A_K)) ? 0 : bask(A_O) ? -20 : 20; *x = c + (i - (SC.nth - 1) * .5f) * (SC.nth > 5 ? 38.5f : SC.nth > 3 ? 38 : 44); *y = 31; }
static void scene_step(float dt)
{
    float t[3], k; int q; static float acc; acc += dt; if (acc > 1) acc = 1;
    while (acc >= 1 / 12.f) { int a = SC.act, o = av_on && SC.who == L_O, n = av_on && SC.who == L_K; float vo = VX_.on ? .25f + .6f * absf(sn(pt * 17)) * absf(sn(pt * 7.3f)) : 0; int vw = VX_.on ? VO[VX_.id].who : -1; acc -= 1 / 12.f; pt += 1 / 12.f; if (pt > 5000) pt = 0; pose_n++; boil = (pose_n / 4) % 3;
        pose_actor(&AO, 0, SC.who != L_K ? a : AC_NONE, vw == S_B ? vo : o ? cl01(av_open * 1.3f) : 0); pose_actor(&AK, 1, SC.who != L_O ? a : AC_NONE, vw == S_T ? vo : n ? cl01(av_open * 1.2f) : 0);
        if (SC.who == L_O) AK.lx = lerp_(AK.lx, -.8f, .5f); if (SC.who == L_K) AO.lx = lerp_(AO.lx, .8f, .5f);
        { float px_ = (SC.vis & (A_O | A_K)) == (A_O | A_K) ? 0 : bask(A_O) ? 64 : bask(A_K) ? -64 : 0; if (SC.act == AC_WAVE && SC.who == L_K && !bask(A_O)) px_ = -30; AP.x = lerp_(AP.x, px_, .12f); AP.y = 13; AP.s = .95f; AP.t = pt; AP.lx = .5f * sn(pt * .6f); AP.ly = .1f; AP.turn = px_ > 0 ? -1 : 1; AP.mouth = vw == S_P ? vo : 0; { float b = pt * .27f; b -= fli(b); AP.blink = b < .05f; } AP.mood = tgt_mood[0] < -.5f || SC.act == AC_SAD ? -1 : 0; AP.bob = vw == S_P ? -2 * absf(sn(pt * 6)) : 0; }
        SC.bk = lerp_(SC.bk, SC.bub ? 1 : 0, .45f); for (q = 0; q < 2; q++) { } }
    AO.x = -66; AK.x = 66; AO.s = AK.s = 1; cam_set(SC.cam, t); t[1] += lift_; k = minf(1, dt * 5); camv = 0; for (q = 0; q < 3; q++) { float d = (t[q] - cam_[q]) * k; cam_[q] += d; camv += absf(d) * (q == 2 ? 100 : 1); }
}
static void scene_paint(void);
/* the puppets move twelve times a second, so when the camera rests every second picture is used twice: half the work for the small processor */
static void scene_draw(void)
{
    static u32 keep[W * H]; static int fresh, sig; int s = SC.vis * 7919 + SC.mood * 131 + SC.cam * 17 + SC.nth * 1009 + SC.bub * 313 + SC.pick * 37 + SC.act * 71 + SC.who * 5 + pose_n % 1024 * 65536; if (fresh && s == sig && camv < .5f && okT <= 0) { memcpy(fb, keep, sizeof fb); fresh = 0; return; }
    scene_paint(); if (camv < .5f) { memcpy(keep, fb, sizeof fb); fresh = 1; sig = s; } else fresh = 0;
}
static void scene_paint(void)
{
    int i, both = (SC.vis & (A_O | A_K)) == (A_O | A_K); float x, y; hall_bake(SC.mood); MT[MX_EYE].em = SC.mood == 5 ? .75f : .06f; CAM.x = cam_[0] + .7f * sn(rt * .31f); CAM.y = cam_[1] + .5f * sn(rt * .43f); CAM.z = cam_[2] * (1 + .006f * sn(rt * .22f)); grp = 1; hall_back(rt); clay_clear(0, H);
    if (bask(A_O)) boluma(&AO); if (bask(A_K)) tsk(&AK); if (bx0 < bx1) clay_light(SX(0), .02f); hall_table(); clay_clear(0, H); print_ = .8f; (void)both;
    if (bask(A_P)) pell(&AP);
    if (bask(A_KO)) kidO(bask(A_CH) ? -28 : -44, bask(A_CH) ? 14 : 24, 1.05f, pt, 0); if (bask(A_KK)) kidK(bask(A_CH) ? 28 : 44, bask(A_CH) ? 14 : 24, 1.05f, pt, 0);
    if (bask(A_CH)) { thing(TH_CHAIR, -28, 30, .8f, pt); thing(TH_CHAIR, 28, 30, .8f, pt); thing(TH_CHAIR, -58, 34, .72f, pt); thing(TH_CHAIR, 58, 34, .72f, pt); kidO(-58, 21, .7f, pt + 2, 0); kidK(58, 21, .7f, pt + 1, 0); }
    if (bask(A_W)) person(-2, 38, .85f, 1, 0, 1, 0);
    for (i = 0; i < SC.nth; i++) if (SC.th[i]) { th_pos(i, &x, &y); if (SC.cam == CM_TITLE && SC.th[i] == TH_CHAIR) { thing(TH_CHAIR, 0, 11, 1.55f, 0); glow(SX(0), SY(-14), 60, C(0xffd090), .22f); continue; } if (okT > 0 && SC.pick == i && SC.who >= 0 && ST[si].k == K_PICK) { float u = sst(.1f, .8f, okT), tx = SC.who == L_O ? AO.x + 8 : AK.x - 8; if (okT > .85f) continue; x = mixf(x, tx, u); y = mixf(y, -38, u) - 26 * sn(u * 3.14f); } thing(SC.th[i], x, SC.pick == i ? y - 3 - 2 * absf(sn(pt * 5)) : y, SC.pick == i ? 1.12f : .95f, pt); }
    if (SC.bk > .05f && SC.bside >= 0 && SC.bub) bubble(SC.bside ? 2 - 4 * (SC.cam == CM_WIDE) : -2 + 4 * (SC.cam == CM_WIDE), SC.cam == CM_WIDE ? -104 : -94, SC.cam == CM_WIDE ? 1.15f : 1, SC.bub, pt, SC.bk);
    print_ = 1; if (bx0 < bx1) clay_light(SX(0), .02f);
    /* the light that falls through the water draws on the wood; the candle is a lamp */
    for (i = 0; i < SC.nth; i++) { th_pos(i, &x, &y); if (SC.th[i] == TH_WATER) { int q; for (q = 0; q < 5; q++) { float a = rt * .9f + q * 1.3f, u = SX(x + 14 + 4 * sn(a)), v = SY(y + 3 + 2 * cs(a * 1.3f)); ell(u, v, (4 + sn(a * 1.7f)) * CAM.z, 1.1f * CAM.z, C(0xc8f0ff), .30f); } glow(SX(x + 14), SY(y + 3), 18 * CAM.z, C(0x90d8ff), .5f); } if (SC.th[i] == TH_FIRE) glow(SX(x), SY(y - 24), (44 + 3 * sn(rt * 9)) * CAM.z, C(0xffa040), .8f); }
    hall_lamp(rt); light_apply(0);
}
/* ---- the cellar: a long wall of clay bricks, one lamp ---- */
#define CLW 480
static u32 cel_[CLW * 170]; static int cel_ok; static float yx, yv, ywalk, yface = 1; static int cnight, wgoal;
static const float WX[8] = { 0, 170, 360, 660, 950, 1230, 1230, 1230 };
static const struct { float x; const char *t; } CHAIR[6] = { { 262, "Interpreter 46: Wren. Somebody cleans this chair every night." }, { 470, "Interpreter 31: Bram. He said a wrong word about soup. Do not talk about soup." }, { 560, "Interpreter 23: Juna. She learned forty words for stone. There are six." }, { 800, "Interpreter 12: Odo. He stayed for one lunch." }, { 865, "Interpreter 7: Ilse. She slept in this chair for nine years. Nobody saw it." }, { 1090, "Interpreter 1. The name is scratched away." } };
static void cel_bake(void)
{
    int s, x, y, r; Rig q = { { -.25f, -.45f, .86f, 0xffe0c0, 1.0f, .2f }, { .8f, .1f, .5f, 0x7060b0, .4f, .3f }, { 0, -1, 0, 0, 0, 0 }, 0x484058 }; Ball kb[2]; if (cel_ok) return; cel_ok = 1; memcpy(kb, ball, sizeof kb); ball_make(&ball[0], &q); ball[1] = ball[0];
    for (s = 0; s < 2; s++) { CAM.x = 0; CAM.y = 0; CAM.z = 1; for (x = 0; x < W * H; x++) fb[x] = C(0x181020); clay_clear(0, 170); grp = 1; for (r = 0; r < 12; r++) for (x = -1; x < 7; x++) { int id = (x + s * 6 + 12) % 12, h; float bx = x * 40.f - 120 + (r & 1) * 20, by = r * 14.5f - 100; h = hsh(id, r); box(bx + 1, by + 1, 38 + (h & 1), 13, (h >> 3 & 7) * .8f, 3.5f, (h >> 7 & 7) == 0 ? MX_STONE : (h >> 7 & 1) ? MX_BARK : MX_DARK, 1 + ((h >> 4) & 3) + (r & 1) * 4 + 1); } clay_light(120, 0); for (y = 0; y < 170; y++) memcpy(cel_ + y * CLW + s * W, fb + y * W, W * 4); }
    memcpy(ball, kb, sizeof kb);
}
static float pellx;
static void cell_draw(void)
{
    int x, y, i; float cx = clf(yx, 110, 1260); static Ball b2[2]; static int bb; Rig q = { { .35f, -.25f, .82f, 0xffd8a0, 1.15f, .25f }, { -.8f, -.2f, .5f, 0x5050a0, .35f, .3f }, { .8f, -.5f, .1f, 0xffc080, 1.0f, .1f }, 0x282038 }; cel_bake(); if (!bb) { bb = 1; ball_make(&b2[0], &q); q.key.x = -.35f; ball_make(&b2[1], &q); } { Ball *sv = ball; (void)sv; } static Ball kb[2]; memcpy(kb, ball, sizeof kb); memcpy(ball, b2, sizeof b2); mood_ = -1;
    CAM.x = cx; CAM.y = -44; CAM.z = 1.25f; { int off = (int)(cx * 1.0f), fy = (int)SY(0); for (y = 0; y < fy && y < H; y++) { const u32 *s = cel_ + (y < 170 ? y : 169) * CLW; u32 *o = fb + y * W; for (x = 0; x < W; x++) { u32 c = s[(x + off) % CLW]; o[x] = ((c >> 2) & 0x3f3f3f) + ((c >> 3) & 0x1f1f1f) + 0xff000000u; } }
        for (y = fy; y < H; y++) { float d = (y - fy) / 80.f; u32 *o = fb + y * W; for (x = 0; x < W; x++) { int u = (int)((x - 120) / (1 + d * .6f) + cx * 1.0f + 4000), n = ntex[((int)(d * 150) & 255) * 256 + ((u * 2) & 255)]; o[x] = mix(C(0x2a1c28), C(0x4c3440), n); } }
        /* a wet line on the floor.  It goes to the door */
        for (x = 0; x < W; x++) { float wx = (x - 120) / CAM.z + cx, yy = SY(17 + 4 * sn(wx * .021f)), a = wx > 700 ? 1 : cl01((wx - 520) / 180); if (wx < 1236 && a > 0) for (i = -2; i <= 2; i++) px(x, (int)yy + i, C(0xc8b8f0), a * (i == 0 ? .75f : i == 1 || i == -1 ? .4f : .12f) * (.7f + .3f * n1(wx * .2f, 4))); } }
    /* a shadow that is not yours */
    if (!cnight && yx > 985 && yx < 1200) { float u = (yx - 985) / 215, X = SX(yx + 26 + u * 62), Y = SY(-26), a = .95f * sst(0, .12f, u) * (1 - sst(.75f, 1, u)), s = 1.35f * CAM.z; u32 k = C(0x000004); for (y = 0; y < 2; y++) { float g_ = y * 3, b = a * (y ? .45f : .6f); ell(X - 5 * s, Y - 14 * s, 16 * s + g_, 15 * s + g_, k, b); ell(X + 2 * s, Y + 2 * s, 24 * s + g_, 4 * s + g_, k, b); cap(X + 16 * s, Y, 5 * s + g_, X + 21 * s, Y - 16 * s, 5 * s + g_, k, b); cap(X + 20 * s, Y - 20 * s, 1.4f * s + g_, X + (17 + 2 * sn(rt * 2)) * s, Y - 34 * s, 2.6f * s + g_, k, b); cap(X + 23 * s, Y - 20 * s, 1.4f * s + g_, X + (28 + 2 * sn(rt * 2)) * s, Y - 34 * s, 2.6f * s + g_, k, b); } }
    grp = 1; clay_clear(0, H);
    for (i = 0; i < 6; i++) if (absf(CHAIR[i].x - cx) < 130) thing(TH_CHAIR, CHAIR[i].x, 3, 1.25f, 0);
    for (i = 1; i < 5; i++) if (absf(WX[i] - cx) < 150) { float x0 = WX[i]; int g = grp++; if (i > 1) { box(x0 - 36, -36, 72, 6, 14, 2.5f, MX_WOOD, g); saus(x0 - 28, -30, 6, 2.5f, x0 - 28, -2, 6, 2.5f, MX_BARK, g, 0); saus(x0 + 28, -30, 6, 2.5f, x0 + 28, -2, 6, 2.5f, MX_BARK, g, 0); tablet(L_O, x0 - 16, -50, 13, 20, 0, grp++); tablet(L_K, x0 + 14, -50, 13, 20, .3f, grp++); } else thing(TH_HORN, x0, -2, 1.5f, 0); }
    if (absf(1230 - cx) < 170) { int g = grp++; box(1196, -96, 68, 98, 10, 6, MX_STONE, g); box(1203, -89, 54, 91, 16, 4, wgoal == 7 || (cnight && wgoal == 0) ? MX_DARK : MX_WOOD, g); if (!(wgoal == 7)) { for (i = 0; i < 3; i++) box(1203, -78 + i * 28, 54, 6, 20, 2, MX_BRASS, g); egg(1246, -40, 22, 4, 4, 4, MX_BRASS, g, 0); } else tablet(L_BOTH, 1230, -44, 20, 14, 0, g); }
    if (wgoal == 7) { AP.x = pellx; AP.y = 6; AP.s = 1.15f; AP.turn = 1; AP.t = pt; AP.mood = -1; AP.lx = .6f; AP.ly = -.2f; AP.mouth = VX_.on && VO[VX_.id].who == S_P ? .3f + .5f * absf(sn(pt * 15)) : 0; pell(&AP); }
    person(yx, 9, 1.1f, yface, ywalk, 0, 1); clay_light(SX(yx), .02f); memcpy(ball, kb, sizeof kb);
    /* light: one lamp, and what shines by itself; a low mist */
    { float lx = SX(yx + 17 * yface), ly = SY(-6), fl = 1 + .05f * sn(rt * 11) + .04f * sn(rt * 17); for (y = 0; y < H; y++) { u32 *o = fb + y * W; float dy = (y - ly) * (1 / 118.f); dy *= dy; for (x = 0; x < W; x++) { float dx = (x - lx) * (1 / 118.f), d = 1 - dx * dx - dy; int k = d > 0 ? (int)(d * 215) : 0; u32 c = o[x]; k += 40; o[x] = 0xff000000u | ((((c & 0xff00ff) * k) >> 8) & 0xff00ff) | ((((c >> 8 & 0xff) * k) >> 8) << 8); } }
      for (y = (int)SY(-26); y < (int)SY(34) && y < H; y++) if (y >= 0) { float u = absf(y - SY(6)) / (30 * CAM.z), a = .24f * (1 - u * u); const uint8_t *n = ntex + ((y * 2) & 255) * 256; int A_ = (int)(a * 256); if (A_ > 0) for (x = 0; x < W; x++) { int m = n[((int)(x + cx * CAM.z + rt * 9)) & 255]; m = m > 90 ? (m - 90) : 0; fb[y * W + x] = mix(fb[y * W + x], C(0x9080a0), (m * A_) >> 7); } }
      glow(lx, ly, 100 * fl, C(0xffa850), .50f * fl); glow(lx + 4 * yface, ly + 6, 22, C(0xffe0a0), .6f); }
    for (i = 1; i < 5; i++) { int on = wgoal == i || (wgoal > i && 0); if (absf(WX[i] - cx) < 170) { float a = on ? .75f + .25f * sn(rt * 3) : .2f; glow(SX(WX[i]), SY(i == 1 ? -30 : -52), on ? 60 : 40, i == 1 ? AMBER : TEAL, a); } } if ((wgoal == 5 || wgoal == 6) && absf(1230 - cx) < 170) glow(SX(1230), SY(-40), 80, C(0x9a80ff), .4f);
    light_apply(0); for (i = 0; i < 2; i++) { float X = (i * 700 + 300 - cx) * 1.9f + 120; if (X > -60 && X < 300) { rect(X - 16, 0, 32, 240, C(0x0c0810), .94f); rect(X - 18, 0, 2, 240, C(0x0c0810), .5f); rect(X + 16, 0, 2, 240, C(0x0c0810), .5f); } }
}
/* ---- one step ---- */
static float stt; static int cur, tries, hint, nsel, sub, why; static int8_t sel[6], tray[24]; static int ntray; static float subt, badT; static char badS[120]; static int lastans, lastq[2];
static int gd_btn; static float gd_x, gd_y; static int gd_mark;          /* what the screen tells you to press now, and where the marker is */
static int thingC(int th) { static const int8_t M[TH_N] = { -1, C_WATER, C_FISH, C_STONE, C_FIRE, C_TREE }; return th > 0 && th < 6 ? M[th] : -1; }
static u32 whocol(int w) { return w == S_P ? C(0xe0b0e8) : w == S_W ? AMBER : w == S_B ? TEAL : w == S_T ? ORNG : w == S_YOU ? C(0x90b8ff) : CREAM; }
static const char *WHO[6] = { "Pell", "Wren", "Boluma", "Tsk", "You", "" };
static float lastv;
static void step_setup(const Step *s)
{
    int i; switch (s->k) { case K_MOOD: SC.mood = s->v; break; case K_ACT: SC.vis = s->v; SC.pick = -1; break; case K_PUT: SC.nth = nwords(s->w); for (i = 0; i < SC.nth; i++) SC.th[i] = s->w[i]; break; case K_CAM: SC.cam = s->v; break; case K_FACE: SC.face[0] = s->v; SC.face[1] = s->n; tgt_mood[0] = s->v; tgt_mood[1] = s->n; break;
    case K_CELL: SC.cell = s->v >= 0; cnight = s->v == 1; yx = cnight ? 1010 : 40; wgoal = 0; yface = 1; if (s->v < 0) AP.x = 0; break; case K_WALK: wgoal = s->v; if (s->v == 7) { pellx = 1070; yface = -1; yx = 1208; } break; case K_DAY: SC.vis = 0; SC.cell = 0; SC.bub = 0; SC.act = 0; SC.who = -1; SC.nth = 0; SC.pick = -1; tgt_mood[0] = tgt_mood[1] = 0; break; default: break; }
}
static void tray_fill(const Step *s, int lang)
{
    int c, i, q; int8_t ns[24]; u32 want = 0; ntray = 0; for (i = 0; i < 8 && (i == 0 || s->a[i][0] > 0 || s->a[i][1] > 0); i++) for (q = 0; q < 4 && s->a[i][q] >= 0; q++) { if (i == 0) learn(s->a[i][q], lang); if (known(s->a[i][q], lang)) want |= 1u << nrm(s->a[i][q], lang); }
    for (c = 0; c < NC; c++) if (known(c, lang) && nrm(c, lang) == c) { if (want >> c & 1) ns[ntray++] = c; else if (ntray < 24) ns[ntray++] = c | 64; }
    while (ntray > 14) { int k = hsh(si, ntray) % ntray, n = 0; while (!(ns[k] & 64) && n++ < 24) k = (k + 1) % ntray; for (i = k; i < ntray - 1; i++) ns[i] = ns[i + 1]; ntray--; } for (i = 0; i < ntray; i++) tray[i] = ns[i] & 63;
}
static void say_words(const int8_t *w, int l) { av_say(w, nwords(w), l); }
static void serve_start(void); static void dark_start(int n); static void storm_start(int from, int n, int hard); static void over_start(int c, int n); static void V_done(void); static void set_step(int i);
static float mfade; static int mode_endless;
static void step_enter(void)
{
    const Step *s = &ST[si]; stt = 0; cur = 0; tries = 0; hint = 0; nsel = 0; sub = 0; subt = 0; okT = badT = 0; why = 0; lift_ = 0; SC.pick = -1; av_stop(); if (s->k != K_VO) vox_stop();
    if (s->k != K_TALK && s->k != K_PICK && s->k != K_NEWSAY) { SC.bub = 0; SC.act = 0; SC.who = -1; }
    switch (s->k) {
    case K_DAY: song(SG_NONE, 60, 0); snd_bell(1); mfade = 1; break;
    case K_VO: { int w = VO[s->v].who; vox(s->v); if (!SC.cell && w == S_P && bask(A_P) && SC.cam != CM_KIDS && !(s->v == V_b3)) SC.cam = CM_P; if (s->v == V_e2) SC.cam = CM_K; if (s->v == V_a3) SC.cam = CM_O; if (s->v == V_b1) SC.cam = CM_K; break; }
    case K_SAY: if (!SC.cell && s->who == S_P && bask(A_P)) SC.cam = CM_P; else if (!SC.cell && s->who == S_YOU && SC.vis && SC.cam == CM_P) { } break;
    case K_TALK: { int i, tb = 0; SC.who = s->who; SC.act = s->act; for (i = 0; i < SC.nth; i++) if (SC.th[i] == s->th && s->th) tb = i + 1; if ((SC.vis & (A_KO | A_KK)) && SC.cam == CM_KIDS) { } else SC.cam = tb ? (s->who == L_O ? CM_TO : CM_TK) : s->act == AC_AWAY ? CM_WIDE : s->who == L_O ? (SC.vis & A_KO && s->act != AC_YOU ? CM_TO : CM_O) : CM_K; SC.bub = tb ? 0 : s->th; SC.bk = 0; SC.bside = s->who; SC.pick = tb - 1; say_words(s->w, s->who); break; }
    case K_PICK: SC.who = s->who; SC.act = AC_OPEN; SC.cam = s->who == L_O ? CM_TO : CM_TK; SC.pick = 0; say_words(s->w, s->who); break;
    case K_MEAN: if (s->who == L_BOTH) { over_start(s->v, 0); V_done(); } if (s->who != L_BOTH) { int8_t w[2] = { s->v, -1 }; SC.cam = s->who == L_O ? CM_O : CM_K; SC.who = s->who; say_words(w, s->who); } lastq[0] = si; for (sub = 0; sub < 4; sub++) sel[sub] = 0; { int r = hsh(si, 5) & 3, i, k = 0; for (i = 0; i < 4; i++) sel[i] = i == r ? s->v : s->w[k++]; } sub = 0; break;
    case K_MAKE: SC.cam = s->who == L_O ? CM_TO : CM_TK; lift_ = 6; SC.who = s->who; tray_fill(s, s->who); if (s->w[0] >= 0 && s->w[0] != s->w[1]) av_say(s->w, nwords(s->w), 1 - s->who); break;
    case K_PAIRS: { int i, n = nwords(s->w); for (i = 0; i < n; i++) learn(s->w[i], L_BOTH); snd_page(); break; }
    case K_CHAT: SC.cam = s->who == L_O ? CM_TO : s->who == L_K ? CM_TK : CM_WIDE; lift_ = 6; break;
    case K_STORM: SC.cam = CM_WIDE; storm_start(s->who, s->v, s->n); break; case K_OVER: over_start(s->v, s->n); break; case K_NEW: ntray = 0; for (cur = 0; cur < NC; cur++) if (known(cur, L_O) && known(cur, L_K) && nrm(cur, 0) == cur && ntray < 21) tray[ntray++] = cur; cur = 0; song(SG_WORK, 70, .6f); break;
    case K_NEWSAY: { static int8_t nw[2] = { C_NEW, -1 }; SC.cam = s->who == S_P ? CM_P : s->who == S_B ? CM_O : CM_K; SC.who = s->who == S_B ? L_O : s->who == S_T ? L_K : -1; SC.act = s->who == S_P ? AC_SAD : AC_SELF; if (s->who == S_P) SC.act = 0; av_say(nw, 1, 2); break; }
    case K_SERVE: SC.cam = CM_DINE; SC.pick = 3; serve_start(); break; case K_DARK: SC.cam = CM_WIDE; dark_start(s->n); break; case K_FIN: break; default: break; }
}
static int instant(int k) { return k == K_MOOD || k == K_SONG || k == K_ACT || k == K_PUT || k == K_CAM || k == K_FACE || k == K_CELL; }
static void save_state(void); static void finish(void);
static int chapter_of(int i) { while (i > 0 && ST[i].k != K_DAY) i--; return i; }
static float song_vol = .8f;
static void set_step(int i)          /* go to step i, passing the ones that only change the picture */
{
    for (;;) { if (i >= NST) i = NST - 1; if (ST[i].k == K_SONG) song(ST[i].v, ST[i].n, song_vol); else step_setup(&ST[i]); if (ST[i].k == K_VO && ST[i].n == 1 && lastans != 0) { i++; continue; } if (ST[i].k == K_SAY && ST[i].n && ST[i].n - 1 != G.choice) { i++; continue; } if (!instant(ST[i].k)) break; i++; }
    si = i; G.step = i; step_enter(); if (ST[i].k == K_DAY) cam_jump(); save_state();
}
static void next_step(void) { if (ST[si].k == K_FIN) { finish(); return; } set_step(si + 1); }
static void rebuild(int i)           /* after a save: play all picture changes since the day began */
{
    int k = chapter_of(i), sg = SG_NONE, b = 60; for (; k < i; k++) { if (ST[k].k == K_SONG) { sg = ST[k].v; b = ST[k].n; } step_setup(&ST[k]); if (ST[k].k == K_TALK) SC.cam = CM_WIDE; if (ST[k].k == K_WALK && ST[k].v < 8) yx = WX[ST[k].v] - (ST[k].v == 7 ? 34 : 30); } lastans = 1; AP.x = 0; song(sg, b, song_vol); set_step(i); cam_jump();
}
/* ---- right, wrong ---- */
static void good_(void) { okT = .001f; chime_ok(); }
static void wrong(const char *t) { snprintf(badS, sizeof badS, "%s", t); badT = .001f; tries++; snd_no(); if (tries >= 3 && hint < 2) hint = 2; }
static int help_level(void) { return hint >= 2; }
static void mark(float x, float y) { gd_mark = 1; gd_x = x; gd_y = y; }
/* picks a way to a place on a grid or list with the arrows */
static int go_to(int c, int want, int cols) { if (c == want) return B_A; if (cols > 0) { if (c / cols != want / cols) return want > c ? B_DOWN : B_UP; return want > c ? B_RIGHT : B_LEFT; } return want > c ? B_RIGHT : B_LEFT; }
static void topbar(const char *s) { rect(0, 0, W, 20, INK, .80f); if (G.guide) { text(0, 6, 0, s, AMBER, 1, 0); button(220, 2, "Y", CREAM); } }
static void again(int y) { button(6, y, "X", CREAM); text(2, 27, y - 1, "hear again", DIM, 1, 0); }
static int talk_line(int y, const Step *s) { int l = wrap(0, s->t, 0, 0, 226, 17, 0, 0, 0); wrap(0, s->t, -1, y, 226, 17, CREAM, 1, 1); return l; }
static void dialog(int who, const char *t, float a) { int l = wrap(0, t, 0, 0, 222, 17, 0, 0, 0), y = H - 8 - l * 17 - (WHO[who][0] ? 16 : 0); panel(y - 6); if (WHO[who][0]) { text(0, 9, y - 4, WHO[who], whocol(who), a, 0); y += 14; } wrap(0, t, 9, y, 222, 17, CREAM, a, 1); }
/* ---- the storm of words ---- */
static struct { int from, n, hard, i, right, calm, assist, bad, w, opt[3], ans, score, over, streak, endless; float t, T, out; int outk; float ox, oy; int seen; } Z;
static const int8_t SW_[] = { C_WATER, C_FISH, C_STONE, C_SUN, C_TREE, C_HOUSE, C_CHILD, C_YOU, C_WE, C_NO, C_GOOD, C_SLEEP, C_MANY, C_BIG, C_FIRE, C_HEART, C_SONG, C_WORD };
static void storm_next(void)
{
    int i, k, n = sizeof SW_; u32 h = hsh(Z.i * 7 + Z.seen, 91 + Z.from + si); Z.t = 0; Z.out = 0; if (Z.endless) Z.from = (Z.i / 8) & 1; do { Z.w = SW_[h % n]; h = h * 31 + 7; } while (!known(Z.w, 0) || !known(Z.w, 1) || Z.w == lastq[1]); lastq[1] = Z.w; Z.bad = Z.hard && (h >> 9) % 10 < 3 && Z.i > 0; Z.ans = (h >> 13) % 3; for (i = 0; i < 3; i++) { if (i == Z.ans) { Z.opt[i] = Z.w; continue; } do { k = SW_[(h >> 5) % n]; h = h * 1664525u + 1013904223u; } while (k == Z.w || !known(k, 1) || !known(k, 0) || (i && k == Z.opt[i - 1]) || (i == 2 && k == Z.opt[0])); Z.opt[i] = k; }
    Z.T = (Z.endless ? maxf(1.5f, 3.6f - Z.i * .035f) : Z.hard ? 4.2f - minf(1.2f, Z.i * .08f) : 5.2f) * (1 + .3f * Z.assist); { int8_t q[2] = { Z.w, -1 }; av_say(q, 1, Z.from); } SC.who = Z.from; SC.act = AC_ANGRY; }
static void storm_start(int from, int n, int hard) { int a = Z.assist, s = Z.seen + (mode_endless ? pose_n : 0); memset(&Z, 0, sizeof Z); Z.assist = stt == 0 && si != Z.seen ? 0 : a; Z.seen = s + 1; Z.from = from; Z.n = n; Z.hard = hard; Z.calm = 5; lastq[1] = -1; Z.assist = a; storm_next(); }
static void storm_hit(int k)           /* 0..2 an answer, 3 swallow, 4 too late */
{
    int ok = Z.bad ? k == 3 : k == Z.ans; Z.outk = k; Z.out = .001f; if (ok) { Z.right++; Z.streak++; Z.score += 1 + (Z.streak >= 5) + (Z.streak >= 12); if (k == 3) snd_gulp(); else { snd_clay(1); ding(minf(8, Z.streak), .16f); } } else { Z.calm--; Z.streak = 0; snd_no(); if (Z.bad && k < 3) snd_boom(.7f); } Z.over = ok ? 1 : 2; }
static void storm_draw(int full)
{
    float u = cl01(Z.t / Z.T), sx = Z.from == L_O ? 66 : 174, x = mixf(sx, 120, sst(0, .55f, u)), y = 88 + 34 * u - 14 * sn(u * 3.14f); int i, gl = !Z.endless && (!Z.hard || Z.assist > 0), ow = 1 - Z.from; static const int OX[3] = { 22, 100, 178 }, OY[3] = { 186, 160, 186 }; char b[40];
    shade_box(150, 240, INK, .55f); if (Z.out > 0) { float q = cl01(Z.out / .4f), tx = Z.from == L_O ? 176 : 64; if (Z.outk < 3) { x = mixf(OX[Z.outk] + 20, tx, q); y = mixf(OY[Z.outk] + 20, 66, q) - 30 * sn(q * 3.14f); } else if (Z.outk == 3) { y = mixf(130, 226, q); x = 120; } else { x = 120 + 5 * sn(q * 30); y = 122 + q * 40; } }
    { int sz = 0; float bx = x - 20 + (Z.bad ? 1.5f * sn(rt * 40) : 0), by = y - 20; if (Z.bad && !(Z.out > 0 && Z.outk < 3)) { for (i = 0; i < 12; i++) { float a = i * .5236f + rt * 1.2f, r = 31 + 4 * sn(rt * 17 + i * 2); tri(x + sn(a) * r * 1.2f, y - cs(a) * r * 1.2f, x + sn(a + .22f) * 19, y - cs(a + .22f) * 19, x + sn(a - .22f) * 19, y - cs(a - .22f) * 19, C(0xe02838), .95f); } glow(x, y, 50, C(0xff2030), .8f); } else glow(x, y, 40, AMBER, .5f);
      tile_draw(sz, Z.w, Z.out > 0 && Z.outk < 3 ? ow : Z.from, (int)bx, (int)by, 1, 1); if (Z.bad && Z.out <= 0) { for (i = 0; i < 40; i++) span((int)by + i, bx, bx + 40, C(0xd01028), .46f); } if (Z.out <= 0 && !Z.endless) { const char *g = Z.bad ? "swallow!" : gloss(Z.w, Z.from); int w = tw(0, g, 0); rbox((int)x - w / 2 - 4, (int)by - 19, w + 8, 18, INK, .7f); text(0, (int)x - w / 2, (int)by - 20, g, Z.bad ? ROSE : CREAM, 1, 0); } }
    for (i = 0; i < 3; i++) { int dim = Z.out > 0; tile_draw(0, Z.opt[i], ow, OX[i], OY[i], dim ? .45f : 1, 1); arrow(i == 0 ? OX[i] - 10 : i == 1 ? 120 : OX[i] + 50, i == 1 ? OY[i] - 9 : OY[i] + 20, i == 0 ? 2 : i == 1 ? 0 : 3, 7, AMBER, 1); if (gl) { const char *g = gloss(Z.opt[i], ow); text(2, OX[i] + 20 - tw(2, g, 0) / 2, OY[i] + 38 - (i == 1) * 0, g, CREAM, 1, 0); } }
    if (Z.hard) { rbox(94, 220, 52, 17, C(0x802030), Z.bad ? 1 : .5f); arrow(104, 228, 1, 5, CREAM, 1); text(2, 114, 220, "gulp", CREAM, 1, 0); }
    /* time, and how calm it still is */
    rect(60, 22, 120, 4, INK, .7f); rect(60, 22, 120 * (1 - u), 4, u > .7f ? ROSE : AMBER, 1); for (i = 0; i < 5; i++) disc(12 + i * 11, 30, 4, i < Z.calm ? TEAL : INK, i < Z.calm ? 1 : .5f); if (Z.endless) snprintf(b, sizeof b, "%d", Z.score); else snprintf(b, sizeof b, "%d/%d", minf(Z.i + 1, Z.n), Z.n); text(0, 234 - tw(0, b, 0), 22, b, CREAM, 1, 0); (void)full;
}
static int storm_frame(float dt)       /* 1: done, 2: too much */
{
    if (Z.out > 0) { Z.out += dt; if (Z.out > .45f) { Z.i++; if (Z.calm <= 0) return 2; if (!Z.endless && Z.i >= Z.n) return 1; storm_next(); } return 0; } Z.t += dt; { int k = pressed[B_LEFT] ? 0 : pressed[B_UP] ? 1 : pressed[B_RIGHT] ? 2 : pressed[B_DOWN] ? 3 : -1; if (k == 3 && !Z.hard) k = -1; if (k >= 0 && Z.t > .12f) storm_hit(k); else if (Z.t > Z.T) storm_hit(Z.bad && 0 ? 3 : 4); }
    { static const int BT[4] = { B_LEFT, B_UP, B_RIGHT, B_DOWN }; if (Z.out <= 0 && Z.t > .25f) { if (Z.bad) gd_btn = B_DOWN; else if (!Z.hard || Z.assist > 0) gd_btn = BT[Z.ans]; if (Z.assist > 1 && !Z.bad) mark(Z.ans == 0 ? 42 : Z.ans == 1 ? 120 : 198, Z.ans == 1 ? 158 : 184); } } return 0;
}
/* ---- dinner: two orders at the same time ---- */
typedef struct { int8_t w[4], end_, th; } Order;
static struct { Order o[2][7]; int i[2], n, miss, right; float t[2], fly; int fth, fto, fok; } D;
static void ord(int g, int k, int a, int b, int c, int th) { Order *o = &D.o[g][k]; o->w[0] = a; o->w[1] = b; o->w[2] = c; o->w[3] = -1; o->end_ = -1; o->th = th; }
static void serve_start(void)
{
    int m = G.mk[0] >= 0 && G.mk[1] != G.mk[0], i0 = m ? G.mk[0] : C_WATER, i1 = m ? G.mk[1] : C_STONE, s0, s1, h0, h1; m = G.mk[2] >= 0 && G.mk[3] != G.mk[2]; s0 = m ? G.mk[2] : C_SUN; s1 = m ? G.mk[3] : C_CHILD; m = G.mk[4] >= 0 && G.mk[5] != G.mk[4]; h0 = m ? G.mk[4] : C_HOUSE; h1 = m ? G.mk[5] : C_WATER;
    memset(&D, 0, sizeof D); D.n = 7; ord(0, 0, C_STONE, -1, -1, TH_STONE); ord(0, 1, i0, i1, -1, TH_ICE); ord(0, 2, C_STONE, C_NO, C_TREE, TH_TREE); ord(0, 3, C_FISH, -1, -1, TH_FISH); ord(0, 4, h0, h1, -1, TH_SHIP); ord(0, 5, C_FISH, C_NO, C_STONE, TH_STONE); ord(0, 6, s0 == C_FIRE ? C_SUN : s0, s1 == C_FIRE ? C_SUN : s1, -1, TH_STAR); if (D.o[0][6].w[0] == D.o[0][6].w[1]) D.o[0][6].w[1] = C_CHILD;
    ord(1, 0, C_FIRE, -1, -1, TH_FIRE); ord(1, 1, C_FISH, C_NO, C_TREE, TH_TREE); ord(1, 2, s0, s1, -1, TH_STAR); ord(1, 3, i0, i1, -1, TH_ICE); ord(1, 4, C_TREE, C_NO, C_FIRE, TH_FIRE); ord(1, 5, h0, h1, -1, TH_SHIP); ord(1, 6, C_FISH, -1, -1, TH_FISH); { int k, q; for (k = 0; k < 7; k++) for (q = 0; q < 3; q++) { if (D.o[0][k].w[q] >= 0) learn(D.o[0][k].w[q], 0); if (D.o[1][k].w[q] >= 0) learn(D.o[1][k].w[q], 1); } }
    D.t[1] = -1.5f; av_say(D.o[0][0].w, nwords(D.o[0][0].w), 0); SC.who = 0; }
static int serve_find(int th) { int i; for (i = 0; i < SC.nth; i++) if (SC.th[i] == th) return i; return 0; }
/* ---- no lamp: words by ear ---- */
static struct { int i, n, w, l, opt[3], ans, show, miss; float t; } Q;
static void dark_next(void) { static const int8_t WS[7][4] = { { C_FISH, C_SUN, C_MANY, 0 }, { C_STONE, C_HOUSE, C_NO, 1 }, { C_CHILD, C_WATER, C_GOOD, 0 }, { C_FIRE, C_MANY, C_WE, 1 }, { C_SLEEP, C_WE, C_YOU, 0 }, { C_WATER, C_BIG, C_GO, 1 }, { C_WE, C_FISH, C_STONE, 0 } }; const int8_t *q = WS[Q.i % 7]; int r = hsh(Q.i, 17) % 3, k; int8_t w[2]; Q.l = q[3]; Q.w = q[0]; for (k = 0; k < 3; k++) { Q.opt[(k + r) % 3] = q[k]; learn(q[k], Q.l); } Q.ans = r; Q.t = 0; Q.show = G.vol == 0; w[0] = Q.w; w[1] = -1; cur = 1; SC.who = Q.l; av_say(w, 1, Q.l); }
static void dark_start(int n) { memset(&Q, 0, sizeof Q); Q.n = n; dark_next(); }
/* ---- two halves of a stone ---- */
static struct { int c, lv, alt[3], a; float x, y, r; int rot; float ok; float want; } V;
static void over_start(int c, int lv) { static const int8_t AL[5][2] = { { C_HOUSE, C_FISH }, { C_TREE, C_WATER }, { C_HOUSE, C_FIRE }, { C_MANY, C_SLEEP }, { C_FISH, C_BIG } }; int q = c == C_SONG ? 2 : c == C_WORD ? 3 : c == C_WAR ? 4 : 0; memset(&V, 0, sizeof V); V.c = c; V.lv = lv; V.alt[0] = c; V.alt[1] = AL[q][0]; V.alt[2] = AL[q][1]; V.a = lv >= 2 ? 1 + (c & 1) : 0; V.rot = lv >= 1 ? 1 + (c % 3) : 0; V.r = V.rot; V.x = 62 - 124 * (c & 1); V.y = lv ? 40 : -34; }
static void V_done(void) { V.ok = 2; V.x = V.y = 0; }
static void over_draw(void)
{
    int x, y, i, g = 1; float cx = 120, cy = 116, k = 4.3f, R = 56, cr = cs(V.r * 1.5708f), sr = sn(V.r * 1.5708f); static Ball kb[2], b1; static int bb; Rig q = { { -.35f, -.62f, .70f, 0xffe0b0, 1.1f, .25f }, { .8f, .1f, .5f, 0x6060c0, .5f, .3f }, { .7f, -.5f, .1f, 0xffc080, 1.0f, .1f }, 0x302848 }; if (!bb) { bb = 1; ball_make(&b1, &q); }
    for (y = 0; y < H; y++) for (x = 0; x < W; x++) { float d = ((x - 120) * (x - 120) + (y - 110) * (y - 110)) * (1 / 26000.f); int n = ntex[((y * 2) & 255) * 256 + ((x * 2 + (int)(rt * 6)) & 255)]; fb[y * W + x] = scl(mix(C(0x382838), C(0x54404c), n), maxf(.18f, 1 - d)); }
    memcpy(kb, ball, sizeof kb); ball[0] = ball[1] = b1; mood_ = -1; CAM.x = 0; CAM.y = 0; CAM.z = 1; clay_clear(0, H); shx = -6; shy = -8;
    if (V.ok > 0) { tablet(L_BOTH, 0, cy - 100, R, 20, 0, g); carve(V.c, V.c, 3, cx, cy, k, 5, 1, 0, 6, MX_DARK, g); } else { tablet(L_O, 0, cy - 100, R, 20, 0, g); carve(V.c, V.c, 1, cx, cy, k, 5, 1, 0, 6, MX_DARK, g); }
    clay_light(120, 0); shx = -9; shy = -13; memcpy(ball, kb, sizeof kb);
    if (V.ok <= 0) { int a = V.alt[V.a], n = 0; float fx = cx + V.x, fy = cy + V.y; static const float P[8][2] = { { -.62f, -.94f }, { .70f, -.98f }, { .98f, -.55f }, { .94f, .66f }, { .58f, .97f }, { -.66f, .93f }, { -.97f, .55f }, { -.93f, -.64f } }; for (i = 0; i < 8; i++) { int j = (i + 1) & 7; float R2 = R * .96f, x0 = fx + (P[i][0] * cr - P[i][1] * sr) * R2, y0 = fy + (P[i][0] * sr + P[i][1] * cr) * R2, x1 = fx + (P[j][0] * cr - P[j][1] * sr) * R2, y1 = fy + (P[j][0] * sr + P[j][1] * cr) * R2; tri(fx, fy, x0, y0, x1, y1, C(0xff9a40), .20f); cap(x0, y0, 1.2f, x1, y1, 1.2f, C(0xffc070), .8f); }
        for (i = 0; i < 12; i++) { const Lin *l = &LINS[a][i]; if (l->a == l->c && l->b == l->d) break; n++; cap(fx + (l->a * cr - l->b * sr) * k + 1.5f, fy + (l->a * sr + l->b * cr) * k + 2, 4.6f, fx + (l->c * cr - l->d * sr) * k + 1.5f, fy + (l->c * sr + l->d * cr) * k + 2, 4.6f, C(0x3a1408), .55f); } for (i = 0; i < n; i++) { const Lin *l = &LINS[a][i]; cap(fx + (l->a * cr - l->b * sr) * k, fy + (l->a * sr + l->b * cr) * k, 4, fx + (l->c * cr - l->d * sr) * k, fy + (l->c * sr + l->d * cr) * k, 4, C(0xffd890), 1); } glow(fx, fy, 70, C(0xff9030), .35f); }
    else { glow(cx, cy, 90 + 40 * minf(1, V.ok), C(0xffd080), maxf(.25f, .9f - V.ok * .5f)); for (i = 0; i < 16; i++) { float a = i * 2.4f, r = 40 + V.ok * (50 + 40 * rnd(i, 2)); disc(cx + cs(a) * r, cy + sn(a) * r, 2, AMBER, maxf(0, 1 - V.ok * .9f)); } }
    light_apply(0);
}
