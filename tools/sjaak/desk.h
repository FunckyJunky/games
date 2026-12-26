/* desk.h - Sjaak builds his own system, one for every era: text mode, '95, XP, Vista and the future.  A mouse that works, and everything on it is a prank.
   D-pad moves, A clicks, B closes, START opens the menu.  In text mode: up and down choose a command, A types it.  The way out is in the menu, or he crashes by himself. */
enum { DW_NO, DW_PC, DW_BIN, DW_NET, DW_GAME, DW_FMT, DW_HELP, DW_FIND, DW_ERR, DW_SURE, DW_AD, DW_GAMES };
static int dwn, dph, dmenu, dopen, derr, dflee, dboom, dbg, dcl; static float dt_, dwt, mx = 120, my = 90, mhold, inv, bx, by, nx, ny, fp, didle, doff; static uint8_t dsw[6][9];
static const char *DI[7] = { "DEZE SJAAK", "PRULLENBAK", "INTERNET", "MIJNENVEGER", "NIET KLIKKEN", "HULP", "SPELLETJES" }, *DM[5] = { "ZOEKEN", "SPELLETJES", "SCREENSAVER", "UPGRADEN", "AFSLUITEN" };
static const int DI_W[7] = { DW_PC, DW_BIN, DW_NET, DW_GAME, DW_FMT, DW_HELP, DW_GAMES };
#define NDC 11
static float cz; static int dout; static int dnext, dsure, kev; static float adt, kx[6], kv[6]; static char dl[10][34]; static int dln, dcmd; static float dty; static const char *DC[NDC] = { "DIR", "HELP", "CD ..", "FORMAT C:", "BAL.EXE", "SLANG.EXE", "KRAT.EXE", "AVON.EXE", "RAAD.EXE", "UPGRADE", "EXIT" };
static void dos_put(const char *s) { if (dln == 9) { memmove(dl[0], dl[1], sizeof dl[0] * 8); dln = 8; } snprintf(dl[dln++], sizeof dl[0], "%s", s); }
static void dbtn(int x, int y, int w, const char *s, int hot);
#include "games.h"
static void desk_go(int k)
{
    gm = 0;
    static const int OS[7] = { 0, V_os2, V_os3, V_os5, V_os8, V_os4, V_os7 }; if (!k) k = ES[era]; desk = k; dph = dwn = dmenu = dopen = derr = dflee = dboom = dbg = dcl = dsure = kev = 0; dt_ = dwt = inv = didle = doff = 0; mx = 150; my = 90; bx = 28; by = 62; ui = 0; qn = 0;
    dln = 0; dcmd = 0; dty = -1; if (k == 5) { dos_put("SJAAK-DOS 6.66"); dos_put("(C) 1990 SJAAK. BLIJF ERAF."); dos_put(""); dph = 1; } cz = 0; dout = 0; if (!(dseen >> k & 1)) { start_(V_os1); then_(OS[k]); if (k != 5) then_(V_dk18); dseen |= 1 << k; } else { dph = 1; dt_ = 8; if (rn() % 3 == 0) start_(OS[k]); }
}
static void dos_run(void)
{
    char b[34]; snprintf(b, sizeof b, "C:/SJAAK>%s", DC[dcmd]); dos_put(b); dty = -1;
    switch (dcmd) { case 0: dos_put(" WROK     TXT   640K"); dos_put(" SCHELD   EXE   999K"); dos_put(" TRAAN    DAT     1K"); start_(V_cm1); break; case 1: dos_put(" HULP IS ONDERWEG."); dos_put(" (NIET WAAR)"); start_(V_cm2); break; case 2: dos_put(" ACHTER DEZE MAP: LEEGTE"); start_(V_cm4); break;
    case 3: dos_put(" JOUW SPULLEN: GEWIST"); dos_put(" SJAAKS SPULLEN: VEILIG"); shake = .6f; start_(V_dk8); break; case 4: case 5: case 6: dos_put(" LADEN... KRAKEN... KLAAR."); game_go(dcmd - 3); break; case 7: dos_put(" LADEN... KRAKEN... KLAAR."); game_go(21); break; case 8: dos_put(" RAAD EEN GETAL, 1 TOT 10"); snprintf(b, sizeof b, " JIJ: %d. FOUT. HET WAS 11.", 1 + (int)(rn() % 10)); dos_put(b); start_(V_cm3); break;
    case 9: snprintf(b, sizeof b, " LIJDEN: %d%%. TE WEINIG.", (int)minf(99, ep * 100.f / EGOAL)); dos_put(b); start_(V_ugn); break; default: dph = 2; doff = 0; start_(V_dk16); }
}
static void dos_press(int b)
{
    blip(2, 1, .12f, .02f, 0); if (dty >= 0) return; if (b == B_UP) dcmd = (dcmd + NDC - 1) % NDC; else if (b == B_LEFT) dcmd = (dcmd + NDC - 1) % NDC; else if (b == B_DOWN || b == B_RIGHT) dcmd = (dcmd + 1) % NDC; else if (b == B_A) dty = 0; else if (b == B_START) { dout = 1; } else if (b == B_B) dcmd = NDC - 1; else if (cur < 0 && rn() % 3 == 0) start_(pick(P_ERA0));
}
static void dos_draw(void)
{
    int i; char b[40]; for (i = 0; i < W * 200; i++) fb[i] = C(0); for (i = 0; i < dln; i++) tx(2, 8, 8 + i * 13, dl[i], C(0xb8c0b8));
    snprintf(b, sizeof b, "C:/SJAAK>%s", DC[dcmd]); if (dty >= 0) b[9 + (int)minf(dty * 14, strlen(DC[dcmd]))] = 0; i = tx(2, 8, 8 + dln * 13, b, C(0xffffff)); if ((int)(T * 4) & 1) rect(i + 2, 16 + dln * 13, 6, 2, C(0xffffff), 1);
    rect(0, 146, W, 1, C(0x405040), 1); for (i = 0; i < NDC; i++) { int X = 8 + (i % 4) * 58, Y = 150 + (i / 4) * 12; if (i == dcmd) rect(X - 3, Y - 1, 56, 12, C(0xb8c0b8), 1); tx(2, X, Y, DC[i], i == dcmd ? C(0) : C(0x90a090)); } tx(2, 8, 188, "OP/NEER: KIES     A: TYPEN", C(0x607060));
}
static void icon_xy(int i, float *x, float *y) { *x = i < 3 ? 34 : i < 6 ? 112 : 192; *y = 6 + (i % 3) * 57; if (i == 1) { *x = bx + 4; *y = by + 1; } }
static int in_(float x, float y, float w, float h) { return mx >= x && mx < x + w && my >= y && my < y + h; }
static void dopen_(int w)
{
    dwn = w; dwt = 0; dopen++; dmenu = 0; blip(0, 620, .1f, .05f, 0);
    if (dopen > 9 && rn() % 3 == 0) { dph = 3; doff = 0; start_(V_dk17); return; }
    if (desk == 3 && w != DW_SURE && w <= DW_FIND && dsure < 2) { dnext = w; dwn = DW_SURE; dsure++; start_(dsure == 1 ? V_ed1 : V_cm6); return; } dsure = 0;
    if (desk == 4 && w <= DW_HELP) { int r_ = rn() % 4; if (r_ == 0) { dwn = DW_AD; adt = 5; start_(V_ee2); return; } if (r_ == 1) { dwn = DW_PC + (w + rn() % 3) % 6; start_(V_cm5); if (dwn == DW_GAME) { memset(dsw, 0, sizeof dsw); dboom = 0; } if (dwn == DW_FMT) { fp = 0; nx = 150; ny = 120; } return; } }
    switch (w) { case DW_PC: start_(V_dk1); break; case DW_NET: start_(V_dk4); break; case DW_GAME: memset(dsw, 0, sizeof dsw); dboom = 0; break; case DW_FMT: fp = 0; nx = 150; ny = 120; start_(V_dk7); break; case DW_HELP: start_(V_dk13); break; case DW_FIND: start_(V_dk14); break; case DW_ERR: derr = 1; start_(V_dk10); break; default: break; }
}
static void desk_click(void)
{
    int i; float x, y; blip(2, 1, .15f, .02f, 0); dcl++; for (i = 0; i < kev; i++) if (in_(kx[i] - 12, 158, 24, 24)) { if (kev < 6) { kx[kev] = kx[i]; kv[kev] = -kv[i] * 1.2f; kev++; } blip(0, 1200, .2f, .08f, -4); if (cur < 0 || kev == 2) start_(V_ec3); return; }
    if (dmenu) { for (i = 0; i < 5; i++) if (in_(2, 80 + i * 19, 116, 19)) { dmenu = 0; if (i == 0) dopen_(DW_FIND); else if (i == 1) dopen_(DW_GAMES); else if (i == 2) { desk = 0; hush(); sav_go(0); } else if (i == 3) start_(V_ugn); else { dph = 2; doff = 0; dwn = 0; start_(V_dk16); } return; } dmenu = 0; return; }
    if (in_(0, 179, 62, 22)) { dmenu = 1; return; }
    if (dwn == DW_ERR) { if (derr >= 13) { dwn = 0; start_(V_dk12); shake = .5f; } else { derr += 2; blip(0, 300 + derr * 30, .2f, .12f, 0); if (derr == 3) start_(V_dk11); } return; }
    if (dwn == DW_SURE) { int sw = dsure & 1; if (in_(sw ? 40 : 128, 122, 72, 20)) { i = dnext; dwn = 0; dopen_(i); } else if (in_(sw ? 128 : 40, 122, 72, 20)) { dwn = 0; dsure = 0; } return; }
    if (dwn == DW_AD) { if (adt <= 0 && in_(70, 136, 100, 20)) dwn = 0; else if (adt > 0) adt = minf(5, adt + 1); return; }
    if (dwn && in_(210, 22, 22, 20)) { dwn = 0; if (desk == 1 && rn() % 4 == 0) { dph = 0; dt_ = 0; start_(V_eb4); } return; }
    if (dwn == DW_GAME && in_(48, 48, 144, 96)) { if (dboom) { memset(dsw, 0, sizeof dsw); dboom = 0; return; } dsw[(int)(my - 48) / 16][(int)(mx - 48) / 16] = 1; dboom = 1; dwt = 0; shake = 1; blip(2, 1, .8f, .5f, 0); blip(1, 90, .9f, .5f, -3); start_(V_dk6); return; }
    if (dwn == DW_FMT && fp < 100) { if (in_(nx - 22, ny, 44, 20)) { dwn = 0; start_(V_dk9); return; } if (in_(38, 120, 56, 20)) { fp = 100; dwt = 0; start_(V_dk8); shake = .6f; return; } }
    if (dwn == DW_GAMES) for (i = 0; i < 6 && GE[era][i]; i++) if (in_(20, 43 + i * 19, 200, 19)) { game_go(GE[era][i]); return; }
    if (dwn == DW_HELP && dwt > 2) { dwn = 0; inv = 14; start_(V_dk15); return; }
    if (dwn && in_(10, 24, 220, 140)) return;
    for (i = 0; i < 7; i++) { icon_xy(i, &x, &y); if (in_(x - 26, y - 2, 52, 44)) { dopen_(DI_W[i]); return; } }
    if (++dbg % 3 == 1 && cur < 0) start_(V_dk19);
}
static void desk_press(int b)
{
    if (dout) return; if (gm) { if (b == B_START && gst != 1) { gm = 0; hush(); dout = 1; return; } game_press(b); return; }
    didle = 0; if (desk == 5 && dph == 1) { dos_press(b); return; } if (dph == 2 || dph == 3) return; if (dph == 0) { if (dt_ > 1.2f && b == B_A) dt_ = maxf(dt_, 5); return; }
    switch (b) { case B_A: desk_click(); break; case B_B: if (dmenu) dmenu = 0; else if (dwn == DW_ERR) desk_click(); else if (dwn == DW_SURE) { dwn = 0; dsure = 0; } else if (dwn == DW_AD) desk_click(); else if (dwn) dwn = 0; else dmenu = 1; break; case B_START: dout = 1; dwn = dmenu = 0; blip(0, 300, .1f, .15f, 3); break; case B_MENU: dmenu = !dmenu; break; case B_L: case B_R: if (cur < 0) start_(pick(EPOOL[era])); break; case B_X: case B_Y: if (dwn != DW_ERR) dopen_(DW_ERR); else desk_click(); break; default: break; }
}
static void desk_think(float dt)
{
    float vx = 0, vy = 0, s, d; if (dout) { cz -= dt * 1.9f; if (cz <= 0) { cz = 0; desk = 0; dout = 0; gm = 0; after = 0; since = 0; } return; } cz = minf(1, cz + dt * (cz < .02f ? .05f : 1.5f)); if (gm) { game_think(dt); return; } if (dt_ > 150 && cur < 0 && dph == 1) { dph = 3; doff = 0; dwn = 0; start_(V_dk17); } dt_ += dt; dwt += dt; didle += dt; since = 0;
    if (dph == 0) { if (dt_ > 5.5f) dph = 1; return; }
    if (desk == 5 && dph == 1) { if (dty >= 0) { int a = (int)(dty * 14); dty += dt; if ((int)(dty * 14) != a) blip(2, 1, .10f, .015f, 0); if (dty * 14 > strlen(DC[dcmd]) + 4) dos_run(); } if (didle > 40 && cur < 0) { dph = 3; doff = 0; start_(V_dk17); } return; }
    if (dph >= 2) { doff += dt; if (doff > 2.5f && cur < 0) dout = 1; return; }
    if (btn[B_LEFT] || pressed[B_LEFT]) vx--; if (btn[B_RIGHT] || pressed[B_RIGHT]) vx++; if (btn[B_UP] || pressed[B_UP]) vy--; if (btn[B_DOWN] || pressed[B_DOWN]) vy++;
    if (vx || vy) { mhold += dt; didle = 0; } else mhold = 0; s = (62 + 120 * cl01(mhold * 2.2f)) * dt; if (vx && vy) s *= .72f; if (inv > 0) { inv -= dt; vx = -vx; } mx = clf(mx + vx * s, 0, 237); my = clf(my + vy * s, 0, 196);
    if (desk == 2 && dt_ > 14 && !kev) { kev = 1; kx[0] = -14; kv[0] = 17; } { int i; for (i = 0; i < kev; i++) { kx[i] += kv[i] * dt; if (kx[i] > 228) kv[i] = -absf(kv[i]); if (kx[i] < 12) kv[i] = absf(kv[i]); } } if (dwn == DW_AD) adt -= dt;
    d = sqrtf((mx - bx) * (mx - bx) + (my - by - 16) * (my - by - 16)); if (d < 27 && dflee < 6 && !dwn && !dmenu && dph == 1) { dflee++; bx = 30 + rn() % 180; by = 8 + rn() % 126; if (absf(bx - mx) < 50) bx = mx < 120 ? 196 : 40; blip(0, 500, .2f, .12f, 9); if (dflee == 1) start_(V_dk2); else if (dflee == 3) start_(V_dk3); }
    if (dwn == DW_FMT && fp < 100) { fp += dt * 6; if (fp >= 100) { fp = 100; dwt = 0; start_(V_dk8); shake = .6f; } else { float ax = nx - mx, ay = ny + 10 - my; d = sqrtf(ax * ax + ay * ay) + .1f; if (d < 46) { nx += ax / d * 128 * dt; ny += ay / d * 128 * dt; } nx = clf(nx, 40, 202); ny = clf(ny, 62, 138); if (d < 60 && (nx <= 41 || nx >= 201) && (ny <= 63 || ny >= 137) && d < 20) { nx = 120; ny = 90; blip(0, 700, .2f, .1f, 9); } } }
    if (dwn == DW_NET) { if (dwt < 6.4f && dwt > .4f) { int k = (int)(dwt * 9), k0 = (int)((dwt - dt) * 9); if (k != k0) { if (dwt < 2) blip(0, 600 + (k * 37 % 5) * 130, .12f, .08f, 0); else { blip(2, 1, .13f, .12f, 0); blip(0, 1000 + (k * 53 % 7) * 210, .07f, .1f, (k & 1) ? 3 : -3); } } } if (dwt >= 6.4f && dwt - dt < 6.4f) start_(V_dk5); }
    if (didle > 40 && cur < 0) { dph = 3; doff = 0; dwn = 0; start_(V_dk17); }
}
#define dwin(x, y, w, h, t) win(x, y, w, h, t, 1)
static void dbtn(int x, int y, int w, const char *s, int hot) { if (desk == 1) { btnw(x, y, w, s, hot); return; } rect(x + 1, y, w - 2, 20, C(0x204a8a), 1); rect(x, y + 1, w, 18, C(0x204a8a), 1); rect(x + 1, y + 1, w - 2, 18, hot ? C(0xf8c060) : C(0xffffff), 1); rect(x + 2, y + 2, w - 4, 16, hot ? C(0xfff0c8) : C(0xf4f3ec), 1); tc(0, x + w / 2, y, s, C(0)); }
static void schroef(float x, float y, float s, float t) { int i; float w = sn(t * 3) * 2; for (i = 0; i < 7; i++) cap(x - (5 - i * .55f) * s + w * i * .15f, y + (6 + i * 4) * s, 1.5f * s, x + (5 - i * .55f) * s + w * i * .15f, y + (4 + i * 4) * s, 1.5f * s, i & 1 ? C(0x8a929e) : C(0xc4ccd8), 1); tri(x - 2 * s + w, y + 32 * s, x + 2 * s + w, y + 32 * s, x + w, y + 38 * s, C(0x8a929e), 1);
    ell(x, y, 13 * s, 8 * s, C(0x5a626e), 1); ell(x, y - 1, 12 * s, 7 * s, C(0xb4bcc8), 1); disc(x - 5 * s, y - 2 * s, 4 * s, C(0xffffff), 1); disc(x + 5 * s, y - 2 * s, 4 * s, C(0xffffff), 1); disc(x - 5 * s + sn(t) * 1.6f * s, y - 1.4f * s, 1.7f * s, C(0), 1); disc(x + 5 * s + sn(t) * 1.6f * s, y - 1.4f * s, 1.7f * s, C(0), 1); }
