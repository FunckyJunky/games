/* game.h - the evenings.  A chapter is a row of small tasks; each frame it says the goal, the next action, where to go and which button: the guide draws it, and the test player obeys only that. */
enum { M_TRAILER, M_TITLE, M_HOW, M_CARD, M_PLAY, M_END, M_PAUSE, M_CHAPS, M_FREE, M_NIGHT, M_OVER, M_CREDITS };
#define NSEC 30
static struct { int ch, cp, vol, voice, guide, seen, finished, sec, best, top; } G;
static int mode, page, menu_i, confirm, has_save, pmode, replay; static float mt, fade; static int rep_ch, rep_cp, keep_ch = -1, tr_ch = -1;
#define NCH 11
enum { CITY = 8, BELL = 9, OTHR = 10 }; static const int ORD[NCH] = { 0, 1, 2, CITY, 3, 4, OTHR, 5, BELL, 6, 7 };
static int pos_of(int ch) { int i; for (i = 0; i < NCH; i++) if (ORD[i] == ch) return i; return 0; }
static const struct { const char *t, *s; int pal, song; float bpm; int n0; } CHP[NCH] = {
    { "The Pier", "Late October. The sea is warm and the wind is good.", 0, 1, 84, 60 }, { "The Fog", "On the sea there is a wood of steel trees.", 1, 2, 70, 600 }, { "The Falcon", "We are hungry. So is she.", 2, 3, 108, 750 }, { "The Roof", "A town. Smoke. Somebody small looks up.", 3, 4, 92, 750 },
    { "The Snow", "In one night the world is white, and there is no food.", 4, 5, 66, 840 }, { "The Boat", "Somebody follows us over the sea. In a very small boat.", 5, 6, 96, 900 }, { "The Storm", "We could fly around it. But what if she is in there?", 6, 7, 120, 1000 }, { "One", "", 7, 8, 60, 0 },
    { "The City", "Here it is never night. That is the problem.", 10, 2, 76, 750 }, { "The Bell", "The wind turns. Seven boats are still at sea.", 11, 6, 88, 1000 }, { "The Others", "On the lake, somebody is already dancing.", 13, 4, 92, 900 } };
