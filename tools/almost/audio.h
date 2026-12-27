/* audio.h - the Department's little band (all made here: plucks, a reed, brushes), noises, and the voices.  Mono, 22050 Hz.
 * While the second stands still, only a music box thinks of the tune.  When time runs, the band plays it. */
#define SR 22050
#include "voices.h"
__asm__(".section .rodata\n.global vox_data\n.balign 4\nvox_data:\n.incbin \"voices.bin\"\n.byte 0\n.previous\n"); extern const uint8_t vox_data[];
typedef struct { float p, dp, m, dm, env, dec, idx, idec; int on; } Bell;
#define NB 22
static Bell bells[NB]; static int bell_n;
typedef struct { float p, dp, gl, env, dec; int on, sh; } Swp; static Swp swp[5]; static int swp_n;       /* a tone that slides: boing, bark, whoosh */
typedef struct { float env, dec, lp, k, hp; int on; } Nz; static Nz nzs[5]; static int nz_n;                /* a burst of noise: smash, splash, brush */
static struct { volatile float music, master, rain, wind, roll, water, still; volatile int song, bpm, voice; } A;
static struct { volatile int id, on; volatile int pos; int pred, idx; float fr, cur, nxt; } VX_;
static float ast(float p) { int i; float f; p -= fli(p); p *= 1024; i = (int)p; f = p - i; i &= 1023; return sintab[i] + (sintab[i + 1] - sintab[i]) * f; }
static float mf[128];
static void audio_init(void) { int i; double v = 8.1757989; for (i = 0; i < 128; i++) { mf[i] = (float)v; v *= 1.0594630943592953; } }
static void bell_raw(float f, float vol, float decs, float ratio, float idx) { Bell *b = &bells[bell_n = (bell_n + 1) % NB]; b->on = 0; b->p = b->m = 0; b->dp = f / SR; b->dm = f * ratio / SR; b->env = vol; b->dec = 1 - 4.6f / (decs * SR); b->idx = idx; b->idec = 1 - 9.f / (decs * SR); b->on = 1; }
static void nz_raw(float vol, float decs, float k, float hp) { Nz *n = &nzs[nz_n = (nz_n + 1) % 5]; n->on = 0; n->env = vol; n->dec = 1 - 4.6f / (decs * SR); n->lp = 0; n->k = k; n->hp = hp; n->on = 1; }
static void sfx(float f, float vol, float decs, float ratio, float idx) { SDL_LockAudio(); bell_raw(f, vol, decs, ratio, idx); SDL_UnlockAudio(); }
static void hiss(float vol, float decs, float k, float hp) { SDL_LockAudio(); nz_raw(vol, decs, k, hp); SDL_UnlockAudio(); }
static void sweep(float f0, float f1, float secs, float vol, int sh) { Swp *s; SDL_LockAudio(); s = &swp[swp_n = (swp_n + 1) % 5]; s->p = 0; s->dp = f0 / SR; s->gl = (f1 - f0) / SR / (secs * SR); s->env = vol; s->dec = 1 - 3.f / (secs * SR); s->sh = sh; s->on = (int)(secs * SR * 1.2f); SDL_UnlockAudio(); }
static void vox(int id) { if (id < 0 || !A.voice) return; SDL_LockAudio(); VX_.id = id; VX_.pos = 0; VX_.pred = VX_.idx = 0; VX_.fr = 0; VX_.cur = VX_.nxt = 0; VX_.on = 1; SDL_UnlockAudio(); }
static void vox_stop(void) { VX_.on = 0; }
static float vox_next(void)
{
    static const int8_t IX[8] = { -1, -1, -1, -1, 2, 4, 6, 8 }; int p = VX_.pos, c, st, d;
    if (p >= VO[VX_.id].len) { VX_.on = 0; return 0; }
    c = vox_data[VO[VX_.id].off + (p >> 1)]; c = p & 1 ? c >> 4 : c & 15; st = ima_st[VX_.idx]; d = (st >> 3) + (c & 4 ? st : 0) + (c & 2 ? st >> 1 : 0) + (c & 1 ? st >> 2 : 0);
    VX_.pred += c & 8 ? -d : d; if (VX_.pred > 32767) VX_.pred = 32767; if (VX_.pred < -32768) VX_.pred = -32768; VX_.idx += IX[c & 7]; if (VX_.idx < 0) VX_.idx = 0; if (VX_.idx > 88) VX_.idx = 88; VX_.pos = p + 1; return VX_.pred * (1.f / 32768);
}
enum { SG_NONE, SG_STILL, SG_RUN, SG_OFFICE, SG_FINALE, SG_WINTER, SG_TRAILER };
/* the tune of the Department: sixteen bars of eight */
static const uint8_t TUNE[128] = { 74,0,77,0,81,0,77,0, 76,0,74,0,73,74,0,0, 70,0,74,0,79,0,77,0, 76,0,73,0,69,0,0,0, 74,0,77,0,81,0,86,0, 82,0,81,79,77,0,74,0, 79,0,77,0,76,0,73,0, 74,0,0,0,0,0,69,72,
    72,0,77,0,81,0,77,0, 79,77,76,0,70,0,72,0, 69,0,72,0,77,0,81,0, 78,0,81,0,84,0,81,0, 82,0,79,0,74,0,70,0, 77,0,74,0,69,0,65,0, 68,0,71,0,73,0,76,0, 74,0,74,0,74,0,0,0 };
