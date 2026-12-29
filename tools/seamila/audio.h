/* audio.h - the sea itself (surf that follows the water in the picture), a small beach band (plucked strings, squeeze-box, bass, wood and shells) and the voices.  Mono, 22050 Hz. */
#define SR 22050
#include "voices.h"
__asm__(".section .rodata\n.global vox_data\n.balign 4\nvox_data:\n.incbin \"voices.bin\"\n.byte 0\n.previous\n"); extern const uint8_t vox_data[];
typedef struct { float p, dp, m, dm, env, dec, idx, idec; int on; } Bell;
#define NB 28
static Bell bells[NB]; static int bell_n;
typedef struct { float p, dp, gl, env, dec; int on, sh; } Swp; static Swp swp[5]; static int swp_n;       /* a tone that slides: gull, boing */
typedef struct { float env, dec, lp, k, hp; int on; } Nz; static Nz nzs[6]; static int nz_n;                /* a burst of noise: splash, shaker, spade */
static struct { volatile float music, master, surf, crash, rain, wind; volatile int song, bpm, voice; } A;
static struct { volatile int id, on; volatile int pos; int pred, idx; float fr, cur, nxt; } VX_;
static float ast(float p) { int i; float f; p -= fli(p); p *= 1024; i = (int)p; f = p - i; i &= 1023; return sintab[i] + (sintab[i + 1] - sintab[i]) * f; }
static float mf[128];
static void audio_init(void) { int i; double v = 8.1757989; for (i = 0; i < 128; i++) { mf[i] = (float)v; v *= 1.0594630943592953; } }
static void bell_raw(float f, float vol, float decs, float ratio, float idx) { Bell *b = &bells[bell_n = (bell_n + 1) % NB]; b->on = 0; b->p = b->m = 0; b->dp = f / SR; b->dm = f * ratio / SR; b->env = vol; b->dec = 1 - 4.6f / (decs * SR); b->idx = idx; b->idec = 1 - 9.f / (decs * SR); b->on = 1; }
static void nz_raw(float vol, float decs, float k, float hp) { Nz *n = &nzs[nz_n = (nz_n + 1) % 6]; n->on = 0; n->env = vol; n->dec = 1 - 4.6f / (decs * SR); n->lp = 0; n->k = k; n->hp = hp; n->on = 1; }
static void sfx(float f, float vol, float decs, float ratio, float idx) { SDL_LockAudio(); bell_raw(f, vol, decs, ratio, idx); SDL_UnlockAudio(); }
static void hiss(float vol, float decs, float k, float hp) { SDL_LockAudio(); nz_raw(vol, decs, k, hp); SDL_UnlockAudio(); }
static void sweep(float f0, float f1, float secs, float vol, int sh) { Swp *s; SDL_LockAudio(); s = &swp[swp_n = (swp_n + 1) % 5]; s->p = 0; s->dp = f0 / SR; s->gl = (f1 - f0) / SR / (secs * SR); s->env = vol; s->dec = 1 - 3.f / (secs * SR); s->sh = sh; s->on = (int)(secs * SR * 1.2f); SDL_UnlockAudio(); }
static void vox(int id) { if (id < 0 || !A.voice) return; SDL_LockAudio(); VX_.id = id; VX_.pos = 0; VX_.pred = VX_.idx = 0; VX_.fr = 0; VX_.cur = VX_.nxt = 0; VX_.on = 1; SDL_UnlockAudio(); }
static void vox_stop(void) { VX_.on = 0; }
static float vox_next(void)
{
    static const int8_t IX8[8] = { -1, -1, -1, -1, 2, 4, 6, 8 }; int p = VX_.pos, c, st, d;
    if (p >= VO[VX_.id].len) { VX_.on = 0; return 0; }
    c = vox_data[VO[VX_.id].off + (p >> 1)]; c = p & 1 ? c >> 4 : c & 15; st = ima_st[VX_.idx]; d = (st >> 3) + (c & 4 ? st : 0) + (c & 2 ? st >> 1 : 0) + (c & 1 ? st >> 2 : 0);
    VX_.pred += c & 8 ? -d : d; if (VX_.pred > 32767) VX_.pred = 32767; if (VX_.pred < -32768) VX_.pred = -32768; VX_.idx += IX8[c & 7]; if (VX_.idx < 0) VX_.idx = 0; if (VX_.idx > 88) VX_.idx = 88; VX_.pos = p + 1; return VX_.pred * (1.f / 32768);
}
enum { SG_NONE, SG_SEA, SG_DUEL, SG_BIG, SG_QUIET, SG_STORM, SG_HAPPY, SG_TRAILER };
/* the sea's waltz: sixteen bars of six eighths, in G (0 = hold).  Mila's march: sixteen bars of eight, the same first notes, but cheeky */
static const uint8_t WALTZ[96] = {
    74,0,0,71,0,74, 79,0,0,0,0,78, 76,0,0,72,0,76, 74,0,0,0,0,0, 72,0,0,69,0,72, 76,0,0,0,0,74, 71,0,72,71,0,69, 67,0,0,0,0,0,
    74,0,0,71,0,74, 83,0,0,0,0,81, 79,0,0,76,0,79, 81,0,0,0,78,0, 76,0,0,79,0,76, 74,0,0,71,0,67, 69,0,71,72,0,69, 67,0,0,0,0,0 };
