/* life.h - what makes him less of a jukebox: he answers with his face, sticks another swear word on every joke, asks questions and remembers the answer,
   feels the real volume, light and battery of the FunKey, and mumbles when nobody listens. */
#include <SDL/SDL_thread.h>
/* ---- faces instead of lines ---- */
enum { R_NONE, R_ROLL, R_AWAY, R_WINK, R_WAVE, R_STARE, R_MORSE, NREACT };
static int rk, rlast; static float rt;
static void react(void)
{
    int k; do k = 1 + rn() % (NREACT - 1); while (k == rlast); rlast = rk = k; rt = 0;
    if (k == R_WAVE) { blip(0, 420, .10f, .12f, 6); blip(0, 260, .10f, .3f, -4); } else if (k == R_WINK) blip(0, 990, .10f, .05f, 0); else if (k == R_AWAY) blip(0, 200, .12f, .18f, -3);
    if ((k == R_ROLL || k == R_AWAY || k == R_STARE) && rn() % 3 == 0) start_(pick(rn() & 1 ? P_SIGH : P_HRD));
}
static void react_think(float dt) { if (!rk) return; { float a = rt; rt += dt; if (rk == R_MORSE) { static const float N[] = { .05f, .2f, .35f, .62f, .77f }; int i; for (i = 0; i < 5; i++) if (a < N[i] && rt >= N[i]) blip(0, 760, .12f, i == 2 ? .16f : .05f, 0); } } if (rt > 1.5f) rk = 0; }
static void react_eye(float *lid, float *brow, float *x, float *y, float *pup)
{
    float a = rt * 4.2f; switch (rk) { case R_ROLL: *lid = .42f; *brow = -.3f; *x = -cs(a) * 11; *y = -absf(sn(a)) * 12; break; case R_AWAY: *lid = .55f; *brow = .8f; *x = last_b & 1 ? 12 : -12; *y = 5; break; case R_WINK: *lid = rt > .25f && rt < .6f ? 1 : .3f; *brow = -.5f; break; case R_STARE: *lid = .02f; *brow = .9f; *x = *y = 0; *pup = .45f; break; case R_MORSE: *lid = (int)(rt * 7) & 1 ? .9f : .3f; break; default: break; }
}
/* ---- another swear word on every joke ---- */
static int has_sw(int id) { static const char *N[] = { "eikel", "Eikel", "lul", "ukkel", "ufter", "lootzak", "ijkerd", "loojo", "annenkoek", "lapjanus", "ladiool", "zak hooi" }; int i; for (i = 0; i < 12; i++) if (strstr(VO[id].t, N[i])) return 1; return 0; }
static void stick(int id) { int k = rn() % 10; if (val[2] <= 0) return; if (has_sw(id) && k > 3) return; if (k < 5) then_(pick(P_HRD)); else if (k < 9) then_(pick(P_SCH)); else { then_(pick(P_HRD)); then_(pick(P_SCH)); } }        /* fuck, shit, godverdomme and friends most of all; then one from the dictionary */
/* ---- questions; A is yes, B is no, and he remembers ---- */
static int ynq, ynn; static float ynt;
static void yn_go(void) { static const int Q[5] = { V_yq1, V_yq2, V_yq3, V_yq4, V_yq5 }; int i, k = rn() % 5; for (i = 0; i < 5 && yns[k]; i++) k = (k + 1) % 5; ynq = k + 1; ynt = 0; ynn++; start_(Q[k]); }
static int yn_old(void) { static const int M[2][2] = { { V_ym1, V_ym2 }, { V_ym3, V_ym4 } }; int k = rn() & 1; if (!yns[k]) k ^= 1; if (!yns[k]) return pick(P_SOLO); return M[k][yns[k] - 1]; }         /* what you once said comes back */
static void yn_press(int b)
{
    static const int A[5][2] = { { V_yy1, V_yn1 }, { V_yy2, V_yn2 }, { V_yy3, V_yn3 }, { V_yy4, V_yn4 }, { V_yy5, V_yn5 } }; if (ynt < .5f || (b != B_A && b != B_B)) { blip(0, 180, .12f, .08f, -2); return; }
    { int k = ynq - 1, no = b == B_B; ynq = 0; yns[k] = no + 1; ep += 3; blip(0, no ? 260 : 660, .15f, .15f, no ? -2 : 2); start_(A[k][no]); save_state(); }
}
static int yn_think(float dt) { if (!ynq) return 0; ynt += dt; since = minf(since, 5); if (cur < 0 && ynt > 14) { ynq = 0; start_(pick(P_SIGH)); } return 1; }
static void yn_draw(void)
{
    float q; if (!ynq) return; q = pop(ynt * .7f); { int y = (int)(200 - 54 * q); rect(20, y, 200, 48, C(0x050608), 1); rect(21, y + 1, 198, 46, C(0xe8e2cc), 1); rect(21, y + 1, 198, 3, C(0xffffff), 1); btnw(30, y + 15, 84, "A: JA", (int)(T * 2) & 1); btnw(126, y + 15, 84, "B: NEE", !((int)(T * 2) & 1)); tc(2, 120, y + 36, "HIJ ONTHOUDT HET", C(0x8a7a60)); }
}
/* ---- the body: volume, light, battery.  Read beside the game, because the two commands take their time ---- */
static volatile int hvol = -1, hlit = -1, hbat = -1, hchg; static volatile int hrun = 1;
#ifdef FUNKEY
static int askn(const char *c) { FILE *f = popen(c, "r"); int n = -1; if (f) { if (fscanf(f, "%d", &n) != 1) n = -1; pclose(f); } return n; }
static int hw_loop(void *u)
{
    char s[24]; FILE *f; int n; (void)u; while (hrun) {
        hvol = askn("volume get 2>/dev/null"); hlit = askn("brightness get 2>/dev/null"); if ((f = fopen("/sys/class/power_supply/axp20x-battery/capacity", "r"))) { if (fscanf(f, "%d", &n) == 1) hbat = n; fclose(f); }
        if ((f = fopen("/sys/class/power_supply/axp20x-battery/status", "r"))) { if (fscanf(f, "%23s", s) == 1) hchg = !strcmp(s, "Charging"); fclose(f); } for (n = 0; n < 30 && hrun; n++) SDL_Delay(100); }
    return 0;
}
#endif
static int cpull_(void);
static int hw_think(float dt)                                                        /* 1: he felt something */
{
    static int v = -1, l = -1, c = -1, low; static float cool; int id = -1, b = hbat; if (cool > 0) cool -= dt;
    if (melt || upd || upg || fin || qst || carla || cpull_() || (cur >= 0 && (late || VO[cur].pool == P_SONG || VO[cur].pool == P_DEAD || VO[cur].pool == P_BOOT || VO[cur].pool == P_HW))) return 0;      /* he keeps it for later */
    if (hvol >= 0) { if (v >= 0 && hvol != v) id = hvol < v ? V_hv1 : V_hv2; v = hvol; } if (hlit >= 0) { if (l >= 0 && hlit != l) id = hlit < l ? V_hl1 : V_hl2; l = hlit; }
    if (cool > 0) id = -1;
    if (b >= 0) { if (c >= 0 && hchg && !c) { id = V_hb2; low = 0; } c = hchg; if (!hchg && b <= 5 && low < 2) { id = V_hb3; low = 2; } else if (!hchg && b <= 20 && low < 1) { id = V_hb1; low = 1; } else if (b > 25) low = 0; }
    if (id < 0) return 0; cool = 25; ynq = 0; start_(id); return 1;
}
/* ---- a few notes of his own, one tune per system ---- */
static struct { float t, f, v, d; int k; } nq_[20]; static int nqn;
static void note(float t, float f, float v, float d, int k) { if (nqn < 20) { nq_[nqn].t = t; nq_[nqn].f = f; nq_[nqn].v = v; nq_[nqn].d = d; nq_[nqn++].k = k; } }
static void notes(float dt) { int i; for (i = 0; i < nqn; ) { nq_[i].t -= dt; if (nq_[i].t <= 0) { blip(nq_[i].k, nq_[i].f, nq_[i].v, nq_[i].d, 0); nq_[i] = nq_[--nqn]; } else i++; } }