static const uint8_t CHD[16][4] = { { 50, 57, 62, 65 }, { 50, 57, 62, 65 }, { 55, 58, 62, 67 }, { 57, 55, 61, 64 }, { 50, 57, 62, 65 }, { 46, 58, 62, 65 }, { 55, 58, 62, 64 }, { 50, 57, 62, 65 }, { 53, 57, 60, 65 }, { 48, 58, 60, 64 }, { 53, 57, 60, 65 }, { 50, 54, 60, 66 }, { 55, 58, 62, 67 }, { 50, 57, 62, 65 }, { 52, 56, 62, 64 }, { 50, 57, 62, 65 } };
/* the winter waltz: six steps a bar, eight bars */
static const uint8_t WTUNE[48] = { 81,0,0,0,79,0, 77,0,0,0,76,0, 74,0,0,0,77,0, 81,0,0,0,0,0, 82,0,0,0,81,0, 79,0,0,0,77,0, 76,0,0,0,79,0, 77,0,0,0,0,0 };
static const uint8_t WCH[8][4] = { { 53, 60, 65, 69 }, { 57, 60, 64, 69 }, { 50, 57, 62, 65 }, { 53, 60, 65, 69 }, { 58, 62, 65, 70 }, { 55, 58, 62, 67 }, { 48, 58, 64, 67 }, { 53, 57, 60, 65 } };
static volatile int mu_i = -1; static float mu_t = 1; static struct { float p, dp, tgt, env, tg; } reed;
static void reed_note(float f, float v) { reed.tgt = f / SR; if (reed.env < .01f) reed.dp = reed.tgt; reed.tg = v; }
static void music_step(int i, float g)
{
    int bar = (i >> 3) & 15, s = i & 7, k, n = TUNE[i & 127]; const uint8_t *c = CHD[bar];
    switch (A.song) {
    case SG_STILL: { static const uint8_t AR[8] = { 0, 9, 2, 9, 3, 9, 1, 9 }; if (AR[s] < 4 && !((bar ^ s) & 1 && s > 3)) bell_raw(mf[c[AR[s]] + 24], .036f * g, 2.8f, 2.76f, .5f); if (n && s == 0) bell_raw(mf[n + 12], .040f * g, 3.4f, 3.98f, .35f); if (s == 0 && !(bar & 1)) bell_raw(mf[c[0] + 12], .05f * g, 4, 1.002f, .7f); } break;
    case SG_RUN:
        if (n) { bell_raw(mf[n], .15f * g, .42f, 2.f, 1.7f); bell_raw(mf[n + 12], .05f * g, .3f, 3.f, 1); reed_note(mf[n - 12], .055f * g); } else if (s & 1) reed.tg *= .75f;
        if (s == 0) bell_raw(mf[c[0]], .22f * g, .4f, 1, 2.1f); if (s == 4) bell_raw(mf[c[1] > 54 ? c[1] - 12 : c[1]], .19f * g, .34f, 1, 2.1f);
        if (s == 2 || s == 6) for (k = 1; k < 4; k++) bell_raw(mf[c[k] + 12], .040f * g, .16f, 1, 1.5f);
        nz_raw((s & 3) == 2 ? .10f * g : .035f * g, (s & 3) == 2 ? .10f : .035f, .8f, .75f); break;
    case SG_OFFICE:
        if (n && !(i & 1)) reed_note(mf[n - 12], .085f * g); else if ((s & 3) == 3) reed.tg *= .4f;
        if (s == 0) { bell_raw(mf[c[0]], .17f * g, 1.4f, 1, 1.4f); } if (s == 3 || s == 6) for (k = 1; k < 4; k++) bell_raw(mf[c[k]], .045f * g, 1.0f, 2, .6f); if (s == 4) nz_raw(.022f * g, .2f, .5f, .6f); break;
    case SG_FINALE: if (n) { reed_note(mf[n], .085f * g); bell_raw(mf[n], .11f * g, .8f, 2, 1.1f); bell_raw(mf[n + 12], .05f * g, .7f, 3.98f, .6f); } { static const uint8_t AR[8] = { 1, 2, 3, 2, 1, 3, 2, 3 }; bell_raw(mf[c[AR[s]] + 12], .045f * g, .7f, 2, .8f); } if (s == 0) bell_raw(mf[c[0]], .22f * g, .9f, 1, 1.8f); if (s == 4) bell_raw(mf[c[1] > 54 ? c[1] - 12 : c[1]], .17f * g, .6f, 1, 1.8f); nz_raw((s & 3) == 2 ? .07f * g : .02f * g, .09f, .8f, .75f); break;
    default: break; }
}
static void waltz_step(int i, float g) { int bar = (i / 6) & 7, s = i % 6, n = WTUNE[i % 48], k; if (n) { bell_raw(mf[n], .10f * g, 2.0f, 3.01f, .5f); bell_raw(mf[n + 12], .035f * g, 1.6f, 2.76f, .5f); } if (s == 0) bell_raw(mf[WCH[bar][0]], .14f * g, 1.4f, 1, 1.1f); if (s == 2 || s == 4) for (k = 1; k < 4; k++) bell_raw(mf[WCH[bar][k]], .034f * g, .8f, 2, .5f); }
static void audio_cb(void *ud, Uint8 *st, int len)
{
    static float w1, w2, w3, lp, dc, g[7], sw, dl[7000], gm, duck = 1, rp, pp[3], vib; static u32 rs = 99991; static int di, tk;
    int16_t *o = (int16_t *)st; int i, k, n = len / 2; (void)ud;
    for (i = 0; i < n; i++) {
        float s = 0, w, x; rs = rs * 1664525u + 1013904223u; w = (int32_t)rs * (1.f / 2147483648.f);
        if (!(i & 15)) { g[1] += (A.rain - g[1]) * .01f; g[2] += (A.wind - g[2]) * .02f; g[3] += (A.roll - g[3]) * .03f; g[4] += (A.water - g[4]) * .01f; g[5] += (A.music - g[5]) * .02f; g[6] += (A.still - g[6]) * .006f; gm += (A.master - gm) * .02f; duck += ((VX_.on ? .32f : 1) - duck) * .02f; }
        if (A.song && A.song != SG_TRAILER) { float need = 1; mu_t += A.bpm / 30.f / SR; if (A.song == SG_OFFICE) need = (mu_i & 1) ? .76f : 1.24f; if (mu_t >= need) { mu_t -= need; mu_i++; if (A.song == SG_WINTER) waltz_step(mu_i, g[5]); else music_step(mu_i, g[5]); } }
        sw += .07f / SR; if (sw >= 64) sw -= 64;
        w1 += (w - w1) * .07f; w2 += (w1 - w2) * (.04f + .03f * ast(sw * 2.1f)); w3 += (w - w3) * .02f;
        s += (w1 - w2) * g[2] * (.6f + .5f * ast(sw * 3.3f)) * .9f + (w - w1) * g[1] * .06f + w3 * g[3] * (1.4f + ast(sw * 90)) * .9f + (w1 - w2) * g[4] * .5f * (.6f + .4f * ast(sw * 5.1f));
        if (g[6] > .01f) { static const float PF[3] = { 293.66f, 440.f, 587.9f }; for (k = 0; k < 3; k++) { pp[k] += PF[k] / SR; if (pp[k] > 1) pp[k] -= 1; s += ast(pp[k]) * .013f * g[6] * (.7f + .3f * ast(sw * (2 + k))); } if (++tk > SR * 2) { tk = 0; bell_raw(1900, .035f * g[6], .03f, 1.41f, 2); } }
        for (k = 0; k < NB; k++) if (bells[k].on) { Bell *b = &bells[k]; b->m += b->dm; if (b->m >= 1) b->m -= fli(b->m); b->p += b->dp; if (b->p >= 1) b->p -= 1; s += ast(b->p + b->idx * .159f * ast(b->m)) * b->env; b->env *= b->dec; b->idx *= b->idec; if (b->env < .0004f) b->on = 0; }
        vib += 5.2f / SR; if (vib > 1) vib -= 1; reed.env += (reed.tg - reed.env) * .0022f; if (reed.env > .001f) { reed.dp += (reed.tgt - reed.dp) * .004f; reed.p += reed.dp * (1 + .006f * ast(vib)); if (reed.p >= 1) reed.p -= 1; x = ast(reed.p); s += (x + .32f * ast(reed.p * 3) + .16f * ast(reed.p * 5)) * reed.env; } rp = 0; (void)rp; if (!A.song) reed.tg = 0;
        for (k = 0; k < 5; k++) { if (swp[k].on > 0) { Swp *q = &swp[k]; q->on--; q->dp += q->gl; q->p += q->dp; if (q->p >= 1) q->p -= 1; x = ast(q->p); s += (q->sh ? x + .5f * ast(q->p * 2) + .3f * ast(q->p * 3) : x) * q->env; q->env *= q->dec; } if (nzs[k].on) { Nz *q = &nzs[k]; q->lp += (w - q->lp) * q->k; s += (q->lp - w * 0 - q->hp * w3) * q->env; q->env *= q->dec; if (q->env < .0005f) q->on = 0; } }
        x = dl[di]; lp += (x - lp) * .35f; dl[di] = s * .28f + lp * .40f; if (++di >= 7000) di = 0; s = (s + lp * .36f) * duck;
        if (VX_.on) { VX_.fr += 16000.f / SR; if (VX_.fr >= 1) { VX_.fr -= 1; VX_.cur = VX_.nxt; VX_.nxt = vox_next(); } s += (VX_.cur + (VX_.nxt - VX_.cur) * VX_.fr) * (A.voice == 1 ? .5f : A.voice == 2 ? .8f : 1.15f); }
        s *= gm; dc += (s - dc) * .045f; s -= dc * .85f; s *= 1.6f; s = s > 1.5f ? 1.f : s < -1.5f ? -1.f : s - s * s * s * .148f; o[i] = (int16_t)(s * 30000);
    }
}
