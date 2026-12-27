/* trailer.h - half a minute before the title, drawn live by the same engine.
 * Rhythm: a paradox in the first three seconds, a new picture every two to five seconds, one big phrase in each picture. */
static int tplace = -1, trsub; static float trt; static int trcue;
static void trailer_place(int c) { vox_stop(); G.carry = -1; tplace = c; curcase = -1; load_place(CS[c].th, &CS[c].b, CS[c].dc, 0); sim(&B, &R, 1); cam.oy = 0; joy = 0; look = -1; memset(pops, 0, sizeof pops); wt = 4; }
static void shot_cam(float x, float y, float z, float S, float yaw, float pitch) { cam.tx = x; cam.ty = y; cam.tz = z; cam.S = S; cam.yaw = yaw; cam.pitch = pitch; cam.oy = 0; }
static void shot_draw(float tt, int live, float light) { static_layer(); nD = 0; curfl = 0; draw_ents(tt, live); deco_moving(decos, 14); (void)light; }
static void you_at(float x, float y, float z, float yaw, int pose, float ph, int hold, int dir) { curfl = FL_ALIVE; person(W_YOU, x, y, z, yaw, pose, ph, hold ? PR_NONE : PR_LAMP); if (hold) { curfl = FL_ALIVE | FL_ITEM; item(hold, x + cs(yaw) * .1f, y + sn(yaw) * .1f, z + 1.32f, dir, 0, .72f); } curfl = 0; { V3 p = proj(v3(x, y, z + .5f)); lens.x = p.x; lens.y = p.y; } }
static void shot_end(float shaft) { compose(); item_lines(INK); air_draw(TM[curth].air); deco_glow(decos, 14); if (shaft > 0) shafts(shaft); light_apply(flash); tilt_shift(1); }
static void title_scene(float dt, float p)
{
    float T; if (tplace != 0) trailer_place(0);
    if (p < .35f) { T = p / .35f * 5.4f; wt += dt; frz = maxf(0, frz - dt * 3); } else if (p < .86f) { T = 5.4f; frz = minf(1, frz + dt * 4); } else { T = 5.4f * (1 - (p - .86f) / .14f); wt -= dt * 2; }
    shot_cam(4.5f, 3.2f, 1.1f, 27, .30f + .22f * sn(mt * .12f), .46f); lens.r = 48; shot_draw(T, 1, 0); you_at(4.2f, 4.6f, 0, -.6f, P_STAND, fli(rt * 12) / 12.f, 0, 0); shot_end(.45f * (1 - frz));
}
static void trailer_start(void) { mode = M_TRAILER; mt = 0; trt = 0; trcue = 0; trsub = -1; tplace = -1; fade = 1; set_song(SG_TRAILER, 60, 1); ambience(TH_FLATS, 0); A.still = 0; }
static void trailer_done(void) { G.seen_trailer = 1; trailer_place(0); enter_title(); save_state(); }
static void bigword(const char *a, const char *b, float t, int y) { if (t <= 0) return; stamp(a, t, y, CREAM); if (b) textc(0, y + 60, b, GOLD, minf(1, t * 3 - .6f), 1); }
static void hit(float f) { bell_raw(f, .4f, 1.8f, 1.41f, 2.2f); bell_raw(f * .5f, .45f, 1.2f, 1, 2); nz_raw(.4f, .4f, .25f, 0); }
static void trailer_frame(float dt)
{
    /* cut times */
    static const float C_[11] = { 0, 4.6f, 9.4f, 14.2f, 15.6f, 17.0f, 18.4f, 19.8f, 24.0f, 28.0f, 32.5f }; int s = 0, i, k; float t, st12 = fli(rt * 12) / 12.f; trt += dt; while (s < 10 && trt >= C_[s + 1]) s++; t = trt - C_[s];
    for (i = 0; i < NBTN; i++) if (pressed[i] && trt > .25f) { trailer_done(); return; }
    if (s >= 10) { trailer_done(); return; }
    if (s != trsub) { static const int8_t PL[10] = { 1, 1, 7, 6, 5, 4, 8, 0, 7, 0 }; trsub = s; if (PL[s] != tplace) trailer_place(PL[s]); flash = s > 0 && s < 8 ? .12f : 0; if (s == 8) trailer_place(7); }
    /* the score: a clock, a stop, a small band, a stop */
#define CUE(T_, X_) if (trcue == k_ && trt >= T_) { trcue++; SDL_LockAudio(); X_; SDL_UnlockAudio(); } k_++
    { int k_ = 0; for (i = 0; i < 8; i++) { CUE(.2f + i * .5f, (bell_raw(i & 1 ? 1500 : 1900, .10f, .05f, 1.41f, 2), bell_raw(mf[38 + (i > 3 ? 1 : 0)], .24f, .5f, 1, 2))); }
        CUE(4.1f, hit(110)); CUE(4.62f, (bell_raw(mf[74], .06f, 4, 2.76f, .5f), bell_raw(mf[81], .05f, 4, 2.76f, .5f)));
        for (i = 0; i < 6; i++) { static const uint8_t Q[6] = { 74, 77, 81, 86, 82, 81 }; CUE(6.2f + i * .5f, bell_raw(mf[Q[i] + 12], .05f, 2.5f, 3.98f, .4f)); }
        for (i = 0; i < 9; i++) { static const uint8_t Q[9] = { 70, 74, 79, 77, 76, 73, 69, 73, 76 }; CUE(9.4f + i * .5f, (bell_raw(mf[Q[i]], .12f, .7f, 2, 1.4f), bell_raw(mf[i < 4 ? 55 : 45], i & 1 ? .0001f : .2f, .5f, 1, 2))); }
        for (i = 0; i < 32; i++) { CUE(14.2f + i * .175f, (bell_raw(mf[TUNE[(i * 1) & 127] ? TUNE[i & 127] : 62], TUNE[i & 127] ? .15f : .0001f, .4f, 2, 1.7f), (i & 3) == 0 ? bell_raw(mf[CHD[(i >> 3) & 15][0]], .24f, .35f, 1, 2.1f) : (void)0, nz_raw((i & 3) == 2 ? .13f : .04f, .08f, .8f, .7f))); }
        CUE(19.8f, hit(98)); for (i = 0; i < 5; i++) { static const uint8_t Q[5] = { 69, 74, 77, 74, 81 }; CUE(20.6f + i * .6f, bell_raw(mf[Q[i] + 12], .05f, 2.6f, 2.76f, .5f)); }
        CUE(24.0f, bell_raw(mf[38], .3f, 3, 1, 1.5f)); CUE(26.0f, bell_raw(mf[41], .26f, 2.4f, 1, 1.5f)); CUE(28.15f, hit(73.4f)); CUE(28.2f, (bell_raw(mf[62], .15f, 3.5f, 2, 1), bell_raw(mf[65], .12f, 3.5f, 2, 1), bell_raw(mf[69], .12f, 3.5f, 2, 1), bell_raw(mf[74], .12f, 3.5f, 2, 1))); (void)k; }
    { static const struct { float t; int8_t v; } VC[5] = { { .35f, V_t1 }, { 4.9f, V_t2 }, { 9.7f, V_t3 }, { 20.3f, V_t4 }, { 25.2f, V_t5 } }; static int vn; if (trt < .1f) vn = 0; if (vn < 5 && trt >= VC[vn].t) { vox(VC[vn].v); vn++; } if (trsub == 9) vn = 5; if (trt < .1f) vn = 0; }
    lens.r = 0; frz = 0;
    switch (s) {
    case 0: { float T = t < 4.1f ? 4.8f * sst(0, 4.6f, t) : 4.4f; wt += dt * (t < 4.1f ? .8f : 0); frz = t > 4.1f ? minf(1, (t - 4.1f) * 5) : 0; shot_cam(mixf(3.2f, 4.0f, t / 4.6f), 2.6f, mixf(2.9f, 1.8f, t / 4.6f), mixf(36, 46, t / 4.6f), .62f - .06f * t, .16f); shot_draw(T, 1, 0); shot_end(.5f); shade_box(196, 240, INK, .5f); bigword("4:32", 0, t < 4 ? t - .6f : 0, 2); } break;
    case 1: { float a = t / 4.8f; frz = 1; shot_cam(4.3f, 2.5f, 1.55f, 60 + 8 * a, .3f - 1.15f * sst(0, 1, a) + .2f, .20f + .1f * a); shot_draw(4.4f, 1, 0); shot_end(0); bigword("Stop.", 0, t - .15f, 0); } break;
    case 2: { float a = t / 4.8f, x = 1.2f + minf(1, a * 1.15f) * 2.6f; int wk = a * 1.15f < 1; frz = 1; shot_cam(mixf(3.0f, 4.0f, a), 3.4f, 1.5f, 42, .75f - .35f * a, .24f); lens.r = 66; shot_draw(0, 0, 0); you_at(x, 4.5f, 0, 0, wk ? P_WALK : P_CARRY, t * 1.9f, I_BED, 0); shot_end(0); bigword("One thing.", 0, t > 2 ? t - 2 : 0, 0); } break;
    case 3: wt += dt * 1.5f; shot_cam(4.6f, 2.7f, 1.6f, 44, .2f + t * .1f, .30f); shot_draw(minf(4.6f, .5f + t * 3), 1, 0); shot_end(.3f); break;
    case 4: wt += dt * 1.5f; shot_cam(4.3f, 4.0f, .8f, 42, .55f - t * .12f, .36f); shot_draw(minf(4.3f, t * 3.2f), 1, 0); shot_end(.5f); break;
    case 5: wt += dt * 1.5f; shot_cam(3.2f + t * .9f, 4.1f, .6f, 56, .30f, .30f); shot_draw(minf(3.6f, t * 2.6f), 1, 0); shot_end(.5f); break;
    case 6: wt += dt * 1.5f; shot_cam(3.4f, 2.8f, .9f, 44, .15f + t * .12f, .30f); shot_draw(minf(5, t * 2.6f), 1, 0); shot_end(0); break;
    case 7: { const float a = t / 4.2f; wt += dt * .7f; shot_cam(6.4f, 3.2f, .9f, 60 - 14 * a, .62f - .2f * a, .24f); static_layer(); nD = 0; curfl = 0; deco_moving(decos, 14); person(W_IDA, 7.2f - a * 1.6f, 3.5f, 0, 3.14f, P_WALK, wt * 1.4f, PR_CAKES); shot_end(.5f); } break;
    case 8: { const float a = t / 4.f; frz = 1; lens.r = 60; shot_cam(3.8f, 3.5f, mixf(1.2f, 4.55f, sst(.30f, .85f, a)), mixf(48, 54, a), -.1f + .4f * a, .10f); shot_draw(0, 0, 0); you_at(4.6f, 3.6f, 0, 3.4f, P_STAND, st12, 0, 0); shot_end(0); } break;
    default: { float cy = .55f; mt = t; frz = 1; title_scene(0, cy); shade_box(0, 240, INK, .30f); stamp("Almost.", t - .15f, 78, CREAM); shade_box(145, 167, INK, .55f * sst(1.2f, 2.0f, t)); textc(0, 146, "One second. Take your time.", GOLD, sst(1.2f, 2.0f, t), 0); if (t > 3.8f) shade_box(0, 240, INK, (t - 3.8f) / .8f); } break; }
    if (VX_.on && VX_.id >= V_t1 && VX_.id <= V_t5) { const char *q = VO[VX_.id].t; int l = wrap(0, q, 0, 0, 220, 18, 999, 0, 1, 0), j; char ln[2][60]; (void)ln; shade_box(234 - l * 18, 240, INK, .55f); if (l == 1) textc(0, 217, q, CREAM, 1, 0); else { wrap(0, q, 12, 236 - l * 18, 220, 18, 999, CREAM, 1, 1); } (void)j; }
    if (trt > 1.f && trt < 4 ) { text(2, 196, 1, "skip: A", CREAM, .55f, 0); }
}
