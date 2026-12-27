/* opt.h - FN + MENU: the real settings, and the only polite way out.  The game stands still, and Sjaak has nothing to say about it. */
static int osel, osay, osure, oq; static float ot; static Voice vkeep;
static void opt_open(void) { SDL_LockAudio(); vkeep = VX; VX.on = 0; SDL_UnlockAudio(); opt = 1; osel = osure = oq = 0; ot = 0; blip(0, 520, .1f, .08f, 0); }
static void opt_close(void) { SDL_LockAudio(); VX = vkeep; SDL_UnlockAudio(); opt = 0; save_state(); }
static void opt_test(void) { static const int L[] = { V_b2, V_x2, V_h2, V_a1 }; vox(L[osay++ & 3]); }
static void reborn(void)                                                            /* everything he knows, rewired or remembers is gone; the first start again */
{
    vox_stop(); opt = 0; qn = 0; unmap(); rm_on = seqn = combo = rmn = 0; rmc = 6; ctime_ = 0; memset(heard, 0, sizeof heard); memset(yns, 0, sizeof yns); memset(lastp, 0, sizeof lastp); ynq = ynn = st_k = st_l = st_n = fpn = lampoff = rk = 0; st_q = 0; stw = 32; fall_ = 0; ugd = 1; eact = 0; presses = run_n = hot = melt = idle_n = 0; last_b = -1; pend = -1;
    anger = since = mash = shake = flinch = after = 0; late = clean = 0; ui = us = startn = filt = sav = desk = upg = 0; era = ep = cyc = gm = fin = qst = carla = cstep = dseen = toff = fly = 0; calm = qwait = 0; qnr = 0; lastt = 0; clock_new(); memset(gbest, 0, sizeof gbest); savt_ = 2; ftime = 0; light = 1; lighto = 0; vgain = 1; val[0] = val[1] = 5; val[2] = 10; upd = uphit = 0; upfl = 0; eff = 7; often = 5; F.open = 0; F.knob = 0; bpop = 9;
    d0_reset(); crisis = sttk = 0; cur = -1; save_state();
}
static void track(int y, const char *name, const char *val, int v, int std, int on)
{
    int i; if (on) rect(12, y - 2, 216, 40, C(0xaebfe6), 1); tx(0, 18, y - 2, name, C(0)); tx(0, 222 - tw(0, val, 0), y - 2, val, C(0x000090));
    bevel(22, y + 21, 196, 5, C(0xffffff), 1); for (i = 0; i <= 10; i++) rect(25 + i * 18.6f, y + 30, 1, i == std ? 6 : 3, C(0), 1); bevel(20 + (int)(v * 18.6f), y + 16, 11, 15, PAPER, 0); if (on) rect(24 + (int)(v * 18.6f), y + 19, 3, 8, C(0xe02018), 1);
}
static void opt_frame(float dt)
{
    static const char *E_[] = { "GEWONE VENT", "BIJNA GEWOON", "BEETJE BLIK", "BLIKKERIG", "HALF ROBOT", "ROBOTTIG", "BIJNA SJAAK", "SJAAK", "MEER BLIK", "ROEST", "VOL BLIK" }, *O_[] = { "NOOIT", "ZELDEN", "AF EN TOE", "SOMS", "REGELMATIG", "STANDAARD", "VAAK", "VAKER", "HEEL VAAK", "BIJNA ALTIJD", "KAPOT" };
    int i, d = pressed[B_RIGHT] - pressed[B_LEFT]; float lx = 0, ly = 0; char b[48]; int e_ = pressed[B_R] - pressed[B_L]; ot += dt; if (e_) { fall_ = 0; ugd = 1; ynq = st_k = 0; st_q = 0; era = (era + e_ + NERA) % NERA; ep = 0; hera = -1; crisis = sttk = 0; if (!era) d0_reset(); else awake = NAWK; blip(0, 880, .1f, .08f, 2); if (desk || upg || sav || fin || qst || carla) { desk = upg = sav = fin = qst = carla = gm = 0; vkeep.on = 0; cur = -1; late = 0; qn = 0; } } nrn = 0;
    if (oq == 2 && !VX.on) { clean = 1; running = 0; opt_close(); return; } if (oq && (pressed[B_UP] || pressed[B_DOWN])) oq = 0;
    if (pressed[B_UP]) { osel = (osel + 7) % 8; osure = 0; blip(0, 700, .08f, .03f, 0); } if (pressed[B_DOWN]) { osel = (osel + 1) % 8; osure = 0; blip(0, 700, .08f, .03f, 0); }
    if (d && osel < 2) { volatile int *v = osel ? &often : &eff; int n = *v + d; if (n >= 0 && n <= 10) { *v = n; if (!VX.on) opt_test(); } }
    if (d && osel == 2) { savt_ = (savt_ + d + 6) % 6; blip(0, 600, .08f, .03f, 0); }
    if (d && osel == 3) { toff += d; if (toff > 23) toff = 0; if (toff < -23) toff = 0; clock_new(); if (!toff) lasth = nowt()->tm_hour; blip(0, 880, .08f, .05f, 0); }
    if (pressed[B_A]) { if (osel == 3) { toff = 0; clock_new(); return; } if (osel == 2) { opt_close(); hush(); ui = upd = desk = upg = fin = qst = carla = gm = 0; sav_go(0); return; } if (osel < 2) opt_test(); else if (osel == 4) { eff = 7; often = 5; opt_test(); } else if (osel == 6) { if (osure) { osure = 0; reborn(); return; } osure = 1; blip(0, 200, .2f, .2f, 0); } else { if (osel == 7) { if (oq == 0) { oq = 1; vox(V_pl9); return; } if (oq == 1) { oq = 2; vox(V_pl10); } return; } opt_close(); return; } }
    if (pressed[B_B] || pressed[B_START] || pressed[B_MENU]) { opt_close(); return; }
    rect(0, 0, W, H, C(0x008080), 1); pal(0); wforce = 1; i = win(4, 4, 232, 232, "ECHTE INSTELLINGEN", 1); wforce = 0; if (!i) return;
    snprintf(b, sizeof b, "PAUZE  L/R: %s %d%%", EN[era], (int)minf(99, ep * 100.f / EGOAL)); tc(2, 120, 17, b, C(0x404048));
    track(29, "STEMEFFECT", E_[eff], eff, 7, osel == 0); track(68, "GLITCHES", O_[often], often, 5, osel == 1);
    if (osel == 2) rect(12, 107, 216, 17, C(0xaebfe6), 1); tx(0, 18, 105, "SCREENSAVER", C(0)); bevel(136, 107, 84, 17, C(0xffffff), 1); tc(0, 178, 105, SAVN[savt_], C(0x000090)); tri(133, 111, 133, 120, 127, 115.5f, C(0), 1); tri(223, 111, 223, 120, 229, 115.5f, C(0), 1);
    for (i = 0; i < 4; i++) { static const char *N[] = { "STANDAARD HERSTELLEN", "TERUG NAAR SJAAK", "SJAAK RESETTEN", "APP AFSLUITEN" }; int y = 145 + i * 17, on = osel == i + 4; bevel(18, y, 204, 17, PAPER, 0); if (on) rect(20, y + 2, 200, 12, i == 2 && osure ? C(0xf0c040) : C(0xaebfe6), 1); tc(0, 120, y - 2, i == 2 && osure ? "ALLES WISSEN? NOG EENS A" : i == 3 && oq == 1 ? "ECHT? NOG EENS A" : i == 3 && oq == 2 ? "HIJ TELT AF..." : N[i], i >= 2 ? C(0xb01010) : C(0)); }
    if (osel == 3) rect(12, 125, 216, 17, C(0xaebfe6), 1); tx(0, 18, 123, "TIJD (TEST)", C(0)); bevel(136, 125, 84, 17, C(0xffffff), 1); { struct tm *t = nowt(); snprintf(b, sizeof b, "%02d:%02d", t->tm_hour, t->tm_min); tc(0, 178, 123, b, toff ? C(0xb01010) : C(0x000090)); } tri(133, 129, 133, 138, 127, 133.5f, C(0), 1); tri(223, 129, 223, 138, 229, 133.5f, C(0), 1); (void)lx; (void)ly;
    tc(2, 120, 216, osel == 3 ? "< > UUR VERZETTEN    A: ECHTE TIJD" : osel == 2 ? "< > TIJD    A: BEKIJKEN    B: TERUG" : osel < 2 ? "< > SCHUIF    A: LUISTER    B: TERUG" : "A: OK    B: TERUG", C(0x202028));
}
