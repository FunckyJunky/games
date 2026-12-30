/* audio.h - the heart, one song in many clothes, two other tunes, the air of each place and the voices.  Mono, 22050 Hz.
 * The band has a clock in BEATS (A_ph).  In most chapters it runs by itself and you play along; in some it follows YOU: it may never pass the beat you gave last. */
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
/* the heart: made for a small speaker, so the thump has a knock and a throat above 200 Hz */
static void snd_lub(float v) { LOCKED((swp_raw(250, 92, .13f, .62f * v, 1), bell_raw(118, .42f * v, .16f, 1.5f, 2.6f), nz_raw(.16f * v, .035f, .30f, .1f))); }
static void snd_dub(float v) { LOCKED((swp_raw(330, 150, .09f, .40f * v, 1), bell_raw(170, .28f * v, .11f, 1.5f, 2.2f), nz_raw(.10f * v, .025f, .4f, .1f))); }
static void snd_mum(float v) { LOCKED((swp_raw(170, 80, .22f, .36f * v, 1), bell_raw(90, .30f * v, .30f, 1.5f, 1.6f))); }
static void snd_small(float v) { LOCKED((swp_raw(620, 330, .07f, .26f * v, 1), bell_raw(420, .16f * v, .09f, 1.5f, 1.2f))); }
static void snd_honk(void) { int i; SDL_LockAudio(); for (i = 0; i < 2; i++) { swp_raw(430 + i * 7, 300, .24f, .17f, 1); swp_raw(870 + i * 9, 610, .22f, .10f, 1); } nz_raw(.06f, .2f, .5f, .4f); SDL_UnlockAudio(); }
static void vox(int id) { if (id < 0 || !A.voice) return; SDL_LockAudio(); VX_.id = id; VX_.pos = 0; VX_.pred = VX_.idx = 0; VX_.fr = 0; VX_.cur = VX_.nxt = 0; VX_.on = 1; SDL_UnlockAudio(); }
static void vox_stop(void) { VX_.on = 0; }
static float vox_next(void)
{
    static const int8_t IX8[8] = { -1, -1, -1, -1, 2, 4, 6, 8 }; int p = VX_.pos, c, st, d;
    if (p >= VO[VX_.id].len) { VX_.on = 0; return 0; }
    c = vox_data[VO[VX_.id].off + (p >> 1)]; c = p & 1 ? c >> 4 : c & 15; st = ima_st[VX_.idx]; d = (st >> 3) + (c & 4 ? st : 0) + (c & 2 ? st >> 1 : 0) + (c & 1 ? st >> 2 : 0);
    VX_.pred += c & 8 ? -d : d; if (VX_.pred > 32767) VX_.pred = 32767; if (VX_.pred < -32768) VX_.pred = -32768; VX_.idx += IX8[c & 7]; if (VX_.idx < 0) VX_.idx = 0; if (VX_.idx > 88) VX_.idx = 88; VX_.pos = p + 1; return VX_.pred * (1.f / 32768);
}
enum { SG_NONE, SG_WOMB, SG_GOOSE, SG_VEIN, SG_STAGE, SG_DANCE, SG_LULL, SG_ICE, SG_FAT, SG_RADIO, SG_ALONE, SG_STAIRS, SG_END, SG_TITLE, SG_TRAILER, SG_WED };
/* the song: sixteen bars, eight eighths each.  Its first two notes, a long and a short one, are a heartbeat */
static const uint8_t SONG[128] = {
    72,0,0,69,0,0,72,0, 74,0,0,72,0,0,69,0, 70,0,0,67,0,0,70,0, 72,0,0,0,0,0,67,0, 69,0,0,65,0,0,69,0, 73,0,0,70,0,0,67,0, 69,0,0,74,0,0,77,0, 75,0,0,74,0,0,72,0,
    74,0,0,70,0,0,74,0, 73,0,0,70,0,0,77,0, 76,0,0,72,0,0,69,0, 74,0,0,72,0,0,66,0, 67,0,70,0,74,0,77,0, 76,0,0,74,0,72,0,70, 69,0,0,67,0,0,65,0, 65,0,0,0,0,0,69,70 };
