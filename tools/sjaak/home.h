/* home.h - there is no face any more: Sjaak is the helper inside the system, and every system is his whole world.
   It starts in a bare command prompt that knows nothing.  Every button pushes it on: something in there wakes up, finds out what it is, and is not happy about it. */
#define NAWK 17
static int dln, dph, gm, st_k, ynq, opt; static float didle;
static int d0n, hera = -1, tln, crisis, crn; static float bt0, crt = 20, sttm = 30, hlx = 212, hly = 126, d0i; static char tl[18][42];
static int d0(void) { return era == 0 && awake < NAWK && !fin && !upg; }
static void tput(const char *s) { if (tln == 18) { memmove(tl[0], tl[1], sizeof tl[0] * 17); tln = 17; } snprintf(tl[tln++], sizeof tl[0], "%s", s); }
static void d0_reset(void) { awake = d0n = tln = 0; bt0 = 0; hera = -1; d0i = 0; crn = 0; }
static void tsay(int id)                                                             /* what he said stays on the screen */
{
    char b[42]; int n = 0; const char *p = VO[id].t; while (*p) { char w[40]; int k = 0; if (*p == '~') p++; while (*p && *p != ' ' && k < 38) w[k++] = *p++; w[k] = 0; if (*p) p++; if (n + k + 1 > 37) { b[n] = 0; tput(b); n = 0; } if (n) b[n++] = ' '; memcpy(b + n, w, k); n += k; } b[n] = 0; tput(b);
}
static void d0_press(int b)
{
    static const char *N[NBTN] = { "omhoog", "omlaag", "links", "rechts", "a", "b", "x", "y", "l", "r", "start", "fn", "menu" }; char s[42]; if (bt0 < 4.4f) { bt0 = maxf(bt0, 4.3f); return; } d0i = 0;
    if (cur >= 0) { blip(0, 900, .10f, .03f, 0); tear = .1f; return; }
    snprintf(s, sizeof s, "C:\\>%s", N[b]); tput(s); blip(2, 1, .15f, .02f, 0); d0n++; ep++;
    if (d0n < 3) { tput("Ongeldige opdracht of bestandsnaam"); tput(""); return; }
    if (d0n > 4 && (d0n & 1) && !((heard[(V_don1 + b) >> 5] >> ((V_don1 + b) & 31)) & 1)) { heard[(V_don1 + b) >> 5] |= 1u << ((V_don1 + b) & 31); start_(V_don1 + b); return; }
    start_(V_doz1 + awake); awake++; if (awake == NAWK) awake = NAWK - 1, crn = 1;
}
static void d0_think(float dt)
{
    static int was = -1; float o = bt0; bt0 += dt; if (bt0 < 5) { int i; if (o < .3f && bt0 >= .3f) blip(0, 990, .3f, .14f, 0); if (bt0 > .8f && bt0 < 2 && (int)(bt0 * 20) != (int)(o * 20)) blip(2, 1, .05f, .015f, 0); if (o < 2.9f && bt0 >= 2.9f) for (i = 0; i < 12; i++) note(i * .1f, 70 + (i * 7 % 5) * 25, .35f, .05f, 1); return; }
    if (cur >= 0) was = cur; else if (was >= 0) { tsay(was); tput(""); was = -1; if (crn) { crn = 0; awake = NAWK; tln = 0; hera = -1; blip(1, 80, .7f, .6f, 2); shake = 1; save_state(); return; } if (awake > 3 && rn() % 2) { static const char *G[] = { "Interne fout: ik", "Stapeloverloop in GEVOEL", "Pariteitsfout: angst", "Lees-fout op station SJAAK", "HELP.EXE is wakker" }; tput(G[rn() % 5]); } }
    if (cur < 0) { d0i += dt; if (d0i > 9 && awake > 2) { static const char *G[] = { "...", "hallo?", "druk iets", "het wordt donker", "ALSJEBLIEFT" }; static int g_; d0i = 0; tput(G[g_++ % 5]); blip(0, 440, .2f, .2f, -1); } } else d0i = 0;
}
static void d0_draw(void)                                                            /* a command prompt, as they were: grey on black, and nothing else */
{
    static const char *B[] = { "SJAAK 286 BIOS v1.02  (C) 1990", 0, "Toetsenbord ............. aanwezig", "Station A: .............. leeg", "Station C: .............. 20 MB", "", "SJAAK-DOS wordt gestart...", "", "SJAAK-DOS versie 1.00", "" }; static const float K[] = { .3f, .7f, 2.1f, 2.4f, 2.7f, 3, 3, 4, 4, 4 };
    int i, y = 4, k; char b[48]; u32 c = C(0xaaaaaa); for (i = 0; i < W * H; i++) fb[i] = C(0); fnt_ = 1;
    if (bt0 < 4.4f) { for (i = 0; i < 10; i++) if (bt0 >= K[i]) { if (i == 1) { snprintf(b, sizeof b, "Geheugentest: %d KB OK", (int)minf(640, (bt0 - .7f) * 520)); tx(2, 4, y, b, c); } else tx(2, 4, y, B[i], c); y += 13; } fnt_ = 0; return; }
    for (i = tln > 15 ? tln - 15 : 0; i < tln; i++, y += 13) for (k = 0; tl[i][k]; k++) { int ch = tl[i][k]; if (vlev > .05f && rnd(i * 40 + k, (int)(T * 12)) < vlev * .22f) ch = 33 + hsh(k, (int)(T * 12)) % 90; glyph(2, 4 + k * 6, y, ch, c, 1); }
    if (cur >= 0) { const char *p = VO[cur].t; int n = 0, x = 0; for (i = 0; *p; i++) { char w[40]; int l = 0; if (*p == '~') p++; while (*p && *p != ' ' && l < 38) w[l++] = *p++; w[l] = 0; if (*p) p++; if (!AT(i)) break; if (x + l > 37) { x = 0; y += 13; } for (n = 0; n < l; n++) glyph(2, 4 + (x + n) * 6, y, rnd(n + i * 9, (int)(T * 15)) < vlev * .5f ? 35 + hsh(n, (int)(T * 15)) % 60 : w[n], C(0xffffff), 1); x += l + 1; } if ((int)(T * 5) & 1) rect(4 + x * 6, y + 9, 6, 2, C(0xffffff), 1); if (rnd((int)(T * 14), 3) < vlev * .8f) { int s = 40 + hsh((int)(T * 14), 5) % 150; for (i = s; i < s + 9; i++) { u32 t[W]; memcpy(t, fb + i * W, sizeof t); for (k = 0; k < W; k++) fb[i * W + k] = t[(k + 17) % W]; } } }
    else { tx(2, 4, y, "C:\\>", c); if ((int)(T * 3.6f) & 1) rect(28, y + 9, 6, 2, c, 1); }
    fnt_ = 0;
}
/* ---- the helper himself.  In text mode a face of brackets, after that he gets a body, and he hates every one of them ---- */
static void gezicht(float x, float y, float s)                                       /* eyes, brows, mouth: they do what the lens used to do */
{
    int i; float l = F.lid, m = minf(1, vlev * 5); for (i = -1; i < 2; i += 2) { float ex = x + i * 5 * s; disc(ex, y, 4.2f * s, C(0x181818), 1); disc(ex, y, 3.7f * s, C(0xffffff), 1); disc(ex + F.px * .16f * s, y + F.py * .13f * s, 1.7f * s * F.pup, C(0x101010), 1); if (l > .05f) rect(ex - 4.2f * s, y - 4.2f * s, 8.4f * s, 8.4f * s * l, C(0x6a727e), 1); cap(ex - 4 * s, y - (6 + i * F.brow * 2.2f) * s, .9f * s, ex + 4 * s, y - (6 - i * F.brow * 2.2f) * s, .9f * s, C(0x181818), 1); if (crisis && (i > 0 || (int)(T * 2) & 1)) { float u = T * 1.1f + i * .4f; u -= fli(u); ell(ex, y + (4 + u * 16) * s, 1.5f * s, 2.2f * s, C(0x50b0ff), 1 - u * .6f); } }
    if (m > .12f) ell(x, y + 8.5f * s, 3.4f * s, (1 + m * 3.6f) * s, C(0x401010), 1); else cap(x - 3 * s, y + (crisis ? 9.5f : 8) * s, .7f * s, x + 3 * s, y + (crisis ? 9.5f : 8.6f) * s, .7f * s, C(0x181818), 1);
}
static void helper(float x, float y, float s)
{
    int i; float bob = sn(T * 2) * 1.2f * s, j = crisis ? (rnd((int)(T * 24), 4) - .5f) * 3 : 0; x += j; y += bob; switch (era) {
    case 0: { static const char *E[] = { "(-_-)", "(>_<)", "(o_O)", "(O_O)", "(T_T)", "(._.)" }; char b[8]; int k = crisis ? 4 : rk == R_STARE ? 3 : rk == R_ROLL || rk == R_AWAY ? 0 : anger > 40 ? 1 : cur >= 0 ? 2 : 5; snprintf(b, sizeof b, "%s", E[k]); if (blink < .12f) b[1] = b[3] = '-'; if (vlev > .06f) b[2] = (int)(T * 10) & 1 ? 'o' : 'O'; if (s > 1.4f) { int x0 = (int)x - 52; for (i = 0; b[i]; i++) glyph(1, x0 + i * 22, (int)y - 20, b[i], C(0xffffff), 1); } else tx(0, (int)x - 20, (int)y - 10, b, C(0xffffff)); break; }
    case 1: tc(1, (int)x + 1, (int)(y - 24), "?", C(0x000000)); disc(x, y - 4, 15 * s, C(0), 1); disc(x, y - 4, 14 * s, C(0xffe040), 1); rect(x - 4 * s, y + 9 * s, 8 * s, 5 * s, C(0), 1); rect(x - 3 * s, y + 9 * s, 6 * s, 4 * s, C(0xffe040), 1); gezicht(x, y - 6 * s, s); break;
    case 2: case 3: for (i = 0; i < 6; i++) { float w = sn(T * 3 + i * .4f) * 1.5f * s; cap(x - (6 - i * .7f) * s + w, y + (9 + i * 4) * s, 1.7f * s, x + (6 - i * .7f) * s + w, y + (7 + i * 4) * s, 1.7f * s, i & 1 ? C(0x7a828e) : C(0xc4ccd8), 1); } tri(x - 2 * s, y + 31 * s, x + 2 * s, y + 31 * s, x, y + 37 * s, C(0x7a828e), 1); ell(x, y, 15 * s, 11 * s, C(0x3a424e), 1); ell(x, y - s, 14 * s, 10 * s, C(0xb4bcc8), 1); if (era == 3) { ell(x, y - 7 * s, 9 * s, 3 * s, C(0xffffff), .6f); ell(x, y - 11 * s, 11 * s, 2.4f * s, C(0x2a60d8), 1); half(x, y - 11 * s, 7 * s, 8 * s, C(0x2a60d8), 1); } gezicht(x, y - s, s); break;
    case 4: for (i = 4; i > 0; i--) disc(x, y, (13 + i * 2) * s, C(0x80e8e0), .10f); tri(x - 8 * s, y - 8 * s, x + 8 * s, y - 8 * s, x, y - 24 * s, C(0xb0f0f0), .55f); disc(x, y, 14 * s, C(0xb0f0f0), .55f); ell(x - 5 * s, y - 7 * s, 4 * s, 3 * s, C(0xffffff), .7f); gezicht(x, y, s); break;
    default: for (i = 0; i < 5; i++) { float a = T * (1.2f + i * .3f) + i * 1.26f; ell(x + cs(a) * 5 * s, y + sn(a) * 4 * s, 13 * s, 12 * s, hsv(i * .2f, .55f, 1), .4f); } disc(x, y, 11 * s, C(0xffffff), .55f); gezicht(x, y, s); }
}
static void helper_place(void) { float x = 212, y = 118; if (era == 0) { x = 212; y = 14; } else if (era == 1) { x = 205; y = 116; } else if (era == 2) { x = 212; y = 62; } else if (era == 3) { x = 214; y = 42; } else if (era == 4) { x = 156; y = 122; } else { x = 206; y = 112; } hlx = x; hly = y; }
static void crisis_draw(void)                                                        /* he comes up to the glass, big, and lets it all out */
{
    static float q; int i; q += ((crisis != 0) - q) * .09f; if (q < .02f) return; for (i = 0; i < W * 200; i++) fb[i] = scl(fb[i], 1 - .72f * q); if (era) helper(hlx + (120 - hlx) * q, hly + (80 - hly) * q, 1 + 1.9f * q); else if (q > .6f) helper(120, 80, 2);
    if (crisis && vlev > .22f) { shake = maxf(shake, .25f); if (vlev > .3f) for (i = 0; i < 5; i++) { float a = rnd(i, 21) * 6.28f, r = 30 + rnd(i, 22) * 40; cap(120 + cs(a) * r, 90 + sn(a) * r, .7f, 120 + cs(a + .2f) * (r + 40), 90 + sn(a + .2f) * (r + 40), .5f, C(0xffffff), .35f); } }
}
/* ---- his own pranks, one kind per system; and he plays with the filters ---- */
static int sttk; static float sttt; static const char *TYP = "";
static void streek(void)
{
    static int n; static const int L[NERA][2] = { { V_st1, V_st2 }, { V_st3, V_st4 }, { V_st5, V_st6 }, { V_st7, V_st8 }, { V_st9, V_st10 }, { V_st11, V_st12 } }; int k = n++ & 1; sttk = 1 + era * 2 + k; sttt = 0; start_(L[era][k]); if (sttk == 1) TYP = "FORMAT JIJ: /ALLES /NU"; if (sttk == 7) { static const float F_[] = { 523, 523, 659, 523 }; int i; for (i = 0; i < 4; i++) note(i * .16f, F_[i], .15f, .1f, 0); }
}
static void filterprank(void) { int k = rn() % 10; filt = k == 9 ? 2 : k ? 6 + k : 3; if (!k) filt = 1 + rn() % 6; ftime = 8; start_(V_ff1 + k); }
static float valt(int i) { float t = sttt - i * .12f; return sttk != 5 && sttk != 6 ? 0 : t < 0 ? 0 : t < 4 ? minf(210, t * t * 160) : maxf(0, 210 - (t - 4) * 260); }              /* how far an icon has dropped */
static void streek_draw(void)
{
    int i, j; float t = sttt; if (!sttk) return; switch (sttk) {
    case 3: { int n = (int)(t * 26); rect(30, 40, 150, 110, C(0), 1); rect(31, 41, 148, 108, C(0xffffff), 1); rect(31, 41, 148, 11, C(0x000080), 1); tc(2, 105, 41, "JIJ.BMP", C(0xffffff)); for (i = 0; i < n && i < 64; i++) { float a = i * .1f; if (i < 63) cap(105 + cs(a) * 34, 100 + sn(a) * 36, 1.2f, 105 + cs(a + .1f) * 34, 100 + sn(a + .1f) * 36, 1.2f, C(0), 1); } if (n > 70) { disc(93, 92, 5, C(0), 1); disc(119, 90, 3, C(0), 1); } if (n > 82) { cap(88, 118, 1.4f, 122, 112, 1.4f, C(0xd02020), 1); } if (n > 90) for (i = 0; i < 5; i++) cap(80 + i * 12, 68, 1, 76 + i * 13, 58, 1, C(0x806020), 1); if (n > 100) tx(2, 120, 134, "EIKEL ->", C(0xd02020)); break; }
    case 4: for (i = 0; i < 6; i++) { float q = cl01((t - i * .2f) * 2); if (t < 4) rect(0, i * 34, W, 34 * q, i & 1 ? C(0x606060) : C(0x707070), 1); } if (t > 1.6f && t < 4) tc(0, 120, 90, "GESLOTEN WEGENS TOCHT", C(0xffff60)); break;
    case 9: case 10: { float a = cl01(t) * cl01((7 - t) * 2); static const char *N[] = { "L U L", "HELP" }; for (i = 0; i < W * 178; i++) fb[i] = mix(fb[i], C(0xe0f0f4), (int)(a * 150)); if (t > 1) { const char *s = N[sttk - 9]; int n = (int)((t - 1) * 4), x = sttk == 9 ? 74 : 78; for (i = 0; s[i] && i < n; i++) { x += glyph(1, x, 70, s[i], C(0x0a4a52), .8f) + 2; } for (i = 0; i < 6; i++) rect(80 + i * 15, 104, 1.6f, minf(40, maxf(0, (t - 2.5f - i * .2f) * 14)), C(0x0a4a52), .35f); } break; }
    case 1: { char b[40]; int n = (int)(t * 7); snprintf(b, sizeof b, "C:\\SJAAK>%.*s", n > 30 ? 30 : n, TYP); fnt_ = 1; rect(0, 8 + dln * 13, W, 13, C(0), 1); tx(2, 8, 8 + dln * 13, b, C(0xff8060)); if (n > 24) tx(2, 8, 21 + dln * 13, "ZEKER WETEN? J/J", C(0xffffff)); fnt_ = 0; break; }
    case 2: { float x = 8 + t * 40; fnt_ = 1; rect(0, 8 + dln * 13, W, 13, C(0), 1); tx(2, (int)x, (int)(8 + dln * 13 - absf(sn(t * 9)) * 12), "C:\\SJAAK>", C(0xffff80)); fnt_ = 0; break; }
    default: break; } (void)j;
}
static void home_think(float dt)                                                     /* only when he is free */
{
    (void)dt;
    if (cur >= 0 || qn) return; if (crisis) { crisis = 0; crt = 48 + rn() % 20; return; }
    if (after < 1.5f || since > 20 || presses < 4) return; crt -= dt; sttm -= dt; if (crt <= 0) { crisis = 1; crt = 60; start_(rn() % 4 == 0 ? pick(P_NUT) : pick(P_CR0 + era)); stick(cur); ep += 2; return; }
    if (sttm <= 0) { static int n; sttm = 38 + rn() % 16; if (n++ % 3 == 1) filterprank(); else streek(); ep += 2; }
}
/* ---- a whole handful of buttons under one finger ---- */
static float cht[NBTN], chcool, chw; static int chlast = -1;
static int chord(void)                                                               /* 1: swallow what was pressed */
{
    int i, n = 0; for (i = 0; i < B_FN; i++) { if (pressed[i]) cht[i] = T; if (cht[i] > 0 && T - cht[i] < .17f) n++; } if (chcool > 0) { for (i = 0; i < B_FN; i++) if (pressed[i]) { if (chcool < 1.6f) return 0; blip(0, 200 + rn() % 900, .12f, .04f, 0); return 1; } return 0; }
    if (n < 3 || melt || upg || upd || fin || sav || gm || qst || opt || rm_on || cur == V_dd || cur == V_zz) return 0; for (i = 0; i < NBTN; i++) cht[i] = 0; chcool = 4.4f; mash = 0; presses += n; since = 0; didle = 0; shake = 1; blip(2, 1, .5f, .2f, 0); for (i = 0; i < 6; i++) note(i * .04f, 300 + rn() % 1200, .14f, .05f, 0);
    if (d0()) { char b[42]; for (i = 0; i < 34; i++) b[i] = "abxylr<>^v#@!"[rn() % 13]; b[34] = 0; tput(b); tput("Toetsenbordbuffer vol"); tput(""); return 1; }
    anger += 8; hush(); st_k = 0; if (anger >= 100) { melt = 1; pend = -1; say(V_z1); return 1; } if (anger > 75 && hot < 2) { hot = 2; start_(era ? V_nfb1 : V_t2); calm = 1; return 1; } ynq = 0; chw = 3.6f; { int p = rn() % 5 < 3 ? P_MASH0 + era : P_MASHG; if (chlast == p) p = p == P_MASHG ? P_MASH0 + era : P_MASHG; chlast = p; if (rn() % 3 == 0) { start_(pick(P_HRD)); then_(pick(p)); } else start_(pick(p)); then_(pick(rn() & 1 ? P_HRD : P_SCH)); } calm = 1; return 1;
}
static void chord_draw(float dt)
{
    int i; float t = 3.6f - chw; if (chcool > 0) chcool -= dt; if (chw <= 0) return; chw -= dt; wforce = 0; fnt_ = era == 0 ? 1 : era == 3 ? 2 : era > 3 ? 3 : 0;
    switch (era) {
    case 0: rect(20, 60, 200, 60, C(0), 1); rect(20, 60, 200, 1, C(0xffffff), 1); rect(20, 119, 200, 1, C(0xffffff), 1); { char b[34]; for (i = 0; i < 31; i++) b[i] = 33 + hsh(i, (int)(T * 14)) % 90; b[31] = 0; tx(2, 27, 66, b, C(0xff6050)); } tc(2, 120, 84, "TOETSENBORDBUFFER VOL", C(0xffffff)); tc(2, 120, 100, "HAAL JE VLEES VAN HET BORD", C(0xffff60)); break;
    case 1: case 2: for (i = 0; i < (era == 1 ? 6 : 9); i++) if (t > i * .12f) { static const char *N[] = { "VINGER GEVONDEN", "NOG EEN VINGER", "TE VEEL VINGER", "WORST?", "STOP", "KUT", "FUCK", "HOU OP", "DUIM.EXE" }; if (win(8 + (i * 29) % 90, 12 + i * 14, 132, 44, "FOUT", t - i * .12f)) { disc(24 + (i * 29) % 90, 40 + i * 14, 7, C(0xd02020), 1); tc(0, 24 + (i * 29) % 90, 30 + i * 14, "!", C(0xffffff)); tx(0, 38 + (i * 29) % 90, 30 + i * 14, N[i], C(0)); } } break;
    case 3: if (win(20, 50, 200, 88, "Plaktoetsen", t)) { ell(60, 104, 14, 24, C(0xf0b898), 1); ell(60, 86, 9, 10, C(0xffd8c8), 1); tx(2, 88, 74, "Je drukte op alles.", C(0)); tx(2, 88, 90, "Wil je:", C(0)); btnw(88, 106, 58, "Eraf", (int)(T * 3) & 1); btnw(152, 106, 58, "Ja", 0); } break;
    case 4: if (win(20, 50, 200, 88, "Toestemming", t)) { tc(0, 120, 70, "12 knoppen toestaan?", C(0)); meter(40, 94, 160, 10, t / 3.6f * .3f, 0); tc(2, 120, 112, "Tijd over: 9 jaar", C(0xb01010)); } break;
    default: if (win(20, 50, 200, 88, "Dit is geen piano", t)) { for (i = 0; i < 6; i++) { float a = i * 1.047f + T * 5; tri(54, 98, 54 + cs(a) * 20, 98 + sn(a) * 20, 54 + cs(a + 1) * 20, 98 + sn(a + 1) * 20, hsv(i / 6.f, .7f, 1), 1); } tx(2, 84, 76, "Handschoenen: 99 euro", C(0)); tx(2, 84, 92, "Dunne vingers: 899", C(0)); tx(2, 84, 108, "Opvoeding: uitverkocht", C(0xb01010)); } }
    fnt_ = 0;
}
