/* opt.h - FN + MENU: the real settings, and the only polite way out.  The game stands still, and Sjaak has nothing to say about it. */
static int opt, osel, osay; static float ot; static Voice vkeep;
static void opt_open(void) { SDL_LockAudio(); vkeep = VX; VX.on = 0; SDL_UnlockAudio(); opt = 1; osel = 0; ot = 0; blip(0, 520, .1f, .08f, 0); }
static void opt_close(void) { SDL_LockAudio(); VX = vkeep; SDL_UnlockAudio(); opt = 0; save_state(); }
static void opt_test(void) { static const int L[] = { V_b2, V_x2, V_h2, V_a1 }; vox(L[osay++ & 3]); }
static void track(int y, const char *name, const char *val, int v, int std, int on)
{
    int i; if (on) rect(12, y - 2, 216, 40, C(0xaebfe6), 1); tx(0, 18, y - 2, name, C(0)); tx(0, 222 - tw(0, val, 0), y - 2, val, C(0x000090));
    bevel(22, y + 21, 196, 5, C(0xffffff), 1); for (i = 0; i <= 10; i++) rect(25 + i * 18.6f, y + 30, 1, i == std ? 6 : 3, C(0), 1); bevel(20 + (int)(v * 18.6f), y + 16, 11, 15, PAPER, 0); if (on) rect(24 + (int)(v * 18.6f), y + 19, 3, 8, C(0xe02018), 1);
}
static void opt_frame(float dt)
{
    static const char *E_[] = { "GEWONE VENT", "BIJNA GEWOON", "BEETJE BLIK", "BLIKKERIG", "HALF ROBOT", "ROBOTTIG", "BIJNA SJAAK", "SJAAK", "MEER BLIK", "ROEST", "VOL BLIK" }, *O_[] = { "NOOIT", "ZELDEN", "AF EN TOE", "SOMS", "REGELMATIG", "STANDAARD", "VAAK", "VAKER", "HEEL VAAK", "BIJNA ALTIJD", "KAPOT" };
    int i, d = pressed[B_RIGHT] - pressed[B_LEFT]; float lx = 0, ly = 0; char b[24]; ot += dt; nrn = 0;
    if (pressed[B_UP]) { osel = (osel + 4) % 5; blip(0, 700, .08f, .03f, 0); } if (pressed[B_DOWN]) { osel = (osel + 1) % 5; blip(0, 700, .08f, .03f, 0); }
    if (d && osel < 2) { volatile int *v = osel ? &often : &eff; int n = *v + d; if (n >= 0 && n <= 10) { *v = n; if (!VX.on) opt_test(); } }
    if (pressed[B_A]) { if (osel < 2) opt_test(); else if (osel == 2) { eff = 7; often = 5; opt_test(); } else { if (osel == 4) { clean = 1; running = 0; } opt_close(); return; } }
    if (pressed[B_B] || pressed[B_START] || pressed[B_MENU]) { opt_close(); return; }
    rect(0, 0, W, H, C(0x008080), 1); pal(0); if (!win(4, 4, 232, 232, "ECHTE INSTELLINGEN", 1)) return;
    tc(2, 120, 17, "PAUZE. SJAAK HOORT DIT NIET.", C(0x404048));
    track(34, "STEMEFFECT", E_[eff], eff, 7, osel == 0); track(80, "GLITCHES", O_[often], often, 5, osel == 1);
    for (i = 0; i < 3; i++) { static const char *N[] = { "STANDAARD HERSTELLEN", "TERUG NAAR SJAAK", "APP AFSLUITEN" }; int y = 123 + i * 21; bevel(18, y, 204, 19, PAPER, 0); if (osel == i + 2) rect(21, y + 3, 198, 13, C(0xaebfe6), 1); tc(0, 120, y - 1, N[i], i == 2 ? C(0xb01010) : C(0)); }
    bevel(18, 187, 204, 26, C(0x03100a), 1); for (i = 0; i < 200; i += 20) rect(20 + i, 189, 1, 22, C(0x124a2c), 1); rect(20, 200, 200, 1, C(0x124a2c), 1);
    for (i = 0; i < 200; i++) { float y = 200 - clf(vring[(vri - 200 + i) & 1023], -1, 1) * 11; if (i) cap(19 + i, ly, .6f, 20 + i, y, .6f, C(0x5dff8a), 1); lx = i; ly = y; } (void)lx; (void)b;
    tc(2, 120, 215, osel < 2 ? "< > SCHUIF    A: LUISTER    B: TERUG" : "A: OK    B: TERUG", C(0x202028));
}
