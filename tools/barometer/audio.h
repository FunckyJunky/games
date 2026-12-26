/* audio.h - the hotel band, the lift, the weather and the voices.  Mono, 22050 Hz. */
#define SR 22050
#include "voices.h"
__asm__(".section .rodata\n.global vox_data\n.balign 4\nvox_data:\n.incbin \"voices.bin\"\n.byte 0\n.previous\n"); extern const uint8_t vox_data[];
typedef struct { float p, dp, m, dm, env, dec, idx, idec; int on; } Bell;
#define NB 22
static Bell bells[NB]; static int bell_n;
static struct { volatile float hum, rain, wind, fire, rumble, music, master, water, pad; volatile int song, tr, bpm, voice, radio; } A;
static struct { volatile int id, on; volatile int pos; int pred, idx; float fr, cur, nxt; } VX_;
static float ast(float p) { int i; float f; p -= fli(p); p *= 1024; i = (int)p; f = p - i; i &= 1023; return sintab[i] + (sintab[i + 1] - sintab[i]) * f; }
static float mf[128];
static void audio_init(void) { int i; double v = 8.1757989; for (i = 0; i < 128; i++) { mf[i] = (float)v; v *= 1.0594630943592953; } }
static void bell_raw(float f, float vol, float decs, float ratio, float idx) { Bell *b = &bells[bell_n = (bell_n + 1) % NB]; b->on = 0; b->p = b->m = 0; b->dp = f / SR; b->dm = f * ratio / SR; b->env = vol; b->dec = 1 - 4.6f / (decs * SR); b->idx = idx; b->idec = 1 - 9.f / (decs * SR); b->on = 1; }
static void sfx(float f, float vol, float decs, float ratio, float idx) { SDL_LockAudio(); bell_raw(f, vol, decs, ratio, idx); SDL_UnlockAudio(); }
static void vox(int id) { if (id < 0 || !A.voice) return; SDL_LockAudio(); VX_.id = id; VX_.pos = 0; VX_.pred = VX_.idx = 0; VX_.fr = 0; VX_.cur = VX_.nxt = 0; VX_.on = 1; SDL_UnlockAudio(); }
static void vox_stop(void) { VX_.on = 0; }
static float vox_next(void)
{
    static const int8_t IX[8] = { -1, -1, -1, -1, 2, 4, 6, 8 }; int p = VX_.pos, c, st, d;
    if (p >= VO[VX_.id].len) { VX_.on = 0; return 0; }
    c = vox_data[VO[VX_.id].off + (p >> 1)]; c = p & 1 ? c >> 4 : c & 15; st = ima_st[VX_.idx]; d = (st >> 3) + (c & 4 ? st : 0) + (c & 2 ? st >> 1 : 0) + (c & 1 ? st >> 2 : 0);
    VX_.pred += c & 8 ? -d : d; if (VX_.pred > 32767) VX_.pred = 32767; if (VX_.pred < -32768) VX_.pred = -32768; VX_.idx += IX[c & 7]; if (VX_.idx < 0) VX_.idx = 0; if (VX_.idx > 88) VX_.idx = 88; VX_.pos = p + 1; return VX_.pred * (1.f / 32768);
}
/* the hotel tune: sixteen bars, eight steps each */
static const uint8_t TUNE[128] = { 72,0,0,69,72,0,74,0, 69,0,0,0,65,0,67,69, 70,0,0,67,70,0,72,0, 67,0,0,0,0,0,64,65, 67,0,0,64,67,0,69,0, 66,0,69,0,72,0,70,69, 70,0,69,0,67,0,62,0, 64,0,0,0,0,0,0,0,
    72,0,0,69,72,0,77,0, 75,0,0,0,72,0,69,0, 74,0,0,70,74,0,77,0, 73,0,0,0,70,0,65,0, 69,0,0,72,69,0,65,0, 66,0,69,0,72,0,74,0, 70,0,67,0,64,0,67,0, 65,0,0,0,0,0,0,0 };
