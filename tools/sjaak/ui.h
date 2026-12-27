/* ui.h - the settings.  They work, more or less: Sjaak has been at them.  START (every second time) opens, D-pad and A choose, B goes back. */
enum { U_NONE, U_MAIN, U_VOL, U_LITE, U_SWR, U_LANG, U_WIFI, U_BT, U_FILT };
static int ui, us, us0, val[3] = { 5, 5, 10 }, startn, filt; static float ui_t, ftime, light = 1, lighto;
static const char *UM[] = { "VOLUME", "HELDERHEID", "SCHELDNIVEAU", "TAAL", "WIFI", "BLUETOOTH", "FILTERS", "WEBCAM", "UPDATES", "GRATIS PRIJS!!!", "SCREENSAVER", "SJAAK-OS", "SPELLETJES", "SJAAK UITZETTEN" };
static const char *UL[] = { "FRIES", "DUITS", "FRANS", "BINAIR", "ENGELS" };
const char *UW[5] = { "BUURMAN_KIJKT", "SLOT_OP_DE_DEUR", "SJAAK_5G_SNEL", "GRATIS_1_STREEPJE", "POLITIEBUSJE_4" };
const char *UB[6] = { "JE MOEDER", "GEHOORAPPARAAT OPA", "TANDENBORSTEL", "KOELKAST BUREN", "BROODROOSTER", "JE EX" };
const char *UF[7] = { "SCHOONHEID", "ZWART-WIT", "DRONKEN", "WARMTEBEELD", "ZONDER BRIL", "ZAKCOMPUTER '90", "GEEN FILTER" };
static const char **ui_list(int *n) { switch (ui) { case U_MAIN: *n = 14; return UM; case U_LANG: *n = 5; return UL; case U_WIFI: *n = 5; return UW; case U_BT: *n = 6; return UB; case U_FILT: *n = 7; return UF; default: *n = 0; return UM; } }
static int dph, dwn, dcmd; static float dt_;
static void upd_go(void) { upd = 1; uphit = 0; upt = 0; uprog = 41; upfl = 0; qn = 0; start_(V_up1); }
static void roll(void) { start_(pick(P_BAIT)); then_(pick(P_DISCO)); then_(pick(P_SJAAKT)); }
static void ui_open(void) { ui = U_MAIN; us = 0; ui_t = 0; start_(pick(P_SET)); }
static int one(int a, int b, int c) { int r = rn() % 3; return r == 0 ? a : r == 1 ? b : c; }
static void hush(void) { vox_stop(); cur = -1; late = 0; qn = 0; }
static int ui_press(int b)                                                             /* 1: the settings took it */
{
    int n; if (!ui) return 0; ui_t = 0;
    if (b == B_X || b == B_Y || b == B_L || b == B_R || b == B_FN || b == B_MENU) { ui = 0; return 0; }
    hush(); blip(0, 700, .08f, .03f, 0);
    if (b == B_B || b == B_START) { if (ui == U_MAIN || b == B_START) ui = 0; else { us = ui - U_VOL; ui = U_MAIN; } return 1; }
    if (ui >= U_VOL && ui <= U_SWR) {
        int k = ui - U_VOL, up = b == B_RIGHT || b == B_UP || b == B_A;
        if (k == 0) { int l = up ? one(V_vo2, V_vo2, V_vo4) : one(V_vo1, V_vo3, V_vo4); val[0] = l == V_vo1 || l == V_vo2 ? 11 : l == V_vo3 ? 1 : val[0]; vgain = l == V_vo3 ? .5f : l == V_vo4 ? 1 : 1.25f; start_(l); }
        else if (k == 1) { int l = up ? one(V_li1, V_li4, V_li2) : one(V_li3, V_li3, V_li2); val[1] = up ? 11 : 0; lighto = up ? 1.7f : .28f; start_(l); }
        else { int l = up ? V_sw4 : one(V_sw1, V_sw2, V_sw3); val[2] = up ? 11 : l == V_sw1 ? 10 : 0; start_(l); }
        return 1;
    }
    ui_list(&n);
    if (b == B_UP || b == B_DOWN) { int d = b == B_UP ? -1 : 1; us0 = us; if (rn() % 7 == 0) d = -d, blip(0, 180, .1f, .1f, -3); us = (us + d + n) % n; return 1; }      /* now and then the wrong way */
    if (b == B_LEFT || b == B_RIGHT) return 1;
    switch (ui) {
    case U_MAIN: if (us == 13) { ui = 0; start_(pick(P_MENU)); } else if (us == 12) { ui = 0; desk_go(0); if (desk < 5) { dph = 1; dt_ = 8; dwn = 11; } else dcmd = 4; } else if (us == 11) { ui = 0; desk_go(0); } else if (us == 7) start_(pick(P_CAM)); else if (us == 8) { ui = 0; upd_go(); } else if (us == 9) { ui = 0; roll(); } else if (us == 10) { ui = 0; sav_go(0); } else { ui = U_VOL + us; us = 0; } break;
    case U_LANG: start_(V_la1 + us); break;
    case U_WIFI: start_(V_wi1 + us); break;
    case U_BT: start_(V_bt1 + us); break;
    case U_FILT: if (us == 6) filt = 0; else { filt = us + 1; ftime = 0; start_(V_fi1 + us); } break;
    }
    return 1;
}
static void ui_think(float dt)
{
    if (ui) { ui_t += dt; if (ui_t > 16 && cur < 0) ui = 0; }
    if (!ui && cur < 0) { vgain = 1; val[0] = 5; }
    if (cur < 0 || VO[cur].pool != P_LITE) { if (cur < 0) lighto = 1; if (lighto == 1) val[1] = 5; }
    if (lighto < .1f) lighto = 1;
    light += (lighto - light) * minf(1, dt * 5); if (absf(light - 1) < .01f) light = 1;
    if (filt) { ftime += dt; if (ftime > 18 && cur < 0) filt = 0; }
}
static void ui_draw(void)
{
    int n, i, top; const char **L;
    pal(0); if (!win(7, 114, 226, 85, ui == U_MAIN ? "INSTELLINGEN" : UM[ui - U_VOL], 1)) return;
    if (ui >= U_VOL && ui <= U_SWR) {
        int k = ui - U_VOL, v = val[k]; bevel(28, 146, 184, 18, C(0xffffff), 1); for (i = 0; i < 11; i++) if (i < v) rect(31 + i * 16.3f, 149, 13, 11, i > 8 ? RED : C(0x000090), 1); arrow(26 + v * 16.3f, 156); tri(14, 156, 23, 149, 23, 163, INK, 1); tri(226, 156, 217, 149, 217, 163, INK, 1);
        { char b[24]; snprintf(b, sizeof b, "%d VAN 10", v); tc(0, 120, 177, b, v > 10 ? RED : INK); } return;
    }
    L = ui_list(&n); top = us > 2 ? us - 2 : 0; if (top > n - 4) top = n - 4; if (top < 0) top = 0;
    for (i = 0; i < 4 && top + i < n; i++) { int y = GY0 + 14 + i * 16, on = top + i == us; const char *s = L[top + i]; if (ui == U_MAIN && on && us == 13) s = "SJAAK BLIJFT GEWOON"; if (ui == U_LANG && top + i == 3) s = "01000010"; if (i == 0) bevel(11, GY0 + 12, 217, 67, C(0xffffff), 1); y += 0; if (on) rect(13, y + 1, 206, 15, C(0x000082), 1); tx(0, 20, y - 2, s, on ? C(0xffffff) : INK);
        if (ui == U_WIFI || ui == U_BT) { int k, st = top + i == 3 ? 1 : 4 - (top + i) % 2; for (k = 0; k < 4; k++) rect(196 + k * 5, y + 13 - k * 3, 3, 2 + k * 3, k < st ? (on ? C(0xffffff) : INK) : C(0xb0b0b0), 1); } }
    bevel(219, (int)(GY0 + 14 + top * 63.f / n), 7, (int)(4 * 63.f / n) + 1, PAPER, 0);
}
/* ---- filters over the whole panel ---- */
static void filters(void)
{
    static u32 t[W * 200]; int x, y; if (light != 1) for (x = 0; x < W * 200; x++) fb[x] = scl(fb[x], light);
    if (!filt) return;
#define LUM(c) ((((c >> 16) & 255) * 5 + ((c >> 8) & 255) * 9 + (c & 255) * 2) >> 4)
    switch (filt) {
    case 1: { int i; for (x = 0; x < W * 200; x++) { u32 c = fb[x]; int r = ((c >> 16) & 255) * 9 / 8 + 26, gg = ((c >> 8) & 255) + 8, b = (c & 255) + 22; fb[x] = RGB(r > 255 ? 255 : r, gg > 255 ? 255 : gg, b > 255 ? 255 : b); }
        for (i = 0; i < 12; i++) { float q = T * .5f + i * .083f, x_ = 12 + hsh(i, 3) % 216, y_ = 10 + hsh(i, 4) % 180, s = absf(sn(q * 6.283f)) * 5; cap(x_ - s, y_, .7f, x_ + s, y_, .7f, C(0xffffff), .9f); cap(x_, y_ - s, .7f, x_, y_ + s, .7f, C(0xffffff), .9f); } break; }
    case 2: for (x = 0; x < W * 200; x++) { int l = LUM(fb[x]); l = l < 90 ? l * 3 / 4 : l * 5 / 4 - 45; l = l > 255 ? 255 : l; fb[x] = RGB(l, l, l); } if (hsh((int)(T * 20), 1) % 5 == 0) rect(hsh((int)(T * 20), 2) % 240, 0, 1, 200, C(0xffffff), .4f); break;
    case 3: memcpy(t, fb, sizeof t); for (y = 0; y < 200; y++) { int dx = (int)(sn(y * .045f + T * 2.2f) * 11), d2 = (int)(12 + sn(T * 1.3f) * 12); for (x = 0; x < W; x++) { int a = x + dx, b = a + d2, Y = y + (int)(sn(x * .03f + T * 1.7f) * 6); if (Y < 0) Y = 0; if (Y > 199) Y = 199; a = a < 0 ? 0 : a > 239 ? 239 : a; b = b > 239 ? 239 : b < 0 ? 0 : b; fb[y * W + x] = mix(t[Y * W + a], t[Y * W + b], 128); } } break;
    case 4: { static const u32 K[6] = { C(0x080430), C(0x4010a0), C(0xc02080), C(0xf06020), C(0xffd030), C(0xffffff) }; for (x = 0; x < W * 200; x++) { int l = LUM(fb[x]) * 5, i = l >> 8; fb[x] = mix(K[i], K[i + 1], l & 255); } break; }
    case 5: for (y = 0; y < 200; y += 1) for (x = 0; x < W; x++) t[y * W + x] = fb[y * W + x]; for (y = 0; y < 200; y++) for (x = 0; x < W; x++) { u32 r = 0, g_ = 0, b = 0; int i; static const int8_t O[8][2] = { { 0, -5 }, { 4, -3 }, { 5, 1 }, { 3, 4 }, { -1, 5 }, { -4, 3 }, { -5, -1 }, { -3, -4 } }; for (i = 0; i < 8; i++) { int X = x + O[i][0], Y = y + O[i][1]; u32 c; X = X < 0 ? 0 : X > 239 ? 239 : X; Y = Y < 0 ? 0 : Y > 199 ? 199 : Y; c = t[Y * W + X]; r += (c >> 16) & 255; g_ += (c >> 8) & 255; b += c & 255; } fb[y * W + x] = RGB(r >> 3, g_ >> 3, b >> 3); } break;
    case 7: for (y = 0; y < 100; y++) for (x = 0; x < W; x++) { u32 c = fb[y * W + x]; fb[y * W + x] = fb[(199 - y) * W + 239 - x]; fb[(199 - y) * W + 239 - x] = c; } break;
    case 8: { int i; for (x = 0; x < W * 200; x++) { int l_ = LUM(fb[x]) * (int)(230 + 26 * rnd((int)(T * 18), 9)) >> 8; fb[x] = RGB(l_, l_ * 220 >> 8, l_ * 160 >> 8); } for (i = 0; i < 4; i++) rect(rnd(i, (int)(T * 14)) * 240, 0, 1, 200, C(0xf0e0c0), .35f); for (i = 0; i < 7; i++) disc(rnd(i, (int)(T * 16) + 50) * 240, rnd(i, (int)(T * 16) + 90) * 200, 1 + rnd(i, 7) * 2, C(0x1a1008), .7f); for (y = 0; y < 200; y++) for (x = 0; x < W; x++) { float d = ((x - 120) * (x - 120) + (y - 100) * (y - 100) * 1.4f) * .00006f; if (d > .4f) fb[y * W + x] = scl(fb[y * W + x], maxf(0, 1.4f - d)); } break; }
    case 9: for (y = 0; y < 200; y++) for (x = 0; x < W; x++) { int l_ = LUM(fb[y * W + x]) + (int)(hsh(x + (int)(T * 20) * 7, y) % 50) - 20; l_ = l_ < 0 ? 0 : l_ > 255 ? 255 : l_; if (y & 1) l_ = l_ * 3 / 4; fb[y * W + x] = RGB(l_ / 6, l_, l_ / 5); } ring(120, 100, 96, 1.6f, C(0x102010), .9f); tc(2, 120, 6, "GEEN HERSENS GEVONDEN", C(0xc0ffc0)); break;
    case 10: for (y = 0; y < 200; y++) for (x = 0; x < W; x++) { float h_ = (x + y) * .004f + T * .4f; int l_ = LUM(fb[y * W + x]); fb[y * W + x] = mix(fb[y * W + x], scl(hsv(h_ - fli(h_), .8f, 1), .25f + l_ / 300.f), 170); } break;
    case 11: for (x = 0; x < W * 200; x++) fb[x] = (fb[x] ^ 0xffffff) | 0xff000000u; break;
    case 12: { int i, j; for (y = 0; y < 200; y += 10) for (x = 0; x < W; x += 10) { u32 r_ = 0, g_ = 0, b_ = 0; for (j = 0; j < 10; j += 3) for (i = 0; i < 10; i += 3) { u32 c = fb[(y + j) * W + x + i]; r_ += (c >> 16) & 255; g_ += (c >> 8) & 255; b_ += c & 255; } rect(x, y, 10, 10, RGB(r_ >> 4, g_ >> 4, b_ >> 4), 1); } break; }
    case 13: for (y = 0; y < 200; y++) for (x = 0; x < W; x++) { int l_ = LUM(fb[y * W + x]); l_ = l_ * (y % 3 ? 210 : 140) >> 8; fb[y * W + x] = RGB(l_, l_ * 250 >> 8, l_ * 240 >> 8); } { char b_[32]; time_t n_ = time(NULL); struct tm *t_ = localtime(&n_); snprintf(b_, sizeof b_, "CAM 4  %02d:%02d:%02d", t_->tm_hour, t_->tm_min, t_->tm_sec); tx(2, 6, 4, b_, C(0xffffff)); if ((int)(T * 2) & 1) disc(228, 10, 4, C(0xff2020), 1); tx(2, 6, 186, "VERDACHTE: JIJ", C(0xffffff)); } break;
    case 14: memcpy(t, fb, sizeof t); for (y = 0; y < 200; y++) for (x = 0; x < W; x++) { float dx = x - 120, dy = y - 100, d = sqrtf(dx * dx + dy * dy), a_ = sn(d * .05f - T * 3) * 9; int X = x + (int)(a_ * dx / (d + 8)), Y = y + (int)(a_ * dy / (d + 8)); X = X < 0 ? 0 : X > 239 ? 239 : X; Y = Y < 0 ? 0 : Y > 199 ? 199 : Y; fb[y * W + x] = t[Y * W + X]; } break;
    case 6: { static const u32 K[4] = { C(0x1a2c14), C(0x3c6428), C(0x86a83a), C(0xc8d860) }; for (y = 0; y < 200; y += 2) for (x = 0; x < W; x += 2) { int l = LUM(fb[y * W + x]) + (((x >> 1) ^ (y >> 1)) & 1 ? 22 : -8), i = l < 38 ? 0 : l < 92 ? 1 : l < 165 ? 2 : 3; fb[y * W + x] = fb[y * W + x + 1] = fb[(y + 1) * W + x] = fb[(y + 1) * W + x + 1] = K[i]; } break; }
    }
}
