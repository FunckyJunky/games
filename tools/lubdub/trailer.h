/* trailer.h - half a minute before the title, drawn live by the same engine.  A quiet start, then a new picture every two to four seconds, few big words, the title at the end */
static float trt; static int trsub, trvn; static float trb;
static void trailer_start(void) { mode = M_TRAILER; mt = 0; trt = 0; trsub = -1; trvn = 0; trb = 0; fade = 1; vox_stop(); song(SG_NONE, 60, 0); A.wind = 0; A.water = .06f; A.muf = 1; }
static void big(const char *w, int y, float t, u32 c) { float a = sst(0, .12f, t); if (t < 0) return; { int x = 120 - tw(3, w, 1) / 2, o = (int)((1 - a) * 14); text(3, x + 3, y + 3 - o, w, INK, a * .75f, 1); text(3, x, y - o, w, c, a, 1); } }
/* the name of the game, written by a heart: one line from left to right */
static float logo(float x, float y, float k, float u)           /* u 0..1; returns where the pen is */
{
    static const float P[][2] = { { -6, 0 }, { 0, 0 }, { 0, 10 }, { 0, 0 }, { 5, 0 }, { 8, 0 }, { 8, 10 }, { 8, 2 }, { 10, 0 }, { 12, 0 }, { 14, 2 }, { 14, 10 }, { 14, 0 }, { 16, 0 }, { 16, 10 }, { 20, 10 }, { 22, 8 }, { 20.5f, 5.3f }, { 16.5f, 5.3f }, { 20.5f, 5.3f }, { 22.5f, 2.6f }, { 20.5f, 0 }, { 16, 0 }, { 22, 0 }, { 29, 0 },
        { 29, 10 }, { 32, 10 }, { 35, 7 }, { 35, 3 }, { 32, 0 }, { 29, 0 }, { 35, 0 }, { 37, 0 }, { 37, 10 }, { 37, 2 }, { 39, 0 }, { 41, 0 }, { 43, 2 }, { 43, 10 }, { 43, 0 }, { 45, 0 }, { 45, 10 }, { 49, 10 }, { 51, 8 }, { 49.5f, 5.3f }, { 45.5f, 5.3f }, { 49.5f, 5.3f }, { 51.5f, 2.6f }, { 49.5f, 0 }, { 45, 0 }, { 51, 0 }, { 60, 0 } };
    int n = sizeof P / sizeof P[0], i, q; float L_ = 0, d, px_ = x, py = y; for (i = 1; i < n; i++) { float a = P[i][0] - P[i - 1][0], b = P[i][1] - P[i - 1][1]; L_ += sqrtf(a * a + b * b); }
    for (q = 0; q < 2; q++) { d = L_ * cl01(u); for (i = 1; i < n && d > 0; i++) { float a = P[i][0] - P[i - 1][0], b = P[i][1] - P[i - 1][1], l = sqrtf(a * a + b * b), f = d < l ? d / l : 1, x0 = x + P[i - 1][0] * k, y0 = y - P[i - 1][1] * k, x1 = x0 + a * f * k, y1 = y0 - b * f * k, w; { static const float G_[7] = { -6, 5, 14, 22, 35, 43, 51 }; int g; w = .74f; if (P[i][1] == 0 && P[i - 1][1] == 0) for (g = 0; g < 7; g++) if (P[i - 1][0] == G_[g] && a > 0) w = .28f; } if (q) cap(x0, y0, k * w, x1, y1, k * w, w < .5f ? C(0xff9078) : CREAM, 1); else cap(x0 + 1.5f, y0 + 2, k * (w + .4f), x1 + 1.5f, y1 + 2, k * (w + .4f), C(0xa01830), 1); px_ = x1; py = y1; d -= l; } }
    if (u < 1) { disc(px_, py, k * 1.4f, C(0xffffff), 1); } (void)py; return px_;
}
static void title_picture(float t, float beat)
{
    Pose p = p_stand(t); Look a = EMIL19; float hx, hy; int i; a.s = 3.2f; p.nod = .10f; p.mouth = 2; p.a[2] = -.42f; p.a[3] = -.15f; p.a[0] = .5f; p.a[1] = .9f; set_go(ST_RIVER); set_back(150 + 5 * sn(t * .1f), t); person(&a, &p, 60, 364, 1); hx = HTX; hy = HTY; warm_light(hx, hy, 34, 150, .85f + .4f * beat, beat > 0 ? 1 - beat : -1, 2.0f); lit_resolve(); glow(hx, hy, 40 + 12 * beat, C(0xff4820), .45f + .4f * beat); light_apply(0); heart_sprite(hx, hy, 2.6f, beat * .7f, C(0xff9060));
    for (i = 0; i < 14; i++) { float u = t * .12f + i * .071f; u -= fli(u); disc(hx + 40 * sn(i * 2.4f + u * 3) + 60 * u, hy - 10 - u * 130, 1.1f, AMBER, (1 - u) * .8f); }
}
static void trailer_done(void) { G.seen_trailer = 1; vox_stop(); enter_title(); fade = .5f; save_state(); }
static void trailer_frame(float dt)
{
    static const float C_[10] = { 0, 3.6f, 6.6f, 8.5f, 10.9f, 13.6f, 16.6f, 19.6f, 22.4f, 30.4f }; int s = 0, i; float t; Pose p; for (i = 0; i < NBTN; i++) if (pressed[i] && trt > .25f) { trailer_done(); return; }
    trt += dt; while (s < 9 && trt >= C_[s + 1]) s++; t = trt - C_[s]; if (s >= 9) { trailer_done(); return; }
    if (s != trsub) { trsub = s; fade = s == 0 ? 1 : .35f; if (s) { LOCKED((bell_raw(52, .6f, .6f, 1, 4), nz_raw(.22f, .3f, .25f, .1f))); } A.water = s == 6 ? .2f : 0; A.muf = 1;
        if (s == 1) { play_start(C_AIR); S.z = 30; song(SG_VEIN, 116, .95f); mu_layers = 1; } if (s == 2) { play_start(C_GOOSE); song(SG_DANCE, 96, .9f); song_at(0); mu_layers = 1; S.dist = 20; S.gap = 70; S.jump = 99; } if (s == 3) { play_start(C_VERA); song(SG_DANCE, 96, .95f); song_at(8); mu_layers = 1; S.ph = 8; nmk = 0; } if (s == 4) song(SG_NONE, 60, 0);
        if (s == 5) { play_start(C_GOOSE); song(SG_GOOSE, 156, 1); mu_layers = 1; S.dist = 60; S.gap = 22; snd_honk(); } if (s == 6) { play_start(C_ICE); song(SG_ICE, 60, 1); S.x = 15.6f * 32; S.y = 4.6f * 32; S.step = 3; } if (s == 7) { play_start(C_ROAD); S.z = 150; song(SG_FAT, 126, 1); mu_layers = 1; S.seg = 0; } if (s == 8) song(SG_TITLE, 84, 1); S.goldT = -1; S.gold = 2; S.str = .9f; }
    { static const float BT[9] = { .92f, .5f, .55f, .62f, .7f, .39f, .95f, .48f, .714f }; trb += dt; if (trb > BT[s] && !(s == 0 && trt < 1.0f)) { trb = 0; S.beat = 1; S.ring = 0; S.glow = 1; sbeat = 1; snd_lub(s == 0 || s == 4 ? .8f : .45f); twave[fli(trt * 3) % 3] = .4f; } S.beat = maxf(0, S.beat - dt * 3); sbeat = maxf(0, sbeat - dt * 2.6f); if (S.ring >= 0) { S.ring += dt * 1.9f; if (S.ring > 1) S.ring = -1; } S.glow = maxf(0, S.glow - dt * .5f); for (i = 0; i < 3; i++) if (twave[i] > 0) { twave[i] += dt * 15; if (twave[i] > 17) twave[i] = 0; } S.t += dt; }
    { static const struct { float t; int v; } VC[6] = { { .9f, V_t1 }, { 3.9f, V_t2 }, { 6.75f, V_t3 }, { 11.1f, V_t4 }, { 13.75f, V_t5 }, { 25.6f, V_t6 } }; if (trvn < 6 && trt >= VC[trvn].t) { vox(VC[trvn].v); trvn++; } }
    switch (s) {
    case 0: S.ch = C_WOMB; S.seg = 1; S.prog = .4f + .2f * t; S.str = .15f + .2f * t; S.ph = trt * 2; S.lookT = 0; play_view(0); shade_box(0, 240, C(0), 1 - sst(.3f, 1.8f, t)); break;
    case 1: S.z += dt * 13; S.px = .4f * sn(t * 2.4f); S.py = .3f * cs(t * 1.8f); vein_view(rt, 0); break;
    case 2: S.dist += dt * 2.3f; S.est = 132; S.gap = 200; S.obst = -1; play_view(0); break;
    case 3: S.ph += dt * 1.6f; S.lookT = t > 1 ? 1 - (t - 1) * .5f : 0; play_view(0); break;
    case 4: body_view(0, rt, 0); break;
    case 5: S.dist += dt * 2.8f; S.est = 150; S.gap = 34 - 8 * sn(t * 2); S.obst = -1; play_view(0); lift(14); big("RUN!", 26, t - .35f, CREAM); break;
    case 6: S.vx = 66; S.vy = 16 * sn(t * 1.6f); S.x += dt * 26; S.y += S.vy * dt * .4f; S.foot += dt * 1.1f; S.face = 1; S.air = 1; dive_view(rt); big("DIVE!", 176, t - .5f, SKYB); break;
    case 7: S.z += dt * 11; S.px = .3f * sn(t * 3); S.py = .3f * cs(t * 2); vein_view(rt, 0); big("DO NOT", 60, t - .3f, CREAM); big("STOP", 108, t - .9f, ROSE); break;
    default: title_picture(rt, sbeat); logo(18, 74, 3.55f, cl01(t / 2.4f)); if (t > 7.2f) shade_box(0, 240, INK, (t - 7.2f) / .8f); break; }
    (void)p; if (s == 2 || s == 3) lift(34); if (VX_.on && VX_.id <= V_t6) subtitle(VX_.id, 1); if (trt > 1.2f && trt < 3.4f) text(2, 184, 4, "skip: A", CREAM, .7f, 0);
}
