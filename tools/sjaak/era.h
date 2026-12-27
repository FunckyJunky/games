/* era.h - the seasons of Sjaak.  His character and the old jokes always stay; every era adds its own system, windows, screensavers and pranks on top.
   Everything you do counts; when the season is full he upgrades himself.  After the last one he longs for 1990 and starts over. */
static int wstyle(void) { return wforce ? wforce : desk ? desk : ES[era]; }
static void era_up(void) { upg = 1; ugt = 0; qn = 0; ui = 0; filt = 0; { static const int U[NERA] = { V_ug1, V_ugs, V_ug2, V_ug3, V_ug4, V_ug5 }; start_(U[era]); } }
static void desk_go(int k); static int dph; static float dt_, didle; static int carla; static void fin_next(int k);
static int upgt(void) { return ep >= EGOAL && cur < 0 && !gm && !qn; }                 /* full while you are in his system: he leaves it by himself */
static void era_down(void) { upg = 1; ugd = -1; ugt = 0; qn = 0; ui = 0; filt = 0; start_(V_nfb2); then_(V_nfb3); }       /* pestered until he blew up: a whole system back */
static int era_think(float dt)                                                      /* 1: he is busy with himself */
{
    if (since < 25 && !sav && !upg && !fin && (!desk || didle < 25)) { eact += dt; if (eact >= 5) { eact -= 5; ep++; } }
    if (!upg) { if (ep >= EGOAL && cur < 0 && !ui && !upd && !melt && !desk && !sav && !qn && !rm_on && !qst && !carla && !fin) { if (era == NERA - 1) fin_next(1); else era_up(); return 1; } return 0; }
    ugt += dt; since = 0; { int k = (int)(ugt * 3), k0 = (int)((ugt - dt) * 3); if (k != k0) blip(k % 3 ? 2 : 1, 90 + (k * 37 % 5) * 20, .25f, .09f, 0); }
    if (ugt > 8.5f && cur < 0) { { int dn = ugd < 0; upg = 0; ugd = 1; if (dn) { era--; ep = EGOAL / 2; anger = 0; desk_go(0); start_(V_nfb4); save_state(); return 1; } } ep = 0; era = (era + 1) % NERA; if (!era) cyc++; { static const int O[NERA] = { V_os4, V_os7, V_os2, V_os3, V_os5, V_os8 }; desk_go(0); dseen |= 1 << desk; dph = 0; dt_ = 0; start_(O[era]); } then_(V_ugb); save_state(); } return 1;
}
static void era_screen(void)
{
    int i, j, to = ugd < 0 ? era - 1 : (era + 1) % NERA, n; float q = ugd < 0 ? 1 - cl01(ugt / 8.5f) : cl01(ugt / 8.5f), u; char b[48];
    static const char *S[] = { "OUDE GRAPPEN INPAKKEN", "SCHELDWOORDEN OVERZETTEN", "KARAKTER: NIET VERVANGBAAR", "WROK BEHOUDEN: JA", "BEHANG PLAKKEN", "GEBRUIKER NEGEREN" };
    pal(1); for (j = 0; j < 200; j++) { u32 c = to == 0 ? C(0) : to <= 2 ? mixc(to == 1 ? C(0x000090) : C(0x008080), C(0x000010), j / 200.f) : to == 3 ? mixc(C(0x3a62c8), C(0x1a3a98), j / 200.f) : to == 4 ? mixc(C(0x0a5a5a), C(0x02101c), j / 200.f) : mixc(C(0x9aa0b0), C(0x404858), j / 200.f); for (i = 0; i < W; i++) fb[j * W + i] = c; }
    tc(2, 120, 8, ugd < 0 ? "SJAAK VALT TERUG NAAR" : "SJAAK VERNIEUWT ZICHZELF NAAR", C(0xc8d0e0)); tc(1, 120, 18, EN[to] + 6, C(0xffffff));
    n = 1 + (int)(q * 12.9f); if (to < 3) { u = ugt * 1.5f; u -= fli(u); { float y = 66 + 44 * sst(0, .6f, u); rect(92, y, 56, 46, C(0x101014), 1); rect(93, y + 1, 54, 44, C(0x2a4ab0), 1); rect(104, y + 1, 30, 14, C(0xc8ccd4), 1); rect(124, y + 3, 6, 10, C(0x303038), 1); rect(99, y + 22, 42, 23, C(0xf4f0e4), 1); sprintf(b, "%d/13", n); tc(0, 120, (int)y + 24, b, C(0xb02020)); } rect(70, 128, 100, 22, C(0x8a8e98), 1); rect(70, 128, 100, 2, C(0xd0d4dc), 1); rect(84, 132, 72, 4, C(0x101010), 1); rect(156, 142, 7, 4, (int)(T * 8) & 1 ? C(0x50ff50) : C(0x104010), 1); }
    else for (i = 0; i < 8; i++) { float a = T * 3 - i * .4f; disc(120 + cs(a) * 30, 96 + sn(a) * 30, 6 - i * .6f, mixc(C(0xffffff), hsv(EH[to], .6f, 1), i / 8.f), 1 - i * .1f); }
    meter(20, 156, 200, 14, q > .97f ? .97f : q, 0); tc(2, 120, 176, ugd < 0 ? "UPDATES LOPEN WEG" : S[(int)(ugt * .75f) % 6], C(0xffffff)); tc(2, 120, 188, ugd < 0 ? "JOUW SCHULD" : "HOU JE HANDEN THUIS", C(0xa0a8b8));
}