/* ---- the guide ---- */
static const char *g_goal, *g_act, *g_help; static int g_btn, g_hold, g_arrow; static float g_x, g_a, g_tol; static int help_on;
static void guide_clear(void) { g_goal = g_act = g_help = 0; g_btn = -1; g_hold = g_arrow = 0; g_tol = 10; }
static void go_to(float x, float a) { g_arrow = 1; g_x = x; g_a = a; }
static void tell(const char *goal, const char *act, int b, int hold, const char *help) { g_goal = goal; g_act = act; g_btn = b; g_hold = hold; g_help = help; }
/* ---- voices, one after the other, always with their words ---- */
static int sq[8], sqn; static float sayT, sayL;
static float vlen(int v) { float a = VO[v].len / 16000.f, b = strlen(VO[v].t) * .055f; return (a > b ? a : b) + .75f; }
static void say(int v) { if (sqn < 8) { sq[sqn++] = v; if (sqn == 1) { sayT = 0; sayL = vlen(v); vox(v); } } }
static void say_stop(void) { sqn = 0; vox_stop(); }
static void say_step(float dt) { int i; if (!sqn) return; sayT += dt; if (sayT > sayL) { for (i = 1; i < sqn; i++) sq[i - 1] = sq[i]; sqn--; if (sqn) { sayT = 0; sayL = vlen(sq[0]); vox(sq[0]); } } }
/* ---- paper, buttons ---- */
#define PAP C(0xf6ecd8)
#define TXT C(0x2a2030)
#define TX2 C(0x7c6a70)
static void strip(int y0, int y1, float a) { int x, y; for (y = y0 < 0 ? 0 : y0; y < y1 && y < H; y++) span(y, 0, W, PAP, a); if (y0 > 2) for (x = 0; x < W; x++) { int h = (int)(2.6f * n1(x * .21f, 77)); for (y = 1; y <= h; y++) px(x, y0 - y, PAP, a); } if (y1 < H - 2) for (x = 0; x < W; x++) { int h = (int)(2.6f * n1(x * .19f, 78)); for (y = 0; y < h; y++) px(x, y1 + y, PAP, a); } }
static int btn_(int x, int y, const char *s, u32 c) { int w = tw(2, s, 0) + 10; if (w < 19) w = 19; rbox(x, y, w, 17, C(0x180f18), .35f); rbox(x, y - 1, w, 17, c, 1); { int xx = x + (w - tw(2, s, 0)) / 2; const char *p; for (p = s; *p; p++) xx += glyph(2, xx, y - 1, *p, C(0xffffff), 1); } return x + w; }
static u32 bcol(int b) { return b == B_A ? C(0xc8342a) : b == B_B ? C(0x2a6a8a) : b == B_X ? C(0x4a7a3a) : C(0x6a5a6a); }
static const char *bname(int b) { static const char *N[NBTN] = { "up", "down", "left", "right", "A", "B", "X", "Y", "L", "R", "START", "Fn", "MENU" }; return N[b]; }
static void arrow_to(float x0, float y0, float x1, float y1, float r0, float a)  /* a red arrow beside the flock, that points to the place */
{
    float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy), r, b = 2.5f * sn(rt * 6), ax, ay; if (l < 1) return; dx /= l; dy /= l; r = r0 + 14 + b; if (r > l - 6) return; ax = clf(x0 + dx * r, 16, W - 16); ay = clf(y0 + dy * r, 38, 202); tri(ax + dx * 15, ay + dy * 15, ax - dy * 11 - dx * 7, ay + dx * 11 - dy * 7, ax + dy * 11 - dx * 7, ay - dx * 11 - dy * 7, C(0xfff4e0), a); tri(ax + dx * 11, ay + dy * 11, ax - dy * 7.5f - dx * 4.6f, ay + dx * 7.5f - dy * 4.6f, ax + dy * 7.5f - dx * 4.6f, ay - dx * 7.5f - dy * 4.6f, RED, a);
}
static void target_ring(float x, float y, float r) { float q = r + 2.5f * sn(rt * 4); int i; for (i = 0; i < 8; i++) { float a = i * .7854f + rt * .6f; cap(x + q * cs(a), y + q * sn(a), 1.7f, x + q * cs(a + .36f), y + q * sn(a + .36f), 1.7f, C(0xfff4e0), .9f); } for (i = 0; i < 8; i++) { float a = i * .7854f + rt * .6f; cap(x + q * cs(a), y + q * sn(a), .9f, x + q * cs(a + .36f), y + q * sn(a + .36f), .9f, RED, 1); } }
static float cntS; static int hero_on; static struct { float x, a, vx, va, ph, s; int f; } HB;
static void hud(void)
{
    char b[24]; int w, n = hero_on ? 1 : nb; float px_ = hero_on ? HB.x : F.x, pa = hero_on ? HB.a : F.a; cntS += (n - cntS) * .12f; snprintf(b, 24, "%d", absf(cntS - n) < 1.5f ? n : (int)cntS); w = tw(0, b, 0);
    if (G.guide && g_goal) { strip(0, 21, .9f); text(0, 6, -1, g_goal, TXT, 1, 0); text(0, 234 - w, -1, b, C(0xb03024), 1, 0); if (g_arrow) { float X = X_(g_x), Y = Y_(g_a); if (X > 6 && X < W - 6 && Y > 24 && Y < 216) target_ring(X, Y, 12); arrow_to(X_(px_), Y_(pa), X, Y, hero_on ? 24 : F.R * cam.z * .8f, 1); } if (g_act && !sqn) { int x = 6; strip(218, H, .9f); if (g_btn >= 0) x = btn_(6, 221, bname(g_btn), bcol(g_btn)) + 6; text(0, x, 217, g_act, TXT, 1, 0); } }
    else { rbox(228 - w, 2, w + 10, 19, PAP, .85f); text(0, 233 - w, 0, b, C(0xb03024), 1, 0); }
    if (sqn) { int v = sq[0], nl = wrap(0, VO[v].t, 0, 0, 226, 18, 0, 0, 0), y = 236 - nl * 18; static const char *const WHO[4] = { "We", "The falcon", "Ona", "The others" }; static const u32 WC[4] = { C(0x7c6a70), C(0xa86a10), C(0xc0382a), C(0x8a3c28) }; strip(y - 15, H, .93f); text(2, 7, y - 16, hero_on && !VO[v].who ? "I" : WHO[VO[v].who], WC[VO[v].who], 1, 0); wrap(0, VO[v].t, 7, y - 2, 226, 18, TXT, 1, 1);  if (G.guide && g_act && g_goal) { int yy = y - 37, x = 10, wd = tw(0, g_act, 0) + 14 + (g_btn >= 0 ? tw(2, bname(g_btn), 0) + 16 : 0); rbox(4, yy, wd, 20, PAP, .93f); if (g_btn >= 0) x = btn_(8, yy + 2, bname(g_btn), bcol(g_btn)) + 5; text(0, x, yy - 2, g_act, TXT, 1, 0); } }
}
static void help_draw(void) { const char *s = g_help ? g_help : "Fly with the arrows. Follow the red arrow."; int n = wrap(0, s, 0, 0, 208, 19, 0, 0, 0), y = 108 - n * 9; rbox(8, y - 26, 224, n * 19 + 58, C(0x180f18), .4f); rbox(8, y - 28, 224, n * 19 + 58, PAP, .98f); text(1, 18, y - 27, "What now?", C(0xb03024), 1, 0); wrap(0, s, 18, y, 208, 19, TXT, 1, 1); btn_(18, y + n * 19 + 8, "Y", bcol(B_Y)); text(0, 44, y + n * 19 + 4, "back to the sky", TX2, 1, 0); }
/* ---- calls: a ring that runs through the air ---- */
static struct { float x, a, r; } ping[3]; static int pingn; static float callT;
static void snd_chirp(float v) { int i; static int k; k++; SDL_LockAudio(); for (i = 0; i < 3; i++) { float f = 1500 + (hsh(k, i) % 1500); swp_raw(f, f * (hsh(k, i + 9) & 1 ? 1.7f : .6f), .07f + .05f * i, .08f * v, 0); } bell_raw(2300 + (hsh(k, 20) % 700), .05f * v, .2f, 1.5f, 1.2f); SDL_UnlockAudio(); }
static void call(float x, float a) { ping[pingn].x = x; ping[pingn].a = a; ping[pingn].r = 6; pingn = (pingn + 1) % 3; callT = 0; snd_chirp(1); }
static void pings_step(float dt) { int i; callT += dt; for (i = 0; i < 3; i++) if (ping[i].r > 0) { ping[i].r += 230 * dt; if (ping[i].r > 420) ping[i].r = 0; } }
static void pings_draw(void) { int i; for (i = 0; i < 3; i++) if (ping[i].r > 0) { float a = .75f * (1 - ping[i].r / 420); ring(X_(ping[i].x), Y_(ping[i].a), S_(ping[i].r), 2.2f, WHT, a); ring(X_(ping[i].x), Y_(ping[i].a), S_(ping[i].r - 9), 1.3f, WHT, a * .5f); } }
/* ---- secrets ---- */
static const struct { int ch; float x, a; } SEC[NSEC] = { { 0, 950, 62 }, { 0, 1560, 22 }, { 0, 1951, 96 }, { 1, 450, 2 }, { 1, 950, 3 }, { 1, 1470, 3 }, { 2, 500, 2 }, { 2, 905, 2 }, { 2, 1330, 2 }, { 3, 236, 41 }, { 3, 375, 59 }, { 3, 205, 54 }, { 4, 400, 2 }, { 4, 1075, 2 }, { 4, 1745, 2 }, { 5, 470, 2 }, { 5, 800, 3 }, { 5, 1120, 2 }, { 7, 250, 130 }, { 7, 655, 330 }, { 7, 930, 620 }, { CITY, 560, 78 }, { CITY, 985, 2 }, { CITY, 1840, 90 }, { BELL, 640, 52 }, { BELL, 860, 3 }, { BELL, 1120, 3 }, { OTHR, 210, 2 }, { OTHR, 330, 3 }, { OTHR, 690, 2 } };
static int sec_id = -1; static float secT[NSEC], sec_show;
static void secrets_draw(int ch, float s) { int i; for (i = 0; i < NSEC; i++) if (SEC[i].ch == ch && seen(SEC[i].x, 50)) { float x = X_(SEC[i].x), y = Y_(SEC[i].a); secret_draw(i, x, y, s * cam.z, secT[i]); if (!(G.sec >> i & 1)) { float q = absf(sn(rt * 2.4f + i)); y -= (i == 3 ? 16 : i < 18 || i > 20 ? 24 : 12) * s; line(x - 4 * q - 1, y, x + 4 * q + 1, y, 1.5f, WHT, 1); line(x, y - 5 * q - 1, x, y + 5 * q + 1, 1.5f, WHT, 1); } } }
static void secrets_step(int ch, float x, float a, float dt) { int i; for (i = 0; i < NSEC; i++) { if (secT[i] > 0) secT[i] += dt; if (SEC[i].ch == ch && callT < .05f) { float dx = SEC[i].x - x, da = SEC[i].a + 10 - a; if (dx * dx + da * da < 72 * 72) { secT[i] = .01f; if (!(G.sec >> i & 1)) { G.sec |= 1 << i; sec_id = i; sec_show = 6; snd_find(); } } } } if (sec_show > 0 && !sqn) sec_show -= dt; }
static void secret_note(void) { if (sec_show > 0 && sec_id >= 0 && !sqn) { int n = wrap(0, SECRET[sec_id][1], 0, 0, 216, 18, 0, 0, 0), low = Y_(hero_on ? HB.a : F.a) > 104 || (g_arrow && Y_(g_a) > 150 && absf(g_x - (hero_on ? HB.x : F.x)) < 200), y = low ? 44 + 18 * (G.ch == 2 || G.ch == 4 || G.ch == CITY || G.ch == BELL || G.ch == OTHR) : 212 - n * 18; char b[40]; rbox(4, y - 19, 232, n * 18 + 22, PAP, .95f); snprintf(b, 40, "%s", SECRET[sec_id][0]); text(0, 12, y - 21, b, C(0xb03024), 1, 0); { int k, c = 0; for (k = 0; k < NSEC; k++) c += G.sec >> k & 1; snprintf(b, 40, "%d of 30", c); text(2, 228 - tw(2, b, 0), y - 18, b, TX2, 1, 0); } wrap(0, SECRET[sec_id][1], 12, y - 3, 216, 18, TXT, 1, 1); } }
/* ---- wind you can see ---- */
static void streaks(float k, float sp, int seed) { int i; if (k <= 0) return; for (i = 0; i < 26; i++) { float s = sp * (.7f + .6f * rnd(i, seed)), x = rnd(i, seed + 1) * 300 + rt * s, y = 24 + rnd(i, seed + 2) * 190; x = x - fli(x / 300) * 300 - 30; if (sp < 0) { } cap(x, y, .5f, x + (sp > 0 ? -1 : 1) * (16 + 26 * rnd(i, seed + 3)), y + 1, .2f, WHT, .5f * k); } }
static void snowfall(float k, float wx) { int i; for (i = 0; i < 110; i++) { float z = .4f + .6f * rnd(i, 51), x = rnd(i, 52) * 260 + rt * (wx * z) + 9 * sn(rt + i) - cam.x * z * .6f, y = rnd(i, 53) * 250 + rt * (26 + 30 * z); x -= fli(x / 260) * 260; y -= fli(y / 250) * 250; disc(x - 10, y - 5, .6f + z, WHT, k * (.4f + .6f * z)); } }
static void rain(float k, float wx) { int i; for (i = 0; i < 90; i++) { float z = .5f + .5f * rnd(i, 55), x = rnd(i, 56) * 300 - rt * (wx * z), y = rnd(i, 57) * 260 + rt * 420 * z; x -= fli(x / 300) * 300; y -= fli(y / 260) * 260; line(x - 20, y - 10, x - 20 - wx * .03f, y + 2 + 9 * z, .9f, C(0xb8bcd8), k * .5f * z); } }
/* ---- everything of one evening ---- */
static struct { float t, warm, food[6], rev[9], w, pt, fx, fa, ft, fvx, tired, boat, bv, tilt, wave, strikeT, gust, scr, d; int st, done, k, inside, hits, dodge, wasl, phase, n, seg, f, dot, huddle, sub, warned; } Q;
static int chdone; static void chapter_end(void); static void save_state(void);
static const struct { float x, a; int n, kind; const char *go, *act; } GRP[9] = { { 300, 82, 60, 0, "Friends sit on the mast", "call them" }, { 560, 97, 60, 0, "Friends sit on the wire", "call them" }, { 800, 128, 60, 0, "Friends on the big wheel", "call them" }, { 1130, 52, 60, 1, "Friends in the warehouse", "call them" }, { 1420, 92, 80, 2, "A very long wire", "hold: be wide, reach all" }, { 1690, 150, 60, 0, "Friends on the crane", "call them" }, { 1950, 140, 60, 0, "Friends on the church", "call them" }, { 2170, 20, 50, 0, "Friends on the rocks", "call them" }, { 2400, 46, 50, 0, "Friends on the ferry", "call them" } };
static float ferry_x(void) { float a = Q.t * .16f; return 2420 + 90 * sn(a); }
#define GX_(i) ((i) == 8 ? ferry_x() : GRP[i].x)
static const float MILL[8][3] = { { 300, 92, 56 }, { 560, 146, 60 }, { 830, 84, 52 }, { 1090, 150, 64 }, { 1350, 96, 60 }, { 1610, 142, 58 }, { 2240, 88, 56 }, { 2480, 146, 60 } }; static const float FBOAT[3] = { 690, 1220, 2100 };
static const float FIELD[4] = { 330, 720, 1120, 1520 };
static const struct { int k; float x; } SNW[9] = { { 0, 260 }, { 0, 560 }, { 1, 730 }, { 0, 900 }, { 0, 1230 }, { 1, 1420 }, { 2, 1610 }, { 0, 1900 }, { 3, 2110 } };      /* 0 tree, 1 cold friends, 2 the falcon, 3 chimney */
static const short FIG[4][15][2] = { { { -66, 0 }, { -38, 27 }, { 4, 33 }, { 38, 12 }, { 70, 36 }, { 62, 0 }, { 70, -36 }, { 38, -12 }, { 4, -33 }, { -38, -27 }, { -66, 0 } }, { { -66, -12 }, { -40, -40 }, { 40, -40 }, { 66, -12 }, { 2, -12 }, { 2, 56 }, { 50, 2 }, { 2, 2 }, { 2, -12 }, { -66, -12 } }, { { 0, -46 }, { -40, -4 }, { -60, 24 }, { -46, 48 }, { -20, 48 }, { 0, 24 }, { 20, 48 }, { 46, 48 }, { 60, 24 }, { 40, -4 }, { 0, -46 } }, { { -84, 10 }, { -52, 40 }, { -14, 12 }, { 0, 20 }, { 14, 12 }, { 52, 40 }, { 84, 10 }, { 48, 16 }, { 14, -14 }, { 0, -36 }, { -14, -14 }, { -48, 16 }, { -84, 10 } } }; static const int FIGN[4] = { 11, 10, 11, 13 };
static const char *const FIGT[4] = { "Draw a fish for Ona", "Draw a boat for Ona", "Draw a heart for Ona", "Draw a bird for Ona" };
static const float ROOFX = 300, FIGA = 138; static float fpx[80][2]; static int fpn;
#define NLAMP 7
static const struct { float x, a; int k; float sx, sa; } LAMP[NLAMP] = { { 330, 104, 0, 356, 74 }, { 780, 128, 1, 640, 66 }, { 1200, 112, 2, 1110, 64 }, { 1640, 146, 1, 1490, 62 }, { 2090, 164, 0, 2120, 132 }, { 2530, 120, 2, 2440, 72 }, { 2960, 150, 3, 2960, 150 } };       /* 0 a lever to sit on, 1 a cloth to carry, 2 a cable to sit on */
#define BELX 420.f
#define BELA 152.f
#define BELL_L 46.f
static int popc(int v) { int n = 0; while (v) { n += v & 1; v >>= 1; } return n; }
static int base_count(int ch, int cp)
{
    int n = CHP[ch].n0, i; if (ch == 0) for (i = 0; i < 9; i++) if (cp >> i & 1) n += GRP[i].n; if (ch == 1) n += 50 * popc(cp & 7); if (ch == 4) { if (cp > 2) n += 30; if (cp > 5) n += 30; } if (ch == 5 && cp & 1) n += 100; return n;
}
static float cp_x(int ch, int cp)
{
    if (ch == 0) { int i; for (i = 0; i < 9; i++) if (!(cp >> i & 1)) return i ? GRP[i - 1].x + 40 : 120; return 2100; }
    if (ch == 1) { int z = cp >> 3; return z ? MILL[z - 1][0] + 110 : 90; }
    if (ch == 2) return cp >= 4 ? 1400 : FIELD[cp] - 210; if (ch == 3) return ROOFX; if (ch == 4) return cp ? SNW[cp - 1].x + 60 : 90; if (ch == 5) return 100 + 130 * (cp >> 1); if (ch == CITY) return cp ? LAMP[cp - 1].x + 30 : 90; if (ch == BELL) return cp > 5 ? 1000 : 300; return 100;
}
static void settle(int k, float x, float a);
static void chapter_start(int ch, int cp)
{
    int i; settle(0, 0, 0); memset(&Q, 0, sizeof Q); keep_ch = -1; G.ch = ch; G.cp = cp; mode = M_PLAY; mt = 0; fade = 1; chdone = 0; say_stop(); help_on = 0; hero_on = 0; no_ = 0; sec_show = 0; hushed = 0; for (i = 0; i < NSEC; i++) secT[i] = 0; for (i = 0; i < 3; i++) ping[i].r = 0; callT = 9; spdk = 1; P_ = PAL[CHP[ch].pal]; birdc = P_.ink; ground = ch == 2 || ch == 3 || ch == 4 || ch == CITY ? LAND : SEA; smin_ = 20; amin_ = 16; amax_ = 206; nb = base_count(ch, cp); cntS = nb; Q.warm = 1; Q.st = cp;
    smax_ = (float[NCH]){ 2560, 2740, 1800, 420, 2200, 2050, 1e9f, 1700, 3200, 1800, 640 }[ch]; flock_at(cp_x(ch, cp), ch == 3 ? 100 : 110); if (ch == 1 && cp >> 3) { float *m = (float *)MILL[(cp >> 3) - 1]; F.a = m[1] < 120 ? 180 : 50; flock_at(F.x, F.a); } cam.x = cam.tx = F.x + 20; cam.a = cam.ta = 90; cam.z = cam.tz = 1; song(CHP[ch].song, CHP[ch].bpm, .8f);
    if (ch == 2) { Q.fx = F.x + 60; Q.fa = 190; Q.ft = 0; Q.n = cp; for (i = 0; i < cp && i < 4; i++) Q.food[i] = 1; } if (ch == 5) { Q.boat = cp >> 1 ? 130 * (cp >> 1) + 60 : 170; Q.wave = Q.boat + 420; } if (ch == 3) { smin_ = 190; smax_ = 410; amin_ = 74; } if (ch == 7) { hero_on = 1; nb = 0; HB.x = 60; HB.a = 90; HB.vx = 30; HB.va = 0; HB.s = .9f; HB.f = 1; amax_ = 900; Q.fx = 200; Q.fa = 800; cam.x = cam.tx = 90; } if (ch == 6) { spdk = 1.2f; smin_ = -1e9f; } if (ch == CITY) Q.d = cp / (float)NLAMP; if (ch == OTHR) { others_at(560, 130, 500); smin_ = 60; Q.st = cp; } if (ch == BELL) { smin_ = 190; Q.n = cp > 6 ? 6 : cp; Q.boat = 1400; Q.phase = cp > 5; }
    if (!cp) { if (ch == 0) { say(V_a1); say(V_a2); } else if (ch == 1) say(V_b1); else if (ch == 2) { } else if (ch == 3) say(V_d1); else if (ch == 4) say(V_e1); else if (ch == 5) { say(V_f1); say(V_f2); } else if (ch == 6) say(V_g1); else if (ch == CITY) { say(V_k1); say(V_k2); } else if (ch == OTHR) say(V_n1); else if (ch == BELL) { say(V_m1); say(V_m2); } else say(V_h1); } Q.wasl = 0; G.top = G.top > pos_of(ch) ? G.top : pos_of(ch); if (!replay) save_state();
}
static void set_cp(int cp) { if (cp != G.cp) { G.cp = cp; if (!replay) save_state(); } }
static void card_start(int ch) { keep_ch = -1; no_ = 0; G.ch = ch; G.cp = 0; mode = M_CARD; mt = 0; fade = 1; say_stop(); hero_on = 0; P_ = PAL[9]; birdc = C(0x221c28); nb = ch == 7 ? 1 : CHP[ch].n0 < 300 ? 300 : 700; flock_at(0, 100); cam.x = cam.tx = 0; cam.a = cam.ta = 90; cam.z = cam.tz = 1; ground = SEA; hushed = 0; song(0, 60, 0); if (!replay) save_state(); }
static void join(float x, float a, int n, float sx, float sa) { int i; for (i = 0; i < n; i++) flock_add(x, a, sx, sa); snd_join(); }
#define NEAR(x_, a_, r_) ((F.x - (x_)) * (F.x - (x_)) + (F.a - (a_)) * (F.a - (a_)) < (r_) * (r_))
/* the flock takes the shape of a place: 1 on the ground, 2 in a tree, 3 a sail, 4 on a cable, 5 on a roof, 6 a cloth */
static int shape_; static void settle(int k, float x, float a)
{
    int i; if (!k) { if (shape_) { release_all(); perched = 0; } shape_ = 0; return; } perched = k == 1 || k == 2 || k == 4 || k == 5 || k == 7; for (i = 0; i < nb; i++) if (stt[i] == ST_FLOCK || stt[i] == ST_HOLD) { float u = rnd(i, 301), v = rnd(i, 302), w; if (stt[i] == ST_FLOCK && rnd(i, 303) > .06f + .94f * .12f && shape_ == k && rnd(i, (int)(rt * 30)) > .12f) continue; if (stt[i] == ST_HOLD && shape_ == k && k != 3 && k != 4 && k != 6) { if (rnd(i, (int)(rt * 4)) > .992f) tx[i] += (u - .5f) * 6; continue; } stt[i] = ST_HOLD;
        switch (k) { case 1: tx[i] = x + (u - .5f) * (150 + 40 * v); ta_[i] = 1 + 17 * v * v; break; case 2: w = sqrtf(v) * 33; tx[i] = x + w * sn(u * 6.283f); ta_[i] = 46 + w * .8f * cs(u * 6.283f); break; case 3: tx[i] = x + 3 + u * sn(v * 3.0f + .1f) * 40; ta_[i] = a + 12 + v * 98; break; case 4: { float q = (u - .5f) * 2; tx[i] = x + q * 62; ta_[i] = a + 12 * q * q + v * 5; } break; case 5: tx[i] = x + (u - .5f) * 60; ta_[i] = a - absf(u - .5f) * 46 + 5 * v; break; case 7: w = 15 + 11 * v; tx[i] = x + 22 + w * sn(u * 6.283f); ta_[i] = 58 + w * 1.25f * cs(u * 6.283f); break; default: w = sqrtf(v) * 25; tx[i] = x + w * sn(u * 6.283f); ta_[i] = a + w * cs(u * 6.283f); } }
    shape_ = k;
}
/* 1: wake the others */
static void step0(float dt, int wantx)
{
    int i, b = -1; Q.t += dt; float bd = 1e9f; for (i = 0; i < 9; i++) if (!(G.cp >> i & 1)) { float d = absf(GX_(i) - F.x) + (GX_(i) < F.x ? 60 : 0); if (d < bd) { bd = d; b = i; } }
    /* the warehouse: solid, with one small window in the left wall */
    { int in = F.x > 1046 && F.x < 1214 && F.a < 104; if (Q.inside) { if (F.x < 1046) Q.inside = 0; else { F.tight = maxf(F.tight, .85f); if (F.x > 1180) F.x = 1180; F.a = clf(F.a, 36, 66); } } else if (in) { if (F.x < 1080 && F.tight > .55f && F.a > 30 && F.a < 74) Q.inside = 1; else if (F.a > 88) { F.a = 104; F.va = maxf(0, F.va); } else if (F.x < 1130) { F.x = 1046; F.vx = minf(0, F.vx); } else { F.x = 1214; F.vx = maxf(0, F.vx); } } }
    if (b < 0) { chdone = 1; return; }
    { float gx = GX_(b), ga = GRP[b].a; int k = GRP[b].kind, nr = NEAR(gx, ga + (k ? 0 : 6), k == 2 ? 60 : 66); tell(GRP[b].go, "Fly to the red ring", -1, 0, k == 1 ? "The window of the warehouse is small. Hold A: we fly close together. Then fly in through the window on the left and press X." : k == 2 ? "They sit too far apart to hear one call. Fly to the middle of the wire and hold B. Then we are wide, and everybody feels our wind." : "Friends sleep here. Fly close with the arrows. Then press X to call them. They wake up and fly with us.");
      if (Q.inside && k != 1) { go_to(1020, 52); g_act = "Out through the window"; if (F.x < 1060) g_btn = B_A, g_hold = 1; return; }
      if (k == 1) { if (!Q.inside) { if (F.x > 1046) go_to(F.a < 112 ? F.x : 1000, 130); else if (F.x < 1000 || absf(F.a - 52) > 10) { go_to(1014, 52); } else { go_to(1090, 52); } if (F.x > 930 && F.x < 1050) { g_btn = B_A; g_hold = 1; g_act = "hold: small. Fly in"; } } else { go_to(1120, 52); if (F.x > 1085) { g_arrow = 0; g_act = GRP[b].act; g_btn = B_X; } } }
      else if ((F.x < 1216 && F.x > 950 && gx > 1216 && F.a < 112) || (F.x > 1044 && F.x < 1320 && gx < 1046 && F.a < 112)) { g_act = "Fly over the warehouse"; go_to(F.x, 134); }
      else if (nr) { if (k == 0) { g_btn = B_X; g_act = GRP[b].act; go_to(gx, ga); g_tol = 40; } else { g_btn = B_B; g_hold = 1; g_act = GRP[b].act; go_to(gx, ga); g_tol = 30; } } else go_to(gx, ga);
    }
    for (i = 0; i < 9; i++) if (!(G.cp >> i & 1)) { int k = GRP[i].kind, ok = 0; if (k == 0) ok = wantx && NEAR(GX_(i), GRP[i].a + 6, 74); else if (k == 1) ok = wantx && Q.inside; else { if (NEAR(GX_(i), GRP[i].a, 74) && F.wide > .6f) { Q.w += dt; if (Q.w > 1.5f) ok = 1; } } if (ok) { join(GX_(i), GRP[i].a, GRP[i].n, k == 2 ? 75 : 24, 8); set_cp(G.cp | 1 << i); } }
}
static float mill_ang(int i) { return rt * (.75f + .1f * (i % 3)) * (i & 1 ? -1 : 1) + i; }
/* 2: the fog gives an echo */
static void step1(float dt, int wantx)
{
    int i, m = 8, b = -1; static float pr[3]; (void)wantx;
    for (i = 0; i < 8; i++) { int k; float dx = MILL[i][0] - F.x; Q.rev[i] -= dt / 8; if (Q.rev[i] < 0) Q.rev[i] = 0; for (k = 0; k < 3; k++) if (ping[k].r > 0) { float d = sqrtf((MILL[i][0] - ping[k].x) * (MILL[i][0] - ping[k].x) + (MILL[i][1] - ping[k].a) * (MILL[i][1] - ping[k].a)); if (d < ping[k].r && d > ping[k].r - 30 && Q.rev[i] < .9f) { if (Q.rev[i] < .5f) snd_echo(i); Q.rev[i] = 1; } }
        if (absf(dx) < MILL[i][2] + 30) { float r = MILL[i][2] - 2, da = F.a - MILL[i][1], d = sqrtf(dx * dx + da * da), up = MILL[i][1] < 120; int q; for (q = 0; q < 3; q++) { float an = mill_ang(i) + q * 2.0944f, x1 = MILL[i][0] + r * .62f * sn(an), y1 = MILL[i][1] + r * .62f * cs(an); if (d < r + 20) scatter(x1, y1, 17, 150, 1.6f); } if (d < r + 4) { F.va += (up ? 340 : -340) * dt; if (Q.pt <= 0) { snd_bump(); Q.pt = 1; } } } }
    Q.pt -= dt; (void)pr; for (i = 7; i >= 0; i--) if (MILL[i][0] + MILL[i][2] + 18 > F.x) m = i; for (i = 0; i < 3; i++) if (!(G.cp >> i & 1) && FBOAT[i] < (m < 8 ? MILL[m][0] : 1e9f) ) { b = i; break; }
    if (!Q.warned && m < 8 && F.x > 130) { Q.warned = 1; say(V_b2); }
    /* the ship */
    if (F.x > 1700 && !Q.phase) { Q.phase = 1; Q.fx = F.x + 330; snd_horn(); } if (Q.phase == 1) { Q.fx -= 46 * dt; if (F.x > Q.fx - 26 && F.x < Q.fx + 430 && F.a < 160) { F.va += 420 * dt; F.a += 60 * dt; if (Q.pt <= 0) { snd_bump(); Q.pt = 1; } } if (Q.fx + 440 < F.x - 140) Q.phase = 2; }
    { int inship = Q.phase == 1 && F.x > Q.fx - 190 && F.x < Q.fx + 440; for (i = 0; i < 3; i++) if (!(G.cp >> i & 1) && callT < .05f && NEAR(FBOAT[i], 26, 86) && !(inship && i == 2)) { join(FBOAT[i], 24, 50, 16, 6); set_cp(G.cp | 1 << i); }
      if (m >= 8 && b < 0) { if (F.x > 2600) { chdone = 1; return; } tell("Fly out of the fog", "Fly to the light", -1, 0, "The fog is thin here. Fly to the right."); go_to(2680, 110); return; }
      if (inship) { tell("A ship! Fly up!", "Up, over the ship", -1, 0, "A very big ship comes out of the fog. Fly high and go over it."); go_to(F.x + 60, 190); return; }
      if (b >= 0 && F.x > FBOAT[b] - 200) { tell("Friends on a little boat", "Fly down to the lamp", -1, 0, "Some friends are lost in the fog. They sit on a small boat with a lamp. Fly close and press X."); go_to(FBOAT[b], 36); if (NEAR(FBOAT[b], 30, 70)) { g_btn = B_X; g_act = "call them"; g_tol = 50; } return; }
      if (m < 8) { float up = MILL[m][1] < 120, ya = up ? minf(200, MILL[m][1] + MILL[m][2] + 34) : maxf(26, MILL[m][1] - MILL[m][2] - 32), dx = MILL[m][0] - F.x; tell("Pass the hidden windmills", up ? "Fly over the windmill" : "Fly under the windmill", -1, 0, "You can not see the windmills in the fog. Press X to call: the echo shows them for a moment. Then fly over or under the red circle."); if (dx < 250 && Q.rev[m] < .25f && dx > -30) { g_btn = B_X; g_act = "call, and see the echo"; g_arrow = 0; if (callT < 1.2f) g_btn = -1, g_act = "Listen..."; if (dx < 120) go_to(F.x, ya); } else { if (dx > MILL[m][2] + 30 && absf(F.a - ya) > 16 && dx < MILL[m][2] + 80) go_to(F.x, ya); else go_to(dx > 0 ? MILL[m][0] : MILL[m][0] + MILL[m][2] + 40, ya); } if (F.x > MILL[m][0] - 10) { } }
      for (i = 7; i >= 0; i--) if (F.x > MILL[i][0] + MILL[i][2] + 20) { if (i + 1 > G.cp >> 3) set_cp((G.cp & 7) | (i + 1) << 3); break; } }
}
/* 3: she */
static void falcon_ai(float dt, float period, int on)
{
    float dx, da; Q.ft += dt; switch (Q.seg) {
    case 0: { float a = rt * .8f; dx = F.x + 92 * cs(a) - Q.fx; da = 176 + 16 * sn(a * 1.3f) - Q.fa; Q.fx += dx * minf(1, dt * 1.6f); Q.fa += da * minf(1, dt * 1.6f); Q.fvx = -sn(a); if (on && Q.ft > period) { Q.seg = 1; Q.ft = 0; snd_scream(); } } break;
    case 1: Q.fa += (196 - Q.fa) * dt * 2; if (Q.ft > 1.75f) { Q.seg = 2; Q.ft = 0; snd_dive(); Q.d = 0; } break;
    case 2: { float k = dt / maxf(.02f, .5f - Q.ft), x0 = F.x, a0 = F.a; k = minf(1, k); Q.fvx = x0 > Q.fx ? 1 : -1; Q.fx += (x0 - Q.fx) * k; Q.fa += (a0 - Q.fa) * k; if (Q.ft > .5f) { Q.seg = 3; Q.ft = 0; if (F.tight > .6f) { Q.dodge++; Q.hits = 0; scatter(F.x, F.a, 11, 90, .5f); snd_miss(); } else { Q.hits = 1; settle(0, 0, 0); scatter(F.x, F.a, F.R * .9f, 210, 2.2f); snd_bump(); } } } break;
    default: Q.fx += Q.fvx * 190 * dt; Q.fa += (Q.ft < .5f ? -60 : 130) * dt; if (Q.fa < 20) Q.fa = 20; if (Q.ft > 1.7f) { Q.seg = 0; Q.ft = 0; } }
}
static void step2(float dt)
{
    int i, f = 4; for (i = 3; i >= 0; i--) if (Q.food[i] < 1) f = i; if (mt > 2.2f && !Q.warned) { Q.warned = 1; say(V_c1); say(V_c2); }
    if (Q.phase == 0) { int eat = 0;
        falcon_ai(dt, 6.6f - .55f * Q.dodge, mt > 9); for (i = 0; i < 4; i++) if (Q.food[i] < 1 && absf(F.x - FIELD[i]) < 70 && F.a < 62 && F.wide > .5f) { eat = i + 1; Q.food[i] += dt / 7.5f; if (((int)(rt * 9)) % 2 == 0 && rnd((int)(rt * 30), 4) > .6f) snd_peck(); if (Q.food[i] >= 1) { Q.food[i] = 1; chime_ok(); set_cp(i + 1); } }
        settle(eat ? 1 : 0, eat ? FIELD[eat - 1] : 0, 0);
        if (f == 4 && Q.dodge >= 5) { settle(0, 0, 0); Q.phase = 1; Q.seg = 3; Q.ft = 0; say_stop(); }
        if (f < 4) { tell("Eat on the fields", "Fly to the field", -1, 0, "We are hungry. Fly low over the field and hold B: everybody lands and eats. When the falcon screams, hold A: be a ball. Then she can not choose one of us."); go_to(FIELD[f], 42); if (absf(F.x - FIELD[f]) < 56 && F.a < 58) { g_btn = B_B; g_hold = 1; g_act = "hold: land and eat"; g_tol = 30; } } else { tell("She is still hunting", "Wait for her scream", -1, 0, "She must learn that she can not catch us. When she screams and dives, hold A."); }
        if (Q.seg == 1 || (Q.seg == 2)) { g_goal = "She dives!"; g_btn = B_A; g_hold = 1; g_act = "hold: be a ball!"; g_arrow = 0; }
    } else if (Q.phase == 1) {
        float d, px_ = 1660; Q.ft += dt; Q.fvx = 1; Q.fx += (clf(px_ - Q.fx, -60, 60)) * dt * 1.1f; Q.fa += (118 - Q.fa) * dt; if (Q.fx < F.x - 260) Q.fx = F.x - 260; d = NEAR(Q.fx, Q.fa, 48); if (d && F.wide > .55f) { Q.w += dt; if (rnd((int)(rt * 30), 6) > .7f) snd_chirp(.5f); } else Q.w = maxf(0, Q.w - dt * .3f); tell("Now we hunt her!", "Fly to the falcon", -1, 0, "She is tired. Fly to her and hold B: a thousand small birds around one big one. She will not like it."); go_to(Q.fx, Q.fa); if (d) { g_btn = B_B; g_hold = 1; g_act = "hold: be all around her"; g_tol = 14; } if (Q.w > 3.2f) { chdone = 1; } }
}
/* 4: we draw */
static void fig_pt(int f, int i, float *x, float *a) { *x = ROOFX + FIG[f][i][0]; *a = FIGA + FIG[f][i][1]; }
static void step3(float dt, int wantx)
{
    float x, a; int i; spdk = .92f; if (Q.st < 4) {
        int f = Q.st, n = FIGN[f]; if (Q.pt > 0) { Q.pt -= dt; tell(f == 0 ? "We are a fish!" : f == 1 ? "We are a boat!" : f == 2 ? "We are a heart!" : "She draws... us!", "Look!", -1, 0, "Ona can read us."); if (Q.pt <= 0) { release_all(); Q.dot = 0; Q.st++; set_cp(Q.st); hushed = 0; } return; }
        fig_pt(f, Q.dot, &x, &a); tell(FIGT[f], Q.dot ? "Fly from dot to dot" : "Fly to the first dot", -1, 0, "We are the pen. Fly to the red dot, then to the next one. Some of us stay behind in the air and make the line."); go_to(x, a); g_tol = 3;
        if (NEAR(x, a, 13)) { if (Q.dot) { int m = (nb - 40) / (n - 1), j = Q.dot - 1; float x0, a0; fig_pt(f, j, &x0, &a0); for (i = 0; i < m; i++) { int b = j * m + i; float t = (i + .5f) / m; tx[b] = mixf(x0, x, t) + (rnd(b, 3) - .5f) * 4.5f; ta_[b] = mixf(a0, a, t) + (rnd(b, 4) - .5f) * 4.5f; stt[b] = ST_HOLD; } } snd_dot(Q.dot); Q.dot++; if (Q.dot >= n) { for (i = (n - 1) * ((nb - 40) / (n - 1)); i < nb; i++) { int q = hsh(i, 6) % (n - 1); float t = rnd(i, 7), x0, a0, x1, a1; fig_pt(f, q, &x0, &a0); fig_pt(f, q + 1, &x1, &a1); tx[i] = mixf(x0, x1, t); ta_[i] = mixf(a0, a1, t); stt[i] = ST_HOLD; } Q.pt = 4.6f; chime_ok(); if (f == 0) say(V_d2); } }
    } else {                                                          /* her paper is empty: our turn */
        tell("Our turn: draw anything!", "Fly and draw. X: ready", B_X, 0, "Ona gives us an empty page. Fly around: the birds stay in the air and make your line. Press X when your picture is ready."); if (Q.pt > 0) { Q.pt -= dt; tell("Ona copies our picture", "Look!", -1, 0, "She draws what you drew."); if (Q.pt <= 0) { release_all(); chdone = 1; } return; }
        Q.w += dt; { int used = fpn * 10; if (Q.w > 1.2f && fpn < 72 && (fpn == 0 || absf(F.x - fpx[fpn - 1][0]) + absf(F.a - fpx[fpn - 1][1]) > 9)) { for (i = 0; i < 10 && used + i < nb - 20; i++) { float t = (i + .5f) / 10; int b = used + i; tx[b] = fpn ? mixf(fpx[fpn - 1][0], F.x, t) : F.x; ta_[b] = fpn ? mixf(fpx[fpn - 1][1], F.a, t) : F.a; tx[b] += (rnd(b, 3) - .5f) * 4; ta_[b] += (rnd(b, 4) - .5f) * 4; stt[b] = ST_HOLD; } fpx[fpn][0] = F.x; fpx[fpn][1] = F.a; fpn++; if (fpn % 3 == 0) snd_dot(fpn / 3); } }
        if (fpn < 9 && Q.pt <= 0) { g_act = "Fly around: you draw"; g_btn = -1; go_to(ROOFX + 66 * cs(fpn * .75f + 2), FIGA + 44 * sn(fpn * .75f + 2)); wantx = 0; }
        if (wantx && Q.w > 1.5f) { Q.pt = 3.5f; chime_ok(); } }
}
/* 5: warm and hungry */
static void step4(float dt)
{
    int k = Q.st, i, tr = -1; float gustk; if (k > 8) { chdone = 1; return; } Q.gust += dt; gustk = sst(7, 7.6f, Q.gust) * (1 - sst(9.4f, 10, Q.gust)); if (Q.gust > 10) Q.gust = 0; Q.strikeT = gustk; if (gustk > .1f) F.x -= 34 * gustk * (1 - .8f * F.tight) * dt;
    if (Q.huddle) { F.tight = 1; F.wide = 0; Q.warm += dt * .22f; if (Q.warm > .6f) Q.huddle = 0; } else { Q.warm += dt * (F.tight > .5f ? .15f : F.wide > .5f ? -.050f - .05f * gustk : -.024f - .03f * gustk); if (Q.warm > 1) Q.warm = 1; if (Q.warm <= 0) { Q.warm = 0; Q.huddle = 1; snd_cold(); } }
    for (i = 0; i < 9; i++) if (SNW[i].k == 0) tr = i; (void)tr;
    { float x = SNW[k].x; int nr = absf(F.x - x) < 46 && F.a < 90, kd = SNW[k].k; static const char *const GO[4] = { "Find red berries", "Cold friends in the snow", "The falcon. She is cold", "Sleep at the chimney" }; static const char *const AC[4] = { "hold: everybody eats", "hold: keep them warm", "hold: keep her warm?", "hold: sleep close" }; tell(GO[kd], "Fly to the red ring", -1, 0, kd == 0 ? "The snow hides the food, but this tree has berries. Fly to the tree and hold B: be wide, then everybody can eat. Wide is cold! Hold A to get warm again." : kd == 1 ? "These friends are too cold to fly. Go to them and hold A. Close together is warm." : kd == 2 ? "The falcon sits in the tree with ice on her wings. She can not hunt tonight. You can keep her warm: hold A beside her." : "A warm chimney. Fly to it and hold A. Tomorrow we fly on."); go_to(x, kd == 3 ? 92 : kd == 1 ? 34 : 56); if (kd == 3) nr = absf(F.x - x) < 40 && F.a < 118;
      if (Q.warm < .3f) Q.sub = 1; if (Q.warm > .78f) Q.sub = 0; if (nr) { g_btn = kd == 0 ? B_B : B_A; g_hold = 1; g_act = AC[kd]; g_tol = 24; } if (Q.sub || Q.huddle) { g_goal = "We are cold!"; g_btn = B_A; g_hold = 1; g_act = Q.huddle ? "Close together. Wait" : "hold: get warm"; g_arrow = 0; }
      if (kd == 2 && absf(F.x - x) < 150 && !Q.warned) { Q.warned = 1; say(V_e2); }
      { int sit = nr && ((kd == 0 && F.wide > .5f) || ((kd == 3 || kd == 2) && F.tight > .6f)); settle(sit ? (kd == 3 ? 5 : kd == 2 ? 7 : 2) : 0, x, 74); }
      if (nr && (kd == 0 ? F.wide > .5f : F.tight > .6f)) { Q.w += dt / (kd == 0 ? 6.5f : kd == 2 ? 6.5f : 5.f); if (kd == 0) { if (rnd((int)(rt * 30), 4) > .75f) snd_peck(); } if (Q.w >= 1) { Q.w = 0; chime_ok(); if (kd == 1) join(x, 12, 30, 22, 4); if (kd == 2) snd_soft(); Q.st++; if (Q.st < 9) set_cp(Q.st); else chdone = 1; } } }
}
/* 6: we are the sail */
static void step5(float dt)
{
    float behind = Q.boat - 46, wx = Q.wave - Q.boat, pull; int atb; Q.wave -= 64 * dt; if (Q.wave < Q.boat - 190) Q.wave = Q.boat + 430 + 120 * rnd((int)Q.boat, 5);
    pull = F.wide > .45f && F.x < Q.boat - 4 && F.x > Q.boat - 110 && F.a < 104 ? 1 : 0; Q.bv += ((pull ? 40 : 3) - Q.bv) * dt * 1.1f; atb = absf(F.x - Q.boat - 10) < 36 && F.a < 62 && F.tight > .5f; if (wx > -8 && wx < 26) { float up = 1; if (!atb && !Q.hits) { Q.hits = 1; Q.bv = -95; snd_splash(1); } if (atb && !Q.hits) { Q.hits = 2; snd_splash(.4f); chime_ok(); } (void)up; } if (wx < -40) Q.hits = 0;
    if (pull) { float y = 0; if (absf(wx) < 50) y = 30 * (1 - wx * wx / 2500); settle(3, Q.boat, y); } else settle(0, 0, 0);
    if (Q.hits == 1 && Q.bv < 0) Q.bv += 60 * dt; Q.boat += Q.bv * dt; if (Q.boat < 150) Q.boat = 150; Q.tilt += (((wx < 70 && wx > -10) ? (atb ? -.05f : -.5f) : (wx <= -10 && wx > -70) ? .22f : .05f * sn(rt * 1.6f)) - Q.tilt) * dt * 4;
    if (!(G.cp & 1) && callT < .05f && NEAR(980, 24, 84)) { join(980, 22, 100, 20, 6); set_cp(G.cp | 1); }
    { int s = (int)((Q.boat - 60) / 130); if (s > G.cp >> 1 && s < 14) set_cp((G.cp & 1) | s << 1); }
    if (Q.boat > 1850) { chdone = 1; return; }
    if ((G.cp & 1) || Q.boat < 885) F.x = clf(F.x, Q.boat - 122, Q.boat + 136); else F.x = clf(F.x, 830, 1085);
    if (!(G.cp & 1) && Q.boat > 890) { tell("Friends on the buoy", "Fly to the buoy", -1, 0, "A hundred friends sit on a buoy. Fly there and press X. The boat waits."); go_to(980, 40); if (NEAR(980, 30, 72)) { g_btn = B_X; g_act = "call them"; g_tol = 50; } Q.boat = minf(Q.boat, 940); return; }
    if (wx < 155 && wx > -12) { tell("A big wave!", "hold: sit on the boat", B_A, 1, "A big wave comes. Fly to the boat and hold A: we are heavy together, and the boat does not turn over."); go_to(Q.boat + 10, 40); g_tol = 8; }
    else { tell("Bring Ona to the harbour", "Fly behind the boat", -1, 0, "Ona has no sail. Fly to the left of her boat and hold B: we are wide, the wind pushes us, and we push the boat."); go_to(behind, 62); g_tol = 12; if (absf(F.x - behind) < 40 && absf(F.a - 62) < 36) { g_btn = B_B; g_hold = 1; g_act = "hold: be the sail"; } }
}
/* 7: the storm.  relative places: Q.scr is how far the storm has carried us */
static void lose(int n) { int i; for (i = 0; i < n && i < nb; i++) { int b = nb - 1 - i; if (b > 0) { stt[b] = ST_GONE; tmr[b] = 1.6f + lagb[b]; } } }
static void step6(float dt)
{
    static const float EV[10][3] = { { 8, 0, 0 }, { 14, 1, -46 }, { 20, 0, 0 }, { 26, 1, 40 }, { 32, 1, -30 }, { 38, 0, 0 }, { 44, 1, 50 }, { 50, 1, -50 }, { 55, 1, 46 }, { 60, 0, 0 } }; float t = Q.t; int e; Q.t += dt; Q.scr += 62 * dt; F.x += 62 * dt; F.x = clf(F.x, Q.scr + 20, Q.scr + 210); cam.tx = Q.scr + 115; cam.x = cam.tx; e = Q.k; tell("Stay together!", "Fly on", -1, 0, "We are in the storm. When the wind comes, hold A. When a cloud glows, lightning comes there: fly away from it."); go_to(Q.scr + 110, 120); g_arrow = 0;
    if (e < 10) { float w = t - EV[e][0]; if (EV[e][1] < .5f) { Q.gust = sst(0, .8f, w) * (1 - sst(3.2f, 4, w)); if (w > -.1f && w < 3.4f) { g_goal = "The wind tears at us!"; g_btn = B_A; g_hold = 1; g_act = "hold: stay together!"; if (w > .9f && F.tight < .5f) { Q.w += dt; if (Q.w > .35f) { Q.w = 0; lose(4); } } } if (w > 0 && w - dt <= 0) { snd_gust(); if (e == 2) say(V_g2); } if (w > 4) { Q.k++; lose(12); } }
        else { if (w > 0 && w - dt <= 0) { Q.pt = clf(F.x - Q.scr + EV[e][2] * .3f, 50, 180); snd_rumble(); } if (w > 0 && w < 1.9f) { float side = F.x - Q.scr - Q.pt; g_goal = "The cloud glows!"; g_act = "Fly away from the light"; if (absf(side) < 58) go_to(Q.scr + (Q.pt > 115 ? Q.pt - 90 : Q.pt + 90), F.a); Q.strikeT = w / 1.9f; } else Q.strikeT = 0; if (w > 1.9f && w - dt <= 1.9f) { snd_strike(); Q.ft = .5f; if (absf(F.x - Q.scr - Q.pt) < 40) { scatter(F.x, F.a, 60, 230, 2); lose(20); } else lose(8); } if (w > 2.6f) Q.k++; } }
    else if (Q.phase == 0) { Q.gust = minf(1.4f, Q.gust + dt * .7f); g_goal = "Stay together!"; g_btn = B_A; g_hold = 1; g_act = "hold!"; Q.w += dt; if (Q.w > 2) { Q.phase = 1; Q.w = 0; say_stop(); say(V_g3); snd_gust(); } }
    else { static const int N_[5] = { 800, 300, 60, 6, 1 }; static const float TT[5] = { .1f, 1.15f, 2.2f, 3.1f, 4.4f }; g_goal = "Stay together!"; g_act = "hold!"; g_btn = B_A; g_hold = 1; Q.w += dt; if (Q.sub < 5 && Q.w > TT[Q.sub]) { int alive = 0, i; for (i = 0; i < nb; i++) alive += stt[i] != ST_GONE; if (alive > N_[Q.sub]) { int c = alive - N_[Q.sub]; for (i = nb - 1; i > 0 && c > 0; i--) if (stt[i] != ST_GONE) { stt[i] = ST_GONE; tmr[i] = 1.2f + .8f * lagb[i]; c--; } } Q.sub++; snd_gust(); } if (Q.w > 7.5f) chdone = 1; } if (Q.ft > 0) Q.ft -= dt; }
