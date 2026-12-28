/* trailer.h - half a minute before the title, drawn live by the same engine.
 * Rhythm: a hook in the first three seconds, a new picture every two to five seconds, one big word where it helps - and Nora writes it with her finger. */
static float trt; static int trsub = -1, trvn, trcue;
static void trailer_start(void) { mode = M_TRAILER; mt = 0; trt = 0; trsub = -1; trvn = 0; trcue = 0; fade = 1; vox_stop(); set_song(SG_TRAILER, 60, .8f); ambience(.35f, .05f, .2f, 1); cleaner_on = 0; gustk = 0; }
static void trailer_done(void) { G.seen_trailer = 1; vox_stop(); enter_title(); fade = .5f; save_state(); }
static void autoplay(void) { Now_ n; now_(&n); up_ = n.act < 0; dn_ = n.act == 1; lf_ = n.tx < D[me].x - 5; rt_i = n.tx > D[me].x + 5; }
static void clip_race(float dt, float a) { float left = dt; autoplay(); while (left > 0) { float s = minf(left, .017f); race_step(s); left -= s + .0001f; } mem_open = -1; if (phase_ == PH_CAUGHT) phase_ = PH_RUN; race_view(dt, 0); if (a > 0 && raceT <= 0) { const char *nm[2] = { "MINE", "HIS" }; int k; for (k = 0; k < 2; k++) textc(0, -40, "", 0, 0, 0), text(1, (int)D[k].x - tw(1, nm[k], 0) / 2, 14, nm[k], k ? AMBER : TEAL, sst(.4f + k * 1.5f, .8f + k * 1.5f, trt - 3.6f), 0); } }
static void clip_start(int l, float y, float m) { race_start(l); race_at(y); D[0].m = m; D[1].m = 50; D[1].y = y + 22; D[1].x = clf(D[0].x + 40, 20, 220); phase_ = PH_RUN; raceT = 0; memgot = 3; bgth = -1; { int i; for (i = 0; i < nbd; i++) if (bd[i].k == BD_MEM) bd[i].on = 0; } }
static void word(const char *w, float y, float t, float s) { finger(w, 120 - fingerw(w, s) / 2, y + (int)camy, s, 3.2f, t * 90, maxf(0, t - 1.9f)); }
static void thud(float f, float v) { bell_raw(f, v, 1.6f, 1, 2.6f); nz_raw(v * .5f, .3f, .2f, 0); }
static void trailer_frame(float dt)
{
    static const float C_[12] = { 0, 3.6f, 8.2f, 11.6f, 13.2f, 14.8f, 16.4f, 18.0f, 20.0f, 23.4f, 27.6f, 32.6f }; int s = 0, i, k; float t; for (i = 0; i < NBTN; i++) if (pressed[i] && trt > .25f) { trailer_done(); return; }
    trt += dt; while (s < 11 && trt >= C_[s + 1]) s++; t = trt - C_[s]; if (s >= 11) { trailer_done(); return; }
    if (s != trsub) {                                           /* cuts */
        trsub = s; cleaner_on = 0; gustk = warnk = 0; fade = s == 0 ? 1 : s == 8 || s == 10 ? .7f : .22f; bgth = -1; A.wind = .05f; A.rails = s < 2 ? .2f : s < 8 ? .4f : .15f;
        if (s == 0) { glass_fill(120); idn = 0; dist = 300; } if (s == 1) { race_start(L_CITY); D[0].x = 78; D[1].x = 156; D[0].m = 60; D[1].m = 56; raceT = 0; glass_fill(205); } if (s == 2) clip_start(L_BREATH, 1130, 60); if (s == 3) { clip_start(L_WIND, 1500, 50); raceT = 5 + 2.2f; } if (s == 4) clip_start(L_TUNNEL, 1690, 60); if (s == 5) { clip_start(L_SPONGE, 1400, 70); raceT = 4; blade = 1400 - 96; bladev = 60; } if (s == 6) clip_start(L_FROST, 1180, 60); if (s == 7) clip_start(L_RIVER, 1560, 60); if (s == 8 || s == 9) { glass_fill(26); } if (s == 10) { glass_fill(212); title_drops(); }
    }
    /* the score: rain, a few notes of Nora's tune, a drum that comes nearer, and then only the piano */
#define CUE(T_, X_) if (trcue == k_ && trt >= T_) { trcue++; SDL_LockAudio(); X_; SDL_UnlockAudio(); } k_++
    { int k_ = 0; static const uint8_t M1[7] = { 78, 76, 74, 69, 71, 74, 69 }; static const float T1[7] = { .5f, 1.4f, 1.7f, 2.3f, 2.9f, 3.8f, 4.1f };
        for (i = 0; i < 7; i++) { CUE(T1[i], (keyn(M1[i], .16f, 2.6f), i == 0 || i == 4 ? keyn(i ? 47 : 50, .2f, 3) : (void)0)); }
        CUE(5.0f, (keyn(43, .2f, 3), pad_note(0, mf[55], .04f), pad_note(1, mf[59], .04f), pad_note(2, mf[62], .04f))); for (i = 0; i < 4; i++) { CUE(5.6f + i * .5f, keyn(67 + (i == 1 ? 2 : i == 2 ? 4 : i == 3 ? 7 : 0), .13f, 1.6f)); }
        for (i = 0; i < 40; i++) { static const uint8_t R[5] = { 50, 47, 43, 45, 52 }; int b = (i >> 3) % 5; const uint8_t *c = CHD[b == 4 ? 6 : b]; CUE(8.2f + i * .2f, (keyn(c[1 + i % 3] + 12, .07f + .001f * i, .4f), (i & 3) == 0 ? (keyn(R[b], .22f, .5f), bell_raw(52, .36f, .2f, 1, 3)) : (void)0, (i & 3) == 2 ? nz_raw(.10f, .09f, .8f, .7f) : (void)0, (i & 7) == 0 ? (pad_note(0, mf[c[1]], .045f), pad_note(1, mf[c[2]], .045f), pad_note(2, mf[c[3]], .045f)) : (void)0)); }
        CUE(16.4f, (void)0); for (i = 0; i < 18; i++) { const uint8_t *c = CHD[i < 9 ? 13 : 14]; CUE(16.5f + i * .2f, (keyn(c[1 + i % 3] + 12, .10f, .4f), keyn(74 + (i % 6) * 2 - (i % 6 > 2 ? 1 : 0), .10f, .4f), (i & 3) == 0 ? (keyn(c[0], .24f, .5f), bell_raw(52, .4f, .2f, 1, 3)) : (void)0, nz_raw((i & 1) ? .09f : .04f, .07f, .8f, .7f))); }
        CUE(20.05f, (thud(49, .4f), pad[0].tg = pad[1].tg = pad[2].tg = .0f, keyn(47, .22f, 3.4f), keyn(66, .13f, 3))); CUE(21.4f, keyn(71, .12f, 2.4f)); CUE(22.2f, keyn(74, .12f, 2.4f)); CUE(23.4f, (keyn(43, .2f, 3), keyn(71, .13f, 2.6f))); CUE(24.6f, keyn(74, .12f, 2.4f)); CUE(25.5f, (keyn(45, .2f, 3), keyn(76, .13f, 2.4f))); CUE(26.6f, keyn(73, .12f, 2));
        CUE(27.65f, (thud(73.4f, .34f), keyn(50, .24f, 4), keyn(74, .16f, 4), keyn(66, .1f, 4), keyn(69, .1f, 4), pad_note(0, mf[57], .05f), pad_note(1, mf[62], .05f), pad_note(2, mf[66], .05f))); CUE(29.2f, keyn(81, .1f, 3)); CUE(30.0f, keyn(78, .1f, 3)); CUE(31.2f, (pad[0].tg = pad[1].tg = pad[2].tg = 0)); (void)k_; }
    { static const struct { float t; int8_t v; } VC[5] = { { .9f, V_t1 }, { 3.9f, V_t2 }, { 8.6f, V_t3 }, { 21.0f, V_t4 }, { 24.0f, V_t5 } }; if (trvn < 5 && trt >= VC[trvn].t) { vox(VC[trvn].v); trvn++; } }
    switch (s) {
    case 0: { float r = 6 + 9 * sst(0, 3.4f, t), y = 40 + 62 * sst(.2f, 3.6f, t), x = 120 + 7 * sn(y * .06f); spd = 90; world_tick(TH_CITY, dt, 1, 2); glass_base(0); bokeh(1); wet(x, y - 2, r * .9f, 5); glass_fog(0, C(PL[TH_CITY].tint), .8f, .85f); beads_still(44, 700, 240); caustic(x, y, r, C(0xffffff), 1.2f, rt); lens_draw((int)x, (int)y, r, t < 3 ? 1 : 0, C(0xf0f8ff), 1.35f); end_glow(TH_CITY); } break;
    case 1: if (t > .3f && t < 3) word("TWO DROPS", 128, t - .3f, 2.9f); if (t > 2.9f && phase_ == PH_READY) { phase_ = PH_RUN; bell_raw(mf[86], .12f, .8f, 2, 1); } clip_race(dt, 1); break;
    case 2: clip_race(dt, 0); break; case 3: clip_race(dt, 0); A.wind = .8f; A.roll = 1.2f; break; case 4: A.roll = 0; clip_race(dt, 0); break; case 5: clip_race(dt, 0); break; case 6: clip_race(dt, 0); break; case 7: clip_race(dt, 0); break;
    case 8: cabin(dt, TH_FIELD, 0, 0, t + 1); break; case 9: spd = 150; { int q = 1; mirror_scene(dt, t); (void)q; } break;
    default: idle_drops(dt, 250); finger("WINDOW", 20, 24, 4.55f, 3.6f, t * 84, maxf(0, t - 1.8f)); { int o_ = pen_on; float a_ = pen_x, b_ = pen_y; if (t > 1.75f) finger("SEAT", 48, 74, 4.55f, 3.6f, (t - 1.75f) * 84, maxf(0, t - 2.9f)); else { pen_on = o_; pen_x = a_; pen_y = b_; } } { float px_ = pen_x, py = pen_y; int on = pen_on; wetglass(dt, TH_CITY, 0); beads_still(34, 500, 240); idle_draw(); if (on) fingertip(px_, py, mixc(SKIN, C(0x33285e), .18f), 1); } end_glow(TH_CITY); soft_box(142, 184, .5f * sst(2.6f, 3.2f, t)); textc(0, 144, "One night. One window.", CREAM, sst(2.6f, 3.1f, t), 0); textc(0, 162, "Two drops.", CREAM, sst(3.0f, 3.5f, t), 0); if (t > 4.2f) shade_box(0, 240, INK, (t - 4.2f) / .8f); break; }
    if (VX_.on && VX_.id >= V_t1 && VX_.id <= V_t5) subtitle(VX_.id, 1);
    if (trt > 1.f && trt < 3.4f) text(2, 186, 1, "skip: A", CREAM, .6f, 0); (void)k;
}
