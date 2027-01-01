/* audio.h - a small jazz band that walks on its toes: one tune in many clothes, with a hole in it until the piano key is back; a slow song for the last house; rockets, old wood,
 * sleepers, and the voices.  Mono, 22050 Hz. */
#define SR 22050
#include "voices.h"
__asm__(".section .rodata\n.global vox_data\n.balign 4\nvox_data:\n.incbin \"voices.bin\"\n.byte 0\n.previous\n"); extern const uint8_t vox_data[];
typedef struct { float p, dp, m, dm, env, dec, idx, idec; int on; } Bell;
#define NB 28
static Bell bells[NB]; static int bell_n;
typedef struct { float p, dp, gl, env, dec; int on, sh; } Swp; static Swp swp[6]; static int swp_n;
typedef struct { float env, dec, lp, k, hp; int on; } Nz; static Nz nzs[6]; static int nz_n;
static struct { volatile float music, master, wind, water, muf; volatile int song, voice; volatile float bpm; volatile double ph, lim; } A = { 0, 0, 0, 0, 1, 0, 0, 60, 0, 1e9f };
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
static void snd_step(int hard) { static int k; k++; if (hard) LOCKED((swp_raw(210 + 30 * (k & 1), 90, .07f, .30f, 1), nz_raw(.14f, .05f, .35f, .2f))); else LOCKED(nz_raw(.022f, .05f, .30f, .2f)); }
static void snd_creak(void) { static int k; float f = 300 + 70 * (k % 3); k++; SDL_LockAudio(); swp_raw(f, f * 1.5f, .16f, .17f, 1); swp_raw(f * 2.02f, f * 3.1f, .15f, .09f, 1); bell_raw(f * 1.1f, .14f, .22f, 7.03f, 3.2f); nz_raw(.05f, .12f, .5f, .5f); SDL_UnlockAudio(); }
static void snd_whistle(void) { LOCKED((swp_raw(520, 1900, 1.15f, .055f, 0), nz_raw(.020f, .9f, .7f, .6f))); }
static void snd_bang(int n) { SDL_LockAudio(); swp_raw(260, 60, .55f, .55f, 1); swp_raw(150 + 20 * (n & 1), 55, .9f, .40f, 1); nz_raw(.75f, .50f, .22f, .0f); nz_raw(.34f, 1.7f, .07f, .0f); SDL_UnlockAudio(); }
static void snd_crackle(void) { LOCKED(nz_raw(.10f, .03f, .8f, .5f)); }
static void snd_stir(void) { LOCKED((swp_raw(230, 180, .30f, .13f, 1), swp_raw(345, 300, .25f, .05f, 1))); }
static void snd_wake(void) { LOCKED((swp_raw(240, 420, .28f, .22f, 1), swp_raw(480, 800, .25f, .08f, 1))); }
static void snd_see(void) { LOCKED((bell_raw(622, .17f, .35f, 1.f, 2.f), bell_raw(932, .10f, .3f, 1.f, 1.f))); }
static void snd_caught(void) { SDL_LockAudio(); bell_raw(392, .24f, .8f, 1.f, 2.f); bell_raw(370, .22f, .8f, 1.f, 2.f); bell_raw(523, .14f, .7f, 1.f, 2.f); SDL_UnlockAudio(); }
static void snd_put(void) { int i; static const int N[5] = { 69, 72, 76, 81, 88 }; SDL_LockAudio(); for (i = 0; i < 5; i++) bell_raw(mf[N[i]], .11f, 1.2f + .3f * i, 3.98f, .5f); SDL_UnlockAudio(); }
static void chime_ok(void) { LOCKED((bell_raw(784, .12f, .4f, 3.98f, .5f), bell_raw(1175, .09f, .5f, 3.98f, .4f))); }
static void snd_meow(void) { LOCKED((swp_raw(560, 880, .16f, .13f, 1), swp_raw(900, 480, .42f, .10f, 1))); }
static void snd_woof(void) { LOCKED((swp_raw(380, 160, .11f, .45f, 1), nz_raw(.20f, .08f, .3f, .1f))); }
static void snd_knock(void) { LOCKED((swp_raw(300, 130, .07f, .60f, 1), bell_raw(210, .34f, .12f, 1.5f, 2.f), nz_raw(.30f, .03f, .5f, .1f))); }
static void snd_water(void) { int i; SDL_LockAudio(); nz_raw(.07f, .7f, .5f, .5f); for (i = 0; i < 4; i++) bell_raw(900 + 260 * ((i * 3) % 4), .05f, .25f + .2f * i, 2.f, .4f); SDL_UnlockAudio(); }
static void snd_page(void) { LOCKED((nz_raw(.12f, .14f, .8f, .6f), nz_raw(.06f, .05f, .5f, .2f))); }
static void snd_switch(void) { LOCKED((nz_raw(.28f, .015f, .8f, .2f), bell_raw(330, .18f, .05f, 1.5f, 2.f))); }
static void snd_boom(float v) { LOCKED((swp_raw(200, 62, .6f, .5f * v, 1), nz_raw(.35f * v, .5f, .12f, 0))); }
static void snd_door(void) { LOCKED((swp_raw(240, 330, .7f, .09f, 1), swp_raw(487, 660, .6f, .05f, 1), nz_raw(.10f, .2f, .3f, .1f))); }
static void vox(int id) { if (id < 0 || !A.voice) return; SDL_LockAudio(); VX_.id = id; VX_.pos = 0; VX_.pred = VX_.idx = 0; VX_.fr = 0; VX_.cur = VX_.nxt = 0; VX_.on = 1; SDL_UnlockAudio(); }
static void vox_stop(void) { VX_.on = 0; }
static float vox_next(void)
{
    static const int8_t IX8[8] = { -1, -1, -1, -1, 2, 4, 6, 8 }; int p = VX_.pos, c, st, d;
    if (p >= VO[VX_.id].len) { VX_.on = 0; return 0; }
    c = vox_data[VO[VX_.id].off + (p >> 1)]; c = p & 1 ? c >> 4 : c & 15; st = ima_st[VX_.idx]; d = (st >> 3) + (c & 4 ? st : 0) + (c & 2 ? st >> 1 : 0) + (c & 1 ? st >> 2 : 0);
    VX_.pred += c & 8 ? -d : d; if (VX_.pred > 32767) VX_.pred = 32767; if (VX_.pred < -32768) VX_.pred = -32768; VX_.idx += IX8[c & 7]; if (VX_.idx < 0) VX_.idx = 0; if (VX_.idx > 88) VX_.idx = 88; VX_.pos = p + 1; return VX_.pred * (1.f / 32768);
}
enum { SG_NONE, SG_SNEAK, SG_ROOF, SG_PARTY, SG_BLOOM, SG_HOME, SG_TITLE, SG_TRAIL, SG_END, NSONG };
static int key_back;                                                     /* the piano key: until Greta gives it back, every E in the song is a hole */
static const uint8_t SONG[128] = {
    69,0,72,0,76,0,75,76, 0,0,72,0,69,0,0,0, 74,0,77,0,81,0,80,81, 0,0,76,0,71,0,68,0, 69,0,72,0,76,0,75,76, 77,0,76,0,72,0,69,0, 74,0,72,0,71,0,68,0, 69,0,0,0,64,0,69,0,
    79,0,76,0,72,0,76,0, 74,0,71,0,67,0,71,0, 72,0,69,0,65,0,69,0, 71,0,68,0,64,0,68,71, 72,0,76,0,81,0,76,0, 75,0,72,0,69,0,72,0, 71,0,76,0,80,0,83,0, 81,0,0,0,76,0,69,0 };
