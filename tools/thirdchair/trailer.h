/* trailer.h - half a minute, drawn live by the same puppets: a cold open, one idea a shot, few big words, a joke, the title */
static float trt; static int trs, trv;
static void trailer_start(void) { mode = M_TRAILER; mt = 0; trt = 0; trs = -1; trv = 0; fade = 1; vox_stop(); av_stop(); song(SG_NONE, 60, 0); memset(&SC, 0, sizeof SC); SC.pick = -1; SC.who = -1; tgt_mood[0] = tgt_mood[1] = 0; }
static void big(const char *w, int y, float t, u32 c) { float a = sst(0, .12f, t); int x = 120 - tw(3, w, 1) / 2, o = (int)((1 - a) * 16); if (t < 0) return; text(3, x + 2, y + 3 - o, w, INK, a, 1); text(3, x, y - o, w, c, a, 1); }
static void logo(int y, float a) { int i; for (i = 0; i < 84; i++) span(i, 0, W, C(0x1a0c1e), a * (i < 44 ? .62f : .62f * (84 - i) / 40)); textc(1, y, "THE THIRD", CREAM, a, 3); textc(3, y + 15, "CHAIR", AMBER, a, 3); }
static void trailer_done(void) { G.seen_trailer = 1; vox_stop(); av_stop(); enter_title(); fade = .5f; save_state(); }
static void bars(void) { rect(0, 0, W, 18, C(0x060308), 1); rect(0, 222, W, 18, C(0x060308), 1); }
static void trailer_frame(float dt)
{
    static const float C_[11] = { 0, 2.9f, 5.6f, 8.6f, 11.4f, 13.4f, 16.0f, 18.6f, 21.6f, 24.2f, 32.0f }; int s = 0, i; float t, z; for (i = 0; i < NBTN; i++) if (pressed[i] && trt > .25f) { trailer_done(); return; }
    trt += dt; while (s < 10 && trt >= C_[s + 1]) s++; if (s >= 10) { trailer_done(); return; } t = trt - C_[s];
    if (s != trs) { trs = s; fade = s == 0 ? 1 : .25f; SC.bub = 0; SC.nth = 0; SC.cell = 0; SC.act = 0; SC.who = -1; SC.mood = 2; SC.vis = A_O | A_K; if (s) snd_boom(s == 3 ? .3f : .8f);
        switch (s) { case 0: SC.act = AC_ANGRY; tgt_mood[0] = tgt_mood[1] = -1; SC.mood = 3; SC.cam = CM_O; song(SG_TRAIL, 76, .8f); break; case 1: SC.act = AC_ANGRY; SC.mood = 3; SC.cam = CM_K; break; case 2: SC.act = AC_ANGRY; SC.mood = 3; SC.cam = CM_TITLE; break;
        case 3: SC.vis = 0; SC.mood = 0; tgt_mood[0] = tgt_mood[1] = 0; SC.cam = CM_KIDS; song(SG_NONE, 60, 0); break; case 4: SC.cam = CM_O; SC.mood = 0; break; case 5: { SC.cam = CM_TITLE; SC.mood = 2; song(SG_TRAIL, 122, 1); song_at(32); break; }
        case 6: SC.cell = 1; cnight = 0; wgoal = 2; yx = 250; yface = 1; break; case 7: SC.vis = A_O | A_K | A_P; SC.mood = 1; SC.act = AC_HAPPY; tgt_mood[0] = tgt_mood[1] = 1; SC.cam = CM_TITLE; song(SG_TITLE, 100, .9f); song_at(4); break; case 8: SC.mood = 3; SC.act = AC_ANGRY; tgt_mood[0] = tgt_mood[1] = -1; SC.cam = CM_TITLE; song(SG_NONE, 60, 0); break; default: tgt_mood[0] = tgt_mood[1] = 0; title_scene(); SC.mood = 0; song(SG_TITLE, 96, .9f); song_at(0); break; } cam_jump(); }
    { static const struct { float t; int v; } VC[7] = { { .5f, V_t1 }, { 5.8f, V_t2 }, { 9.0f, V_t3 }, { 11.6f, V_t4 }, { 18.8f, V_t5 }, { 21.8f, V_t6 }, { 25.4f, V_t7 } }; if (trv < 7 && trt >= VC[trv].t) { vox(VC[trv].v); trv++; } }
    z = 1; if (s == 0) z = 1.35f + t * .06f; if (s == 1) z = 1.35f + t * .06f; if (s == 2) z = 1.0f - t * .02f; if (s == 3) z = 1.9f - t * .05f; if (s == 4) z = 1.5f + t * .10f; if (s == 5) z = 1 + .03f * sn(t * 8); if (s == 7) z = 1.05f + t * .03f; if (s == 8) z = 1.0f + t * .10f; if (s == 9) z = 1.05f - .05f * sst(0, 3, t);
    scene_step(dt); camv = 9; { float kz = cam_[2], ky = cam_[1], kx = cam_[0]; cam_[2] *= z; if (s == 0) { cam_[1] -= 22 - t * 2; cam_[0] += 4 - t * 2; } if (s == 1) { cam_[1] -= 20; cam_[0] -= 4 - t * 2; } if (s == 3) cam_[1] -= 4; if (s == 4) { cam_[1] -= 26; AO.ly = .9f; AO.lx = .3f; } if (s == 6) { yx += dt * 46; ywalk += dt * 46 * .115f; yv = 40; }
      if (s == 3) { SC.nth = 0; scene_draw_with_chair(t); } else draw_world(); cam_[2] = kz; cam_[1] = ky; cam_[0] = kx; }
    if (s == 5) { for (i = 0; i < 9; i++) { float q = t * .75f + i * .21f; int c = SW_[(i * 5 + 2) % 15]; q -= fli(q); { int l = i & 1; float x = l ? 250 - 270 * q : -10 + 270 * q, y = 118 - 70 * sn(q * 3.14f) + (i % 3) * 30 - 14; tile_draw(0, c, l, (int)x - 20, (int)y - 20, 1, 1); } } big("LISTEN", 170, t - .3f, CREAM); }
    if (s == 0) big("300", 26, t - 1.0f, CREAM); if (s == 1) big("YEARS", 26, t - .2f, CREAM); if (s == 6) big("SEARCH", 170, t - .4f, AMBER); if (s == 8 && t > .9f) { shade_box(0, 240, C(0), cl01((t - .9f) * 6)); }
    if (s < 9) bars(); else { logo(6, sst(.4f, 1.2f, t)); if (t > 7) shade_box(0, 240, INK, (t - 7) / .8f); }
    if (VX_.on && VX_.id <= V_t7) { const char *q = VO[VX_.id].t; int l = wrap(0, q, 0, 0, 226, 17, 0, 0, 0), y = 222 - l * 17 + (s == 9 ? 14 : -2); shade_box(y - 3, y + l * 17 + 3, INK, .62f); wrap(0, q, -1, y - 1, 226, 17, CREAM, 1, 1); } if (trt > 1.4f && trt < 4) text(2, 190, 2, "A: skip", DIM, 1, 0);
}