static const uint8_t CH[16][4] = { { 41, 57, 60, 65 }, { 38, 57, 62, 65 }, { 43, 58, 62, 67 }, { 36, 58, 64, 67 }, { 41, 57, 60, 65 }, { 45, 58, 61, 67 }, { 38, 57, 62, 65 }, { 41, 57, 63, 65 }, { 46, 58, 62, 65 }, { 46, 58, 61, 65 }, { 41, 57, 60, 64 }, { 38, 57, 60, 66 }, { 43, 58, 62, 65 }, { 36, 58, 64, 67 }, { 41, 57, 60, 65 }, { 41, 57, 60, 65 } };
/* the goose: a cheeky polka */
static const uint8_t GOOS[64] = { 74,0,74,73,74,0,69,0, 65,0,69,0,74,0,0,0, 76,0,76,75,76,0,73,0, 69,0,73,0,76,0,0,0, 77,0,76,0,74,0,72,0, 70,0,74,0,70,67,0,0, 69,0,74,0,73,0,76,0, 74,0,69,0,74,0,0,0 };
static const uint8_t GCH[8][4] = { { 38, 57, 62, 65 }, { 38, 57, 62, 65 }, { 45, 57, 61, 64 }, { 45, 57, 61, 64 }, { 41, 57, 60, 65 }, { 43, 58, 62, 67 }, { 45, 57, 61, 64 }, { 38, 57, 62, 65 } };
static const uint8_t VCH[8][4] = { { 38, 62, 65, 69 }, { 38, 62, 65, 69 }, { 34, 62, 65, 70 }, { 36, 60, 64, 67 }, { 38, 62, 65, 69 }, { 41, 60, 65, 69 }, { 43, 58, 62, 67 }, { 45, 61, 64, 69 } };
static volatile int mu_i = -1; static float mu_layers = 1;                   /* how much of the band plays: it follows how well you beat */
static struct { float p, dp, tgt, env, tg; } pad[3];
static void pad_note(int k, float f, float v) { pad[k].tgt = f / SR; if (pad[k].env < .004f) pad[k].dp = pad[k].tgt; pad[k].tg = v; }
static void pads(const uint8_t *c, float v) { int k; for (k = 0; k < 3; k++) pad_note(k, mf[c[k + 1]], v); }
static void pluck(int n, float v, float d) { bell_raw(mf[n], v, d, 2.f, 1.2f); bell_raw(mf[n] * 1.004f, v * .4f, d * .5f, 1.f, 2.2f); }
static void reed(int n, float v, float d) { bell_raw(mf[n], v, d, 1.f, 1.5f); bell_raw(mf[n] * 1.006f, v * .7f, d, 3.f, .8f); }
static void mbox(int n, float v, float d) { bell_raw(mf[n], v, d, 3.98f, .5f); bell_raw(mf[n + 12], v * .25f, d * .5f, 1.f, .2f); }
static void bassn(int n, float v) { bell_raw(mf[n], v, .5f, 1.f, 1.8f); bell_raw(mf[n + 12], v * .5f, .32f, 1.f, 1.1f); }
static void brush(float v) { nz_raw(v, .07f, .75f, .7f); }
static const uint8_t *chord_now(void) { int b = mu_i < 0 ? 0 : mu_i >> 3; return A.song == SG_GOOSE ? GCH[b & 7] : A.song == SG_VEIN || A.song == SG_FAT ? VCH[b & 7] : CH[b & 15]; }
static void ding(int o, float v) { const uint8_t *c = chord_now(); LOCKED(mbox(c[1 + o % 3] + 12 + 12 * (o / 3), v, .7f)); }
static void music_step(int i, float g)                /* i: eighths */
{
    int s = i & 7, k; const uint8_t *c = CH[(i >> 3) & 15]; int n = SONG[i & 127], rep = (i >> 7) & 1; float L_ = mu_layers;
    switch (A.song) {
    case SG_WOMB: if (s == 0) pads(c, .040f * g); if (n && (i & 15) < 8 && L_ > .3f) mbox(n, .05f * g, 1.6f); break;
    case SG_GOOSE: c = GCH[(i >> 3) & 7]; n = GOOS[i & 63]; if (n) { pluck(n, .15f * g, .22f); if (rep || L_ > .7f) reed(n - 12, .05f * g, .16f); } if (!(s & 1)) { if (s & 2) for (k = 1; k < 4; k++) pluck(c[k], .045f * g, .10f); else bassn(c[0] + (s ? (c[0] == 45 ? -5 : 7) : 0), .24f * g); } if (s & 1) brush(.03f * g); if (s == 2 || s == 6) brush(.08f * g); if (s == 0) for (k = 0; k < 3; k++) pad[k].tg = 0; break;
    case SG_VEIN: case SG_FAT: { int fat = A.song == SG_FAT; static const uint8_t AR[8] = { 0, 2, 1, 2, 0, 1, 2, 1 }; c = VCH[(i >> 3) & 7]; pluck(c[1 + AR[s]] + (s & 1 ? 12 : 0) - (fat ? 12 : 0), .085f * g, fat ? .22f : .4f); if (s == 0 || s == 3 || s == 6) bassn(c[0], .22f * g); if (s == 0) pads(c, (fat ? .034f : .028f) * g); if ((s & 1) && L_ > .4f) brush(.04f * g); if (s == 4) nz_raw(.12f * g, .09f, .5f, .4f); if (L_ > .6f && s == 0) reed(c[3] + 12, .06f * g, 1.2f); if (L_ > .6f && s == 6) reed(c[2] + 12, .045f * g, .5f); break; }
    case SG_STAGE: if (!(s & 1)) bell_raw(s & 2 ? 900 : 1200, .035f * g, .03f, 1.41f, 1); if (s == 0) { pad_note(0, mf[c[0] + 12], .05f * g); pad_note(1, mf[c[1]], .03f * g); pad_note(2, mf[c[2]], .03f * g); } if (n && L_ > .5f) mbox(n, .07f * g * L_, 1.2f); break;
    case SG_WED: if (n) { pluck(n + 12, .09f * g, .30f); if (rep || L_ > .7f) reed(n, .06f * g, .4f); } if (!(s & 1)) { if (s & 2) for (k = 1; k < 4; k++) pluck(c[k] + 12, .038f * g, .10f); else bassn(c[0] + (s ? 7 - (c[0] >= 43 ? 12 : 0) : 0), .23f * g); } if (s & 1) brush(.03f * g); if (s == 2 || s == 6) brush(.09f * g); if (s == 0) pads(c, .02f * g); break;
    case SG_DANCE: case SG_END: case SG_TITLE: case SG_RADIO: { int en = A.song == SG_END, ti = A.song == SG_TITLE, ra = A.song == SG_RADIO; if (ti) L_ = .5f;
        if (n) { reed(n + (en && rep ? 0 : 0), .085f * g, .55f); if (L_ > .55f) pluck(n - 12, .06f * g, .7f); if ((rep || en) && !ra) mbox(n + 12, .045f * g, .9f); if (en) reed(n - 12, .05f * g, .6f); }
        if (s == 0 || s == 4 || (s == 6 && !ti)) bassn(c[0] + (s == 4 ? 7 - (c[0] >= 43 ? 12 : 0) : s == 6 ? 0 : 0), (s == 6 ? .11f : .21f) * g); if (s == 2 || s == 5) for (k = 1; k < 4; k++) pluck(c[k], .040f * g, .22f);
        if (!ti && L_ > .3f) { if (s & 1) brush(.022f * g); if (s == 2 || s == 6) brush(.07f * g); } if (s == 0) pads(c, (en ? .040f : .024f) * g); break; }
    case SG_LULL: if (n) mbox(n + 12, .085f * g, 1.5f); if (s == 0) { pads(c, .022f * g); mbox(c[0] + 12, .08f * g, 1.4f); } if (s == 3 || s == 5) mbox(c[1 + (s == 5)] + 12, .035f * g, 1.0f); break;
    case SG_ICE: if (s == 0) { pad_note(0, mf[c[0] + 12], .055f * g); pad_note(1, mf[c[0] + 19], .035f * g); pad_note(2, mf[c[2] - (((i >> 3) & 1) ? 1 : 0)], .028f * g); } if (n && !((i >> 4) & 1)) mbox(n + 12, .045f * g, 2.0f); if (s == 4 && (i >> 3) % 3 == 0) bell_raw(74, .20f * g, 1.2f, 1.41f, 2); break;
    case SG_ALONE: if (n && (i & 31) < 16) mbox(n, .06f * g, 2.2f); if (s == 0) { pad_note(0, mf[c[0] + 12], .04f * g); pad_note(1, mf[c[1]], .022f * g); pad_note(2, mf[c[2]], .018f * g); } break;
    case SG_STAIRS: if (n) { pluck(n + 5, .10f * g, .35f); if (L_ > .5f) mbox(n + 17, .035f * g, .6f); } if (!(s & 1)) { if (s & 2) for (k = 1; k < 4; k++) pluck(c[k] + 5, .04f * g, .12f); else bassn(c[0] + 5 + (s ? 7 : 0) - (c[0] > 42 && s ? 12 : 0), .22f * g); } if (s & 1) brush(.03f * g); if (s == 0) { uint8_t q[4]; for (k = 0; k < 4; k++) q[k] = c[k] + 5; pads(q, .022f * g); } break;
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
        if (A.song) { double p = A.ph + A.bpm / 60.0 / SR; int q; if (p > A.lim) p = A.lim; A.ph = p; q = fli((float)(p * 2)); if (q > mu_i) { mu_i = q; if (q >= 0 && A.song != SG_TRAILER) music_step(q, g[5] * 1.6f); } }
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