static void dicon(int i, float x, float y)
{
    switch (i) {
    case 0: bevel((int)x - 14, (int)y, 28, 22, C(0xc3c3c3), 0); rect(x - 11, y + 3, 21, 15, C(0x101418), 1); disc(x, y + 10, 5.5f, C(0x801008), 1); disc(x, y + 10, 2.2f, C(0xffa040), 1); rect(x - 9, y + 22, 18, 4, C(0x9a9a9a), 1); break;
    case 1: { int k; tri(x - 11, y + 6, x + 11, y + 6, x + 7, y + 27, C(0x9ab8d0), 1); tri(x - 11, y + 6, x - 7, y + 27, x + 7, y + 27, C(0x9ab8d0), 1); for (k = -1; k < 2; k++) cap(x + k * 6, y + 9, .7f, x + k * 4, y + 24, .7f, C(0x5a7890), 1); ell(x, y + 5, 12, 4, C(0x5a7890), 1); ell(x, y + 4, 10, 2.6f, C(0x2a3a48), 1); if (dflee && dflee < 6) { cap(x - 5, y + 27, 1.3f, x - 6 + sn(T * 20) * 4, y + 33, 1.3f, C(0x2a3a48), 1); cap(x + 5, y + 27, 1.3f, x + 6 - sn(T * 20) * 4, y + 33, 1.3f, C(0x2a3a48), 1); } break; }
    case 2: disc(x, y + 13, 13, C(0x1a4a9a), 1); disc(x, y + 13, 12, C(0x3a8ae0), 1); ell(x - 4, y + 9, 5, 4, C(0x4ab04a), 1); ell(x + 5, y + 17, 4, 5, C(0x4ab04a), 1); ell(x - 6, y + 19, 3, 2, C(0x4ab04a), 1); ell(x - 4, y + 6, 4, 2, C(0xffffff), .5f); break;
    case 3: { int k; for (k = 0; k < 4; k++) { float a = k * .785f; cap(x - cs(a) * 13, y + 13 - sn(a) * 13, 1.2f, x + cs(a) * 13, y + 13 + sn(a) * 13, 1.2f, C(0x101010), 1); } disc(x, y + 13, 9, C(0x181818), 1); disc(x - 3, y + 10, 2.5f, C(0xffffff), 1); break; }
    case 4: rect(x - 13, y + 1, 26, 25, C(0x18181c), 1); rect(x - 12, y + 2, 24, 23, C(0xb02020), 1); rect(x - 7, y + 2, 13, 8, C(0xc8ccd4), 1); rect(x + 1, y + 3, 3, 6, C(0x303038), 1); rect(x - 9, y + 13, 18, 12, C(0xf4f0e4), 1); tc(2, (int)x, (int)y + 14, "!!!", C(0xb02020)); break;
    case 6: rect(x - 15, y + 5, 30, 18, C(0x303440), 1); rect(x - 14, y + 6, 28, 16, C(0x8a90a0), 1); rect(x - 11, y + 13, 9, 3, C(0x202020), 1); rect(x - 8, y + 10, 3, 9, C(0x202020), 1); disc(x + 5, y + 17, 2.4f, C(0xe02018), 1); disc(x + 10, y + 12, 2.4f, C(0x30b040), 1); cap(x, y + 5, 1, x + 4, y - 1, 1, C(0x303440), 1); break;
    default: schroef(x, y + 7, .62f, T); break;
    }
}
static void desk_draw(void)
{
    int i, j; float x, y, q, bt = dph == 0 ? dt_ : 99; char b[40]; nrn = 0; pal(1);
    if (gm) { game_draw(); if (shake > 0) shift((int)((rnd((int)(T * 40), 1) - .5f) * 12 * shake), (int)((rnd((int)(T * 40), 2) - .5f) * 9 * shake)); return; }
    if (desk == 5 && dph == 1) { dos_draw(); return; }
    if (dph == 2) { for (i = 0; i < W * H; i++) fb[i] = desk == 1 || desk == 5 ? C(0) : desk == 2 ? C(0x3a62c8) : desk == 3 ? C(0x0a3a44) : desk == 6 ? C(0x000080) : C(0x303440); if (desk == 1 || desk == 5) { tc(0, 120, 78, "HET IS NU VEILIG OM DE", C(0xf08a18)); tc(0, 120, 98, "GEBRUIKER UIT TE ZETTEN.", C(0xf08a18)); } else { rect(0, 0, W, 34, C(0x0a2a90), 1); rect(0, 34, W, 2, C(0xf0a850), 1); rect(0, 166, W, 34, C(0x0a2a90), 1); rect(0, 164, W, 2, C(0xf0a850), 1); tc(0, 120, 84, "SJAAK LOGT JE UIT...", C(0xffffff)); tc(2, 120, 108, "VOORGOED, ALS HET KAN", C(0xc8d8ff)); } return; }
    if (dph == 3) { for (i = 0; i < W * H; i++) fb[i] = C(0x0000a8); rect(88, 24, 64, 18, C(0xc3c3c3), 1); tc(0, 120, 23, "SJAAK", C(0x0000a8)); tx(0, 14, 54, "Fatale fout in", C(0xffffff)); tx(0, 14, 72, "GEBRUIKER.EXE", C(0xffffff)); tx(2, 14, 100, "* DRUK OP EEN TOETS OM TE HUILEN", C(0xffffff)); tx(2, 14, 114, "* DRUK NOG EENS OM HARDER", C(0xffffff)); tx(2, 14, 128, "  TE HUILEN", C(0xffffff)); snprintf(b, sizeof b, "0x%08X : 0x%08X", hsh((int)(T * 6), 1), hsh((int)(T * 6), 2)); tx(2, 14, 152, b, C(0xa8b8ff)); if ((int)(T * 2) & 1) rect(14, 172, 8, 3, C(0xffffff), 1); return; }
    /* wallpaper, put up strip by strip */
    for (j = 0; j < 200; j++) for (i = 0; i < W; i++) { u32 c = C(0x008080); if (desk == 2) { float h1 = 122 - sn(i * .013f + .5f) * 22; c = j < h1 ? mixc(C(0x3a78e0), C(0xb8dcff), j / 130.f) : mixc(C(0x74c038), C(0x2a7a18), (j - h1) / 80.f); } else if (desk == 3) { float d = j - 96 - sn(i * .02f + T * .15f) * 34; c = mixc(C(0x0a5a62), C(0x021420), j / 200.f); if (d > -30 && d < 30) c = mixc(c, C(0x80ffc8), .5f * (1 - absf(d) / 30)); } else if (desk == 4) { float m1 = 108 - absf(sn(i * .021f + 1)) * 46 - absf(sn(i * .057f)) * 12, m2 = 140 - absf(sn(i * .017f + 2.6f)) * 40; c = j > m2 ? mixc(C(0x3a3a68), C(0x141430), (j - m2) / 60.f) : j > m1 ? mixc(j < m1 + 9 ? C(0xffffff) : C(0x8a88b8), C(0x5a5890), cl01((j - m1) / 50.f)) : mixc(C(0x8ab0e8), C(0xffd0c0), j / 110.f); } else if (desk == 6) c = C(0xc0c0c0); if (bt < 3 && ((i / 40 + j / 40 * 5) % 30) * .1f > bt - .3f) c = ((i >> 3) ^ (j >> 3)) & 1 ? C(0x202428) : C(0x2a3036); fb[j * W + i] = c; }
    if (desk == 2 && bt > 3) { for (i = 0; i < 3; i++) { x = i * 96 + sn(T * .05f + i) * 20 + 30; y = 28 + i * 14; ell(x, y, 24, 6, C(0xffffff), .85f); ell(x - 6, y - 5, 12, 6, C(0xffffff), .85f); ell(x + 9, y - 3, 10, 5, C(0xffffff), .85f); } rect(196, 100, 3, 34, C(0x6a4a28), 1); rect(178, 92, 40, 16, C(0xf4f0e0), 1); tc(2, 198, 95, "TE KOOP", C(0xb02020)); }
    if (desk == 6 && bt > 3) { win(2, 2, 236, 174, "PROGRAMMABEHEER", 1); }
    if (desk == 4 && bt > 3) for (i = 0; i < 2; i++) { int k; x = 70 + i * 62 + sn(T * .2f + i) * 10; y = 40 + (i & 1) * 34; for (k = 0; k < 4; k++) { float u = T * .5f + rnd(i, k); u -= fli(u); rect(x - 18 + k * 11, y + 6 + u * 60, 7, 6, C(0xffffff), .8f * (1 - u)); } ell(x, y, 25, 8, C(0xf0eaff), .9f); ell(x - 6, y - 7, 12, 8, C(0xf0eaff), .9f); ell(x + 8, y - 4, 11, 6, C(0xf0eaff), .9f); }
    if (desk == 1 && bt > 3) { tc(1, 170, 128, "95", C(0x007070)); }
    for (i = 0; i < 7; i++) { float tq = bt - 3 - i * .28f; if (tq < 0) continue; q = tq < .35f ? tq / .35f : 1; icon_xy(i, &x, &y); if (desk == 6) y += 14 - (y > 100 ? 8 : 0); y -= (1 - q * q) * (y + 50); if (tq < .4f && tq > .32f && dph == 0) blip(1, 140, .25f, .06f, -3); dicon(i, x, y); { int w = tw(2, DI[i], 0); if (desk != 1 && desk != 6) tc(2, (int)x + 1, (int)y + 31, DI[i], C(0x103010)); if (in_(x - 26, y - 2, 52, 44) && dph == 1 && !dwn) rect(x - w / 2 - 2, y + 30, w + 4, 11, C(0x0a2a90), 1); tc(2, (int)x, (int)y + 30, DI[i], desk == 6 && !(in_(x - 26, y - 2, 52, 44) && dph == 1 && !dwn) ? C(0) : C(0xffffff)); } }
    q = cl01((bt - 2.2f) * 2); y = 200 - 22 * q; if (desk == 1) { bevel(-2, (int)y, 244, 24, C(0xc3c3c3), 0); bevel(3, (int)y + 3, 56, 17, C(0xc3c3c3), dmenu); disc(12, y + 11, 4, C(0xe02018), 1); tx(0, 20, (int)y + 1, "START", C(0)); bevel(186, (int)y + 3, 50, 17, C(0xc3c3c3), 1); }
    else if (desk == 6) { rect(4, y + 1, 54, 19, C(0xffffff), 1); rect(5, y + 2, 52, 17, C(0x000080), 1); tc(0, 31, (int)y, "MENU", C(0xffffff)); }
    else if (desk == 3) { for (i = 0; i < 22; i++) rect(0, y + i, W, 1, i < 10 ? mixc(C(0x5a7a80), C(0x2a4048), i / 10.f) : mixc(C(0x081418), C(0x10282e), (i - 10) / 12.f), 1); disc(14, y + 11, 11, C(0x0a2a34), 1); disc(14, y + 11, 9.5f, C(0x2a90a8), 1); ell(14, y + 7, 7, 4, C(0xffffff), .45f); disc(14, y + 12, 3.4f, C(0xe02018), 1); tx(0, 28, (int)y + 1, "SJAAK", C(0xffffff)); }
    else if (desk == 4) { static const u32 K[5] = { 0xff40a0ff, 0xff50d070, 0xffffb030, 0xffff6070, 0xffa070ff }; rect(4, y + 3, 172, 20, C(0xffffff), .55f); disc(16, y + 10, 8, C(0xc8ccd4), 1); disc(16, y + 10, 6, C(0x801008), 1); disc(16, y + 10, 2.4f, C(0xffb050), 1); tx(2, 29, (int)y + 7, "SJAAK", C(0x303038)); for (i = 0; i < 5; i++) { float X = 76 + i * 21, d = absf(mx - X), r = 7.5f + (my > 160 && d < 30 ? (30 - d) * .22f : 0); rect(X - r, y + 19 - r * 2, r * 2, r * 2, K[i], 1); rect(X - r, y + 19 - r * 2, r * 2, r * .8f, C(0xffffff), .35f); } }
    else { for (i = 0; i < 22; i++) rect(0, y + i, W, 1, mixc(C(0x3a80f0), C(0x1a4ac0), i / 21.f), 1); rect(0, y, 58, 22, C(0x2a7a20), 1); rect(0, y + 1, 57, 9, C(0x58b848), 1); rect(0, y + 10, 57, 11, C(0x3c9830), 1); disc(10, y + 11, 4, C(0xe02018), 1); tx(0, 17, (int)y + 1, "start", C(0xffffff)); rect(182, y, 58, 22, C(0x18a0e8), 1); }
    { struct tm *t_ = nowt(); if ((int)(T / 25) % 5 == 4) snprintf(b, sizeof b, "25:%02d", 61 + (int)(T / 9) % 38); else snprintf(b, sizeof b, "%02d:%02d", t_->tm_hour, t_->tm_min); }                    /* now and then: time zone Sjaak */ tc(0, 211, (int)y + 1, b, desk == 1 || desk == 6 ? C(0x101018) : C(0xffffff));
    if (inv > 0) tc(2, 120, (int)y + 6, "MUIS: SPIEGEL", desk == 1 ? C(0x900000) : C(0xffffff));
    if (dph == 0) { if (dwin(50, 66, 140, 48, "SJAAK BOUWT...")) meter(60, 90, 120, 14, dt_ / 5.5f, 0); tri(196, 60 + sn(T * 14) * 12, 214, 50 + sn(T * 14) * 12, 212, 66 + sn(T * 14) * 12, C(0x8a929e), 1); cap(190, 92, 2, 205, 60 + sn(T * 14) * 12, 2, C(0x8a5a28), 1); return; }
    switch (dwn) {
    case DW_PC: if (dwin(10, 24, 220, 140, "DEZE SJAAK")) { static const char *N[] = { "SCHIJF C:", "SCHIJF D:", "SCHIJF E:", "JOUW BREIN" }, *V[] = { "WROK", "OUDE KOEIEN", "SCHELDWOORDEN", "LEEG" }; static const float P[] = { .99f, .8f, 1, .02f }; for (i = 0; i < 4; i++) { tx(0, 20, 42 + i * 29, N[i], C(0)); tx(2, 222 - tw(2, V[i], 0), 47 + i * 29, V[i], C(0x404048)); bevel(20, 60 + i * 29, 202, 8, C(0xffffff), 1); rect(22, 62 + i * 29, 198 * P[i], 4, P[i] > .9f ? C(0xd02020) : C(0x2050c0), 1); } } break;
    case DW_BIN: if (dwin(10, 24, 220, 140, "PRULLENBAK")) { static const char *N[] = { "JE_DIPLOMA.JPG", "ZELFVERTROUWEN.DOC", "GOEDE_VOORNEMENS.TXT", "HANDLEIDING_SJAAK.PDF", "JE_EX.ZIP" }; for (i = 0; i < 5; i++) { rect(20, 47 + i * 20, 10, 13, C(0x606870), 1); rect(21, 48 + i * 20, 8, 11, C(0xffffff), 1); tx(0, 36, 43 + i * 20, N[i], C(0)); } tx(2, 20, 149, "LEGEN IS NIET MOGELIJK: TE ZIELIG", C(0x900000)); } break;
    case DW_NET: if (dwin(10, 24, 220, 140, "INBELLEN")) { q = cl01(dwt / 6.4f); if (dwt < 6.4f) { tc(0, 120, 46, dwt < 2 ? "NUMMER KIEZEN..." : dwt < 4.2f ? "PIEPEN EN KRAKEN..." : "BIJNA. ECHT WAAR.", C(0)); disc(48, 92, 14, C(0x3a8ae0), 1); disc(192, 92, 14, C(0x9a9aa4), 1); for (i = 0; i < 6; i++) disc(70 + i * 20, 92 + sn(T * 9 + i) * 6, 3, ((int)(T * 8) % 6) == i ? C(0xe02018) : C(0x6a7078), 1); meter(30, 120, 180, 16, q, 0); snprintf(b, sizeof b, "SNELHEID: %d LETTERS PER UUR", 3 + (int)(T * 3) % 4); tc(2, 120, 144, b, C(0x404048)); } else { cap(80, 74, 7, 160, 74, 7, C(0x202428), 1); disc(80, 82, 13, C(0x202428), 1); disc(160, 82, 13, C(0x202428), 1); tc(0, 120, 104, "\"HALLO? WIE IS DAAR?\"", C(0x900000)); tc(0, 120, 128, "VERBINDING VERBROKEN", C(0)); } } break;
    case DW_GAME: if (dwin(40, 24, 190, 140, dboom ? "BOEM" : "MIJNENVEGER")) { for (j = 0; j < 6; j++) for (i = 0; i < 9; i++) { int X = 48 + i * 16, Y = 48 + j * 16; if (dboom && dwt > .05f + ((i * 5 + j * 11) % 17) * .05f) { rect(X, Y, 16, 16, C(0x808080), 1); rect(X + 1, Y + 1, 15, 15, dsw[j][i] ? C(0xe02018) : C(0xb8b8b8), 1); disc(X + 8, Y + 8, 4.4f, C(0x101010), 1); cap(X + 3, Y + 8, .7f, X + 13, Y + 8, .7f, C(0x101010), 1); cap(X + 8, Y + 3, .7f, X + 8, Y + 13, .7f, C(0x101010), 1); rect(X + 6, Y + 6, 2, 2, C(0xffffff), 1); } else bevel(X, Y, 16, 16, C(0xc3c3c3), 0); } tx(2, 48, 148, dboom ? "SCORE: 0   RECORD: 0" : "KIES EEN VAKJE. SUCCES.", C(0)); } break;
    case DW_FMT: if (dwin(10, 24, 220, 140, "SCHIJF WISSEN")) { snprintf(b, sizeof b, "%d%% GEWIST", (int)fp); if (fp < 100) { tc(0, 120, 41, "ALLES WISSEN?", C(0)); dbtn(38, 120, 56, "JA", in_(38, 120, 56, 20)); dbtn((int)nx - 22, (int)ny, 44, "NEE", in_(nx - 22, ny, 44, 20)); } else { tc(1, 120, 66, "LEEG", C(0xd02020)); tc(2, 120, 116, "SJAAK VOELT ZICH LICHTER", C(0x404048)); } meter(20, 144, 130, 14, fp / 100, 0); tx(2, 156, 147, b, C(0)); } break;
    case DW_HELP: q = pop(dwt); schroef(190, 118 + (1 - q) * 90, 1.25f, T); if (dwt > .4f) { rect(20, 40, 150, 72, C(0x202020), 1); rect(21, 41, 148, 70, C(0xffffe0), 1); tri(150, 111, 164, 111, 172, 122, C(0xffffe0), 1); tx(0, 28, 42, "ZO TE ZIEN DOE", C(0)); tx(0, 28, 59, "JE IETS. STOP", C(0)); tx(0, 28, 76, "DAARMEE.", C(0)); tx(2, 28, 97, "A: BEDANKT, SCHROEF", C(0x2040a0)); } break;
    case DW_FIND: if (dwin(10, 24, 220, 140, "ZOEKEN: JE TALENT")) { x = 120 + sn(T * 2.1f) * 60; y = 84 + sn(T * 3.3f) * 18; bevel(20, 46, 200, 74, C(0xffffff), 1); if (dwt < 2.6f) { for (i = 0; i < 5; i++) tx(2, 28, 52 + i * 13, i & 1 ? "C:/JIJ/NIKS/NOPPES" : "C:/JIJ/NADA/LEEG", C(0xa0a4ac)); ring(x, y, 13, 3, C(0x404850), 1); disc(x, y, 11, C(0xb8e0ff), .5f); cap(x + 10, y + 10, 3, x + 20, y + 21, 3, C(0x8a5a28), 1); } else { tc(0, 120, 60, "0 RESULTATEN", C(0xd02020)); tc(2, 120, 88, "BEDOELDE JE: \"TEKORT\"?", C(0x2040a0)); } tx(2, 20, 130, "DOORZOCHT: ALLES. ECHT ALLES.", C(0)); tx(2, 20, 146, "TIP: BEGIN OPNIEUW, BIJ JE GEBOORTE", C(0x404048)); } break;
    case DW_ERR: for (i = 0; i < derr; i++) { int X = 14 + (i * 47) % 74, Y = 8 + (i * 31) % 86; if (dwin(X, Y, 150, 76, "FOUT")) { disc(X + 22, Y + 34, 10, C(0xd02020), 1); cap(X + 18, Y + 30, 1.4f, X + 26, Y + 38, 1.4f, C(0xffffff), 1); cap(X + 26, Y + 30, 1.4f, X + 18, Y + 38, 1.4f, C(0xffffff), 1); { static const char *N[] = { "FOUT: JIJ", "FOUT IN FOUT", "NOG EEN FOUT", "FOUT GELUKT", "TE VEEL KLIK" }; tx(0, X + 40, Y + 24, N[i % 5], C(0)); } dbtn(X + 50, Y + 50, 50, "OK", i == derr - 1 && in_(X + 50, Y + 50, 50, 20)); } } break;
    }
    if (dwn == DW_GAMES && dwin(10, 24, 220, 140, "SPELLETJES")) for (i = 0; i < 6 && GE[era][i]; i++) { int k = GE[era][i] - 1, on = in_(20, 43 + i * 19, 200, 19); rect(20, 43 + i * 19, 200, 18, on ? C(0x0a2a90) : C(0xffffff), 1); tx(0, 28, 41 + i * 19, GN[k], on ? C(0xffffff) : C(0)); if (gbest[k]) { snprintf(b, sizeof b, "TOP %d", gbest[k]); tx(2, 214 - tw(2, b, 0), 46 + i * 19, b, on ? C(0xc0d0ff) : C(0x606870)); } }
    if (dwn == DW_SURE && dwin(24, 40, 192, 110, "SJAAKBEHEER")) { int sw = dsure & 1; tri(46, 62, 32, 88, 60, 88, C(0xf0c020), 1); tc(0, 46, 68, "!", C(0)); tx(0, 72, 62, dsure == 1 ? "WEET JE HET" : "ECHT HEEL", C(0)); tx(0, 72, 80, "ZEKER?", C(0)); tx(2, 34, 104, dsure == 1 ? "HIJ VRAAGT HET MAAR EEN KEER" : "DIT WAS GELOGEN", C(0x606870)); dbtn(sw ? 40 : 128, 122, 72, "JA", in_(sw ? 40 : 128, 122, 72, 20)); dbtn(sw ? 128 : 40, 122, 72, "NEE", in_(sw ? 128 : 40, 122, 72, 20)); }
    if (dwn == DW_AD && dwin(20, 26, 200, 138, "ALLEEN VANDAAG")) { rect(26, 46, 188, 82, hsv(T * .1f, .55f, .9f), 1); star(56, 84, 22 + sn(T * 5) * 3, C(0xffe040)); tx(0, 88, 54, "KLIKKEN?", C(0)); tx(0, 88, 72, "9 EURO!", C(0xb01010)); tx(2, 88, 96, "NIET KLIKKEN: 12 EURO", C(0)); tx(2, 88, 110, "4,9 STERREN (VAN SJAAK)", C(0)); if (adt > 0) snprintf(b, sizeof b, "NOG %d...", (int)adt + 1); else snprintf(b, sizeof b, "SLUITEN"); dbtn(70, 136, 100, b, adt <= 0 && in_(70, 136, 100, 20)); }
    for (i = 0; i < kev; i++) kevin(kx[i], 168 + sn(T * 8 + i) * 2, T + i, .85f);
    if (dmenu) { if (desk == 1) bevel(0, 78, 120, 101, C(0xc3c3c3), 0); else { rect(0, 78, 120, 101, C(0x1a4ac0), 1); rect(2, 80, 116, 97, C(0xffffff), 1); } for (i = 0; i < 5; i++) { int on = in_(2, 80 + i * 19, 116, 19); if (on) rect(2, 80 + i * 19, 115, 19, C(0x0a2a90), 1); tx(0, 12, 79 + i * 19, DM[i], on ? C(0xffffff) : i == 4 ? C(0xb01010) : C(0)); } }
    tri(mx - 1, my - 2, mx - 1, my + 14, mx + 11, my + 10, C(0), 1); tri(mx, my, mx, my + 12, mx + 8.5f, my + 9, C(0xffffff), 1); cap(mx + 4, my + 10, 1.8f, mx + 7, my + 16, 1.8f, C(0), 1); cap(mx + 4, my + 9, .9f, mx + 6.6f, my + 15, .9f, C(0xffffff), 1);
    if (shake > 0) shift((int)((rnd((int)(T * 40), 1) - .5f) * 14 * shake), (int)((rnd((int)(T * 40), 2) - .5f) * 10 * shake));
}
static void cam(void)                                                               /* the camera: from his whole face into the little screen, and back */
{
    static u32 a[W * 200], p[W * 200]; float q = cz * cz * (3 - 2 * cz), rx = 10 * (1 - q), ry = 126 * (1 - q), rw = 220 + 20 * q, rh = 70 + 130 * q, sx = rw / 220, sy = rh / 70; int x, y;
    if (cz >= 1) return; memcpy(a, fb, sizeof a); memcpy(fb, panel, sizeof p); lens(&F, minf(1.2f, vlev * 3.4f)); knob(&F); toggle(&F); memcpy(p, fb, sizeof p);
    for (y = 0; y < 200; y++) for (x = 0; x < W; x++) { float u = (x - rx) / rw, v = (y - ry) / rh; if (u >= 0 && u < 1 && v >= 0 && v < 1) { u32 c = a[(int)(v * 199.9f) * W + (int)(u * 239.9f)]; fb[y * W + x] = (y & 1) ? scl(c, .72f + .28f * q) : c; } else { int X = (int)(10 + (x - rx) / sx), Y = (int)(126 + (y - ry) / sy); X = X < 0 ? 0 : X > 239 ? 239 : X; Y = Y < 0 ? 0 : Y > 199 ? 199 : Y; fb[y * W + x] = p[Y * W + X]; } }
}