/* 8: one */
static const float PATH[6][2] = { { 560, 130 }, { 740, 240 }, { 640, 370 }, { 800, 500 }, { 930, 610 }, { 1060, 700 } }; static const float GAPX = 1420, GAPA = 720;
static void gap_shape(void)                                         /* the others, in the shape of one bird, with one empty place */
{
    static const short SH[] = { 106, 6, 84, 24, 52, 26, 40, 40, 20, 74, -14, 92, -50, 96, -40, 66, -34, 36, -40, 24, -84, 6, -118, -12, -112, -26, -60, -22, 0, -28, 48, -20, 82, -2 }; int n = 17, i, j, k = 0, c = 0; for (i = 0; i < 40000 && c < nb; i++) { float x = -120 + 230 * rnd(i, 101), y = -32 + 132 * rnd(i, 102); int in = 0; for (j = 0, k = n - 1; j < n; k = j++) { float xi = SH[j * 2], yi = SH[j * 2 + 1], xj = SH[k * 2], yj = SH[k * 2 + 1]; if ((yi > y) != (yj > y) && x < (xj - xi) * (y - yi) / (yj - yi) + xi) in = !in; } if (in && (x - 8) * (x - 8) + (y - 4) * (y - 4) > 17 * 17) { tx[c] = GAPX + x - 8; ta_[c] = GAPA + y - 4; bx[c] = tx[c]; ba[c] = ta_[c]; bvx[c] = bva[c] = 0; stt[c] = ST_HOLD; c++; } }
}
static void step7(float dt, int ix, int ia, int flap)
{
    float v = flap ? 128 : 92, k = minf(1, dt * 2.6f), l = ix && ia ? .72f : 1; if (Q.phase == 1 && Q.w > 0) { ix = ia = 0; } HB.vx += (ix * v * l - HB.vx) * k; HB.va += (ia * v * l * .9f - HB.va) * k; HB.x += HB.vx * dt; HB.a += (HB.va + 4 * sn(rt * 3)) * dt; HB.x = clf(HB.x, 20, 1640); HB.a = clf(HB.a, 18, 860); if (ix) HB.f = ix > 0 ? 1 : -1; HB.ph += dt * (flap || ia > 0 ? 17 : 11); F.x = HB.x; F.a = HB.a;
#define HN(x_, a_, r_) ((HB.x - (x_)) * (HB.x - (x_)) + (HB.a - (a_)) * (HB.a - (a_)) < (r_) * (r_))
    switch (Q.phase) {
    case 0: if (Q.sub < 3) { tell("Call the others", callT < 2.4f ? "Listen..." : "call them", callT < 2.4f ? -1 : B_X, 0, "Press X to call the others, as always. Then listen."); if (callT < .05f && Q.w <= 0) { Q.w = 2.4f; } if (Q.w > 0) { Q.w -= dt; if (Q.w <= 0) { Q.sub++; Q.w = 0; } } break; }
        tell("Nobody answers", "Fly. Look around", -1, 0, "You are alone. You are one bird. Fly to the right and look for something to sit on."); go_to(430, 22); if (HN(430, 20, 26)) { Q.phase = 1; Q.w = .01f; } break;
    case 1: tell("Rest a little", "Breathe", -1, 0, "You sit on an old plank. Catch your breath."); HB.x += (430 - HB.x) * k; HB.a += (17 - HB.a) * k; HB.vx = HB.va = 0; Q.w += dt; Q.fx += (480 - Q.fx) * minf(1, dt * 1.5f); Q.fa += (80 - Q.fa) * minf(1, dt * .9f); if (Q.w < 1) { Q.fx = 700; Q.fa = 300; } if (Q.w > 3 && Q.w - dt <= 3) { say(V_h2); say(V_h3); } if (Q.w > 5 && !sqn) { Q.phase = 2; Q.w = 0; Q.n = 0; } break;
    case 2: { float tx_ = PATH[Q.n][0], ta = PATH[Q.n][1]; if (Q.n == 3 && Q.dot < 2) { Q.fx += (tx_ + 90 - Q.fx) * dt; Q.fa += (ta + 60 - Q.fa) * dt; tell("Where is she?", callT < 2 ? "Listen..." : "call her", callT < 2 ? -1 : B_X, 0, "The cloud is thick. You can not see her. Press X to call, and listen where she answers."); if (callT < .05f && Q.w <= 0) Q.w = 1.1f; if (Q.w > 0) { Q.w -= dt; if (Q.w <= 0) { Q.w = 0; Q.dot++; snd_answer(); ping[pingn].x = Q.fx; ping[pingn].a = Q.fa; ping[pingn].r = 6; pingn = (pingn + 1) % 3; } } break; } Q.fx += clf(tx_ + 30 - Q.fx, -70, 70) * dt * 1.6f; Q.fa += clf(ta + 20 - Q.fa, -60, 60) * dt * 1.6f; tell("Follow the falcon", HB.a < ta - 20 ? "hold: fly faster" : "Fly after her", HB.a < ta - 20 ? B_A : -1, 1, "She does not hunt you. She shows you something. Follow her up, through the clouds. Hold A to fly faster."); go_to(tx_, ta); if (HN(tx_, ta, 46)) { Q.n++; snd_dot(Q.n * 2); if (Q.n > 5) { Q.phase = 3; Q.w = 0; nb = 1000; gap_shape(); cntS = 1; say(V_h4); say(V_h5); } } } break;
    default: Q.w += dt; Q.fx += 20 * dt; Q.fa += 24 * dt; tell("They are all there!", "Fly to your place", -1, 0, "The others made the shape of a bird, with one empty place. It is your place. Fly into it."); go_to(GAPX, GAPA); g_tol = 2; if (HN(GAPX, GAPA, 9)) chdone = 1; }
}
/* 9: the city.  Five great lamps; their beams pull us */
static float lamp_ang(int i) { return rt * (.42f + .05f * i) * (i & 1 ? -1 : 1) + i * 1.3f; }
static void step8(float dt)
{
    int c = G.cp, i, k; float dark = c / (float)NLAMP; Q.t += dt; Q.d += (dark - Q.d) * minf(1, dt * .8f); Q.pt -= dt; Q.w = maxf(0, Q.w); if (c >= NLAMP) { chdone = 1; return; }
    Q.inside = 0; for (i = c; i < NLAMP; i++) { float dx = F.x - LAMP[i].x, da = F.a - LAMP[i].a, d = sqrtf(dx * dx + da * da) + .1f, q = absf(dx * sn(lamp_ang(i)) + da * cs(lamp_ang(i))) / d; if (d < 190 && d > 22 && q > .955f && !shape_ && !(i == c && LAMP[i].k == 3 && d < 60)) { float g = (F.wide > .5f ? 90 : 190) * dt / d; F.vx -= dx * g; F.va -= da * g; Q.inside = 1; } if (d < 20 && LAMP[i].k != 3 && !shape_) { F.vx += dx / d * 500 * dt; F.va += da / d * 500 * dt; if (Q.pt < 0) { snd_bump(); Q.pt = 1.2f; } } }
    k = LAMP[c].k; { float x = LAMP[c].sx, a = LAMP[c].sa; static const char *const GO[4] = { "Turn off the lamp", "Cover the lamp", "Turn off the lamp", "The biggest lamp of all" };
        tell(Q.inside ? "The light pulls us!" : GO[k], "Fly to the red ring", -1, 0, k == 0 ? "This lamp has a lever. Fly to the lever and hold A. We are small birds, but together we are heavy." : k == 1 ? "There is a cloth on the roof. Fly to it and hold B to lift it. Keep B down and carry it to the lamp." : k == 2 ? "The lamp gets its power from a cable. Sit on the cable: hold A. It goes down, and the plug comes out." : "No cloth is big enough for this lamp. But we are. Fly in front of it and hold B.");
        if (k == 1) { if (!Q.k) { Q.fx += (x - Q.fx) * minf(1, dt * 4); Q.fa += (a - Q.fa) * minf(1, dt * 4); go_to(x, a); g_tol = 14; if (NEAR(x, a, 34)) { g_btn = B_B; g_hold = 1; g_act = "hold: lift the cloth"; if (F.wide > .5f && absf(Q.fx - x) < 20) { Q.k = 1; snd_page(); } } } else { Q.fx = F.x; Q.fa = F.a - 12; if (F.wide < .4f) { Q.k = 0; } tell("Cover the lamp", "hold: carry it to the lamp", B_B, 1, "Keep B down. Carry the cloth over the lamp."); go_to(LAMP[c].x, LAMP[c].a + 14); if (NEAR(LAMP[c].x, LAMP[c].a + 10, 30)) { Q.k = 0; goto off; } } return; }
        go_to(x, a); g_tol = 9; if (NEAR(x, a, 34)) { g_btn = B_A; g_hold = 1; g_act = k == 2 ? "hold: sit on the cable" : "hold: sit on the lever"; if (k == 3) { g_btn = B_B; g_act = "hold: we are the cloth!"; } if (k == 3 ? F.wide > .5f : F.tight > .6f) { Q.w += dt; settle(k == 3 ? 6 : k == 2 ? 4 : 0, x, k == 2 ? a - 14 - 20 * cl01(Q.w / 3.4f) : a); } else { Q.w -= dt; settle(0, 0, 0); } if (Q.w > 3.4f) goto off; } else { Q.w -= dt * .5f; settle(0, 0, 0); } Q.fx = LAMP[c + 1 >= NLAMP ? NLAMP - 1 : c + 1].sx; Q.fa = LAMP[c + 1 >= NLAMP ? NLAMP - 1 : c + 1].sa; return; }
off: Q.w = 0; settle(0, 0, 0); snd_off(); set_cp(c + 1); if (c + 1 < NLAMP) { Q.fx = LAMP[c + 1].sx; Q.fa = LAMP[c + 1].sa; }
}
/* 10: the bell is a pendulum; push it when it goes your way */
static void step9(float dt)
{
    smax_ = Q.phase ? 1800 : 590; float bx_ = BELX + BELL_L * sn(Q.tilt), ba_ = BELA - BELL_L * cs(Q.tilt), old = Q.bv, push = 0; int on = absf(F.x - bx_) < 40 && absf(F.a - ba_) < 40 && F.tight > .45f; Q.t += dt; if (on && Q.phase == 0) push = clf(F.vx, -90, 90) * .030f; Q.bv += (-5.2f * sn(Q.tilt) - (.10f + .9f * (absf(Q.tilt) > 1.0f)) * Q.bv + push) * dt; Q.tilt += Q.bv * dt; if (Q.pt > 0) Q.pt -= dt;
    if (old * Q.bv <= 0 && Q.t > .3f) { float h = absf(Q.tilt); if (h > .60f) { snd_bell(1); Q.pt = 1.4f; cam.sh = .2f; if (Q.phase == 0 && ++Q.k % 3 == 0) { Q.n++; set_cp(Q.n); chime_ok(); if (Q.n >= 6) { Q.phase = 1; } } } else if (h > .22f) { snd_bell(.3f); } }
    if (Q.phase == 0) { int r = Q.bv >= 0; tell("Ring the bell!", "Fly to the bell", -1, 0, "The boats can not see the harbour. Hold A to be heavy and push the bell. Push it to the side it is going to. Three loud rings bring one boat home."); go_to(bx_ + (r ? 34 : -34), ba_); g_tol = 3; if (absf(F.x - bx_) < 70 && absf(F.a - ba_) < 50) { g_btn = B_A; g_hold = 1; g_act = r ? "hold, and push right" : "hold, and push left"; } }
    else { int nr = absf(F.x - Q.boat) < 120 && F.a < 120; if (nr && F.wide > .5f && F.x < Q.boat + 16) { Q.boat -= 44 * dt; } tell("One boat is still out there", "Fly to the last boat", -1, 0, "It is Ona's father. He can not hear the bell. Fly to him and hold B: be big, so that he sees us. Then fly slowly to the harbour. He follows us."); if (!nr) go_to(Q.boat, 60); else { g_btn = B_B; g_hold = 1; g_act = "hold: be big. Fly home"; go_to(Q.boat - 64, 72); g_tol = 12; } if (Q.boat < 590) chdone = 1; }
}
/* 11: another flock.  They say a word with their bodies, we say it back: 1 ball, 2 wide, 3 call, 4 up, 5 down */
static const char *const TALK[6] = { "", "12", "213", "4215", "13425", "524131" };
static void snd_talk(int k, float v) { static const int N[6] = { 0, 62, 69, 77, 74, 65 }; LOCKED((bell_raw(mf[N[k]], .15f * v, .9f, 3.98f, .7f), bell_raw(mf[N[k] + 12], .07f * v, .7f, 1.f, .5f))); if (k == 3) snd_chirp(.8f); }
static void step10(float dt, int wantx)
{
    float ox = 560, oa = 126, u; const char *w; int n, k, got = 0; static const char *const AC[6] = { "", "hold: a ball", "hold: wide", "call", "Fly up", "Fly down" }; Q.t += dt; O2.x += (ox + 10 * sn(rt * .7f) - O2.x) * dt * 2;
    if (Q.phase == 0) { O2.tight *= 1 - dt * 3; O2.wide *= 1 - dt * 3; O2.a += (oa + 12 * sn(rt) - O2.a) * dt * 2; tell("Who is that?", "Fly to the other birds", -1, 0, "Another flock is on the lake. Fly to them and say hello."); go_to(400, 120); g_tol = 20; if (absf(F.x - 400) < 60 && !sqn) { Q.phase = 1; Q.w = 0; Q.st = G.cp < 1 ? 1 : G.cp; } return; }
    if (Q.phase == 3) { Q.w += dt; u = rt * 1.5f; O2.x = 480 + 74 * cs(u); O2.a = 128 + 34 * sn(u); tell("They understand us!", "hold: dance together", B_B, 1, "We speak the same language. Fly around with them. Hold B."); O2.wide += (.6f - O2.wide) * dt * 2; F.x += (480 - 74 * cs(u) - F.x) * dt * 2.4f; F.a += (128 - 34 * sn(u) - F.a) * dt * 2.4f; if (Q.w > 7) chdone = 1; return; }
    w = TALK[Q.st]; n = (int)strlen(w);
    if (Q.phase == 1) {                                              /* they speak */
        k = (int)(Q.w / 1.35f); u = Q.w - k * 1.35f; tell("They say something", "Watch them", -1, 0, "The other birds make a word with their bodies. Watch: small ball, wide, a call, up or down. Then we do the same, in the same order."); if (F.x > 440) { F.vx -= 200 * dt; } F.a += (120 - F.a) * dt * .9f; Q.w += dt; if (Q.w - dt < 0) return; if (k >= n) { Q.phase = 2; Q.w = Q.d = 0; Q.k = 0; Q.sub = 0; O2.tight *= .5f; return; } { int m = w[k] - '0', on = u > .2f && u < 1.1f; O2.tight += ((m == 1 && on) - O2.tight) * minf(1, dt * 6); O2.wide += ((m == 2 && on) - O2.wide) * minf(1, dt * 5); O2.a += (oa + (on ? (m == 4) * 50 - (m == 5) * 50 : 0) - O2.a) * minf(1, dt * 5); if (u >= .2f && u - dt < .2f) { snd_talk(m, 1); if (m == 3) { ping[pingn].x = O2.x; ping[pingn].a = O2.a; ping[pingn].r = 6; pingn = (pingn + 1) % 3; } } } return; }
    O2.tight *= 1 - dt * 4; O2.wide *= 1 - dt * 4; O2.a += (oa - O2.a) * dt * 3; Q.w += dt; k = w[Q.k] - '0'; { static char gb[40]; snprintf(gb, 40, "Say it back: %d of %d", Q.k + 1, n); tell(gb, AC[k], k == 1 ? B_A : k == 2 ? B_B : k == 3 ? B_X : -1, k < 3, "Do the same as the other birds, in the same order. Hold A is the ball, hold B is wide, X is the call. Or fly up or down. A mistake is only funny: they say it again."); }
    if (k == 4) go_to(400, 196); else if (k == 5) go_to(400, 44); else if (absf(F.x - 400) > 60) go_to(400, 120); if (Q.sub) { Q.d += dt; g_btn = -1; g_act = "Good!"; g_arrow = 0; if (F.tight < .5f && F.wide < .5f) { if (absf(F.a - 120) > 26 && Q.d < 1.6f) go_to(F.x, 120); else Q.sub = 0; Q.w = 0; } return; }
    got = F.tight > .75f ? 1 : F.wide > .75f ? 2 : wantx ? 3 : F.a > 164 ? 4 : F.a < 76 ? 5 : 0; if (k > 3 && got && got < 3) got = 0; if (k < 4 && got > 3) { got = 0; }
    if (got == k) { snd_talk(k, 1); Q.k++; Q.sub = 1; Q.d = 0; if (Q.k >= n) { chime_ok(); Q.phase = 1; Q.w = -1.4f; if (Q.st == 2 && !Q.warned) { Q.warned = 1; say(V_n2); say(V_n3); Q.w = -7.5f; } Q.st++; if (Q.st > 5) { Q.phase = 3; Q.w = 0; } else set_cp(Q.st); } }
    else if (got && Q.w > .7f) { snd_bump(); Q.phase = 1; Q.w = -1.2f; Q.hits++; }
}
/* ---- one step of the evening ---- */
static int in_dir(int a, int b) { return btn[a] - btn[b]; }
static void play_step(float dt)
{
    int wx = pressed[B_X], ix = in_dir(B_RIGHT, B_LEFT), ia = in_dir(B_UP, B_DOWN), ch = G.ch; if (help_on) { int c = Q.st; (void)c; if (pressed[B_Y] || pressed[B_A] || pressed[B_B] || pressed[B_X]) { help_on = 0; memset(pressed, 0, sizeof pressed); } return; }
    guide_clear(); if (wx && callT > .35f) call(F.x, F.a); else if (wx) wx = 0; pings_step(dt); cam.sh = maxf(0, cam.sh - dt);
    if (ch != 7) { int lk = ch == 3 && Q.pt > 0; if (Q.huddle) ix = ia = 0; flock_steer(dt, lk ? 0 : ix, lk ? 0 : ia, btn[B_A] && !lk, btn[B_B] && !lk); }
    switch (ch) { case 0: step0(dt, wx); break; case 1: step1(dt, wx); break; case 2: step2(dt); break; case 3: step3(dt, wx); break; case 4: step4(dt); break; case 5: step5(dt); break; case 6: step6(dt); break; case CITY: step8(dt); break; case BELL: step9(dt); break; case OTHR: step10(dt, wx); break; default: step7(dt, ix, ia, btn[B_A]); }
    flock_step(dt); secrets_step(ch, F.x, F.a, dt); say_step(dt);
    if (ch == 3) { cam.tx = ROOFX; cam.ta = 117; cam.tz = .96f; } else if (ch == 7) { cam.tx = HB.x + HB.f * 26; cam.ta = HB.a + 6; if (cam.ta < 84) cam.ta = 84; cam.tz = 1; if (Q.phase == 3) { float d = clf((GAPX - HB.x) / 360, 0, 1); cam.tx = mixf(GAPX - 10, HB.x + 60, d); cam.ta = mixf(GAPA + 14, HB.a + 6, d); cam.tz = mixf(.86f, 1, d); } } else if (ch != 6) { cam.tx = F.x + clf(F.vx * .34f, -44, 44); cam.ta = clf(F.a * .55f + 42, 78, 142); cam.tz = 1 - .12f * F.wide + .10f * F.tight; if (ch == 1) cam.tz *= .88f; if (ch == CITY) { cam.tz *= .9f; cam.ta += 8; } if (ch == OTHR && F.x > 300) { cam.tx = 480; cam.ta = 104; cam.tz = .86f; } if (ch == BELL && Q.phase == 0) { cam.tx = BELX + 20; cam.ta = 104; cam.tz = 1; } if (ch == 5) { cam.tx = Q.boat + 10; cam.ta = 80; cam.tz = .95f; if (Q.boat > 885 && !(G.cp & 1)) cam.tx = 960; } } else { cam.ta = 100; cam.a = 100; cam.tz = 1; }
    if (sqn && ch != 7 && ch != 6) cam.ta -= 24;                      /* the words need room: lift the picture */
    cam_step(dt); if (pressed[B_Y]) help_on = 1; if (chdone) { chdone = 0; chapter_end(); }
}
