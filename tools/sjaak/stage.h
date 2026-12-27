/* stage.h - the camera of the old days: it walks away from him until you see the whole room, or creeps up to his eye.  And what happens there:
   a lamp of his own, a note on his nose, a blown fuse, a grudge at the window, a secret. */
enum { S_NONE, S_ROOM, S_LAMP, S_NOTE, S_POWER, S_SULK, S_SECRET, S_SLEEP };
static int st_k, st_l, st_hit, st_n, lampoff, fpn; static float st_t, st_a, st_q, stw = 32, st_knock, fpx[12], fpy[12], fpt[12];
static float hlx, hly;
static void servo(int in) { blip(1, in ? 210 : 340, .22f, 1.1f, in ? .75f : -.6f); blip(2, 1, .05f, .5f, 0); }
static void stage_go(int k) { static const int L[8] = { 0, V_fx7, V_fx1, V_fx5, V_fx2, V_fx4, V_fx3, 0 }; st_k = st_l = k; st_t = st_a = 0; st_hit = 0; stw = 0; st_n++; if (k == S_ROOM || k == S_SULK || k == S_SLEEP) servo(0); if (k == S_SECRET) servo(1); if (k == S_POWER) { blip(1, 90, .8f, .5f, -3); blip(2, 1, .5f, .2f, 0); } if (k == S_LAMP) { blip(2, 1, .4f, .02f, 0); blip(0, 180, .2f, .03f, 0); } if (L[k]) start_(L[k]); }
static void stage_off(void) { if (st_k == S_ROOM || st_k == S_SULK || st_k == S_SLEEP) servo(1); st_k = 0; stw = 0; }
static int stage_press(int b)                                                        /* 1: taken */
{
    switch (st_k) {
    case S_ROOM: if (b == B_A) { lampoff = !lampoff; blip(2, 1, .4f, .02f, 0); if (lampoff && cur < 0) start_(V_fx1); st_t = minf(st_t, 5); return 1; } if (b == B_L || b == B_R || b == B_LEFT || b == B_RIGHT) { st_knock = b == B_L || b == B_LEFT ? -1 : 1; blip(1, 130, .6f, .09f, -4); st_t = minf(st_t, 5); if (++st_hit % 4 == 3 && cur < 0) start_(pick(P_SHAKE)); return 1; } stage_off(); return 1;
    case S_LAMP: st_k = 0; stw = 0; blip(2, 1, .4f, .02f, 0); react(); return 1;
    case S_NOTE: blip(2, 1, .25f, .06f, 0); if (++st_hit >= 3) { st_t = 90; } return 1;
    case S_POWER: if (b != B_A) return 1; blip(2, 1, .5f, .12f, 0); blip(1, 110, .6f, .1f, -3); shake = .5f; if (++st_hit >= 4) { st_k = 0; stw = 0; tear = .5f; blip(0, 440, .2f, .1f, 3); blip(0, 880, .2f, .2f, 0); hush(); start_(pick(P_SIGH)); } return 1;
    case S_SULK: if (++st_hit < 4) { blip(0, 170, .12f, .15f, -2); if (cur < 0) start_(pick(P_SIGH)); return 1; } stage_off(); start_(V_fx8); return 1;
    case S_SLEEP: stage_off(); return 0; case S_SECRET: return cur >= 0; default: return 0; }
}
static void stage_think(float dt, int freee)
{
    static const uint8_t O[8] = { S_ROOM, S_NOTE, S_SECRET, S_ROOM, S_LAMP, S_SULK, S_ROOM, S_POWER }; int i; float to;
    for (i = 0; i < fpn; i++) fpt[i] += dt; st_knock -= st_knock * minf(1, dt * 5); if (st_k) st_t += dt, st_a += dt;
    if (!freee) { if (st_k) { st_k = 0; } } else if (!st_k) { stw += dt; if (stw > 28 && cur < 0 && after > (stw > 50 ? .1f : 1) && since < 16 && presses > 3) stage_go(O[st_n % 8]); else if (since > 17 && cur < 0 && !ynq) stage_go(S_SLEEP); }
    else switch (st_k) { case S_ROOM: if (cur < 0 && (st_t > 9 || st_a > 24)) stage_off(); break; case S_LAMP: if (st_t > 7 && cur < 0) stage_press(B_A); break; case S_NOTE: if (st_t > 91.2f) { st_k = 0; stw = 0; } else if (st_t > 16 && st_t < 90) st_t = 90; break; case S_POWER: if (st_t > 12) { st_hit = 9; stage_press(B_A); } break; case S_SULK: if (st_t > 12 && cur < 0) stage_off(); break; case S_SECRET: if (cur < 0 && st_t > 2) { st_k = 0; stw = 0; servo(0); } break; case S_SLEEP: if (since < 1) stage_off(); break; default: break; }
    to = st_k == S_ROOM || st_k == S_SULK || st_k == S_SLEEP || st_k == S_SECRET; { float sp = st_k == S_SLEEP ? .22f : freee ? .5f : 1.6f; st_q = to > st_q ? minf(to, st_q + dt * sp) : maxf(to, st_q - dt * sp * 1.3f); }
}
#define RX 76
#define RY 58
#define RW 92
#define RH 77
static void doos(int back)                                                            /* his case, another one for every system */
{
    static const u32 K[NERA] = { 0xffb8ae90, 0xffd2c8a8, 0xffd8d4c4, 0xffa8b4c8, 0xff16181c, 0xfff0f1f4 }; u32 c = K[era], d = scl(c, .62f), l = mixc(c, C(0xffffff), .5f); int b = era == 5 ? 4 : era == 4 ? 6 : 9, i, bot = era == 5 ? 20 : era == 4 ? 12 : 14, x = RX - b, y = RY - b, w = RW + 2 * b, h = RH + b + bot;
    ell(122, 166, 66, 7, C(0), .45f); if (era >= 3) { rect(112, y + h - 2, 20, 166 - y - h, era == 5 ? C(0xc4c8d0) : d, 1); ell(122, 165, 30, 4, era == 5 ? C(0xd8dce2) : d, 1); } else { rect(98, y + h, 48, 5, d, 1); rect(66, 158, 112, 9, c, 1); rect(66, 158, 112, 1, l, 1); rect(150, 161, 22, 2, C(0x202020), 1); disc(72, 163, 1.4f, C(0x50e060), 1); }
    rect(x + 2, y, w - 4, h, d, 1); rect(x, y + 2, w, h - 4, d, 1); rect(x + 1, y + 1, w - 3, h - 3, c, 1); rect(x + 2, y + 1, w - 5, 1, l, 1); rect(x + 1, y + 2, 1, h - 5, l, 1); if (era == 4) for (i = 0; i < 14; i++) rect(x + 2 + i, y + 2, 1, h - 6, C(0xffffff), .05f);
    if (back) { rect(x + 5, y + 5, w - 10, h - 10, scl(c, .8f), 1); for (i = 0; i < 9; i++) rect(x + 16, y + 14 + i * 5, w - 32, 2, C(0x101010), .7f); for (i = 0; i < 3; i++) cap(112 + i * 10, y + h - 14, 1.5f, 104 + i * 18, 170, 1.5f, i == 1 ? C(0xa03028) : C(0x181818), 1); tc(2, 122, y + h - 24, "NIET NU", C(0x401010)); return; }
    rect(RX - 1, RY - 1, RW + 2, RH + 2, C(0x050505), 1); if (era < 2) tx(2, x + 6, y + h - 12, "S-1990", scl(c, .4f)); else if (era == 5) disc(122, y + h - 10, 3.2f, C(0x9aa0aa), 1); else { disc(122, y + h - 7, 2.4f, C(0x8a1008), 1); } disc(x + w - 8, y + h - 7, 1.6f, C(0x50e060), 1);
}
static void room(void)
{
    struct tm *t = nowt(); int i, h = t->tm_hour, n = h < 7 || h > 20, x, y; float a = lampoff ? 0 : 1, am = (n ? .34f : .72f) + a * .2f;
    { static u32 bg[W * 200]; static int have = -1; if (have != n * 2 + lampoff) { have = n * 2 + lampoff;
    for (y = 0; y < 148; y++) for (x = 0; x < W; x++) { float d = 1 - sqrtf((x - 186.f) * (x - 186) * .6f + (y - 104.f) * (y - 104)) * .011f; u32 c = ((x >> 3) & 3) == 0 ? C(0x7a6a58) : C(0x84745f); c = scl(c, am - y * .0006f); if (a > 0 && d > 0) c = mixc(c, C(0xffd890), d * d * .75f); bg[y * W + x] = c; }
    for (y = 148; y < 200; y++) for (x = 0; x < W; x++) { float d = 1 - absf(x - 190.f) * .012f - (y - 148) * .012f; u32 c = mixc(C(0x6a4426), C(0x4a2c18), (y - 148) / 52.f); c = scl(c, am + .1f + ((x * 3 + y * 17) % 23 == 0 ? -.08f : 0)); if (a > 0 && d > 0) c = mixc(c, C(0xffc878), d * .42f); bg[y * W + x] = c; } } memcpy(fb, bg, sizeof bg); } rect(0, 148, W, 2, C(0xa87848), am);
    rect(7, 9, 54, 72, scl(C(0xe8e0d0), am), 1); for (y = 0; y < 64; y++) for (x = 0; x < 46; x++) fb[(13 + y) * W + 11 + x] = n ? mixc(C(0x050a20), C(0x1a2450), y / 64.f) : h < 9 || h > 18 ? mixc(C(0x5a78c0), C(0xffb070), y / 64.f) : mixc(C(0x5a98d8), C(0xc8e0f0), y / 64.f);
    if (n) { disc(44, 26, 6, C(0xf4eed0), 1); disc(41, 24, 5, C(0x0a1230), 1); for (i = 0; i < 9; i++) rect(13 + hsh(i, 3) % 42, 15 + hsh(i, 4) % 30, 1, 1, C(0xffffff), .4f + .6f * rnd(i + (int)(T * 2), 5)); } else { x = (int)(T * 2) % 80; ell(4 + x * .8f, 28, 0, 0, 0, 0); for (i = 0; i < 2; i++) { float X = 14 + (int)(T * 1.5f + i * 22) % 38; ell(X, 26 + i * 10, 5, 2.4f, C(0xffffff), .85f); } }
    for (i = 0; i < 5; i++) { int bh = 10 + hsh(i, 9) % 16; rect(11 + i * 9.4f, 77 - bh, 9, bh, n ? C(0x0a0c18) : C(0x5a6478), 1); if (n && i % 2) rect(14 + i * 9.4f, 80 - bh, 2, 2, C(0xffd870), 1); } for (i = 0; i < 14; i++) { float u = T * 1.4f + rnd(i, 7); u -= fli(u); rect(11 + rnd(i, 8) * 45, 13 + u * 58, 1, 6, C(0xc0d8ff), .35f); } rect(33, 13, 2, 64, scl(C(0xe8e0d0), am), 1); rect(11, 43, 46, 2, scl(C(0xe8e0d0), am), 1);
    rect(154, 14, 62, 30, scl(C(0x3a2a1a), am), 1); rect(156, 16, 58, 26, scl(C(0xf0e8d0), am + .1f), 1); tc(2, 185, 19, "OOST WEST", C(0x603020)); tc(2, 185, 29, "SJAAK BEST", C(0x603020));
    /* the second screen: Carla watches along */
    rect(9, 104, 50, 38, scl(C(0xc8b898), am), 1); rect(12, 107, 44, 26, C(0x9ab890), am + .15f); { static const char *N[] = { "07734", "1983", "58008", "LOL" }; tc(0, 34, 109, N[(int)(T / 5) & 3], C(0x1a2a18)); } tx(2, 14, 132, "CARLA", scl(C(0x5a3a28), am)); rect(28, 142, 12, 7, scl(C(0xa89878), am), 1); ell(34, 150, 18, 3, C(0), .4f);
    doos(st_k == S_SULK && st_q > .7f);
    cap(214, 150, 3, 222, 112, 2, scl(C(0x9a2820), am + .1f), 1); cap(222, 112, 2, 200, 90, 2, scl(C(0x9a2820), am + .1f), 1); ell(214, 152, 13, 4, scl(C(0x7a1a14), am + .1f), 1); tri(203, 84, 186, 106, 212, 100, scl(C(0xc23830), am + .15f), 1); if (a > 0) { tri(186, 106, 212, 100, 176, 158, C(0xffe8a0), .16f); tri(212, 100, 176, 158, 228, 158, C(0xffe8a0), .16f); ell(199, 104, 8, 4, C(0xfff4c0), 1); }
    rect(186, 160, 15, 17, scl(C(0xe8e4dc), am + .15f), 1); ring(202, 168, 5, 1.6f, scl(C(0xe8e4dc), am + .1f), 1); ell(193.5f, 160, 7.5f, 2.2f, C(0x2a1408), 1); tx(2, 188, 164, "NR1", C(0xb02020)); for (i = 0; i < 3; i++) { float u = T * .35f + i * .33f; u -= fli(u); ell(193 + sn(u * 7 + i) * 3, 156 - u * 22, 2 + u * 2, 3, C(0xffffff), .22f * (1 - u)); }
    { float u = tri_(T * 9, -30, 270); if (((int)(T / 30) & 1)) kevin(u, 188, T, .7f); } rect(70, 180, 104, 13, scl(era == 5 ? C(0xf0f0f4) : era == 4 ? C(0x202228) : C(0xd0c8b0), am), 1); for (i = 0; i < 36; i++) rect(73 + (i % 12) * 8.2f, 182 + (i / 12) * 3.6f, 6.6f, 2.6f, scl(era == 4 ? C(0x484c56) : C(0xf8f4e8), am), 1);
}
static void room_view(float q)                                                       /* fb holds what he shows; q 1 is all the way back */
{
    static u32 a[W * 200], r[W * 200]; int x, y; float cx, cy, cw, ch; if (q <= .002f) return; q = q * q * (3 - 2 * q); memcpy(a, fb, sizeof a); room(); { int sf = fnt_; (void)sf; }
    { int X0 = (int)(st_knock * 5 * sn(T * 40)); if (!(st_k == S_SULK && st_q > .7f)) for (y = 0; y < RH; y++) for (x = 0; x < RW; x++) { int u = (int)((x + .25f) * (239.f / RW)), v = (int)((y + .25f) * (199.f / RH)), X = RX + x + X0; const u32 *p = a + v * W + u; u32 c = mix(mix(p[0], p[1], 128), mix(p[u < 238 && v < 199 ? W : 0], p[u < 238 && v < 199 ? W + 1 : 0], 128), 128); fb[(RY + y) * W + X] = c; } }
    memcpy(r, fb, sizeof r); cx = RX * (1 - q); cy = RY * (1 - q); cw = RW + (W - RW) * q; ch = RH + (200 - RH) * q;
    if (q < .999f) for (y = 0; y < 200; y++) { float v = cy + (y + .5f) * ch / 200 - .5f; int iy = v < 0 ? 0 : (int)v, fy = (int)((v - iy) * 256); if (iy > 198) { iy = 198; fy = 255; } if (fy < 0) fy = 0;
        for (x = 0; x < W; x++) { float u = cx + (x + .5f) * cw / W - .5f, pu = (u + .5f - RX) * (float)W / RW, pv = (v + .5f - RY) * 200.f / RH; if (pu >= 0 && pu < W && pv >= 0 && pv < 200 && !(st_k == S_SULK && st_q > .7f)) { fb[y * W + x] = a[(int)pv * W + (int)pu]; continue; }
            { int ix = u < 0 ? 0 : (int)u, fx = (int)((u - ix) * 256); const u32 *p; if (ix > 238) { ix = 238; fx = 255; } if (fx < 0) fx = 0; p = r + iy * W + ix; fb[y * W + x] = mix(mix(p[0], p[1], fx), mix(p[W], p[W + 1], fx), fy); } } }
}
static void stage_draw(void)
{
    static u32 t[W * 200]; int x, y, i; float q;
    for (i = 0; i < fpn; i++) if (fpt[i] < 60) { float a = .10f * (1 - fpt[i] / 60); ell(fpx[i], fpy[i], 7, 10, C(0xd8e8f0), a); for (y = 1; y < 4; y++) ring(fpx[i], fpy[i], y * 2, .8f, C(0x101418), a * 1.6f); }
    if (st_k == S_SECRET || (st_q > 0 && !st_k && st_l == S_SECRET)) { float z = 1 + 1.7f * st_q * st_q * (3 - 2 * st_q), qx_ = 1 / z; memcpy(t, fb, sizeof t); for (y = 0; y < 200; y++) { float v = hly + (y - hly - (100 - hly) * (z - 1) / 1.7f) * qx_; int iy = v < 0 ? 0 : v > 198 ? 198 : (int)v, fy = (int)((v - iy) * 256); fy = fy < 0 ? 0 : fy > 255 ? 255 : fy; for (x = 0; x < W; x++) { float u = hlx + (x - hlx - (120 - hlx) * (z - 1) / 1.7f) * qx_; int ix = u < 0 ? 0 : u > 238 ? 238 : (int)u, fx = (int)((u - ix) * 256); const u32 *p; fx = fx < 0 ? 0 : fx > 255 ? 255 : fx; p = t + iy * W + ix; fb[y * W + x] = mix(mix(p[0], p[1], fx), mix(p[W], p[W + 1], fx), fy); } } return; }
    if (st_k == S_LAMP) for (y = 0; y < 200; y++) for (x = 0; x < W; x++) { float d = 1 - sqrtf((float)((x - hlx) * (x - hlx) + (y - hly) * (y - hly))) * .014f; fb[y * W + x] = scl(fb[y * W + x], .07f + (d > 0 ? d * .9f : 0)); }
    if (st_k == S_POWER) { q = st_t; for (i = 0; i < W * 200; i++) fb[i] = scl(fb[i], q < .15f ? 2 : 0); if (q < .5f) { rect(0, 99 - 90 * maxf(0, .15f - q) * 6, W, 2, C(0xffffff), 1 - q * 2); } else { tc(1, 120, 74, "STOP ERUIT", (int)(T * 2) & 1 ? C(0xff5040) : C(0x702018)); tc(0, 120, 120, "RAM HEM ERIN: A", C(0xc8ccd4)); for (i = 0; i < 4; i++) rect(84 + i * 19, 150, 15, 15, i < st_hit ? C(0xffd040) : C(0x2a2c32), 1); } }
    if (st_k == S_NOTE) { static const char *N[4][3] = { { "BEN PLASSEN.", "GR. SJAAK", "(COMPUTER)" }, { "MELK KOPEN", "EIEREN KOPEN", "JIJ: NIET" }, { "WACHTWOORD:", "WACHTWOORD1", "NIET LEZEN!" }, { "HIER DRUKKEN", "= DOM", "NIET DOEN" } }; int n = (st_n / 8) & 3; float d = st_t > 90 ? (st_t - 90) * (st_t - 90) * 260 : 0, w = sn(T * 2) * 1.2f + st_hit * 4; int X = 130 + (int)w, Y = (int)(30 + d - (1 - pop(st_t)) * 40); rect(X + 4, Y + 4, 92, 84, C(0), .4f); rect(X, Y, 92, 84, C(0xf8e868), 1); rect(X, Y, 92, 14, C(0xe8d450), 1); tri(X + 92, Y + 84, X + 92 - 12 - st_hit * 9, Y + 84, X + 92, Y + 72 - st_hit * 9, C(0xb8a030), 1); for (i = 0; i < 3; i++) if (Y + 18 + i * 20 < 186) tc(2, X + 46, Y + 24 + i * 18, N[n][i], C(0x302860)); if (d <= 0 && Y > 0) rect(X + 30, Y - 5, 32, 10, C(0xffffff), .4f); }
    if (st_q > 0 && st_k != S_SECRET) room_view(st_q);
    if (st_k == S_ROOM && st_q > .8f && cur < 0) { rect(24, 186, 192, 12, C(0), .6f); tc(2, 120, 187, "A: LAMP   L/R: TIK   B: DICHTBIJ", C(0xe8e0c8)); }
}
