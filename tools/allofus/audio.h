/* audio.h - wings, wind and a small band that grows with the flock: harp, glass, strings, drum.  Starlings, the falcon, the sea, and the voices.  Mono, 22050 Hz. */
#define SR 22050
#include "voices.h"
__asm__(".section .rodata\n.global vox_data\n.balign 4\nvox_data:\n.incbin \"voices.bin\"\n.byte 0\n.previous\n"); extern const uint8_t vox_data[];
typedef struct { float p, dp, m, dm, env, dec, idx, idec; int on; } Bell;
#define NB 28
static Bell bells[NB]; static int bell_n;
typedef struct { float p, dp, gl, env, dec; int on, sh; } Swp; static Swp swp[6]; static int swp_n;
typedef struct { float env, dec, lp, k, hp; int on; } Nz; static Nz nzs[6]; static int nz_n;
static struct { volatile float music, master, wind, water, wings, muf; volatile int song, voice; volatile float bpm; volatile double ph, lim; } A = { 0, 0, 0, 0, 0, 1, 0, 0, 60, 0, 1e9f };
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
static void snd_tap(float v) { LOCKED((bell_raw(880, .10f * v, .05f, 2.f, .8f), nz_raw(.05f * v, .02f, .6f, .3f))); }
static void snd_boom(float v) { LOCKED((swp_raw(200, 62, .6f, .5f * v, 1), nz_raw(.35f * v, .5f, .12f, 0))); }
static void chime_ok(void) { LOCKED((bell_raw(784, .12f, .5f, 3.98f, .5f), bell_raw(1175, .10f, .7f, 3.98f, .4f))); }
static void snd_page(void) { LOCKED((nz_raw(.12f, .14f, .8f, .6f), nz_raw(.06f, .05f, .5f, .2f))); }
static void snd_join(void) { int i; static const int N[6] = { 62, 65, 69, 72, 76, 81 }; SDL_LockAudio(); for (i = 0; i < 6; i++) bell_raw(mf[N[i]], .085f, .7f + .3f * i, 3.98f, .5f); nz_raw(.30f, 1.3f, .35f, .5f); nz_raw(.16f, 2.2f, .20f, .4f); SDL_UnlockAudio(); }
static void snd_find(void) { int i; static const int N[4] = { 74, 81, 86, 93 }; SDL_LockAudio(); for (i = 0; i < 4; i++) bell_raw(mf[N[i]], .09f, .6f + .4f * i, 2.f, .5f); SDL_UnlockAudio(); }
static void snd_echo(int k) { LOCKED((bell_raw(330 + 40 * (k % 3), .20f, 1.6f, 1.41f, 2.4f), bell_raw(662 + 80 * (k % 3), .07f, 1.2f, 2.76f, 1.2f))); }
static void snd_bump(void) { LOCKED((nz_raw(.40f, .35f, .4f, .4f), swp_raw(300, 120, .2f, .24f, 1))); }
static void snd_horn(void) { LOCKED((swp_raw(147, 145, 3.2f, .34f, 1), swp_raw(220, 218, 3.0f, .26f, 1), swp_raw(294, 292, 2.6f, .10f, 1))); }
static void snd_scream(void) { int i; SDL_LockAudio(); for (i = 0; i < 2; i++) { swp_raw(2500 - i * 300, 1700 - i * 200, .5f + .3f * i, .14f, 1); } bell_raw(2100, .10f, .5f, 1.03f, 3.f); nz_raw(.06f, .5f, .8f, .4f); SDL_UnlockAudio(); }
static void snd_answer(void) { LOCKED((swp_raw(1900, 1500, .45f, .08f, 1), swp_raw(1600, 1300, .7f, .05f, 1), bell_raw(880, .06f, 1.4f, 2.f, .5f))); }
static void snd_dive(void) { LOCKED((swp_raw(1500, 260, .55f, .13f, 0), nz_raw(.45f, .6f, .5f, .6f))); }
static void snd_miss(void) { LOCKED((nz_raw(.45f, .4f, .6f, .6f), bell_raw(587, .14f, .5f, 2.f, 1.f), bell_raw(880, .10f, .6f, 2.f, 1.f))); }
static void snd_peck(void) { static int k; k++; LOCKED((nz_raw(.07f, .02f, .7f, .2f), bell_raw(1200 + 300 * (k % 4), .05f, .04f, 1.5f, 1.f))); }
static void snd_dot(int k) { static const int N[8] = { 62, 65, 67, 69, 72, 74, 77, 79 }; int n = N[k & 7] + 12 * ((k >> 3) & 1); LOCKED((bell_raw(mf[n], .14f, .7f, 3.98f, .7f), bell_raw(mf[n + 12], .05f, .5f, 1.f, .3f))); }
static void snd_cold(void) { LOCKED((bell_raw(1568, .08f, .8f, 2.76f, .6f), bell_raw(1480, .08f, .9f, 2.76f, .6f))); }
static void snd_soft(void) { LOCKED((swp_raw(900, 700, .5f, .07f, 1), swp_raw(700, 620, .6f, .05f, 1))); }
static void snd_splash(float v) { LOCKED((nz_raw(.7f * v, .9f, .35f, .2f), nz_raw(.4f * v, 1.6f, .12f, 0))); }
static void snd_gust(void) { LOCKED((nz_raw(.6f, 2.4f, .25f, .2f), swp_raw(240, 420, 1.6f, .06f, 0))); }
static void snd_bell(float v) { SDL_LockAudio(); bell_raw(262, .30f * v, 3.2f, 1.f, .6f); bell_raw(262 * 2.0f, .22f * v, 2.6f, 2.76f, 1.6f); bell_raw(262 * 2.4f, .15f * v, 2.0f, 1.f, .4f); bell_raw(262 * 5.4f, .08f * v, 1.1f, 1.f, .3f); nz_raw(.12f * v, .03f, .7f, .2f); SDL_UnlockAudio(); }
static void snd_off(void) { LOCKED((nz_raw(.35f, .03f, .8f, .2f), swp_raw(420, 90, .9f, .22f, 1), bell_raw(1318, .10f, 1.4f, 3.98f, .4f), bell_raw(1760, .08f, 1.8f, 3.98f, .3f))); }
static void snd_rumble(void) { LOCKED((nz_raw(.34f, 1.9f, .06f, 0), bell_raw(1760, .05f, 1.6f, 1.01f, 2.f))); }
static void snd_strike(void) { LOCKED((nz_raw(.9f, .12f, .8f, 0), nz_raw(.8f, .9f, .16f, 0), nz_raw(.5f, 2.6f, .05f, 0), swp_raw(190, 60, .8f, .4f, 1))); }
static void vox(int id) { if (id < 0 || !A.voice) return; SDL_LockAudio(); VX_.id = id; VX_.pos = 0; VX_.pred = VX_.idx = 0; VX_.fr = 0; VX_.cur = VX_.nxt = 0; VX_.on = 1; SDL_UnlockAudio(); }
static void vox_stop(void) { VX_.on = 0; }
static float vox_next(void)
{
    static const int8_t IX8[8] = { -1, -1, -1, -1, 2, 4, 6, 8 }; int p = VX_.pos, c, st, d;
    if (p >= VO[VX_.id].len) { VX_.on = 0; return 0; }
    c = vox_data[VO[VX_.id].off + (p >> 1)]; c = p & 1 ? c >> 4 : c & 15; st = ima_st[VX_.idx]; d = (st >> 3) + (c & 4 ? st : 0) + (c & 2 ? st >> 1 : 0) + (c & 1 ? st >> 2 : 0);
    VX_.pred += c & 8 ? -d : d; if (VX_.pred > 32767) VX_.pred = 32767; if (VX_.pred < -32768) VX_.pred = -32768; VX_.idx += IX8[c & 7]; if (VX_.idx < 0) VX_.idx = 0; if (VX_.idx > 88) VX_.idx = 88; VX_.pos = p + 1; return VX_.pred * (1.f / 32768);
}
/* one tune, in D: it climbs like counting, and falls back.  Songs: 1 pier 2 fog 3 falcon 4 roof 5 snow 6 boat 7 storm 8 one 9 the end 10 counting 11 title 12 trailer */
#define NSONG 13
static const uint8_t TUNE[128] = {
    62,0,64,0,65,0,69,0, 0,0,67,0,65,0,64,0, 65,0,67,0,69,0,72,0, 0,0,0,0,69,0,0,0, 70,0,72,0,74,0,77,0, 0,0,76,0,74,0,72,0, 69,0,0,0,72,0,67,0, 0,0,0,0,0,0,0,0,
    62,0,64,0,65,0,69,0, 0,0,72,0,70,0,69,0, 74,0,76,0,77,0,81,0, 0,0,79,0,77,0,76,0, 74,0,0,0,70,0,72,0, 74,0,0,0,69,0,0,0, 67,0,69,0,65,0,64,0, 62,0,0,0,0,0,0,0 };
