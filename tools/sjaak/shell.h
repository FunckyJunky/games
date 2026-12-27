/* shell.h - what makes one system look unlike the next: how it starts, its bar, its menu, its icons, its pointer, its tune, and one toy that only it has.
   desk: 1 '95, 2 XP, 3 glass (Vista), 4 Mac, 5 text mode, 6 3.1 */
#define DBOOT 3.2f
enum { DW_CD = 20, DW_NEST, DW_WEER, DW_CPU, DW_STEK };
static float dbsy, cdx, cdy, cdt, koex = 60, koej, balt, fogt; static int isel, koen, baln, dockw, doskl; static uint8_t fog[25][30]; static int cpull; static float cpt; static int cpull_(void) { return cpull; }
static void chime(int k)                                                             /* our own little tunes */
{
    int i; nqn = 0; switch (k) {
    case 5: note(0, 990, .3f, .16f, 0); note(.5f, 990, .3f, .05f, 0); note(.62f, 700, .3f, .22f, 0); break;
    case 6: note(0, 262, .22f, .16f, 0); note(0, 330, .2f, .16f, 0); note(.22f, 392, .2f, .7f, 0); note(.22f, 523, .2f, .7f, 0); note(.22f, 659, .16f, .7f, 0); break;
    case 1: { static const float F[] = { 311, 466, 415, 622, 554, 831 }; for (i = 0; i < 6; i++) note(i * .24f, F[i], .4f, 1.5f, 1); note(1.6f, 104, .5f, 2, 1); break; }
    case 2: { static const float F[] = { 740, 554, 494, 740, 988 }; static const float U[] = { 0, .28f, .44f, .78f, 1.1f }; for (i = 0; i < 5; i++) { note(U[i], F[i], .4f, .7f, 1); note(U[i], F[i] * .5f, .25f, .8f, 1); } break; }
    case 3: { static const float F[] = { 294, 440, 587, 880 }; for (i = 0; i < 4; i++) { note(i * .34f, F[i], .4f, 1.8f, 1); note(i * .34f + .02f, F[i] * 1.004f, .2f, 1.8f, 1); } break; }
    default: { static const float F[] = { 98, 196, 247, 294, 392, 494, 588 }; for (i = 0; i < 7; i++) note(0, F[i], .24f, 2.6f, 1); } }
}
static void clicks(void) { switch (desk) { case 5: blip(0, 990, .12f, .02f, 0); break; case 6: blip(2, 1, .22f, .03f, 0); break; case 2: blip(1, 900, .25f, .03f, -6); break; case 3: blip(1, 1400, .18f, .05f, -2); break; case 4: blip(1, 500, .3f, .02f, -4); break; default: blip(2, 1, .15f, .02f, 0); } }
static void oogje(float x, float y, float r) { disc(x, y, r, C(0x3a0808), 1); disc(x, y, r * .8f, C(0xa01810), 1); disc(x, y, r * .5f, C(0xf03820), 1); disc(x, y, r * .22f, C(0xffd070), 1); disc(x - r * .35f, y - r * .4f, r * .2f, C(0xffffff), .7f); }
static void bootscr(float t)                                                         /* t 0..DBOOT */
{
    int i, j; float q = cl01(t / DBOOT), x; char b[40]; for (j = 0; j < 200; j++) { u32 c = desk == 1 ? mixc(C(0x3a78c8), C(0xc8e4f8), j / 200.f) : desk == 6 ? C(0xffffff) : desk == 4 ? C(0xd8dade) : C(0); for (i = 0; i < W; i++) fb[j * W + i] = c; }
    switch (desk) {
    case 5: { static const char *L[] = { "SJAAK-BIOS (C) 1990", "", 0, "TOETSENBORD ..... NEE", "MUIS ............ ZIELIG", "A: DISKETTE ..... KLEVERIG", "C: SCHIJF ....... WROKKIG", "GEBRUIKER ....... HELAAS", "", "SJAAK-DOS LADEN..." }; for (i = 0; i < 10; i++) { if (t < i * .3f) break; if (i == 2) { snprintf(b, sizeof b, "GEHEUGEN: %dK WROK", (int)minf(640, (t - .6f) * 700)); tx(2, 8, 34, b, C(0xb8c0b8)); } else tx(2, 8, 10 + i * 13, L[i], i ? C(0xb8c0b8) : C(0xffffff)); } break; }
    case 6: rect(20, 30, 200, 130, C(0x000080), 1); rect(23, 33, 194, 124, C(0xffffff), 1); for (j = 0; j < 4; j++) for (i = 0; i < 4; i++) { static const u32 K[4] = { 0xffc02020, 0xff20a040, 0xff2040c0, 0xffe0c020 }; float w = sn(t * 2 + i * .8f) * 2; rect(48 + i * 16, 56 + j * 13 + w, 14, 11, K[(i / 2) + (j / 2) * 2], i < 1 ? .55f : 1); } oogje(80, 82, 13); tx(1, 124, 56, "SJAAK", C(0)); tx(0, 126, 92, "VERSIE 3.1", C(0x000080)); tc(2, 120, 136, "(C) 1992 SJAAK. NU MET VENSTERS.", C(0)); tc(2, 120, 176, "EVEN GEDULD. OF NIET.", C(0x606060)); break;
    case 1: for (i = 0; i < 6; i++) { x = tri_(t * 12 + i * 50, -30, 270); ell(x, 30 + i * 25, 34, 9, C(0xffffff), .75f); ell(x - 8, 24 + i * 25, 15, 9, C(0xffffff), .75f); ell(x + 12, 26 + i * 25, 13, 8, C(0xffffff), .75f); } for (i = 0; i < 9; i++) rect(38 - i * 4, 66 + (i * 7) % 40, 7, 5, C(0x203050), .8f - i * .08f); oogje(76, 88, 26); tx(1, 108, 64, "SJAAK", C(0x101830)); tx(1, 108, 90, "95", C(0xffffff)); rect(0, 188, W, 12, C(0x203878), 1); for (i = 0; i < 40; i++) { x = (int)(i * 6 + t * 90) % 240; rect(x, 189, 5, 10, mixc(C(0x203878), C(0x80b8ff), i / 40.f), 1); } break;
    case 2: oogje(120, 66, 24); tc(1, 112, 94, "SJAAK", C(0xffffff)); tx(0, 164, 96, "xp", C(0xf08030)); rect(76, 146, 88, 13, C(0xa0a4ac), 1); rect(77, 147, 86, 11, C(0), 1); for (i = 0; i < 3; i++) { x = 78 + (int)(t * 60 + i * 11) % 84; rect(x, 149, 9, 7, C(0x3a70f0), 1); rect(x, 149, 9, 3, C(0x90b8ff), 1); } tc(2, 120, 182, "(C) SJAAK. ALLES VAN MIJ.", C(0x707880)); break;
    case 3: { float a = sst(.2f, 1.6f, t); for (i = 40; i > 0; i -= 2) disc(120, 88, i, C(0x20a0c0), .035f * a); oogje(120, 88, 20 * (.6f + .4f * a)); for (i = 0; i < 4; i++) ring(120, 88, 22 + i * 7 + a * 6, 1, C(0x60e0d0), a * (.6f - i * .13f)); rect(70, 158, 100, 6, C(0x303438), 1); x = 70 + (int)(t * 70) % 130 - 30; for (i = 0; i < 30; i++) if (x + i >= 70 && x + i < 170) rect(x + i, 159, 1, 4, mixc(C(0x103810), C(0x80ff60), sn(i * .105f)), 1); if (t > 1.8f) tc(2, 120, 176, "NOG 47 MINUTEN. VERGEET HET.", C(0x708088)); break; }
    default: oogje(120, 80, 22); disc(131, 58, 4, C(0x60a048), 1); rect(60, 140, 120, 5, C(0xa8acb4), 1); rect(61, 141, 118 * q * .92f, 3, C(0x50545c), 1); if (t > 1.8f) tc(2, 120, 160, "Dit is een ervaring.", C(0x606670)); }
}
/* ---- where things are ---- */
static void icon_xy(int i, float *x, float *y)
{
    switch (desk) {
    case 6: *x = 34 + (i % 4) * 57; *y = 36 + (i / 4) * 52; break;
    case 1: *x = 31 + (i / 3) * 63; *y = 6 + (i % 3) * 57; break;
    case 2: *x = i < 3 ? 30 : i < 6 ? 88 : 146; *y = 6 + (i % 3) * 56; break;
    case 3: *x = 28 + (i % 3) * 54; *y = 6 + (i / 3) * 56; break;
    default: { float X = 27 + i * 31; *x = X; *y = 169 - (my > 156 ? maxf(0, 9 - absf(mx - X) * .3f) : 0); if (sttk == 11) *y -= maxf(0, sn(sttt * 5 - i * .7f)) * 26; if (sttk == 12) { *y -= 30 + (i * 53 % 110); *x += sn(sttt * 2 + i) * 14; } if (dwn && i < 7 && DI_W[i] == dwn && dwt < 1.6f) *y -= absf(sn(dwt * 7.8f)) * 16 * (1 - dwt / 1.6f); } }
    if (i == 1 && dflee) { *x = bx + 4; *y = by + 1; }
}
static int icon_hit(int i) { float x, y; icon_xy(i, &x, &y); return desk == 4 && !(i == 1 && dflee) ? in_(x - 15, 164, 31, 36) : in_(x - 26, y - 2, 52, 44); }
static void menu_geo(int *x, int *y, int *w, int *h) { switch (desk) { case 1: *x = 26; *y = 80; *w = 104; *h = 19; break; case 6: *x = 8; *y = 33; *w = 104; *h = 18; break; case 2: *x = 2; *y = 84; *w = 92; *h = 16; break; case 3: *x = 4; *y = 72; *w = 92; *h = 16; break; default: *x = 8; *y = 17; *w = 104; *h = 18; } }
static int menu_hit(void) { int x, y, w, h, i; menu_geo(&x, &y, &w, &h); for (i = 0; i < 5; i++) if (in_(x, y + i * h, w, h)) return i; if (desk == 2 || desk == 3) for (i = 0; i < 4; i++) if (in_(98, (desk == 2 ? 86 : 74) + i * 18, 72, 17)) return 5 + i; return -1; }
static int start_hit(void) { return desk == 6 ? in_(4, 16, 54, 14) : desk == 4 ? in_(0, 0, 54, 14) : desk == 3 ? in_(0, 174, 34, 26) : in_(0, 179, 62, 22); }
static int close_hit(void) { return desk == 4 ? in_(12, 23, 34, 17) : desk == 6 ? in_(12, 25, 17, 17) || in_(210, 22, 22, 20) : in_(210, 22, 22, 20); }
static const char *MR[4] = { "Mijn wrok", "Muziek", "Netwerk", "Jouw schuld" };
static void shell_menu(void)
{
    int x, y, w, h, i, n = menu_hit(); if (!dmenu) return; menu_geo(&x, &y, &w, &h);
    if (desk == 1) { bevel(0, 77, 132, 102, C(0xc3c3c3), 0); for (i = 0; i < 96; i++) rect(3, 80 + i, 20, 1, mixc(C(0x1084d0), C(0x000050), i / 96.f), 1); { const char *s = "SJAAK95"; for (i = 0; s[i]; i++) glyph(0, 8, 78 + i * 13, s[i], i > 4 ? C(0xffffff) : C(0xc0c8d8), 1); } }
    else if (desk == 6) { rect(6, 31, 108, 94, C(0), 1); rect(7, 32, 106, 92, C(0xffffff), 1); }
    else if (desk == 2) { rect(0, 58, 176, 121, C(0x1a4ac0), 1); for (i = 0; i < 24; i++) rect(1, 59 + i, 174, 1, mixc(C(0x4a90f8), C(0x1a50c8), i / 24.f), 1); oogje(14, 71, 9); tx(0, 28, 61, "SJAAK", C(0xffffff)); rect(1, 82, 174, 2, C(0xf09030), 1); rect(2, 84, 93, 82, C(0xffffff), 1); rect(95, 84, 79, 82, C(0xd0e4fc), 1); for (i = 0; i < 12; i++) rect(1, 166 + i, 174, 1, mixc(C(0x4a90f8), C(0x1a50c8), i / 12.f), 1); tc(2, 128, 167, "Wegwezen", C(0xffffff)); disc(94, 172, 4, C(0xe05028), 1); }
    else if (desk == 3) { rect(1, 60, 176, 118, C(0x041418), .82f); rect(1, 60, 176, 1, C(0x90d0d8), .7f); rect(1, 60, 1, 118, C(0x90d0d8), .5f); rect(176, 60, 1, 118, C(0x90d0d8), .5f); rect(98, 61, 78, 14, C(0xffffff), .10f); rect(4, 66, 92, 90, C(0xf8fafc), 1); rect(6, 160, 88, 14, C(0xffffff), 1); tx(2, 10, 162, "Zoek je leven", C(0x9098a0)); disc(162, 58, 11, C(0x90d0d8), .6f); oogje(162, 58, 9); }
    else { rect(4, 14, 112, 97, C(0), .25f); rect(3, 13, 110, 96, C(0xf4f5f8), 1); }
    for (i = 0; i < 5; i++) { int on = n == i; u32 hc = desk == 2 ? C(0x2a5ac8) : desk == 3 ? C(0xa8dcf0) : desk == 4 ? C(0x3a80f0) : C(0x000080); if (on) rect(x, y + i * h, w, h, hc, 1); if (desk == 1 || desk == 2) { static const u32 K[5] = { 0xffe0c040, 0xff40a050, 0xff4070d0, 0xffd06030, 0xff902020 }; rect(x + 3, y + i * h + h / 2 - 4, 8, 8, K[i], 1); } tx(0, x + (desk == 1 || desk == 2 ? 15 : 8), y + i * h + h / 2 - 11, desk >= 2 && desk <= 4 ? DN_M[desk - 2][i] : DM[i], on && desk != 3 ? C(0xffffff) : i == 4 ? C(0xb01010) : C(0)); }
    if (desk == 2 || desk == 3) for (i = 0; i < 4; i++) { y = (desk == 2 ? 86 : 74) + i * 18; if (n == 5 + i) rect(97, y, 74, 17, desk == 2 ? C(0x2a5ac8) : C(0xffffff), desk == 2 ? 1 : .2f); tx(2, 101, y + 3, MR[i], desk == 3 || n == 5 + i ? C(0xffffff) : C(0x102060)); }
}
static void shell_wall(int j, u32 *p)                                                /* one row of wallpaper */
{
    int i; for (i = 0; i < W; i++) switch (desk) {
    case 2: { float h1 = 122 - sn(i * .013f + .5f) * 22, h2 = 150 - sn(i * .019f + 2.6f) * 16; p[i] = j < h1 ? mixc(C(0x2a68d8), C(0xb8dcff), j / 130.f) : j < h2 ? mixc(C(0x90d048), C(0x4a9a28), (j - h1) / 50.f) : mixc(C(0x5ab030), C(0x2a7a18), (j - h2) / 50.f); break; }
    case 3: { float d = j - 96 - sn(i * .02f + T * .15f) * 34, e = j - 120 - sn(i * .016f - T * .11f + 2) * 26; u32 c = mixc(C(0x0a5a62), C(0x021420), j / 200.f); if (d > -34 && d < 34) c = mixc(c, C(0x80ffc8), .5f * (1 - absf(d) / 34)); if (e > -22 && e < 22) c = mixc(c, C(0x60b0ff), .38f * (1 - absf(e) / 22)); p[i] = c; break; }
    case 4: { float m1 = 108 - absf(sn(i * .021f + 1)) * 46 - absf(sn(i * .057f)) * 12, m2 = 140 - absf(sn(i * .017f + 2.6f)) * 40; p[i] = j > m2 ? mixc(C(0x3a3a68), C(0x141430), (j - m2) / 60.f) : j > m1 ? mixc(j < m1 + 9 ? C(0xffffff) : C(0x8a88b8), C(0x5a5890), cl01((j - m1) / 50.f)) : mixc(C(0x7a90e0), C(0xffc8a8), j / 110.f); break; }
    case 6: p[i] = ((i ^ j) & 1) ? C(0x909090) : C(0xb8b8b8); break; default: p[i] = C(0x008080); }
}
static void tile(int i, float x, float y)                                            /* the plate under an icon */
{
    static const u32 K[7] = { 0xff5a6ad8, 0xffc8ccd8, 0xffe8f0ff, 0xff70b060, 0xffffb8b0, 0xffb890e8, 0xffffb040 }; int k; if (desk == 4) { rect(x - 13, y - 1, 26, 28, K[i], 1); rect(x - 14, y, 28, 26, K[i], 1); for (k = 0; k < 12; k++) rect(x - 13, y - 1 + k, 26, 1, C(0xffffff), .34f - k * .028f); } else if (desk == 3) { disc(x, y + 13, 17, C(0xc0f8ff), .16f); ell(x, y + 27, 13, 3, C(0), .3f); } else if (desk == 2) ell(x + 2, y + 27, 14, 3, C(0), .3f);
}
static void shell_bar(float bt)
{
    float stx = sttk == 7 ? tri_(sttt * 90, 0, 118) : 0;
    int i; float q = cl01((bt - 2.2f) * 2), y = 200 - 22 * q; char b[40]; struct tm *t_ = nowt(); if ((int)(T / 25) % 5 == 4) snprintf(b, sizeof b, "25:%02d", 61 + (int)(T / 9) % 38); else snprintf(b, sizeof b, "%02d:%02d", t_->tm_hour, t_->tm_min);      /* now and then: time zone Sjaak */
    if (desk == 1) { bevel(-2, (int)y, 244, 24, C(0xc3c3c3), 0); bevel(3, (int)y + 3, 56, 17, C(0xc3c3c3), dmenu); oogje(12, y + 11, 5); tx(0, 20, (int)y + 1, "START", C(0)); if (dwn) { bevel(64, (int)y + 3, 78, 17, C(0xdcdcdc), 1); tx(2, 70, (int)y + 6, "ELLENDE.EXE", C(0)); } bevel(172, (int)y + 3, 64, 17, C(0xc3c3c3), 1); rect(177, y + 9, 3, 5, C(0x606000), 1); tri(180, y + 11.5f, 185, y + 6, 185, y + 17, C(0xe0d020), 1); tc(0, 212, (int)y + 1, b, C(0)); }
    else if (desk == 2) { for (i = 0; i < 22; i++) rect(0, y + i, W, 1, i < 3 ? mixc(C(0x70a8ff), C(0x2a62d8), i / 3.f) : mixc(C(0x2a62d8), C(0x1a48b8), i / 21.f), 1); for (i = 0; i < 22; i++) { u32 c = i < 4 ? C(0x70c868) : mixc(C(0x40a038), C(0x247020), i / 22.f); rect(stx, y + i, 54 + 7 * sst(0, 6, minf(i, 21 - i)), 1, dmenu ? scl(c, .75f) : c, 1); } oogje(11 + stx, y + 11, 6); if (stx > 1) { cap(18 + stx, y + 20, 1.4f, 15 + stx + sn(T * 20) * 6, y + 24, 1.4f, C(0x103010), 1); cap(38 + stx, y + 20, 1.4f, 38 + stx - sn(T * 20) * 6, y + 24, 1.4f, C(0x103010), 1); } tx(0, 20 + (int)stx, (int)y + 1, sttk == 8 ? "WEG" : "start", C(0xffffff)); if (dwn) { rect(66, y + 3, 90, 17, C(0x1840a0), 1); rect(66, y + 3, 90, 2, C(0x4a80e8), 1); tx(2, 72, (int)y + 6, "Prutswerk", C(0xffffff)); } for (i = 0; i < 22; i++) rect(178, y + i, 62, 1, mixc(C(0x40b8f8), C(0x1078c8), i / 22.f), 1); rect(177, y, 1, 22, C(0x0a3a80), 1); disc(188, y + 11, 5, C(0xd02818), 1); tc(2, 188, (int)y + 6, "!", C(0xffffff)); tc(0, 216, (int)y + 1, b, C(0xffffff)); }
    else if (desk == 3) { for (i = 0; i < 22; i++) rect(0, y + i, W, 1, i < 10 ? mixc(C(0x90b0b8), C(0x182428), i / 13.f) : C(0x020608), i < 10 ? .62f : .84f); rect(0, y, W, 1, C(0xc0e8f0), .6f); disc(16, y + 8, 15, C(0x061418), 1); ring(16, y + 8, 14, 1.4f, C(0x80d8e8), .8f); oogje(16, y + 8, 10); ell(16, y + 2, 9, 5, C(0xffffff), .3f); if (dwn) { rect(38, y + 2, 92, 18, C(0xffffff), .18f); rect(38, y + 2, 92, 8, C(0xffffff), .14f); tx(2, 44, (int)y + 6, dwt < dbsy ? "Reageert niet" : "Gedoe", C(0xffffff)); } tc(0, 215, (int)y + 1, b, C(0xffffff));
        rect(180, 0, 60, y, C(0x021014), .34f); rect(180, 0, 1, y, C(0xa0e0e8), .35f); { float a; disc(210, 28, 22, C(0xe8f0f4), 1); ring(210, 28, 22, 2, C(0x404850), 1); oogje(210, 28, 7); for (i = 0; i < 12; i++) { a = i * .5236f; disc(210 + sn(a) * 18, 28 - cs(a) * 18, 1.2f, C(0x303840), 1); } a = (t_->tm_hour % 12 + t_->tm_min / 60.f) * .5236f; cap(210, 28, 1.4f, 210 + sn(a) * 11, 28 - cs(a) * 11, 1.2f, C(0x101418), 1); a = t_->tm_min * .10472f; cap(210, 28, 1, 210 + sn(a) * 16, 28 - cs(a) * 16, .8f, C(0x101418), 1); a = t_->tm_sec * .10472f; cap(210, 28, .5f, 210 - sn(a) * 17, 28 + cs(a) * 17, .5f, C(0xd02020), 1); }
        rect(186, 56, 48, 44, C(0x5a6a78), 1); rect(186, 56, 48, 16, C(0xffffff), .14f); ell(206, 72, 12, 6, C(0xb0b8c0), 1); ell(214, 74, 12, 6, C(0x98a0a8), 1); for (i = 0; i < 5; i++) { float u = T * 1.3f + i * .37f; u -= fli(u); rect(198 + i * 5, 78 + u * 10, 1, 4, C(0xb0d8ff), 1 - u); } tx(2, 190, 88, "Grijs", C(0xffffff)); rect(186, 106, 48, 44, C(0x14181c), 1); ring(210, 134, 16, 2.4f, C(0x40484e), 1); { float a = -2.2f + 3.9f * cl01(.9f + sn(T * 3) * .1f); cap(210, 134, 1.2f, 210 + sn(a) * 14, 134 - cs(a) * 14, .8f, C(0xff4030), 1); } tc(2, 210, 140, "100%", C(0xff8060)); }
    else if (desk == 4) { rect(0, 0, W, 14, C(0xf4f5f8), .86f); rect(0, 14, W, 1, C(0x808898), .5f); oogje(10, 7, 5); tx(2, 20, 2, "Sjaak", C(0)); tx(2, 62, 2, "Macht", C(0x404048)); tx(2, 106, 2, "Geld", C(0x404048)); tx(2, 142, 2, "Hulp?", C(0x404048)); tx(2, 212, 2, b, C(0)); y = 200 - 34 * q; rect(8, y, 224, 34, C(0xffffff), .34f); rect(8, y, 224, 1, C(0xffffff), .7f); for (i = 0; i < 7; i++) if (i != 1 || !dflee) disc(27 + i * 31, 198, 1.2f, C(0x202028), i == 0 || (dwn && DI_W[i] == dwn) ? 1 : 0); }
    else if (desk == 6) { static const char *G[] = { "VERF", "KLOK", "MAPPEN", "SPIJT" }; int k; for (i = 0; i < 4; i++) { int X = 32 + i * 58; rect(X - 11, 158, 22, 17, C(0), 1); rect(X - 10, 159, 20, 15, C(0xffffff), 1); rect(X - 10, 159, 20, 4, C(0x000080), 1); if (i == 1) tc(2, X, 164, b, C(0)); else for (k = 0; k < 4; k++) rect(X - 7 + k * 4, 166, 3, 4, k & 1 ? C(0xc02020) : C(0x208040), 1); tc(2, X, 178, G[i], C(0)); } (void)y; }
}
static void shell_ptr(void)
{
    float a; int i; if (dwn && dwt < dbsy) { if (desk == 3) { for (i = 0; i < 10; i++) { a = i * .628f + T * 7; disc(mx + 6 + cs(a) * 7, my + 7 + sn(a) * 7, 2, mixc(C(0x1050a0), C(0xa0f0ff), i / 10.f), 1); } return; } if (desk == 6 || desk == 1) { rect(mx - 1, my - 1, 15, 2, C(0), 1); rect(mx - 1, my + 17, 15, 2, C(0), 1); tri(mx, my + 1, mx + 13, my + 1, mx + 6.5f, my + 10, C(0xffffff), 1); tri(mx, my + 17, mx + 13, my + 17, mx + 6.5f, my + 8, C(0xffffff), 1); tri(mx + 3, my + 17, mx + 10, my + 17, mx + 6.5f, my + 13, C(0), 1); cap(mx, my + 1, .6f, mx + 13, my + 17, .6f, C(0), 1); cap(mx + 13, my + 1, .6f, mx, my + 17, .6f, C(0), 1); return; } if (desk == 4) { for (i = 0; i < 6; i++) { a = i * 1.047f + T * 5; tri(mx + 6, my + 7, mx + 6 + cs(a) * 8, my + 7 + sn(a) * 8, mx + 6 + cs(a + 1) * 8, my + 7 + sn(a + 1) * 8, hsv(i / 6.f, .7f, 1), 1); } return; } }
    { u32 in = desk == 4 ? C(0x101014) : C(0xffffff), o = desk == 4 ? C(0xffffff) : C(0); tri(mx - 1, my - 2, mx - 1, my + 14, mx + 11, my + 10, o, 1); tri(mx, my, mx, my + 12, mx + 8.5f, my + 9, in, 1); cap(mx + 4, my + 10, 1.8f, mx + 7, my + 16, 1.8f, o, 1); cap(mx + 4, my + 9, .9f, mx + 6.6f, my + 15, .9f, in, 1); }
}
/* ---- the toys ---- */
static void toy_reset(void) { cdt = 9; cdy = -40; cdx = 60; koex = 60; koej = 0; koen = 0; balt = 9; baln = 0; fogt = 0; isel = -1; dbsy = 0; dockw = 0; cpull = 0; cpt = 22; memset(fog, 0, sizeof fog); }
static void toy_think(float dt)
{
    int i, j; if (desk == 1) { if (cdy <= -40) { cdt -= dt; if (cdt < 0 && !dwn && !dmenu) { cdy = -39; cdx = 40 + rn() % 150; } } else { cdy += dt * 26; cdx += sn(T * 2) * dt * 24; if (cdy > 172) { cdy = -40; cdt = 24; blip(2, 1, .5f, .2f, 0); blip(0, 1800, .15f, .1f, -5); } } }
    if (desk == 2) { koex = tri_(T * 5, 30, 160); if (koej > 0) koej -= dt * 1.4f; balt -= dt; if (balt < -9) { balt = 16; baln++; } if (balt < 0 && balt + dt >= 0) blip(1, 660, .3f, .12f, 0); }
    if (desk == 3 && fogt > 0) { fogt -= dt; for (j = 0; j < 25; j++) for (i = 0; i < 30; i++) { float X = i * 8 + 4 - mx - 3, Y = j * 8 + 4 - my - 4; if (X * X + Y * Y < 380) fog[j][i] = 0; else if (fogt > 11 && fog[j][i] < 200 && rn() % 3) fog[j][i] = (uint8_t)minf(200, fog[j][i] + dt * 160); } }
}
static int toy_click(void)                                                           /* 1: it was a toy */
{
    int i; if (desk == 1 && cdy > -40 && in_(cdx - 20, cdy - 26, 40, 48)) { cdy = -40; cdt = 40; dwn = DW_CD; dwt = 0; start_(V_ej9); return 1; }
    if (dwn) return 0;
    if (desk == 2) { if (balt < 0 && in_(66, 124, 166, 48)) { balt = 7; baln++; blip(1, 880, .3f, .05f, -4); return 1; } if (in_(koex - 14, 104, 32, 24)) { koej = 1; koen++; blip(0, 175, .3f, .7f, -.5f); blip(0, 177, .2f, .7f, -.6f); if (koen % 3 == 1 && cur < 0) start_(V_ej10); return 1; } }
    if (desk == 3 && mx > 184) { if (in_(186, 56, 48, 44)) { start_(V_ej14); return 1; } if (in_(186, 106, 48, 44)) { fogt = 14; start_(V_ej13); return 1; } if (my < 54) { start_(V_ej15); return 1; } }
    if (desk == 4 && my < 14 && mx > 54) { i = mx < 98 ? 0 : mx < 136 ? 1 : 2; if (i == 0) start_(V_ej18); else if (i == 1) { dwn = DW_AD; dwt = 0; adt = 5; start_(V_ee2); } else { dwn = DW_STEK; dwt = 0; start_(V_ej17); } return 1; }
    return 0;
}
static void toy_back(void)                                                           /* behind the windows */
{
    int i; if (desk == 2) { float x = koex, y = 118 - (koej > 0 ? sn(koej * 3.14f) * 26 : 0); float d = sn(T * .2f) > 0 ? 1 : -1; ell(x, y, 10, 6, C(0xffffff), 1); ell(x - 3, y - 1, 4, 3, C(0x202020), 1); ell(x + 4, y + 2, 3, 2, C(0x202020), 1); for (i = 0; i < 4; i++) rect(x - 8 + i * 5, y + 4, 2, 6, C(0xe8e4e0), 1); ell(x + d * 12, y - 3 + (koej > 0 ? 0 : 3 + sn(T * 3) * 2), 4.4f, 3.6f, C(0xffffff), 1); ell(x + d * 15, y - 1 + (koej > 0 ? 0 : 3 + sn(T * 3) * 2), 2, 2, C(0xf0a0a0), 1); if (koej > 0) { rect(x - 20, y - 26, 42, 13, C(0xffffff), 1); tc(2, (int)x + 1, (int)y - 25, "BOE!", C(0)); } }
}
static void toy_front(void)
{
    int i, j; if (desk == 1 && cdy > -40) { float x = cdx, y = cdy; half(x, y - 12, 18, 14, C(0xf06060), 1); cap(x - 16, y - 12, .5f, x, y + 2, .5f, C(0x404040), 1); cap(x + 16, y - 12, .5f, x, y + 2, .5f, C(0x404040), 1); disc(x, y + 8, 12, C(0xb8c0d0), 1); for (i = 0; i < 6; i++) { float a = i * 1.047f + T * 3; tri(x, y + 8, x + cs(a) * 11, y + 8 + sn(a) * 11, x + cs(a + .5f) * 11, y + 8 + sn(a + .5f) * 11, hsv(i / 6.f, .5f, 1), .7f); } disc(x, y + 8, 4, C(0xffffff), 1); disc(x, y + 8, 1.8f, C(0x008080), 1); }
    if (desk == 2 && balt < 0 && !dmenu && !dwn) { static const char *B[4][2] = { { "Je computer loopt gevaar", "Oorzaak: jij" }, { "Er zijn 97 updates klaar", "Ze doen allemaal niks" }, { "Geen kabel gevonden", "Kijk achter de bank" }, { "Bureaublad opruimen?", "Begin met jezelf" } }; int k = baln & 3; float a = cl01(-balt * 5); if (a > .9f) { rect(67, 127, 166, 40, C(0x303020), 1); rect(66, 126, 166, 40, C(0x303020), 1); rect(67, 127, 164, 38, C(0xffffe0), 1); tri(180, 165, 194, 165, 188, 176, C(0xffffe0), 1); disc(77, 137, 5, C(0xd02818), 1); tc(2, 77, 132, "!", C(0xffffff)); tx(2, 87, 131, B[k][0], C(0)); tx(2, 87, 147, B[k][1], C(0xa01010)); cap(222, 131, .7f, 227, 136, .7f, C(0x404040), 1); cap(227, 131, .7f, 222, 136, .7f, C(0x404040), 1); } }
    if (desk == 3 && fogt > 0) { for (j = 0; j < 200; j++) for (i = 0; i < W; i++) { int X = i - 4, Y = j - 4, ax, ay, fx, fy, v; X = X < 0 ? 0 : X; Y = Y < 0 ? 0 : Y; ax = X >> 3; ay = Y >> 3; fx = X & 7; fy = Y & 7; { int bx_ = ax < 29 ? ax + 1 : 29, by_ = ay < 24 ? ay + 1 : 24; v = (fog[ay][ax] * (8 - fx) * (8 - fy) + fog[ay][bx_] * fx * (8 - fy) + fog[by_][ax] * (8 - fx) * fy + fog[by_][bx_] * fx * fy) >> 6; } if (v > 4) fb[j * W + i] = mix(fb[j * W + i], C(0xd8e8ec), (int)(v * cl01(fogt))); } if (fogt < 10) tc(2, 90, 100, "Veeg maar schoon", C(0x204048)); }
}
