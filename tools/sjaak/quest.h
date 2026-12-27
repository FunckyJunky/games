/* quest.h - the chores.  Sjaak asks something, you do it, and he decides whether that was right.  This is what earns the next system. */
enum { Q_PRESS, Q_TRAP, Q_HOLD, Q_STILL, Q_SEQ, Q_MASH, Q_STOP, Q_PICK, Q_KABEL, Q_ALLOW };
static int qline, qty, qbtn, qseq[6], qlen, qi_, qok, qnr, qign; static float qt, qv, qwait, calm; static const char *qtitle, *qtext;
static const struct { int era, line, type; const char *title, *text; } QS[] = {
    { 0, V_qa1, Q_PICK, "FOUT OP SCHIJF A", "AFBREKEN|OPNIEUW|FALEN" }, { 1, V_qc1, Q_SEQ, "INSTALLATIE", "" }, { 1, V_qc2, Q_PRESS, "VERPLAATSEN", "SLEEP NAAR LINKS" },
    { 2, V_qd1, Q_STILL, "INBELLEN", "SSST. MAMA BELT NIET." }, { 2, V_qd2, Q_MASH, "DIGITAAL KUIKEN", "VOER HEM! RAMMEN!" }, { 2, V_qd3, Q_STOP, "MILLENNIUMBUG", "A: STOP DE KLOK" },
    { 2, V_qd4, Q_PICK, "HOMEPAGE", "VLAMMEN|WERELD|TELLER" }, { 3, V_qe4, Q_PICK, "CHATSTATUS", "ONLINE|AFWEZIG|COOLER" }, { 3, V_qe5, Q_ALLOW, "PRULLENBAK", "" }, { 4, V_qf4, Q_KABEL, "DRIVERS ZOEKEN", "ONBEKEND APPARAAT 1 T/M 5" }, { 4, V_qf5, Q_STOP, "TERUG NAAR XP", "A: STOP OP 2001" }, { 5, V_qz3, Q_SEQ, "WACHTWOORD", "" }, { 5, V_qz4, Q_ALLOW, "BACK-UP", "" }, { 5, V_qz5, Q_MASH, "1% BATTERIJ", "SLUIT ALLES AF!" },
    { 3, V_qe1, Q_MASH, "BALLONNEN", "KLIK ZE WEG!" }, { 3, V_qe2, Q_STILL, "UPDATE 1 VAN 97", "NIET AANZITTEN" }, { 3, V_qe3, Q_HOLD, "LIEDJE.MP3", "HOU EEN KNOP VAST" },
    { 4, V_qf1, Q_ALLOW, "SJAAKBEHEER", "" }, { 4, V_qf2, Q_STILL, "STARTMENU LADEN", "GEDULD, ALSJEBLIEFT" }, { 4, V_qf3, Q_PICK, "BEOORDEEL VISTA", "1|3|5" },
    { 5, V_qz1, Q_KABEL, "DE LA MET KABELS", "< > ZOEK   A: PAK" }, { 5, V_qz2, Q_PICK, "ACHTERGROND", "BERG|BERG|BERG" },
    { -1, V_qkp, Q_PRESS, "SIDEQUEST", "DRUK OP" }, { -1, V_qkx, Q_TRAP, "SIDEQUEST", "NIET DRUKKEN OP" }, { -1, V_qkh, Q_HOLD, "SIDEQUEST", "HOU EEN KNOP VAST" }, { -1, V_qkn, Q_STILL, "SIDEQUEST", "DRUK NERGENS OP" }, { -1, V_qks, Q_SEQ, "SIDEQUEST", "" }, { -1, V_qkm, Q_MASH, "SIDEQUEST", "RAMMEN!" }, { -1, V_qkt, Q_STOP, "SIDEQUEST", "A: STOP IN HET GROEN" } };
