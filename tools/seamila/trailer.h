/* trailer.h - half a minute before the title, drawn live by the same engine.  A hook at once, a new picture every two to five seconds, few big words. */
static float trt; static int trsub, trvn, trcue;
static void trailer_start(void) { mode = M_TRAILER; mt = 0; trt = 0; trsub = -1; trvn = 0; trcue = 0; fade = 1; vox_stop(); set_song(SG_TRAILER, 60, .9f); ambience(.5f, 0, .25f); A.crash = .1f; }
static void trailer_done(void) { G.seen_trailer = 1; vox_stop(); enter_title(); fade = .5f; save_state(); }
static void big(const char *w, int y, float t, u32 c) { float a = sst(0, .12f, t); if (t < 0) return; { int x = 120 - tw(3, w, 1) / 2, o = (int)((1 - a) * 14); text(3, x + 3, y + 3 - o, w, INK, a * .7f, 1); text(3, x, y - o, w, c, a, 1); } }
static void big2(const char *a, const char *b, int y, float t, u32 c) { big(a, y, t, c); big(b, y + 46, t - .22f, c); }
static void tr_play(int d, float x, float pw) { day_build(d); S.aim = x; tide = DAY[d].hi; { int i; for (i = 0; i < NC; i++) wh[i] = maxf(0, tide - bh[i]); } wave_add(x, pw); { int i; for (i = 0; i < 26; i++) world_step(1.f / 30); } }
static void trailer_frame(float dt)
{
    static const float C_[12] = { 0, 3.4f, 6.9f, 12.2f, 13.7f, 18.6f, 20.8f, 22.6f, 24.4f, 26.2f, 28.0f, 33.2f }; int s = 0, i; float t; for (i = 0; i < NBTN; i++) if (pressed[i] && trt > .25f) { trailer_done(); return; }
    trt += dt; while (s < 11 && trt >= C_[s + 1]) s++; t = trt - C_[s]; if (s >= 11) { trailer_done(); return; }
    if (s != trsub) { trsub = s; fade = s == 0 || s == 10 ? 1 : s == 3 ? 0 : .3f; camshake = 0; A.crash = s == 0 ? .35f : s == 1 ? .3f : s == 2 || s == 3 || s == 4 ? .03f : .2f; A.surf = s == 3 || s == 4 ? .1f : .5f;
        if (s == 1) { day_build(2); theme(TH_DUSK); art_theme(); dune_make(0); dune_light(); M.st = MI_NONE; S.nfl = 0; tide = 3; for (i = 0; i < NC; i++) if (orig[i] > -50) { hd[i] = 1; orig[i] = -99; } erK = 3; wave_add(80, 1.2f); wave_add(40, 1); }
        if (s == 5) { day_build(1); dune_make(.35f); dune_light(); M.pose = P_CHEER; } if (s == 6) { tr_play(1, 80, 1.15f); wave_add(80, 1.1f); } if (s == 7) { tr_play(2, 46, 1.1f); M.st = MI_FLEE; M.tx = 90; M.tz = 126; M.x = 70; M.z = 100; } if (s == 8) { tr_play(4, 104, 1); S.clx = 104; S.clz = 102; S.clT = 6; erK = 2.4f; } if (s == 9) { tr_play(3, 56, 1); S.frT = 1; S.friend_ = F_LOG; S.aim = 56; do_friend(); erK = 1.6f; for (i = 0; i < 28; i++) { step_play(1.f / 30, 0); } } }
#define CUE(T_, X_) if (trcue == k_ && trt >= T_) { trcue++; SDL_LockAudio(); X_; SDL_UnlockAudio(); } k_++
    { int k_ = 0; static const uint8_t M1[8] = { 74, 71, 74, 79, 78, 76, 72, 74 }; static const float T1[8] = { 7.1f, 7.9f, 8.5f, 8.9f, 10.0f, 10.4f, 11.0f, 11.5f };
        for (i = 0; i < 9; i++) { CUE(.3f + i * .72f, (bell_raw(46, .62f, .5f, 1, 4), bell_raw(mf[31], .3f, 1.2f, 1, 2), nz_raw(.12f, .4f, .08f, 0), i % 3 == 0 ? (pad_note(0, mf[43 - (i == 6 ? 3 : 0)], .07f), pad_note(1, mf[50 - (i == 6 ? 3 : 0)], .06f), pad_note(2, mf[58 - (i == 6 ? 3 : 0)], .05f)) : (void)0)); }
        CUE(6.9f, (bell_raw(46, .5f, .8f, 1, 3), pad_note(0, mf[55], .045f), pad_note(1, mf[59], .045f), pad_note(2, mf[62], .045f))); for (i = 0; i < 8; i++) { CUE(T1[i], (pluck(M1[i], .12f, 1.8f), i == 0 || i == 4 ? bassn(i ? 48 : 43, .16f) : (void)0)); }
        CUE(12.15f, (pad[0].tg = pad[1].tg = pad[2].tg = 0)); CUE(12.3f, (nz_raw(.5f, .25f, .5f, .3f), bell_raw(180, .4f, .2f, 1.4f, 3))); for (i = 0; i < 6; i++) { CUE(15.0f + i * .55f, wood(.10f, i & 1 ? 700 : 940)); }
        for (i = 0; i < 38; i++) { int n = MARCH[i + (i >= 32 ? 0 : 0)]; const uint8_t *c = MCH[(i >> 3) & 15]; CUE(18.6f + i * .247f, (n ? (pluck(n, .14f, .34f), bell_raw(mf[n - 12], .08f, .3f, 3, 1.3f)) : (void)0, (i & 3) == 0 ? (bassn(c[0], .22f), bell_raw(54, .38f, .2f, 1, 3)) : (void)0, (i & 3) == 2 ? (nz_raw(.09f, .09f, .7f, .6f), pluck(c[2], .05f, .2f)) : wood(.05f, 880), (i & 7) == 0 ? (pad_note(0, mf[c[1]], .035f), pad_note(1, mf[c[2]], .035f), pad_note(2, mf[c[3]], .035f)) : (void)0)); }
        CUE(28.05f, (bell_raw(46, .7f, 1.f, 1, 4), nz_raw(.3f, 1.2f, .2f, .1f), bassn(43, .3f), pluck(79, .16f, 2), pluck(83, .12f, 2), pluck(86, .1f, 2), pad_note(0, mf[55], .05f), pad_note(1, mf[59], .05f), pad_note(2, mf[62], .05f))); CUE(29.9f, pluck(74, .12f, 1.4f)); CUE(30.2f, pluck(71, .12f, 1.4f)); CUE(30.5f, pluck(74, .12f, 1.4f)); CUE(30.8f, pluck(79, .15f, 2.4f)); CUE(32.2f, (pad[0].tg = pad[1].tg = pad[2].tg = 0)); (void)k_; }
    { static const struct { float t; int v; } VC[7] = { { .8f, V_t1 }, { 3.8f, V_t2 }, { 7.3f, V_t3 }, { 12.35f, V_t4 }, { 14.2f, V_t5 }, { 16.0f, V_t6 }, { 20.9f, V_t7 } }; if (trvn < 7 && trt >= VC[trvn].t) { vox(VC[trvn].v); trvn++; } }
    switch (s) {
    case 0: paint_sea(TH_STORM, trt, 150, 300, 60, .35f + .65f * sst(0, 3.2f, t), 1); boat(170 - t * 8, 158 - 26 * sst(1, 3.4f, t), 1.0f, -.9f * sst(.6f, 3, t)); light_apply(0); break;
    case 1: if (fli(t * 30) % 24 == 0) wave_add(30 + 100 * rnd(fli(t * 3), 3), 1.1f); world_step(dt); cam_mix(CA_LOW, CA_LOW2, t / 3.6f); camshake = 1.2f; film_beach(rt, 0, 0); camshake = 0; light_apply(0); break;
    case 2: paint_sea(TH_GOLD, rt, 120 - 16 * sst(0, 5, t), 300, 120, 0, .1f); light_apply(0); break;
    case 3: film_face(TH_MORN, rt, t < .5f ? 2 : 0, 1, 0, 2.0f); light_apply(0); big("STOP!", 178, t - .1f, C(0xff6a50)); break;
    case 4: paint_sea(TH_MORN, rt, 100, 158, 60, .56f + .06f * sn(t), .2f); bigmila(150, 188, .60f + .05f * t, .8f, rt, 0); light_apply(0); break;
    case 5: S.t += dt; world_step(dt); cam_mix(CA_LOW, CA_WIDE, t / 2.4f); film_beach(rt, 0, 0); light_apply(0); big2("ONE", "WEEK", 132, t - .3f, CREAM); break;
    case 6: case 7: case 8: case 9: { int q; for (q = 0; q < 1; q++) step_play(dt, 0); S.bubT = 0; cam_mix(CA_GAME, CA_WIDE, .12f + .10f * t); camshake = s == 9 && S.logT < 0 && S.logT > -3 ? 2 * maxf(0, 3 + S.logT - 2) : 0; view_step(); render_beach(rt, 0); draw_things(rt, 0); camshake = 0; light_apply(0); if (s == 6) big2("ONE", "BEACH", 0, t - .1f, CREAM); if (s == 9) big2("WHO", "WINS?", 128, t - .3f, C(0xffd070)); } break;
    default: title_picture(rt); light_apply(0); logo(18, sst(.05f, .5f, t), 0); if (t > 4.4f) shade_box(0, 240, INK, (t - 4.4f) / .8f); break; }
    if (VX_.on && VX_.id >= V_t1 && VX_.id <= V_t7 && VX_.id != V_t4) subtitle(VX_.id, 1);
    if (trt > 1.2f && trt < 3.4f) text(2, 184, 2, "skip: A", CREAM, .7f, 0);
}