static const uint8_t WCH[16][4] = { { 43, 59, 62, 67 }, { 43, 59, 62, 67 }, { 48, 60, 64, 67 }, { 43, 59, 62, 67 }, { 45, 60, 64, 69 }, { 48, 60, 64, 67 }, { 50, 57, 60, 66 }, { 43, 59, 62, 67 }, { 43, 59, 62, 67 }, { 52, 59, 64, 67 }, { 48, 60, 64, 67 }, { 50, 57, 62, 66 }, { 48, 60, 64, 67 }, { 43, 59, 62, 67 }, { 50, 57, 60, 66 }, { 43, 59, 62, 67 } };
static const uint8_t MARCH[128] = {
    74,0,71,74,79,0,74,0, 76,0,72,76,79,0,0,0, 78,0,74,78,81,0,78,0, 79,0,74,71,67,0,0,0, 74,0,71,74,79,0,83,0, 81,0,79,76,72,0,0,0, 74,76,78,79,81,0,78,0, 79,0,0,79,79,0,0,0,
    76,0,76,79,76,0,72,0, 74,0,74,79,74,0,71,0, 72,0,72,76,72,0,69,0, 71,72,74,0,74,0,0,0, 76,0,76,79,84,0,83,0, 81,0,79,0,76,0,74,0, 72,74,76,74,72,71,69,0, 67,0,0,74,67,0,0,0 };
