/* audio.h - the band, the two languages, the small sounds and the voices.  Mono, 22050 Hz */
#define SR 22050
#include "voices.h"
__asm__(".section .rodata\n.global vox_data\n.balign 4\nvox_data:\n.incbin \"voices.bin\"\n.byte 0\n.previous\n"); extern const uint8_t vox_data[];
typedef struct { float p, dp, m, dm, env, dec, idx, idec; int on; } Bell;
#define NB 28
static Bell bells[NB]; static int bell_n;
typedef struct { float p, dp, gl, env, dec; int on, sh; } Swp; static Swp swp[6]; static int swp_n;
typedef struct { float env, dec, lp, k, hp; int on; } Nz; static Nz nzs[6]; static int nz_n;
static struct { volatile float music, master, wind, water, muf; volatile int song, voice; volatile float bpm; volatile double ph; } A = { 0, 0, 0, 0, 1, 0, 0, 60, 0 };
static struct { volatile int id, on; volatile int pos; int pred, idx; float fr, cur, nxt; } VX_;
static float ast(float p) { int i; float f; p -= fli(p); p *= 1024; i = (int)p; f = p - i; i &= 1023; return sintab[i] + (sintab[i + 1] - sintab[i]) * f; }
static float mf[128];
static void audio_init(void) { int i; double v = 8.1757989; for (i = 0; i < 128; i++) { mf[i] = (float)v; v *= 1.0594630943592953; } }
static void bell_raw(float f, float vol, float decs, float ratio, float idx) { Bell *b = &bells[bell_n = (bell_n + 1) % NB]; b->on = 0; b->p = b->m = 0; b->dp = f / SR; b->dm = f * ratio / SR; b->env = vol; b->dec = 1 - 4.6f / (decs * SR); b->idx = idx; b->idec = 1 - 9.f / (decs * SR); b->on = 1; }
static void nz_raw(float vol, float decs, float k, float hp) { Nz *n = &nzs[nz_n = (nz_n + 1) % 6]; n->on = 0; n->env = vol; n->dec = 1 - 4.6f / (decs * SR); n->lp = 0; n->k = k; n->hp = hp; n->on = 1; }
static void swp_raw(float f0, float f1, float secs, float vol, int sh) { Swp *s = &swp[swp_n = (swp_n + 1) % 6]; s->on = 0; s->p = 0; s->dp = f0 / SR; s->gl = (f1 - f0) / SR / (secs * SR); s->env = vol; s->dec = 1 - 3.f / (secs * SR); s->sh = sh; s->on = (int)(secs * SR * 1.1f); }
#define LOCKED(x) do { SDL_LockAudio(); x; SDL_UnlockAudio(); } while (0)
static void sfx(float f, float vol, float decs, float ratio, float idx) { LOCKED(bell_raw(f, vol, decs, ratio, idx)); }
static void hiss(float vol, float decs, float k, float hp) { LOCKED(nz_raw(vol, decs, k, hp)); }
static void sweep(float f0, float f1, float secs, float vol, int sh) { LOCKED(swp_raw(f0, f1, secs, vol, sh)); }
/* small sounds of clay and wood */
static void snd_tap(float v) { LOCKED((bell_raw(620, .20f * v, .05f, 1.5f, 2.f), nz_raw(.12f * v, .02f, .5f, .3f))); }
static void snd_clay(float v) { LOCKED((swp_raw(420, 190, .07f, .28f * v, 1), nz_raw(.16f * v, .05f, .22f, .1f))); }      /* a piece of clay on wood */
static void snd_no(void) { LOCKED((swp_raw(300, 170, .22f, .26f, 1), swp_raw(320, 160, .30f, .16f, 1))); }
static void snd_boom(float v) { LOCKED((bell_raw(98, .55f * v, 1.1f, 1.41f, 5), bell_raw(233, .22f * v, .8f, 1.5f, 3), nz_raw(.30f * v, .5f, .12f, .05f))); }
static void snd_gulp(void) { LOCKED((swp_raw(520, 160, .12f, .3f, 1), swp_raw(200, 420, .09f, .2f, 0))); }
static void snd_page(void) { LOCKED(nz_raw(.14f, .12f, .6f, .5f)); }
static void snd_bell(float v) { LOCKED((bell_raw(1568, .16f * v, 1.6f, 2.76f, 1.2f), bell_raw(3136, .05f * v, .8f, 1.5f, .4f))); }   /* the clerk's bell */
static void vox(int id) { if (id < 0 || !A.voice) return; SDL_LockAudio(); VX_.id = id; VX_.pos = 0; VX_.pred = VX_.idx = 0; VX_.fr = 0; VX_.cur = VX_.nxt = 0; VX_.on = 1; SDL_UnlockAudio(); }
static void vox_stop(void) { VX_.on = 0; }
static float vox_next(void)
{
    static const int8_t IX8[8] = { -1, -1, -1, -1, 2, 4, 6, 8 }; int p = VX_.pos, c, st, d;
    if (p >= VO[VX_.id].len) { VX_.on = 0; return 0; }
    c = vox_data[VO[VX_.id].off + (p >> 1)]; c = p & 1 ? c >> 4 : c & 15; st = ima_st[VX_.idx]; d = (st >> 3) + (c & 4 ? st : 0) + (c & 2 ? st >> 1 : 0) + (c & 1 ? st >> 2 : 0);
    VX_.pred += c & 8 ? -d : d; if (VX_.pred > 32767) VX_.pred = 32767; if (VX_.pred < -32768) VX_.pred = -32768; VX_.idx += IX8[c & 7]; if (VX_.idx < 0) VX_.idx = 0; if (VX_.idx > 88) VX_.idx = 88; VX_.pos = p + 1; return VX_.pred * (1.f / 32768);
}
/* ---- the two languages, spoken.  Oomu: round, slow, sung through a wide mouth.  Krit: clicks and trills.  Every word has its own small tune, always the same ---- */
typedef struct { float t, len, f, F1, F2, F1b, F2b; int lang, word; } Syl;
static Syl syl[40]; static volatile int syl_n, av_on, av_word = -1; static volatile float av_open; static float av_t, av_end;
static void av_say(const int8_t *w, int n, int lang)
{
    static const float VO_[4][2] = { { 330, 760 }, { 480, 880 }, { 760, 1250 }, { 400, 1900 } }; static const int PEN[7] = { 57, 59, 62, 64, 66, 69, 71 }; int i, k, c = 0, q; float t = .05f; if (n < 1) return; SDL_LockAudio(); av_on = 0;
    for (i = 0; i < n && w[i] >= 0 && c < 34; i++) { int id = w[i], both = lang == 2 || id == 30, l2 = both ? 2 : lang, ns; for (q = 0; q < (l2 == 2 ? 2 : 1); q++) { int L_ = l2 == 2 ? q : l2, key = L_ == 0 && id == 8 ? 7 : L_ == 0 && id == 17 ? 18 : id; float u = t; ns = 2 + (hsh(key, 31 + L_) & 1); for (k = 0; k < ns; k++) { Syl *s = &syl[c++]; u32 h = hsh(key * 5 + k, 77 + L_); s->lang = L_; s->word = i; s->t = u;
                if (L_ == 0) { int a = h & 3, b = (h >> 3) & 3; if (a == b) b = (b + 1) & 3; s->len = .19f + .10f * ((h >> 7 & 3) / 3.f) + (k == ns - 1 ? .10f : 0); s->f = mf[PEN[(h >> 10) % 7]]; s->F1 = VO_[a][0]; s->F2 = VO_[a][1]; s->F1b = VO_[b][0]; s->F2b = VO_[b][1]; u += s->len + .015f; }
                else { s->len = .055f + .05f * ((h >> 7 & 3) / 3.f); s->f = 900 + 260.f * ((h >> 10) & 7); s->F1 = 40 + 14.f * ((h >> 14) & 3); s->F2 = (h >> 17 & 1) ? 1.5f : .6f; u += s->len + .035f; } } if (q == 0 || u > t) t = maxf(t, u); if (l2 == 2 && q == 0) t = syl[c - ns].t; }
        { float e = 0; for (q = 0; q < c; q++) e = maxf(e, syl[q].t + syl[q].len); t = e + (lang == 1 ? .15f : .13f); } }
    syl_n = c; av_end = t; av_t = 0; av_word = 0; av_on = 1; SDL_UnlockAudio();
}
static void av_stop(void) { av_on = 0; av_word = -1; av_open = 0; }
static float av_next(void)
{
    static float am[8], ph, ph2, env, nz, lp; static int cnt; static u32 rs = 7; float o = 0; int i, k; av_t += 1.f / SR; if (av_t > av_end) { av_on = 0; av_word = -1; av_open = 0; return 0; }
    for (i = 0; i < syl_n; i++) { const Syl *s = &syl[i]; float u = av_t - s->t; if (u < 0 || u >= s->len) continue; u /= s->len; av_word = s->word;
        if (s->lang == 0) { float e = minf(1, minf(u * 7, (1 - u) * 5)), f = s->f * (1 + .06f * (u - .3f) * ((i & 1) ? -1 : 1) + .012f * ast(av_t * 5.5f)); if (!(cnt++ & 15)) { float F1 = mixf(s->F1, s->F1b, u), F2 = mixf(s->F2, s->F2b, u), t = 0; for (k = 0; k < 8; k++) { float h = (k + 1) * f, a = (h - F1) / 130, b = (h - F2) / 170; am[k] = 1 / (1 + a * a) + .55f / (1 + b * b); t += am[k]; } for (k = 0; k < 8; k++) am[k] *= .85f / t; av_open = e * cl01((F1 - 250) / 450); }
            ph += f / SR; if (ph >= 1) ph -= 1; { float x = 0; for (k = 0; k < 8; k++) x += am[k] * ast(ph * (k + 1)); o += x * e * .62f; } }
        else { float e = maxf(0, 1 - u) * minf(1, u * 12), f = s->f * (1 + (s->F2 - 1) * u), tr = .5f + .5f * ast(av_t * s->F1); rs = rs * 1664525u + 1013904223u; nz = (int32_t)rs * (1.f / 2147483648.f); lp += (nz - lp) * .5f; ph2 += f / SR; if (ph2 >= 1) ph2 -= 1; o += (ast(ph2) + .35f * ast(ph2 * 2)) * e * (tr * tr) * .42f + (u < .12f ? (nz - lp) * .5f : 0); if (!(cnt++ & 15)) av_open = maxf(av_open, e); } }
    env += (0 - env) * .01f; if (!(cnt & 63)) av_open *= .97f; return o;
}
/* ---- music: one tune in two halves.  The slow half belongs to the Oomu, the quick one lives in its pauses and belongs to the Krit.  Only at the end are they played together ---- */
enum { SG_NONE, SG_TITLE, SG_MORN, SG_KRIT, SG_WORK, SG_CELL, SG_STORM, SG_NIGHT, SG_END, SG_TRAIL, NSONG };
#define __ -99
static const int8_t TO[8][8] = { { 0,__,__,__,2,__,__,__ }, { 4,__,__,__,__,__,__,__ }, { 5,__,__,__,4,__,__,__ }, { 1,__,__,__,__,__,__,__ }, { 2,__,__,__,4,__,__,__ }, { 5,__,__,__,7,__,__,__ }, { 6,__,__,__,4,__,1,__ }, { 0,__,__,__,__,__,__,__ } };
static const int8_t TK[8][8] = { { __,4,2,4,__,4,2,0 }, { __,2,4,5,__,7,5,__ }, { __,5,7,5,__,3,5,__ }, { __,4,6,4,__,6,8,__ }, { __,4,7,4,__,2,4,__ }, { __,3,5,7,__,5,3,__ }, { __,4,6,8,__,6,4,__ }, { __,4,2,4,7,__,__,__ } };
static const int8_t ROOT[8] = { 0, 5, 3, 4, 0, 3, 4, 0 }; static const int8_t SCL[3][7] = { { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 3, 5, 7, 9, 10 }, { 0, 2, 3, 5, 7, 8, 11 } };
static volatile int mu_i = -1;
static int deg(int d, int md, int base) { int o = 0; while (d < 0) { d += 7; o--; } while (d > 6) { d -= 7; o++; } return base + o * 12 + SCL[md][d]; }
static struct { float p, dp, tgt, env, tg; } pad[3];
static void pad_note(int k, float f, float v) { pad[k].tgt = f / SR; if (pad[k].env < .004f) pad[k].dp = pad[k].tgt; pad[k].tg = v * .42f; }
static void pluck(int n, float v, float d) { bell_raw(mf[n], v, d, 2.f, 1.2f); bell_raw(mf[n] * 1.004f, v * .4f, d * .5f, 1.f, 2.2f); }
static struct { float p, dp, tgt, env, tg; int hold; } lead[2]; static int lead_n;
static void ocar(int n, float v, float d) { int k = n >= 74 ? 1 : 0; lead[k].tgt = mf[n] / SR; if (lead[k].env < .003f) lead[k].dp = lead[k].tgt; lead[k].tg = v * .92f; lead[k].hold = (int)(d * SR * .95f); nz_raw(v * .10f, .05f, .6f, .5f); (void)lead_n; }        /* the round half */
static void mari(int n, float v, float d) { v *= 1.9f; d *= 1.6f; bell_raw(mf[n], v, d, 3.93f, .9f); bell_raw(mf[n + 12], v * .22f, d * .4f, 1.f, .3f); nz_raw(v * .10f, .012f, .7f, .6f); }                    /* the straight half */
static void mbox(int n, float v, float d) { bell_raw(mf[n], v, d, 3.98f, .5f); bell_raw(mf[n + 12], v * .25f, d * .5f, 1.f, .2f); }
static void bassn(int n, float v) { bell_raw(mf[n], v, .5f, 1.f, 1.8f); bell_raw(mf[n + 12], v * .5f, .32f, 1.f, 1.1f); }
static void tick_(float v) { nz_raw(v, .03f, .8f, .7f); }
static void tock(float v) { bell_raw(330, v, .05f, 1.41f, 1.5f); }
static void chordpad(int r, int md, int b, float v) { int k; for (k = 0; k < 3; k++) pad_note(k, mf[deg(r + k * 2, md, b)], v); }
static void ding(int o, float v) { int b = mu_i < 0 ? 0 : (mu_i >> 3) & 7; LOCKED(mbox(deg(ROOT[b] + (o % 3) * 2 + 7 * (o / 3), A.song == SG_STORM || A.song == SG_CELL || A.song == SG_NIGHT ? 1 : 0, 74), v, .8f)); }
static void chime_ok(void) { int k; SDL_LockAudio(); for (k = 0; k < 4; k++) mbox(74 + (int)(int8_t[4]){ 0, 4, 7, 12 }[k], .10f, .9f + k * .2f); SDL_UnlockAudio(); }
static void music_step(int i, float g)                /* i: eighths */
{
    int s = i & 7, b = (i >> 3) & 7, rep = (i >> 6), r = ROOT[b], o = TO[b][s], q = TK[b][s], k; if (A.song == SG_WORK) g *= 1.6f; if (A.song == SG_CELL) g *= 1.8f;
    switch (A.song) {
    case SG_TITLE: if (!(rep & 1)) { if (o != __) ocar(deg(o, 0, 62), .13f * g, .9f); } else if (q != __) mari(deg(q, 0, 74), .10f * g, .25f); if (s == 0 || s == 4) bassn(deg(s ? r + 4 : r, 0, s ? 38 : 50) , .15f * g); if (s == 0) chordpad(r, 0, 62, .026f * g); if (s == 2 || s == 6) for (k = 0; k < 3; k++) pluck(deg(r + k * 2, 0, 62), .028f * g, .16f); break;
    case SG_MORN: if (o != __) ocar(deg(o, 0, rep & 1 ? 74 : 62), .11f * g, .7f); if (!(s & 1)) { if (s & 2) for (k = 0; k < 3; k++) pluck(deg(r + k * 2, 0, 62), .036f * g, .11f); else bassn(deg(s ? r - 3 : r, 0, 50), .19f * g); } if (s == 3 && (b & 1)) tock(.05f * g); if (s == 7) tick_(.03f * g); break;
    case SG_KRIT: if (q != __) mari(deg(q, 1, 76), .10f * g, .16f); if (s == 0 || s == 3 || s == 6) bassn(deg(s == 3 ? r + 2 : r, 1, 52), .18f * g); tick_((s & 1 ? .025f : .05f) * g); if (s == 4) { tock(.09f * g); nz_raw(.08f * g, .06f, .5f, .4f); } if (s == 2 || s == 5) for (k = 0; k < 3; k++) pluck(deg(r + k * 2, 1, 64), .03f * g, .08f); break;
    case SG_WORK: if (s == 0) { chordpad(r, 0, 62, .022f * g); bassn(deg(r, 0, 50), .13f * g); } { static const uint8_t AR[8] = { 0, 2, 4, 2, 1, 2, 4, 2 }; if (!(s & 1) || (rep & 1)) pluck(deg(r + AR[s], 0, 62), .034f * g, .3f); } if ((rep & 3) == 1 && o != __) ocar(deg(o, 0, 62), .05f * g, .8f); if ((rep & 3) == 3 && q != __ && s < 4) mari(deg(q, 0, 74), .04f * g, .2f); if (s == 4) tock(.03f * g); break;
    case SG_CELL: if (s == 0 && !(b & 1)) { pad_note(0, mf[deg(r, 1, 50)], .05f * g); pad_note(1, mf[deg(r + 4, 1, 50)], .036f * g); pad_note(2, mf[deg(r + 2, 1, 62)], .022f * g); } if ((rep & 1) == 0 && o != __ && (b & 3) < 2) mbox(deg(o, 1, 74), .05f * g, 2.2f); if ((rep & 1) && q != __ && (b & 3) == 1) mbox(deg(q, 1, 74), .032f * g, 1.6f); if (s == 6 && b == 3) bell_raw(82, .16f * g, 1.4f, 1.41f, 2); break;
    case SG_STORM: { static const uint8_t OS[8] = { 0, 0, 2, 0, 4, 0, 2, 1 }; bassn(deg(r + (s == 7), 2, 50) + (s & 1 ? 12 : 0), (s & 1 ? .08f : .17f) * g); pluck(deg(r + OS[s], 2, 62), .06f * g, .12f); if (s == 0 || s == 3 || s == 6) bell_raw(110, .22f * g, .14f, 1.5f, 3); if (s == 4) nz_raw(.16f * g, .12f, .5f, .3f); tick_(.03f * g); if (q != __ && (rep & 1)) mari(deg(q, 2, 74), .06f * g, .12f); if (o != __ && !(rep & 1)) ocar(deg(o, 2, 62), .10f * g, .5f); if (s == 0) chordpad(r, 2, 62, .02f * g); break; }
    case SG_NIGHT: if (s == 0) { pad_note(0, mf[deg(r, 2, 50)], .042f * g); pad_note(1, mf[deg(r + 2, 2, 62)], .028f * g); pad_note(2, mf[deg(r + 4, 2, 62)], .022f * g); } if (o != __) ocar(deg(o, 2, 62), .09f * g, 1.3f); if ((rep & 1) && s == 6) mbox(deg(r + 4, 2, 74), .03f * g, 1.4f); break;
    case SG_END: if (o != __) { ocar(deg(o, 0, 62), .12f * g, .9f); if (rep & 1) ocar(deg(o, 0, 74), .06f * g, .8f); } if (q != __) mari(deg(q, 0, 74), .09f * g, .25f); if (s == 0 || s == 4 || s == 6) bassn(deg(s == 4 ? r - 3 : r, 0, 50), (s == 6 ? .09f : .18f) * g); if (s == 2 || s == 5) for (k = 0; k < 3; k++) pluck(deg(r + k * 2, 0, 62), .034f * g, .18f); if (s == 0) chordpad(r, 0, 62, .034f * g); if (s & 1) tick_(.025f * g); if (s == 4) nz_raw(.06f * g, .07f, .5f, .4f); if (rep & 1 && s == 0) mbox(deg(r + 4, 0, 86), .025f * g, 1.2f); break;
    case SG_TRAIL: { static const uint8_t OS[8] = { 0, 4, 2, 4, 0, 4, 2, 1 }; if (s == 0) { bell_raw(98, .3f * g, .5f, 1.5f, 3); chordpad(r, 2, 50, .035f * g); } pluck(deg(r + OS[s], 2, 62), .055f * g, .14f); if (rep & 1) { bassn(deg(r, 2, 50), .13f * g); tick_(.04f * g); if (o != __) ocar(deg(o, 2, 74), .10f * g, .6f); if (q != __) mari(deg(q, 2, 74), .06f * g, .14f); } else if (o != __) ocar(deg(o, 2, 62), .10f * g, .8f); break; }
    default: break; }
}
static void song(int s, float bpm, float vol) { SDL_LockAudio(); if (A.song != s) { int k; A.song = s; A.ph = -.3; mu_i = -1; for (k = 0; k < 3; k++) pad[k].tg = 0; lead[0].tg = lead[1].tg = 0; } A.bpm = bpm; A.music = vol; SDL_UnlockAudio(); }
static void song_at(float ph) { SDL_LockAudio(); A.ph = ph; mu_i = fli(ph * 2 - .0001f); SDL_UnlockAudio(); }
static void audio_cb(void *ud, Uint8 *st, int len)
{
    static float w1, w3, w4, lp, dc, g[7], sw, dl[7000], gm, duck = 1, vib, mlp, mlp2; static u32 rs = 99991; static int di;
    int16_t *o = (int16_t *)st; int i, k, n = len / 2; (void)ud;
    for (i = 0; i < n; i++) {
        float s = 0, w, x; rs = rs * 1664525u + 1013904223u; w = (int32_t)rs * (1.f / 2147483648.f);
        if (!(i & 15)) { g[1] += (A.wind - g[1]) * .006f; g[2] += (A.water - g[2]) * .006f; g[3] += (A.muf - g[3]) * .02f; g[5] += (A.music - g[5]) * .02f; gm += (A.master - gm) * .02f; duck += ((VX_.on ? .32f : av_on ? .62f : 1) - duck) * .02f; }
        if (A.song) { double p = A.ph + A.bpm / 60.0 / SR; int q; A.ph = p; q = fli((float)(p * 2)); if (q > mu_i) { mu_i = q; if (q >= 0) music_step(q, g[5] * 1.6f); } }
        sw += .07f / SR; if (sw >= 64) sw -= 64; w1 += (w - w1) * .10f; w3 += (w - w3) * .015f; w4 += (w - w4) * .45f;
        for (k = 0; k < NB; k++) if (bells[k].on) { Bell *b = &bells[k]; b->m += b->dm; if (b->m >= 1) b->m -= fli(b->m); b->p += b->dp; if (b->p >= 1) b->p -= 1; s += ast(b->p + b->idx * .159f * ast(b->m)) * b->env; b->env *= b->dec; b->idx *= b->idec; if (b->env < .0004f) b->on = 0; }
        vib += 5.2f / SR; if (vib > 1) vib -= 1;
        for (k = 0; k < 3; k++) { pad[k].env += (pad[k].tg - pad[k].env) * .0002f; if (!A.song) pad[k].tg = 0; if (pad[k].env > .0008f) { pad[k].dp += (pad[k].tgt - pad[k].dp) * .002f; pad[k].p += pad[k].dp; if (pad[k].p >= 1) pad[k].p -= 1; x = pad[k].p; s += (ast(x) * .8f + .55f * ast(x * 2 + .1f * ast(vib)) + .4f * ast(x * 3) + .25f * ast(x * 5)) * pad[k].env * (1 + .22f * ast(vib)); } }
        for (k = 0; k < 2; k++) { if (lead[k].hold > 0) { if (--lead[k].hold == 0) lead[k].tg = 0; } lead[k].env += (lead[k].tg - lead[k].env) * (lead[k].tg > lead[k].env ? .0016f : .00035f); if (lead[k].env > .0006f) { lead[k].dp += (lead[k].tgt - lead[k].dp) * .0035f; lead[k].p += lead[k].dp * (1 + .004f * ast(vib)); if (lead[k].p >= 1) lead[k].p -= 1; x = lead[k].p; s += (ast(x) + .32f * ast(x * 2) + .16f * ast(x * 3) + .05f * ast(x * 5) + w1 * .22f) * lead[k].env * (1 + .10f * ast(vib)); } }
        /* thin skin, water and a small radio all take the top away from the band */
        if (g[3] < .98f) { float q = .03f + g[3] * g[3] * .8f; mlp += (s - mlp) * q; mlp2 += (mlp - mlp2) * q; s = mlp2 * (1 + (1 - g[3]) * .7f); } else mlp = mlp2 = s;
        s += (w1 - w3) * g[1] * (.5f + .5f * ast(sw * 1.9f) * ast(sw * 1.1f)) * .9f + (w1 * .7f + w3 * 2.2f) * g[2] * (.6f + .4f * ast(sw * 2.7f));
        for (k = 0; k < 6; k++) { if (swp[k].on > 0) { Swp *q = &swp[k]; q->on--; if (q->dp > 20.f / SR || q->gl > 0) q->dp += q->gl; q->p += q->dp; if (q->p >= 1) q->p -= 1; x = ast(q->p); s += (q->sh ? x + .5f * ast(q->p * 2) + .3f * ast(q->p * 3) : x) * q->env; q->env *= q->dec; } if (nzs[k].on) { Nz *q = &nzs[k]; q->lp += (w - q->lp) * q->k; s += (q->lp - q->hp * w1) * q->env; q->env *= q->dec; if (q->env < .0005f) q->on = 0; } }
        x = dl[di]; lp += (x - lp) * .35f; dl[di] = s * .20f + lp * .32f; if (++di >= 4900) di = 0; s = (s + lp * .30f) * duck;
        if (VX_.on) { VX_.fr += 16000.f / SR; if (VX_.fr >= 1) { VX_.fr -= 1; VX_.cur = VX_.nxt; VX_.nxt = vox_next(); } s += (VX_.cur + (VX_.nxt - VX_.cur) * VX_.fr) * (A.voice == 1 ? .5f : A.voice == 2 ? .8f : 1.15f); }
        if (av_on) s += av_next() * .62f * (VX_.on ? .35f : 1);
        s *= gm; dc += (s - dc) * .035f; s -= dc * .85f; s *= 1.6f; s = s > 1.5f ? 1.f : s < -1.5f ? -1.f : s - s * s * s * .148f; o[i] = (int16_t)(s * 30000);
    }
}