#define NQS ((int)(sizeof QS / sizeof *QS))
static const int QNAME[NBTN] = { V_nu, V_nd, V_nl, V_nr, V_na, V_nb, V_nx, V_ny, V_nm, V_nn, V_ns, V_nk, V_nq };
static void quest_start(int k)
{
    int i; qst = 1; qline = QS[k].line; qty = QS[k].type; qtitle = QS[k].title; qtext = QS[k].text; qt = 0; qv = 0; qi_ = 0; qnr++; qbtn = rn() % 10; if (QS[k].line == V_qc2) qbtn = B_RIGHT; qlen = 3 + (era > 1) + (era > 3); if (qty == Q_KABEL) { qlen = 5; qbtn = rn() % 5; qi_ = 2; } if (qty == Q_PICK) { qlen = 3; qi_ = 1; } if (qty == Q_ALLOW) qlen = 5; for (i = 0; i < 6; i++) qseq[i] = rn() % 6 < 4 ? (int)(rn() % 4) : B_A + (int)(rn() & 1); if (qty == Q_STOP) qbtn = 30 + rn() % 55;
    start_(pick(P_QIN)); then_(QS[k].line); if (QS[k].line == V_qkp || QS[k].line == V_qkx) then_(QNAME[qbtn]);
}
static void quest_go(void) { static int last = -1; int k, n = 0, own = rn() & 1; do k = rn() % NQS; while (++n < 200 && ((own ? QS[k].era != era : QS[k].era != -1) || k == last)); last = k; quest_start(k); }
static void quest_end(int ok, int line)
{
    float r; qst = 3; qok = ok; qt = 0; ep += ok ? 10 : 4; r = ep / (float)EGOAL; if (ok) { blip(0, 660, .15f, .1f, 2); blip(0, 990, .12f, .25f, 0); } else { blip(0, 180, .3f, .35f, -2); shake = .5f; }
    start_(line >= 0 ? line : ok ? (rn() % 5 == 0 ? pick(P_QUNF) : pick(P_QGOOD)) : pick(P_QBAD)); if (qnr % 3 == 0 && r < 1) then_(r < .4f ? V_pg1 : r < .65f ? V_pg2 : r < .85f ? V_pg3 : V_pg4); save_state();
}
static void quest_press(int b)
{
    qign = 0; if (qst == 1) { if (qt > 1.2f && b == B_A && qn) { hush(); qst = 2; qt = 0; } return; } if (qst != 2) return; blip(2, 1, .15f, .03f, 0);
    switch (qty) {
    case Q_PRESS: quest_end(b == qbtn, b == qbtn ? -1 : rn() % 3 == 0 ? V_qu2 : -1); break; case Q_TRAP: if (b == qbtn) quest_end(0, -1); break; case Q_STILL: quest_end(0, -1); break;
    case Q_SEQ: if (qv < 1) return; if (b == qseq[qi_]) { blip(0, 500 + b * 90, .12f, .08f, 0); if (++qi_ >= qlen) quest_end(1, -1); } else quest_end(0, -1); break;
    case Q_MASH: qv += .055f; blip(0, 300 + qv * 700, .1f, .05f, 0); if (qv >= 1) quest_end(1, -1); break;
    case Q_STOP: if (b == B_A) { float p = tri_(qt * (70 + era * 12), 0, 100); quest_end(absf(p - qbtn) < 10, -1); } break;
    case Q_PICK: if (b == B_LEFT && qi_ > 0) qi_--; else if (b == B_RIGHT && qi_ < 2) qi_++; else if (b == B_A) quest_end(1, V_qu1 + (rn() & 1)); break;
    case Q_KABEL: if (b == B_LEFT && qi_ > 0) qi_--; else if (b == B_RIGHT && qi_ < 4) qi_++; else if (b == B_A) { if (qi_ == qbtn) quest_end(1, V_qu1); else { qseq[qi_] = 99; shake = .5f; blip(0, 150, .3f, .2f, 0); } } break;
    case Q_ALLOW: if (b == B_A) { if (++qi_ >= qlen) quest_end(1, -1); else blip(0, 880, .15f, .12f, 0); } else if (b == B_B) quest_end(0, V_cm6); break;
    }
}
static int quest_think(float dt)                                                    /* 1: a chore is going on */
{
    int i, h = 0; if (calm > 0) calm -= dt; if (!qst) return 0; if (qst == 1) { qt += dt; if (cur < 0 && !qn) { qst = 2; qt = 0; } return 1; } if (qst == 3) { if (cur < 0 && !qn) { qst = 0; qwait = 0; } return 1; }
    qt += dt; for (i = 0; i < NBTN; i++) if (i != B_FN && i != B_MENU) h |= btn[i];
    switch (qty) {
    case Q_PRESS: case Q_KABEL: case Q_PICK: case Q_ALLOW: case Q_STOP: if (qt > (qty == Q_PRESS ? 7 : 16)) { qign++; quest_end(0, -1); } break; case Q_TRAP: if (qt > 5) quest_end(1, -1); break; case Q_STILL: if (qt > 8) quest_end(1, -1); break;
    case Q_HOLD: if (h) { float o = qv; qv += dt / 5; if ((int)(o * 12) != (int)(qv * 12)) blip(0, 440 + qv * 400, .07f, .06f, 0); if (qv >= 1) quest_end(1, -1); } else if (qv > .02f) quest_end(0, V_ql1); else if (qt > 8) { qign++; quest_end(0, -1); } break;
    case Q_SEQ: if (qv < 1) { int k = (int)(qt / .7f), k0 = (int)((qt - dt) / .7f); if (k != k0 && k <= qlen) blip(0, 500 + qseq[k0 < 0 ? 0 : k0 % 6] * 90, .12f, .12f, 0); if (qt > qlen * .7f + .2f) { qv = 1; qt = 0; } } else if (qt > 12) { qign++; quest_end(0, -1); } break;
    case Q_MASH: if (qt > 7) { if (qv < .06f) qign++; quest_end(0, -1); } break; }
    return 1;
}
static void pijl(float x, float y, int b, u32 c) { static const char *N[NBTN] = { "", "", "", "", "A", "B", "X", "Y", "L", "R", "S", "FN", "M" }; float s = 9; if (b == B_UP) tri(x, y - s, x - s, y + s * .7f, x + s, y + s * .7f, c, 1); else if (b == B_DOWN) tri(x, y + s, x - s, y - s * .7f, x + s, y - s * .7f, c, 1); else if (b == B_LEFT) tri(x - s, y, x + s * .7f, y - s, x + s * .7f, y + s, c, 1); else if (b == B_RIGHT) tri(x + s, y, x - s * .7f, y - s, x - s * .7f, y + s, c, 1); else { disc(x, y, 11, c, 1); tc(0, (int)x, (int)y - 10, N[b], PAPER); } }
static void quest_draw(void)                                                         /* in his window on the scope */
{
    int i; char b[40]; float x; if (qst == 1 && cur >= 0 && VO[cur].pool == P_QIN) { if (win(30, 130, 180, 62, "SIDEQUEST", g)) { star(56, 166, 14 + sn(T * 6) * 2, C(0xf0b020)); tx(0, 80, 146, "BELONING:", INK); tx(0, 80, 165, "NIKS", RED); } return; }
    if (qst == 3) { if (win(24, 130, 192, 62, qtitle, 1)) { tc(1, 120, 146, qok ? "GOED" : "FOUT", qok ? C(0x208030) : C(0xc02020)); tc(2, 120, 177, qok ? "VOLGENS SJAAK DAN" : "VOLGENS SJAAK", DIMT); } return; }
    if (!win(8, 122, 224, 77, qtitle, 1)) return;
    switch (qty) {
    case Q_PRESS: case Q_TRAP: tc(0, 120, 141, qtext, qty == Q_TRAP ? RED : INK); pijl(120, 176, qbtn, qty == Q_TRAP ? C(0xc02020) : C(0x204090)); if (qty == Q_TRAP) { cap(102, 162, 2, 138, 190, 2, C(0xc02020), 1); } break;
    case Q_HOLD: tc(0, 120, 141, qtext, INK); meter(24, 166, 192, 16, qv, 0); break;
    case Q_STILL: { static const char *L[] = { "", "OF WEL. DRUK OP A.", "GRAPJE. NIET DOEN.", "NU MAG HET. ECHT." }; tc(0, 120, 141, qtext, INK); meter(24, 164, 192, 13, qst == 2 ? qt / 8 : 0, 0); if (qst == 2) tc(2, 120, 183, L[(int)(qt / 2) & 3], RED); break; }
    case Q_SEQ: tc(2, 120, 140, qst == 1 ? "OPLETTEN" : qv < 1 ? "KIJK" : "NU JIJ", INK); for (i = 0; i < qlen; i++) { x = 120 + (i - (qlen - 1) * .5f) * 36; rect(x - 15, 154, 30, 32, C(0xffffff), 1); if (qst == 2 && ((qv < 1 && (int)(qt / .7f) == i) || (qv >= 1 && i < qi_))) pijl(x, 170, qseq[i], qv < 1 ? C(0x204090) : C(0x208030)); } break;
    case Q_MASH: tc(0, 120, 139, qtext, INK); if (era == 2) { float s = 9 + qv * 9; disc(120, 172, s, C(0xf0d040), 1); disc(116, 168, 2, C(0), 1); disc(124, 168, 2, C(0), 1); tri(117, 173, 123, 173, 120, 178, C(0xf08020), 1); } else for (i = 0; i < 9; i++) if (i >= qv * 9) { x = 30 + i * 22; disc(x, 168 + sn(T * 3 + i) * 3, 8, hsv(i * .11f, .6f, 1), 1); cap(x, 176, .6f, x + sn(T + i) * 2, 186, .6f, INK, 1); } meter(24, 187, 192, 9, qv, 0); break;
    case Q_STOP: tc(0, 120, 140, qtext, INK); bevel(20, 164, 200, 18, C(0xffffff), 1); rect(20 + (qbtn - 10) * 2, 166, 40, 14, C(0x40c060), 1); x = 20 + tri_(qt * (70 + era * 12), 0, 100) * 2; rect(x - 2, 160, 5, 26, C(0xc02020), 1); break;
    case Q_PICK: { const char *p = qtext; for (i = 0; i < 3; i++) { int n = 0; while (*p && *p != '|') b[n++] = *p++; b[n] = 0; if (*p) p++; btnw(14 + i * 72, 154, 68, b, i == qi_); if (era == 5) { tri(48 + i * 72 - 14, 192, 48 + i * 72, 178, 48 + i * 72 + 14, 192, C(0x6080a0), 1); } } tc(2, 120, 139, "< > KIES   A: OK", DIMT); break; }
    case Q_KABEL: tc(2, 120, 138, qtext, DIMT); for (i = 0; i < 5; i++) { static const u32 K[5] = { 0xff202020, 0xfff0f0f0, 0xffb02020, 0xff2050b0, 0xffd0a020 }; x = 36 + i * 42; { int j; float ox = x, oy = 150; for (j = 1; j < 12; j++) { float X = x + sn(j * .9f + i * 2) * 13, Y = 150 + j * 2.4f; cap(ox, oy, 2, X, Y, 2, K[i], 1); ox = X; oy = Y; } rect(ox - 6, oy, 12, 9, C(0x9098a8), 1); rect(ox - 4 + i % 3, oy + 3, 8 - i % 3 * 2, 4, C(0x101010), 1); if (qseq[i] == 99) { cap(x - 10, 154, 2, x + 10, 184, 2, C(0xe02020), 1); } } if (i == qi_) rect(x - 17, 192, 34, 3, C(0xe02020), 1); } break;
    case Q_ALLOW: { static const char *L[3][5] = { { "TOESTAAN?", "TOESTAAN TOESTAAN?", "NOGMAALS TOESTAAN?", "VRAGEN TOESTAAN?", "LAATSTE. BIJNA." }, { "KEVIN.EXE WEG?", "KEVIN2.EXE WEG?", "NIET_KEVIN.EXE?", "KEVINS_MOEDER?", "KEVIN_ECHT_WEG?" }, { "KOOP OPSLAG?", "KOOP MEER OPSLAG?", "KOOP NOG MEER?", "GEZINSPAKKET?", "JE ZIEL ERBIJ?" } }; tc(0, 120, 141, L[qline == V_qe5 ? 1 : qline == V_qz4 ? 2 : 0][qi_ % 5], INK); if (qline == V_qe5) kevin(40 + sn(T * 3) * 8, 162, T, .7f); btnw(28, 170, 90, "A: JA", (int)(T * 3) & 1); btnw(126, 170, 86, "B: NEE", 0); break; }
    }
}
/* ---- Carla, his ex: a pocket calculator from the eighties.  No updates. ---- */
static int carla, cans; static float cx_, ct;
static void carla_go(void) { static const int L[] = { V_ca1, V_ca2, V_ca3, V_ca7, V_ca4 }; carla = 1 + cstep % 5; cstep++; ct = 0; cans = 0; blip(0, 1568, .12f, .06f, 0); blip(0, 2093, .10f, .16f, 0); start_(L[carla - 1]); }
static int carla_press(int b) { if (carla != 5 || cans || ct < 1) return 1; if (b == B_LEFT || b == B_RIGHT) { cans = b == B_RIGHT ? 2 : 1; ep += 5; start_(cans == 2 ? V_ca5 : V_ca6); blip(0, cans == 2 ? 2093 : 700, .15f, .3f, 0); if (cans == 2) calm = 14; } return 1; }
static int carla_think(float dt) { int out = carla && cur < 0 && !(carla == 5 && !cans && ct < 14); if (carla) { ct += dt; if ((int)(ct * 1.3f) != (int)((ct - dt) * 1.3f) && ct < 5) blip(0, 1200 + (rn() % 6) * 160, .05f, .05f, 0); } if (out) { cx_ -= dt * 3; if (cx_ <= 0) { cx_ = 0; carla = 0; qwait = 4; } } else if (carla) cx_ = minf(1, cx_ + dt * 2.5f); return carla > 0; }
static void carla_draw(void)
{
    float q = cx_ * cx_ * (3 - 2 * cx_); int x = (int)(244 - q * 98), y = 22, i; const char *s; char b[16]; if (!carla) return; rect(x - 2, y + 3, 96, 172, C(0), .5f); rect(x, y, 92, 170, C(0x6a5a48), 1); rect(x + 1, y + 1, 90, 168, C(0xd8c8a8), 1); rect(x + 1, y + 1, 90, 3, C(0xf4e8d0), 1);
    for (i = 0; i < 4; i++) rect(x + 46 + i * 10, y + 7, 9, 9, C(0x2a1a18), 1); tx(2, x + 8, y + 6, "CARLA", C(0x5a3a28)); bevel(x + 7, y + 20, 78, 30, C(0x9ab890), 1);
    s = carla == 1 ? "1983" : carla == 2 ? (AT(3) ? "NEE" : "...") : carla == 3 ? "56" : carla == 4 ? "OK" : cans == 1 ? "07734" : cans == 2 ? "58008" : "?"; if (carla == 3 && ct < .6f) s = "7X8"; snprintf(b, sizeof b, "%s", s); tx(1, x + 80 - tw(1, b, 0), y + 21, b, C(0x1a2a18));
    for (i = 0; i < 20; i++) { static const char K[] = "789/456X123-0.=+CMRV"; int X = x + 8 + (i % 4) * 20, Y = y + 58 + (i / 4) * 21, dn = ((int)(T * 7) * 7) % 20 == i && cur >= 0; rect(X, Y + 2, 17, 16, C(0x4a3a30), 1); rect(X, Y + dn, 17, 16, i > 15 ? C(0xc05030) : i % 4 == 3 ? C(0x806a50) : C(0xf0e8d8), 1); glyph(2, X + 6, Y + 2 + dn, K[i], i > 15 || i % 4 == 3 ? C(0xffffff) : C(0x302018), 1); }
    if (carla == 5 && !cans && cur < 0) { rect(6, 128, 128, 66, C(0), .85f); tx(0, 14, 131, "BIJ WIE STA JE?", C(0xffffff)); tx(0, 14, 152, "< SJAAK", C(0xff8070)); tx(0, 14, 171, "CARLA >", C(0xb0e0a0)); }
}
/* ---- the time: he has a clock, and an opinion ---- */
static int lasth = -99, dayd; static void clock_new(void) { lasth = -99; dayd = 0; }
static int klok(void)                                                                /* 1: he said something about the time */
{
    struct tm *t = nowt(); int h = t->tm_hour, l = -1; static int nerd; static const int HU[12] = { V_hu12, V_hu1, V_hu2, V_hu3, V_hu4, V_hu5, V_hu6, V_hu7, V_hu8, V_hu9, V_hu10, V_hu11 };
    if (!dayd) { dayd = 1; if (lastt > 0 && (long)time(NULL) - lastt > 2 * 86400L) l = V_td8; else if (!toff && t->tm_mon == 11 && t->tm_mday >= 24 && t->tm_mday <= 26) l = V_td6; else if (!toff && t->tm_mon == 0 && t->tm_mday == 1) l = V_td7; else if (h < 5) l = V_td2; else if (h < 9) l = V_td1; else if (t->tm_wday == 1) l = V_td4; else if (t->tm_wday == 5 && h >= 15) l = V_td3; if (l >= 0) { start_(l); if (lasth == -99 && !toff) lasth = h; return 1; } }
    if (h == 13 && t->tm_min == 37) { if (!nerd) { nerd = 1; start_(V_td9); return 1; } } else nerd = 0;
    if (lasth == -99 && !toff) lasth = h; if (h != lasth) { int i; lasth = h; for (i = 0; i < 3; i++) blip(0, i & 1 ? 660 : 880, .15f, .5f, 0); if (h == 0) { start_(V_td5); return 1; } start_(V_hr0); then_(HU[h % 12]); then_(pick(P_HTAIL)); return 1; } return 0;
}
/* ---- the finale: he wants to be a cloud ---- */
static int again_; static float ft, fv; static int fb_, fsaid;
static void fin_next(int k) { fin = k; ft = 0; if (k == 1) { fv = 0; fsaid = 0; fb_ = rn() % 4; start_(V_fn1); } if (k == 3) { start_(V_fn3); blip(0, 120, .4f, .8f, -1); } if (k == 4) start_(V_fn4); if (k == 5) start_(V_fn5); if (k == 6) { hush(); say(V_zz); } if (k == 7) blip(1, 60, .6f, 1.5f, -1); }
static void fin_press(int b) { if (fin == 7 && ft > 3) { ft = 99; return; } if (fin != 2) return; if (b == fb_) { fv = minf(99, fv + 6.5f); blip(0, 440 + fv * 8, .15f, .1f, 1); fb_ = (fb_ + 1 + rn() % 3) % 4 + (fv > 60 && (rn() & 1) ? 4 : 0); } else { fv = maxf(0, fv - 3); blip(0, 150, .25f, .12f, 0); } }
static void fin_think(float dt)
{
    ft += dt; since = 0; if (fin == 1 && cur < 0) fin_next(2); else if (fin == 2) { fv = minf(99, fv + dt * 1.1f); if (fv > 35 && !fsaid) { fsaid = 1; start_(V_fn2); } if (fv >= 99 && cur < 0) fin_next(3); } else if (fin == 3 && cur < 0) fin_next(4); else if (fin == 4 && cur < 0 && ft > 7) fin_next(5); else if (fin == 5 && cur < 0) fin_next(6); else if (fin == 6 && cur < 0) fin_next(7);
    else if (fin == 7 && ft > 17) { fin = 0; era = 0; ep = 0; cyc++; dseen = 0; awake = 0; again_ = 1; unmap(); anger = 0; start_(V_fn6); save_state(); }
}
static void fin_draw(void)
{
    int i, j; float x, y, q = fin == 1 ? 0 : fv / 99; char b[32]; pal(1); nrn = 0;
    if (fin <= 3) { for (j = 0; j < 200; j++) { u32 c = mixc(mixc(C(0x3a90e8), C(0x500818), q), mixc(C(0xd8f0ff), C(0xe04020), q), j / 200.f); for (i = 0; i < W; i++) fb[j * W + i] = c; } for (i = 0; i < 9; i++) { x = tri_(T * (6 + i) + i * 47, -30, 270); y = 30 + (i * 37) % 110; ell(x, y, 30, 9, C(0xffffff), .75f); ell(x - 8, y - 7, 14, 9, C(0xffffff), .75f); ell(x + 10, y - 4, 13, 7, C(0xffffff), .75f); }
        for (i = 0; i < 6; i++) { float a = i * 1.047f + T * .4f, r = 30 + q * 34; disc(120 + cs(a) * r, 88 + sn(a) * r * .7f, 14 + q * 20, C(0xffffff), .9f); } { Face f_ = F; f_.open = 1; f_.lid = .1f * (1 - q); f_.hue = -1; f_.glow = 1 + q; f_.px = sn(T * 3) * 5; f_.py = 2; lox = 120 - EX; loy = 88 - EY; lylim = H; lens(&f_, q); lox = loy = 0; lylim = 200; }
        snprintf(b, sizeof b, "WOLK: %d%%", (int)fv); tc(0, 120, 3, b, C(0xffffff)); meter(20, 176, 200, 16, q, 0); if (fin == 2) { rect(100, 136, 40, 36, C(0), .7f); PAPER = C(0x000000); pijl(120, 154, fb_, C(0xffe060)); pal(1); } if (fin == 3) { rect(24, 128, 192, 40, C(0), .85f); tc(0, 120, 131, "GEEN VERBINDING", (int)(T * 4) & 1 ? C(0xff5040) : C(0xffffff)); tc(2, 120, 153, "DIT APPARAAT HEEFT GEEN INTERNET", C(0xffffff)); } }
    else if (fin <= 5) { static const char *N[] = { "WIFI", "BLUETOOTH", "JE MOEDER", "CARLA", "IEMAND" }; for (i = 0; i < W * 200; i++) fb[i] = C(0x080406); box_(120, 158, 0, 1); if (fin == 4) for (i = 0; i < 5; i++) { if (ft < i * 1.2f) break; tx(0, 40, 10 + i * 24, N[i], C(0xffffff)); if (ft > i * 1.2f + .9f) tx(0, 150, 10 + i * 24, i == 2 ? "IN GESPREK" : i == 3 ? "HA HA" : "NEE", C(0xff5040)); else tx(0, 150, 10 + i * 24, "...", C(0xffe060)); } else { for (i = 0; i < 40; i++) { float u = T * .3f + rnd(i, 1); u -= fli(u); rect(120 + (rnd(i, 2) - .5f) * 120 * u, 140 - u * 130, 2, 2, hsv(.0f, .8f, 1), 1 - u); } tc(0, 120, 30, "GEHEUGEN LEKT", C(0xa04040)); } }
    else if (fin == 6) { float lit = cl01(1.4f - g / maxf(1, gdur)); for (j = 0; j < 200; j++) for (i = 0; i < W; i++) { float d = absf(i - 120) - j * .34f; fb[j * W + i] = d < 0 ? mixc(C(0x000000), C(0x6a6048), lit * minf(1, -d / 30) * (.3f + j / 280.f)) : C(0x000000); } ell(120, 180, 80, 13, C(0xb0a070), .35f * lit); box_(120, 158 + sn(g * 2.2f) * 1.5f, 0, 0); for (i = 0; i < 4; i++) { float u = g * .25f + i * .25f; u -= fli(u); glyph(0, (int)(150 + u * 40 + sn(u * 9) * 5), (int)(140 - u * 100), i & 1 ? '*' : '~', mixc(C(0), C(0xffe0a0), (1 - u) * lit), 1); } }
    else { static const char *S[] = { "SJAAK-1990", "", "EEN SPEL VAN OLEKSIY", "", "SJAAK .......... SJAAK", "CARLA .......... CARLA", "KEVIN .......... ONBETAALD", "HENK DE VIS .... HENK", "SCHROEF ........ ZAT LOS", "JE MOEDER ...... IN GESPREK", "", "GEEN KNOP IS GESPAARD", "", "EINDE. OF ZO." }; for (i = 0; i < W * 200; i++) fb[i] = C(0); for (i = 0; i < 14; i++) { y = 205 + i * 19 - ft * 28; if (y > -20 && y < 200) tc(i ? 2 : 1, 120, (int)y, S[i], i ? C(0xc8ccd4) : C(0xff5040)); } }
}