static const uint8_t MCH[16][4] = { { 43, 59, 62, 67 }, { 48, 60, 64, 67 }, { 50, 57, 62, 66 }, { 43, 59, 62, 67 }, { 52, 59, 64, 67 }, { 48, 60, 64, 69 }, { 50, 57, 60, 66 }, { 43, 59, 62, 67 }, { 48, 60, 64, 67 }, { 43, 59, 62, 67 }, { 45, 57, 60, 64 }, { 43, 59, 62, 67 }, { 48, 60, 64, 67 }, { 52, 59, 64, 67 }, { 50, 57, 60, 66 }, { 43, 59, 62, 67 } };
static volatile int mu_i = -1, keyup = 0; static float mu_t = 1; static struct { float p, dp, tgt, env, tg; } pad[3];
static void pad_note(int k, float f, float v) { pad[k].tgt = f / SR; if (pad[k].env < .004f) pad[k].dp = pad[k].tgt; pad[k].tg = v; }
static void pluck(int n, float v, float d) { bell_raw(mf[n], v, d, 2.f, 1.2f); bell_raw(mf[n] * 1.004f, v * .4f, d * .5f, 1.f, 2.2f); }
static void bassn(int n, float v) { bell_raw(mf[n], v, .55f, 1.f, 1.6f); bell_raw(mf[n + 12], v * .4f, .3f, 1.f, 1.f); }
static void wood(float v, float f) { bell_raw(f, v, .06f, 1.41f, 1.4f); }
static int chord_note(int o) { const uint8_t *c; int bar = mu_i < 0 ? 0 : A.song == SG_DUEL || A.song == SG_BIG ? (mu_i >> 3) & 15 : (mu_i / 6) & 15; c = A.song == SG_DUEL || A.song == SG_BIG ? MCH[bar] : WCH[bar]; return c[1 + o % 3] + 12 + 12 * (o / 3) + keyup; }
static void ding(int o, float v) { sfx(mf[chord_note(o)], v, .5f, 3.5f, .7f); }
static void music_step(int i, float g)
{
    int k, up = keyup;
    if (A.song == SG_DUEL || A.song == SG_BIG) {
        int bar = (i >> 3) & 15, s = i & 7, n = MARCH[i & 127], big = A.song == SG_BIG, second = (i >> 7) & 1; const uint8_t *c = MCH[bar];
        if (n) { pluck(n + up, .125f * g, .34f); if (second || big) { bell_raw(mf[n + up - 12], .07f * g, .30f, 3.f, 1.3f); } if (big) bell_raw(mf[n + up + 12], .045f * g, .25f, 4.f, .4f); }
        if (s == 0 || s == 4) bassn(c[0] + (s ? 7 - (c[0] == 50 ? 12 : 0) : 0) + up, .21f * g); if (s == 2 || s == 6 || (s == 7 && second)) for (k = 1; k < 4; k++) pluck(c[k] + up, .040f * g, .16f);
        if ((s & 1) == 0) nz_raw((s & 3) == 2 ? .060f * g : .024f * g, .05f, .85f, .8f); if (s == 3 || s == 6) wood(.09f * g, 880); if (s == 5) wood(.05f * g, 660); if (big && (s == 0 || s == 4 || s == 7)) bell_raw(54, .34f * g, .18f, 1, 3); if (big && s == 4) nz_raw(.10f * g, .10f, .6f, .5f);
        if (s == 0) for (k = 0; k < 3; k++) pad_note(k, mf[c[k + 1] + up], (second ? .030f : .012f) * g); return; }
    if (A.song == SG_STORM) { int s = i % 6, bar = (i / 6) & 15; static const uint8_t R[8] = { 40, 40, 36, 38, 40, 43, 38, 35 }; const uint8_t r = R[(bar >> 0) & 7]; if (s == 0 || s == 3) { bell_raw(49, .40f * g, .24f, 1, 3); bassn(r, .24f * g); } if (s == 4 || s == 5) bell_raw(62, .20f * g, .12f, 1, 2.5f); { static const uint8_t AR[3] = { 0, 7, 12 }; pluck(r + 24 + AR[(s * 5 + bar) % 3], .055f * g, .2f); } if (s == 0) { pad_note(0, mf[r + 12], .06f * g); pad_note(1, mf[r + 19], .05f * g); pad_note(2, mf[r + (r == 40 || r == 35 ? 27 : 28)], .045f * g); } { int n = WALTZ[i % 96]; if (n && (bar & 4)) bell_raw(mf[n - 12 - (n % 12 == 11 ? 1 : 0)], .075f * g, .9f, 2.f, 1.8f); } return; }
    { int bar = (i / 6) & 15, s = i % 6, n = WALTZ[i % 96], rep = (i / 96) & 1, hap = A.song == SG_HAPPY, q = A.song == SG_QUIET; const uint8_t *c = WCH[bar];
        if (n && !(q && (bar & 3) == 3)) { pluck(n + up + (q ? 0 : 0), (q ? .10f : .13f) * g, q ? 1.6f : 1.0f); if ((rep || hap) && !q) bell_raw(mf[n + up + 12], .045f * g, 1.0f, 3.98f, .4f); if (hap) bell_raw(mf[n + up - 12], .06f * g, .7f, 3.f, 1.2f); }
        if (s == 0) bassn(c[0] + up, (q ? .13f : .20f) * g); if (!q && (s == 2 || s == 4)) for (k = 1; k < 4; k++) pluck(c[k] + up, .034f * g, .3f); if (q && (s == 2 || s == 3 || s == 4)) pluck(c[s - 1] + up, .045f * g, 1.1f); if (hap && (s == 2 || s == 4)) nz_raw(.05f * g, .05f, .85f, .8f); if (hap && s == 0) bell_raw(56, .26f * g, .16f, 1, 3);
        if (s == 0) for (k = 0; k < 3; k++) pad_note(k, mf[c[k + 1] + up], (q ? .020f : hap ? .042f : .032f) * g); }
}
static void audio_cb(void *ud, Uint8 *st, int len)
{
    static float w1, w2, w3, w4, lp, dc, g[7], sw, dl[7000], gm, duck = 1, vib; static u32 rs = 99991; static int di;
    int16_t *o = (int16_t *)st; int i, k, n = len / 2; (void)ud;
    for (i = 0; i < n; i++) {
        float s = 0, w, x; rs = rs * 1664525u + 1013904223u; w = (int32_t)rs * (1.f / 2147483648.f);
        if (!(i & 15)) { g[1] += (A.rain - g[1]) * .006f; g[2] += (A.wind - g[2]) * .006f; g[3] += (A.surf - g[3]) * .01f; g[4] += (A.crash - g[4]) * (A.crash > g[4] ? .05f : .008f); g[5] += (A.music - g[5]) * .02f; gm += (A.master - gm) * .02f; duck += ((VX_.on ? .30f : 1) - duck) * .02f; }
        if (A.song && A.song != SG_TRAILER) { mu_t += A.bpm / 30.f / SR; if (mu_t >= 1) { mu_t -= 1; mu_i++; music_step(mu_i, g[5]); } }
        sw += .07f / SR; if (sw >= 64) sw -= 64;
        w1 += (w - w1) * .10f; w2 += (w1 - w2) * .05f; w3 += (w - w3) * .02f; w4 += (w - w4) * .45f;
        /* surf: low rumble of the swell, bright hiss of the foam */
        s += (w1 - w2) * g[3] * (.45f + .55f * ast(sw * 1.9f) * ast(sw * 1.9f)) * .55f + ((w1 - w2) * 1.1f + w3 * 1.6f + (w4 - w1) * .16f) * g[4] + (w - w4) * g[1] * .10f + (w1 - w2) * g[2] * (.6f + .5f * ast(sw * 3.3f)) * 1.0f;
        for (k = 0; k < NB; k++) if (bells[k].on) { Bell *b = &bells[k]; b->m += b->dm; if (b->m >= 1) b->m -= fli(b->m); b->p += b->dp; if (b->p >= 1) b->p -= 1; s += ast(b->p + b->idx * .159f * ast(b->m)) * b->env; b->env *= b->dec; b->idx *= b->idec; if (b->env < .0004f) b->on = 0; }
        vib += 5.2f / SR; if (vib > 1) vib -= 1;
        for (k = 0; k < 3; k++) { pad[k].env += (pad[k].tg - pad[k].env) * .0002f; if (!A.song) pad[k].tg = 0; if (pad[k].env > .0008f) { pad[k].dp += (pad[k].tgt - pad[k].dp) * .002f; pad[k].p += pad[k].dp; if (pad[k].p >= 1) pad[k].p -= 1; x = pad[k].p; s += (ast(x) * .8f + .55f * ast(x * 2 + .1f * ast(vib)) + .4f * ast(x * 3) + .25f * ast(x * 5)) * pad[k].env * (1 + .22f * ast(vib)); } }
        for (k = 0; k < 6; k++) { if (k < 5 && swp[k].on > 0) { Swp *q = &swp[k]; q->on--; q->dp += q->gl; q->p += q->dp; if (q->p >= 1) q->p -= 1; x = ast(q->p); s += (q->sh ? x + .5f * ast(q->p * 2) + .3f * ast(q->p * 3) : x) * q->env; q->env *= q->dec; } if (nzs[k].on) { Nz *q = &nzs[k]; q->lp += (w - q->lp) * q->k; s += (q->lp - q->hp * w1) * q->env; q->env *= q->dec; if (q->env < .0005f) q->on = 0; } }
        x = dl[di]; lp += (x - lp) * .35f; dl[di] = s * .22f + lp * .34f; if (++di >= 5200) di = 0; s = (s + lp * .30f) * duck;
        if (VX_.on) { VX_.fr += 16000.f / SR; if (VX_.fr >= 1) { VX_.fr -= 1; VX_.cur = VX_.nxt; VX_.nxt = vox_next(); } s += (VX_.cur + (VX_.nxt - VX_.cur) * VX_.fr) * (A.voice == 1 ? .5f : A.voice == 2 ? .8f : 1.15f); }
        s *= gm; dc += (s - dc) * .045f; s -= dc * .85f; s *= 1.6f; s = s > 1.5f ? 1.f : s < -1.5f ? -1.f : s - s * s * s * .148f; o[i] = (int16_t)(s * 30000);
    }
}