static const uint8_t CHO[16][4] = { { 38, 57, 62, 65 }, { 38, 57, 62, 65 }, { 41, 57, 60, 65 }, { 41, 57, 60, 65 }, { 46, 58, 62, 65 }, { 46, 58, 62, 67 }, { 36, 55, 60, 64 }, { 36, 55, 60, 67 }, { 38, 57, 62, 65 }, { 43, 58, 62, 67 }, { 38, 57, 62, 69 }, { 36, 55, 60, 67 }, { 46, 58, 62, 65 }, { 38, 57, 62, 65 }, { 45, 57, 61, 64 }, { 38, 57, 62, 65 } };
static volatile int mu_i = -1;
static struct { float p, dp, tgt, env, tg; } pad[3];
static void pad_note(int k, float f, float v) { pad[k].tgt = f / SR; if (pad[k].env < .004f) pad[k].dp = pad[k].tgt; pad[k].tg = v; }
static void pads(const uint8_t *c, float v) { int k; for (k = 0; k < 3; k++) pad_note(k, mf[c[k + 1]], v); }
static void pluck(int n, float v, float d) { bell_raw(mf[n], v, d, 2.f, 1.2f); bell_raw(mf[n] * 1.004f, v * .4f, d * .5f, 1.f, 2.2f); }
static void reed(int n, float v, float d) { bell_raw(mf[n], v, d, 1.f, 1.5f); bell_raw(mf[n] * 1.006f, v * .7f, d, 3.f, .8f); }
static void mbox(int n, float v, float d) { bell_raw(mf[n], v, d, 3.98f, .5f); bell_raw(mf[n + 12], v * .25f, d * .5f, 1.f, .2f); }
static void bassn(int n, float v) { bell_raw(mf[n], v, .5f, 1.f, 1.8f); bell_raw(mf[n + 12], v * .5f, .32f, 1.f, 1.1f); }
static void brush(float v) { nz_raw(v, .07f, .75f, .7f); }
static volatile int band = 600;                                        /* how many of us: the band grows with it */
static void drumm(float v) { swp_raw(170, 75, .16f, v, 1); nz_raw(v * .25f, .04f, .2f, 0); }
static void music_step(int i, float g)                /* i: eighths */
{
    static const int8_t AR[3][8] = { { 1, 2, 3, 2, 1, 2, 3, 2 }, { 1, 3, 2, 3, 1, 3, 2, 3 }, { 1, 2, 3, 1, 2, 3, 2, 3 } }; int s = i & 7, bar = (i >> 3) & 15, rep = (i >> 7) & 1, n = TUNE[i & 127], k, big = band > 800, m; const uint8_t *c = CHO[bar]; m = c[0] + (c[0] < 43 ? 12 : 0);
    switch (A.song) {
    case 1: case 11: if (s == 0) { bassn(m, .17f * g); pads(c, .009f * g); } if (s == 4) bassn(m + 7, .12f * g); pluck(c[AR[0][s]] + 12, .055f * g, .5f); if (n && (rep || A.song == 11)) mbox(n + 12, .10f * g, 1.3f); if (rep && (s == 2 || s == 6)) brush(.05f * g); break;
    case 2: if (s == 0) pads(c, .015f * g); if (s == 0 && !(bar & 1)) bell_raw(mf[m], .15f * g, 2.6f, 1.f, 1.5f); if (n && (i & 3) == 0) mbox(n + 12, .075f * g, 2.4f); if (s == 6 && rep) mbox(c[2] + 24, .035f * g, 1.6f); break;
    case 3: if (s == 0 || s == 3) bassn(m, .20f * g); if (s == 6) bassn(m + 12, .12f * g); if (!(s & 1)) drumm(.14f * g); if (s == 4) brush(.14f * g); brush(.025f * g); if (rep || bar > 7) pluck(c[AR[1][s]], .06f * g, .2f); if (n && rep) reed(n, .075f * g, .5f); if (s == 0) pads(c, .008f * g); break;
    case 4: if (s == 0) bassn(m, .16f * g); if (s == 3 || s == 6) for (k = 1; k < 4; k++) pluck(c[k] + 12, .035f * g, .22f); if (n) { mbox(n + 12, .10f * g, .9f); if (rep) pluck(n, .06f * g, .4f); } if (s == 2 || s == 6) brush(.045f * g); break;
    case 5: if (s == 0) { pads(c, .010f * g); bell_raw(mf[m], .12f * g, 2.2f, 1.f, 1.4f); } if (n) { mbox(n + 24, .050f * g, 2.2f); if (rep) mbox(n + 12, .055f * g, 1.6f); } if (s == 4) mbox(c[3] + 12, .035f * g, 1.4f); break;
    case 6: if (s == 0 || s == 4) bassn(m + (s ? 7 : 0), .18f * g); pluck(c[AR[2][s]] + 12, .06f * g, .35f); if (s == 0) pads(c, .012f * g); if (n) { reed(n + 12, .055f * g, .7f); if (rep) mbox(n + 12, .07f * g, 1.1f); } if (s == 2 || s == 6) brush(.07f * g); if (s == 0) drumm(.13f * g); break;
    case 7: case 12: bassn(m - 0 + (s == 5 ? 3 : 0), (s & 1 ? .11f : .19f) * g); if (s == 0 || s == 3 || s == 6) drumm(.20f * g); if (s == 4) { brush(.2f * g); drumm(.12f * g); } if (s == 0) pads(c, .016f * g); if (n) { reed(n + 12, .07f * g, .55f); if (A.song == 12) mbox(n + 24, .05f * g, 1.1f); } if (rep || A.song == 12) pluck(c[AR[2][s]] + 12, .05f * g, .2f); break;
    case 8: if (n && (rep || !(bar & 2))) mbox(n + 12, .075f * g, 2.6f); if (s == 0 && rep) pad_note(0, mf[c[1]], .012f * g); break;
    case 9: if (s == 0 || s == 4) bassn(m + (s ? 7 : 0), .17f * g); pluck(c[AR[0][s]] + 12, .055f * g, .5f); if (s == 0) pads(c, .015f * g); if (n) { mbox(n + 12, .09f * g, 1.5f); mbox(n + 24, .04f * g, 1.3f); reed(n, .07f * g, .9f); } if (s == 2 || s == 6) brush(.06f * g); if (s == 0) drumm(.10f * g); break;
    case 10: if (s == 0) { pads(c, .013f * g); bell_raw(mf[m], .13f * g, 2.f, 1.f, 1.4f); } if (!(s & 1)) mbox(c[1 + (s >> 1) % 3] + 12, .05f * g, 1.5f); break;
    default: break; } (void)big;
}
static void song(int s, float bpm, float vol) { SDL_LockAudio(); if (A.song != s) { int k; A.song = s; A.ph = 0; mu_i = -1; for (k = 0; k < 3; k++) pad[k].tg = 0; } A.bpm = bpm; A.music = vol; A.lim = 1e9f; SDL_UnlockAudio(); }
static void song_at(float ph) { SDL_LockAudio(); A.ph = ph; mu_i = fli(ph * 2 - .0001f); SDL_UnlockAudio(); }
static void audio_cb(void *ud, Uint8 *st, int len)
{
    static float w1, w3, w4, lp, dc, g[7], sw, dl[7000], gm, duck = 1, vib, fl, mlp, mlp2; static u32 rs = 99991; static int di;
    int16_t *o = (int16_t *)st; int i, k, n = len / 2; (void)ud;
    for (i = 0; i < n; i++) {
        float s = 0, w, x; rs = rs * 1664525u + 1013904223u; w = (int32_t)rs * (1.f / 2147483648.f);
        if (!(i & 15)) { g[1] += (A.wind - g[1]) * .006f; g[2] += (A.water - g[2]) * .006f; g[3] += (A.muf - g[3]) * .02f; g[4] += (A.wings - g[4]) * .01f; g[5] += (A.music - g[5]) * .02f; gm += (A.master - gm) * .02f; duck += ((VX_.on ? .34f : 1) - duck) * .02f; }
        if (A.song) { double p = A.ph + A.bpm / 60.0 / SR; int q; if (p > A.lim) p = A.lim; A.ph = p; { double h_ = p - (int)p; q = (int)p * 2 + (A.song == 3 || A.song == 4 ? h_ >= .56 : h_ >= .5); } if (q > mu_i) { mu_i = q; if (q >= 0) music_step(q, g[5] * 2.0f); } }
        sw += .07f / SR; if (sw >= 64) sw -= 64; w1 += (w - w1) * .10f; w3 += (w - w3) * .015f; w4 += (w - w4) * .45f;
        for (k = 0; k < NB; k++) if (bells[k].on) { Bell *b = &bells[k]; b->m += b->dm; if (b->m >= 1) b->m -= fli(b->m); b->p += b->dp; if (b->p >= 1) b->p -= 1; s += ast(b->p + b->idx * .159f * ast(b->m)) * b->env; b->env *= b->dec; b->idx *= b->idec; if (b->env < .0004f) b->on = 0; }
        vib += 5.2f / SR; if (vib > 1) vib -= 1;
        for (k = 0; k < 3; k++) { pad[k].env += (pad[k].tg - pad[k].env) * .0002f; if (!A.song) pad[k].tg = 0; if (pad[k].env > .0008f) { pad[k].dp += (pad[k].tgt - pad[k].dp) * .002f; pad[k].p += pad[k].dp; if (pad[k].p >= 1) pad[k].p -= 1; x = pad[k].p; s += (ast(x) * .8f + .55f * ast(x * 2 + .1f * ast(vib)) + .4f * ast(x * 3) + .25f * ast(x * 5)) * pad[k].env * (1 + .22f * ast(vib)); } }
        /* thin skin, water and a small radio all take the top away from the band */
        if (g[3] < .98f) { float q = .03f + g[3] * g[3] * .8f; mlp += (s - mlp) * q; mlp2 += (mlp - mlp2) * q; s = mlp2 * (1 + (1 - g[3]) * .7f); } else mlp = mlp2 = s;
        fl += 13.f / SR; if (fl > 1) fl -= 1; s += (w4 - w1) * g[4] * (.55f + .45f * ast(fl) * ast(sw * 3.1f)); s += (w1 - w3) * g[1] * (.5f + .5f * ast(sw * 1.9f) * ast(sw * 1.1f)) * .9f + (w1 * .7f + w3 * 2.2f) * g[2] * (.6f + .4f * ast(sw * 2.7f));
        for (k = 0; k < 6; k++) { if (swp[k].on > 0) { Swp *q = &swp[k]; q->on--; if (q->dp > 20.f / SR || q->gl > 0) q->dp += q->gl; q->p += q->dp; if (q->p >= 1) q->p -= 1; x = ast(q->p); s += (q->sh ? x + .5f * ast(q->p * 2) + .3f * ast(q->p * 3) : x) * q->env; q->env *= q->dec; } if (nzs[k].on) { Nz *q = &nzs[k]; q->lp += (w - q->lp) * q->k; s += (q->lp - q->hp * w1) * q->env; q->env *= q->dec; if (q->env < .0005f) q->on = 0; } }
        x = dl[di]; lp += (x - lp) * .35f; dl[di] = s * .20f + lp * .32f; if (++di >= 4900) di = 0; s = (s + lp * .30f) * duck;
        if (VX_.on) { VX_.fr += 16000.f / SR; if (VX_.fr >= 1) { VX_.fr -= 1; VX_.cur = VX_.nxt; VX_.nxt = vox_next(); } s += (VX_.cur + (VX_.nxt - VX_.cur) * VX_.fr) * (A.voice == 1 ? .5f : A.voice == 2 ? .8f : 1.15f); }
        s *= gm; dc += (s - dc) * .035f; s -= dc * .85f; s *= 1.6f; s = s > 1.5f ? 1.f : s < -1.5f ? -1.f : s - s * s * s * .148f; o[i] = (int16_t)(s * 30000);
    }
}