static const uint8_t CH[16][4] = { { 53, 57, 60, 64 }, { 50, 57, 60, 65 }, { 55, 58, 62, 65 }, { 48, 58, 60, 64 }, { 57, 55, 60, 64 }, { 50, 54, 60, 66 }, { 55, 58, 62, 65 }, { 48, 58, 62, 64 }, { 53, 57, 60, 64 }, { 53, 57, 63, 65 }, { 58, 57, 62, 65 }, { 58, 56, 61, 65 }, { 48, 57, 60, 65 }, { 50, 54, 60, 66 }, { 55, 58, 62, 64 }, { 53, 57, 60, 65 } };
static const uint8_t TCH[8][4] = { { 50, 57, 62, 65 }, { 50, 57, 62, 65 }, { 46, 58, 62, 65 }, { 45, 57, 61, 64 }, { 50, 57, 62, 69 }, { 55, 58, 62, 67 }, { 57, 57, 61, 67 }, { 57, 58, 61, 64 } };
static volatile int mu_i = -1; static float mu_t = 1;
static void music_step(int i, float g)
{
    int bar = (i >> 3) & 15, s = i & 7, tr = A.tr, k; const uint8_t *c = CH[bar];
    if (A.song == 0) { int n = TUNE[i & 127]; float hush = A.bpm < 80 ? .7f : 1;
        if (n) { bell_raw(mf[n + tr], .13f * g, 1.5f, 1.0f, 1.1f * hush); bell_raw(mf[n + tr + 12], .05f * g, 1.1f, 3.98f, .5f); }
        if (s == 0) bell_raw(mf[c[0] + tr], .20f * g, .8f, 1, 1.9f); if (s == 4) bell_raw(mf[c[0] + 7 - (c[0] > 54 ? 12 : 0) + tr], .16f * g, .6f, 1, 1.9f); if (s == 7 && (bar & 1)) bell_raw(mf[CH[(bar + 1) & 15][0] + 1 + tr], .12f * g, .3f, 1, 1.9f);
        if (s == 2 || s == 5) for (k = 1; k < 4; k++) bell_raw(mf[c[k] + 12 + tr], .035f * g, s == 2 ? .5f : .9f, 2, .4f);
        if ((s & 1) == 0) bell_raw(5200 + (s & 2) * 300, .016f * g, .05f, 1.37f, 6); if (s == 7) bell_raw(5600, .010f * g, .04f, 1.37f, 6);
    } else if (A.song == 1) { const uint8_t *t = TCH[(i >> 3) & 7]; static const uint8_t AR[8] = { 1, 2, 3, 2, 1, 3, 2, 3 }; bell_raw(mf[t[AR[s]] + 12 + (i > 95 ? 12 : 0)], (.07f + .02f * (s == 0)) * g, .5f, 2, 1.2f); if (!(s & 1) || i > 63) bell_raw(mf[t[0] + (s == 6 ? 12 : 0)], .15f * g, .22f, 1, 2.6f); if (s == 0) { bell_raw(165, .26f * g, .4f, .5f, 2.4f); } if (s == 4) bell_raw(1800, .035f * g, .1f, 1.41f, 8);
    } else if (A.song == 2) { static const uint8_t AR[8] = { 0, 1, 2, 3, 2, 1, 3, 2 }; int n = TUNE[i & 127]; bell_raw(mf[c[AR[s]] + 12], .06f * g, 1.6f, 2, .4f); if (n) { bell_raw(mf[n], .13f * g, 2.2f, 1, 1.2f); bell_raw(mf[n + 12], .08f * g, 2, 2.01f, .5f); } if (s == 0) bell_raw(mf[c[0]], .22f * g, 1.6f, 1, 1.6f); if (s == 4) bell_raw(mf[c[2]], .12f * g, 1.2f, 1, 1.4f);
    } else if (A.song == 3) { if (s == 0) { bell_raw(mf[c[1] + 12 - 5], .09f * g, 3.5f, 2.005f, .4f); if (bar & 1) bell_raw(mf[c[3] + 12 - 5], .07f * g, 3.5f, 1.003f, .6f); } }
}
static void audio_cb(void *ud, Uint8 *st, int len)
{
    static float w1, w2, w3, lp, dc, g[10], hp1, hp2, sw, cr, dl[6000], gm, duck = 1, pd[4]; static u32 rs = 99991; static int di;
    int16_t *o = (int16_t *)st; int i, k, n = len / 2; (void)ud;
    for (i = 0; i < n; i++) {
        float s = 0, w, x; rs = rs * 1664525u + 1013904223u; w = (int32_t)rs * (1.f / 2147483648.f);
        if (!(i & 15)) { g[0] += (A.hum - g[0]) * .02f; g[1] += (A.rain - g[1]) * .01f; g[2] += (A.wind - g[2]) * .01f; g[3] += (A.fire - g[3]) * .01f; g[4] += (A.rumble - g[4]) * .03f; g[5] += (A.music - g[5]) * .01f; g[6] += (A.pad - g[6]) * .004f; gm += (A.master - gm) * .02f; duck += ((VX_.on ? .42f : 1) - duck) * .02f; if (A.rumble > 0) A.rumble -= 16.f / SR / 2.2f; }
        if (g[5] > .004f || A.song == 1) { mu_t += A.bpm / 30.f / SR; { float need = (mu_i & 1) ? 1.f : 1.f; if (A.song == 0) need = (mu_i & 1) ? .72f : 1.28f; if (mu_t >= need) { mu_t -= need; mu_i++; music_step(mu_i, g[5]); } } }
        sw += .07f / SR; if (sw >= 64) sw -= 64;
        w1 += (w - w1) * .07f; w2 += (w1 - w2) * (.04f + .03f * ast(sw * 2.1f)); w3 += (w - w3) * .02f;
        s += (w1 - w2) * g[2] * (.6f + .5f * ast(sw * 3.3f)) * .9f + (w - w1) * g[1] * .05f + w3 * g[4] * g[4] * 5.f;
        if (g[3] > .01f) { cr *= .992f; if ((rs >> 20) < 2) cr = w; s += cr * w * .25f * g[3] + w3 * .5f * g[3]; }
        if (g[0] > .01f) { hp1 += (62 + 90 * g[0]) / SR; hp2 += (124.6f + 181 * g[0]) / SR; if (hp1 > 1) hp1 -= 1; if (hp2 > 1) hp2 -= 1; s += ((hp1 * 2 - 1) * .4f + ast(hp2) * .6f + ast(hp1 * 5) * .25f) * (.02f + .045f * g[0]) * minf(1, g[0] * 6); }
        if (g[6] > .01f) { static const float PF[4] = { 174.6f, 220.f, 261.6f, 349.6f }; for (k = 0; k < 4; k++) { pd[k] += PF[k] / SR; if (pd[k] > 1) pd[k] -= 1; s += (ast(pd[k]) + .4f * ast(pd[k] * 2.003f)) * .035f * g[6] * (.8f + .2f * ast(sw * (3 + k))); } }
        for (k = 0; k < NB; k++) if (bells[k].on) { Bell *b = &bells[k]; b->m += b->dm; if (b->m >= 1) b->m -= fli(b->m); b->p += b->dp; if (b->p >= 1) b->p -= 1; s += ast(b->p + b->idx * .159f * ast(b->m)) * b->env; b->env *= b->dec; b->idx *= b->idec; if (b->env < .0004f) b->on = 0; }
        x = dl[di]; lp += (x - lp) * .35f; dl[di] = s * .28f + lp * .38f; if (++di >= 6000) di = 0; s = (s + lp * .34f) * duck;
        if (VX_.on) { VX_.fr += 16000.f / SR; if (VX_.fr >= 1) { VX_.fr -= 1; VX_.cur = VX_.nxt; VX_.nxt = vox_next(); } s += (VX_.cur + (VX_.nxt - VX_.cur) * VX_.fr) * 1.0f; }
        s *= gm; dc += (s - dc) * .045f; s -= dc * .85f; s *= 1.6f; s = s > 1.5f ? 1.f : s < -1.5f ? -1.f : s - s * s * s * .148f; o[i] = (int16_t)(s * 30000);
    }
}