static const uint8_t CH[16][4] = { { 45, 57, 60, 64 }, { 45, 57, 60, 64 }, { 38, 57, 62, 65 }, { 40, 56, 62, 64 }, { 45, 57, 60, 64 }, { 41, 57, 60, 65 }, { 40, 56, 62, 64 }, { 45, 57, 60, 64 }, { 36, 55, 60, 64 }, { 43, 55, 59, 62 }, { 41, 57, 60, 65 }, { 40, 56, 59, 62 }, { 45, 57, 60, 64 }, { 41, 57, 60, 63 }, { 40, 56, 59, 62 }, { 45, 57, 60, 64 } };
/* her sister's song: the same steps, in the light key, slow, in three */
static const uint8_t HOME[96] = { 76,0,0,0,74,0, 72,0,0,0,67,0, 69,0,0,0,72,0, 67,0,0,0,0,0, 65,0,0,0,69,0, 72,0,0,0,76,0, 74,0,0,0,71,0, 72,0,0,0,0,0, 76,0,0,0,74,0, 72,0,0,0,76,0, 79,0,0,0,76,0, 81,0,0,0,0,0, 77,0,0,0,76,0, 74,0,0,0,67,0, 72,0,0,0,71,0, 72,0,0,0,0,0 };
static const uint8_t HCH[16][4] = { { 36, 55, 60, 64 }, { 45, 57, 60, 64 }, { 41, 57, 60, 65 }, { 36, 55, 60, 64 }, { 38, 57, 62, 65 }, { 41, 57, 60, 65 }, { 43, 55, 59, 65 }, { 36, 55, 60, 64 }, { 36, 55, 60, 64 }, { 45, 57, 60, 64 }, { 43, 55, 59, 62 }, { 41, 57, 60, 65 }, { 38, 57, 62, 65 }, { 43, 55, 59, 65 }, { 36, 55, 60, 64 }, { 36, 55, 60, 64 } };
static volatile int mu_i = -1;
static struct { float p, dp, tgt, env, tg; } pad[3];
static void pad_note(int k, float f, float v) { pad[k].tgt = f / SR; if (pad[k].env < .004f) pad[k].dp = pad[k].tgt; pad[k].tg = v; }
static void pads(const uint8_t *c, float v) { int k; for (k = 0; k < 3; k++) pad_note(k, mf[c[k + 1]], v); }
static void pluck(int n, float v, float d) { bell_raw(mf[n], v, d, 2.f, 1.2f); bell_raw(mf[n] * 1.004f, v * .4f, d * .5f, 1.f, 2.2f); }
static void reed(int n, float v, float d) { bell_raw(mf[n], v, d, 1.f, 1.5f); bell_raw(mf[n] * 1.006f, v * .7f, d, 3.f, .8f); }
static void mbox(int n, float v, float d) { bell_raw(mf[n], v, d, 3.98f, .5f); bell_raw(mf[n + 12], v * .25f, d * .5f, 1.f, .2f); }
static void bassn(int n, float v) { bell_raw(mf[n], v, .5f, 1.f, 1.8f); bell_raw(mf[n + 12], v * .5f, .32f, 1.f, 1.1f); }
static void brush(float v) { nz_raw(v, .07f, .75f, .7f); }
static void music_step(int i, float g)                /* i: eighths */
{
    int s = i & 7, k, bar = (i >> 3) & 15, rep = (i >> 7) & 1; const uint8_t *c = CH[bar]; int n = SONG[i & 127], m; static const uint8_t WK[4] = { 0, 7, 12, 10 }; if (!key_back && n && n % 12 == 4) n = 0;
    if (A.song == SG_HOME || A.song == SG_END) { int j = i % 96, t = j % 6; const uint8_t *h = HCH[j / 6]; int en = A.song == SG_END; n = HOME[j]; if (n) { mbox(n + (en ? 0 : 12), .11f * g, 1.6f); if (en) reed(n, .07f * g, .9f); if (en && (i / 96) & 1) mbox(n + 12, .05f * g, 1.2f); } if (t == 0) { bassn(h[0] + (h[0] < 40 ? 12 : 0), .17f * g); pads(h, .010f * g); } if (t == 2 || t == 4) for (k = 1; k < 4; k++) pluck(h[k], .035f * g, .35f); if (en && (t & 1)) brush(.018f * g); return; }
    m = c[0] + (c[0] < 40 ? 12 : 0);
    switch (A.song) {
    case SG_SNEAK: if (!(s & 1)) { pluck(m + (s ? WK[s >> 1] - (m + WK[s >> 1] > 52 ? 12 : 0) : 0), .15f * g, .28f); } if (s == 2 || s == 6) brush(.05f * g); if (rep && n) pluck(n, .11f * g, .22f); if (!rep && n && (bar & 3) == 3) mbox(n, .085f * g, .9f); if (rep && s == 4 && (bar & 1)) for (k = 1; k < 4; k++) pluck(c[k], .030f * g, .12f); break;
    case SG_BLOOM: if (s == 0) { bell_raw(mf[33], .16f * g, 1.4f, 1.f, 2.5f); pad_note(0, mf[c[0] + 12], .024f * g); pad_note(1, mf[c[1]], .014f * g); pad_note(2, mf[c[2]], .014f * g); } if (!(s & 1)) bell_raw(s & 2 ? 900 : 1250, .030f * g, .03f, 1.41f, 1); if (n && rep) mbox(n, .085f * g, 1.0f); if (!rep && (s == 3 || s == 6)) pluck(c[1 + (s == 6)], .055f * g, .22f); break;
    case SG_ROOF: if (n) { mbox(n + 12, .065f * g, 1.3f); mbox(n, .060f * g, 1.0f); } if (n && rep) reed(n, .040f * g, .5f); if (s == 0) { pads(c, .009f * g); pluck(m, .15f * g, .6f); } if (s == 4) pluck(m + 7 - (m > 43 ? 12 : 0), .11f * g, .5f); if (s == 2 || s == 6) for (k = 1; k < 4; k++) pluck(c[k], .026f * g, .2f); break;
    case SG_PARTY: case SG_TITLE: case SG_TRAIL: { int p = A.song == SG_PARTY, tr = A.song == SG_TRAIL; if (!(s & 1)) bassn(m + (s ? WK[s >> 1] - (m + WK[s >> 1] > 52 ? 12 : 0) : 0), .20f * g); if (s & 1) brush(.035f * g); if (s == 2 || s == 6) brush(.11f * g); if (s == 3 || (s == 6 && p)) for (k = 1; k < 4; k++) pluck(c[k] + 12, .038f * g, .11f); if (n) { reed(n, (p ? .075f : .060f) * g, .35f); pluck(n, .07f * g, .25f); if (rep || tr) mbox(n + 12, .045f * g, .7f); } if (s == 0) pads(c, .007f * g); break; }
    default: break; }
}
static void song(int s, float bpm, float vol) { SDL_LockAudio(); if (A.song != s) { int k; A.song = s; A.ph = 0; mu_i = -1; for (k = 0; k < 3; k++) pad[k].tg = 0; } A.bpm = bpm; A.music = vol; A.lim = 1e9f; SDL_UnlockAudio(); }
static void song_at(float ph) { SDL_LockAudio(); A.ph = ph; mu_i = fli(ph * 2 - .0001f); SDL_UnlockAudio(); }
static void audio_cb(void *ud, Uint8 *st, int len)
{
    static float w1, w3, w4, lp, dc, g[7], sw, dl[7000], gm, duck = 1, vib, mlp, mlp2; static u32 rs = 99991; static int di;
    int16_t *o = (int16_t *)st; int i, k, n = len / 2; (void)ud;
    for (i = 0; i < n; i++) {
        float s = 0, w, x; rs = rs * 1664525u + 1013904223u; w = (int32_t)rs * (1.f / 2147483648.f);
        if (!(i & 15)) { g[1] += (A.wind - g[1]) * .006f; g[2] += (A.water - g[2]) * .006f; g[3] += (A.muf - g[3]) * .02f; g[5] += (A.music - g[5]) * .02f; gm += (A.master - gm) * .02f; duck += ((VX_.on ? .34f : 1) - duck) * .02f; }
        if (A.song) { double p = A.ph + A.bpm / 60.0 / SR; int q; if (p > A.lim) p = A.lim; A.ph = p; { double h_ = p - (int)p; q = (int)p * 2 + (A.song == SG_HOME || A.song == SG_END ? h_ >= .5 : h_ >= .62); } if (q > mu_i) { mu_i = q; if (q >= 0) music_step(q, g[5] * 1.6f); } }
        sw += .07f / SR; if (sw >= 64) sw -= 64; w1 += (w - w1) * .10f; w3 += (w - w3) * .015f; w4 += (w - w4) * .45f;
        for (k = 0; k < NB; k++) if (bells[k].on) { Bell *b = &bells[k]; b->m += b->dm; if (b->m >= 1) b->m -= fli(b->m); b->p += b->dp; if (b->p >= 1) b->p -= 1; s += ast(b->p + b->idx * .159f * ast(b->m)) * b->env; b->env *= b->dec; b->idx *= b->idec; if (b->env < .0004f) b->on = 0; }
        vib += 5.2f / SR; if (vib > 1) vib -= 1;
        for (k = 0; k < 3; k++) { pad[k].env += (pad[k].tg - pad[k].env) * .0002f; if (!A.song) pad[k].tg = 0; if (pad[k].env > .0008f) { pad[k].dp += (pad[k].tgt - pad[k].dp) * .002f; pad[k].p += pad[k].dp; if (pad[k].p >= 1) pad[k].p -= 1; x = pad[k].p; s += (ast(x) * .8f + .55f * ast(x * 2 + .1f * ast(vib)) + .4f * ast(x * 3) + .25f * ast(x * 5)) * pad[k].env * (1 + .22f * ast(vib)); } }
        /* thin skin, water and a small radio all take the top away from the band */
        if (g[3] < .98f) { float q = .03f + g[3] * g[3] * .8f; mlp += (s - mlp) * q; mlp2 += (mlp - mlp2) * q; s = mlp2 * (1 + (1 - g[3]) * .7f); } else mlp = mlp2 = s;
        s += (w1 - w3) * g[1] * (.5f + .5f * ast(sw * 1.9f) * ast(sw * 1.1f)) * .9f + (w1 * .7f + w3 * 2.2f) * g[2] * (.6f + .4f * ast(sw * 2.7f));
        for (k = 0; k < 6; k++) { if (swp[k].on > 0) { Swp *q = &swp[k]; q->on--; if (q->dp > 20.f / SR || q->gl > 0) q->dp += q->gl; q->p += q->dp; if (q->p >= 1) q->p -= 1; x = ast(q->p); s += (q->sh ? x + .5f * ast(q->p * 2) + .3f * ast(q->p * 3) : x) * q->env; q->env *= q->dec; } if (nzs[k].on) { Nz *q = &nzs[k]; q->lp += (w - q->lp) * q->k; s += (q->lp - q->hp * w1) * q->env; q->env *= q->dec; if (q->env < .0005f) q->on = 0; } }
        x = dl[di]; lp += (x - lp) * .35f; dl[di] = s * .20f + lp * .32f; if (++di >= 4900) di = 0; s = (s + lp * .30f) * duck;
        if (VX_.on) { VX_.fr += 16000.f / SR; if (VX_.fr >= 1) { VX_.fr -= 1; VX_.cur = VX_.nxt; VX_.nxt = vox_next(); } s += (VX_.cur + (VX_.nxt - VX_.cur) * VX_.fr) * (A.voice == 1 ? .5f : A.voice == 2 ? .8f : 1.15f); }
        s *= gm; dc += (s - dc) * .035f; s -= dc * .85f; s *= 1.6f; s = s > 1.5f ? 1.f : s < -1.5f ? -1.f : s - s * s * s * .148f; o[i] = (int16_t)(s * 30000);
    }
}
