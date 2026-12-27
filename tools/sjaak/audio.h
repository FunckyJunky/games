/* audio.h - Sjaak's voice, a few blips, room hum.  Mono, 22050 Hz. */
#define SR 22050
#include "voices.h"
__asm__(".section .rodata\n.global vox_data\n.balign 4\nvox_data:\n.incbin \"voices.bin\"\n.byte 0\n.previous\n"); extern const uint8_t vox_data[];
typedef struct { float p, dp, env, dec, slide; int kind, on; } Blip;             /* kind 0 square, 1 sine, 2 noise */
static Blip bl[12]; static int bl_n; static volatile float vgain = 1;
typedef struct { int pred, idx; } Ima;
typedef struct { volatile int id, on, pos; Ima a, b; int wi, evt, kc, fx, n, rl, rp, reps, since; uint64_t old; float hold, acc, ph, a0, a1; int hc; float rec[1900]; } Voice;
static Voice VX; static volatile float vlev; static float vring[1024]; static volatile int vri; static volatile unsigned cbs;
static volatile int eff = 7, often = 5;                                               /* the real settings: 0..10; 7 and 5 are the sound of the approved preview */
static const float GAPS[11] = { 1e9f, 7, 5, 3.4f, 2.2f, 1.5f, 1.1f, .8f, .5f, .28f, .1f };
enum { FX_NO, FX_STUT, FX_CRUSH, FX_GATE, FX_TAPE, FX_STATIC, FX_DEEP, FX_ZAP };
static float ast(float p) { int i; float f; p -= fli(p); p *= 1024; i = (int)p; f = p - i; i &= 1023; return sintab[i] + (sintab[i + 1] - sintab[i]) * f; }
static void blip(int kind, float f, float vol, float secs, float slide)
{
    Blip *b; SDL_LockAudio(); b = &bl[bl_n = (bl_n + 1) % 12]; b->kind = kind; b->p = 0; b->dp = f / SR; b->env = vol; b->dec = 1 - 5.f / (secs * SR); b->slide = 1 + slide / SR; b->on = 1; SDL_UnlockAudio();
}
static void vox(int id)
{
    static Voice n; const char *p; int w = 0; volatile uint8_t sink = 0; uint32_t k; memset(&n, 0, sizeof n); n.id = id; n.kc = VX.kc + 1;
    for (p = VO[id].t; *p; w++) { if (*p == '~' && w < 64) n.old |= 1ull << w; while (*p && *p != ' ') p++; if (*p) p++; }
    for (k = 0; k < (uint32_t)VO[id].len / 2; k += 4096) { sink += vox_data[VO[id].off + k]; sink += vox_data[VO[id].dry + k / 2]; }        /* from the card now, not while the sound runs */
    n.on = 1; SDL_LockAudio(); VX = n; SDL_UnlockAudio();
}
static void vox_stop(void) { SDL_LockAudio(); VX.on = 0; SDL_UnlockAudio(); }
static inline float ima(Ima *s, int base, int p)
{
    static const int8_t IX[8] = { -1, -1, -1, -1, 2, 4, 6, 8 }; int c = vox_data[base + (p >> 1)], st, d; c = p & 1 ? c >> 4 : c & 15; st = ima_st[s->idx]; d = (st >> 3) + (c & 4 ? st : 0) + (c & 2 ? st >> 1 : 0) + (c & 1 ? st >> 2 : 0);
    s->pred += c & 8 ? -d : d; if (s->pred > 32767) s->pred = 32767; if (s->pred < -32768) s->pred = -32768; s->idx += IX[c & 7]; if (s->idx < 0) s->idx = 0; if (s->idx > 88) s->idx = 88; return s->pred * (1.f / 32768);
}
static float raw(void)                                                              /* the next sample: his own voice and the robot, mixed */
{
    int p = VX.pos; float a, b, m = eff >= 7 ? 1 : eff / 7.f; if (p >= VO[VX.id].len) { VX.on = 0; return 0; }
    b = ima(&VX.b, VO[VX.id].off, p); if (VO[VX.id].dry == VO[VX.id].off) a = b; else if (p & 1) a = (VX.a0 + VX.a1) * .5f; else { VX.a0 = VX.a1; VX.a1 = ima(&VX.a, VO[VX.id].dry, p >> 1); a = VX.a0; } VX.pos = p + 1; VX.since++;
    if (VX.wi < VO[VX.id].nw && p >= WT[VO[VX.id].w0 + VX.wi] * 220) { VX.wi++; VX.evt = 1; }
    return a + (b - a) * m;
}
static float voice(float w)                                                          /* raw() with the glitches, decided at the start of a word */
{
    static const uint8_t K[8] = { FX_STUT, FX_CRUSH, FX_GATE, FX_TAPE, FX_STUT, FX_STATIC, FX_DEEP, FX_CRUSH }; float s = 0; int i, pool = VO[VX.id].pool;
    if (VX.evt) {
        int k = VX.wi - 1, old = (VX.old >> k) & 1, was = k > 0 && ((VX.old >> (k - 1)) & 1); VX.evt = 0;
        if (pool != P_SONG && old != was && eff > 1) { VX.fx = FX_ZAP; VX.n = old ? 4180 : 1980; }
        else if (k > 0 && (!old || pool == P_DOZ || pool == P_DON) && VX.fx == FX_NO && pool != P_NAME && pool != P_LINK && pool != P_WORD && pool != P_DISCO && pool != P_SONG && VX.since > GAPS[often] * SR * (pool == P_DOZ || pool == P_DON ? .22f : 1)) { VX.since = 0; VX.fx = K[VX.kc++ & 7]; VX.rl = VX.rp = 0; VX.hc = 0; VX.acc = 0; VX.reps = 2 + VX.kc % 3; VX.n = VX.fx == FX_STATIC ? 3500 : VX.fx == FX_GATE ? 8800 : VX.fx == FX_TAPE ? 9500 : 9900; }
    }
    switch (VX.fx) {
    case FX_ZAP: i = VX.n--; s = i > 1760 ? w * .5f * ((i / 137 * 7919) % 5 > 1) : ((i / (i > 880 ? 7 : 16)) & 1 ? .16f : -.16f); if (VX.n <= 0) VX.fx = FX_NO; return s;
    case FX_STATIC: i = VX.n--; s = i > 880 ? w * .5f * ((i / 137 * 7919) % 5 > 1) : ((i / 9) & 1 ? .16f : -.16f); if (VX.n <= 0) VX.fx = FX_NO; return s;
    case FX_STUT: if (VX.rl < 1874) { s = raw(); VX.rec[VX.rl++] = s; if (!VX.on) VX.fx = FX_NO; return s; }
        i = VX.rp++; if (i < 441) return 0; i -= 441; if (i >= 1874) { VX.rp = 0; if (--VX.reps <= 0) VX.fx = FX_NO; return 0; } return VX.rec[i] * (i < 70 ? i / 70.f : 1);
    case FX_CRUSH: s = raw(); if (VX.hc-- <= 0) { VX.hc = 5; VX.hold = (int)(s * 8 + (s < 0 ? -.5f : .5f)) / 8.f; } s = VX.hold; break;
    case FX_GATE: s = raw(); s *= ((VX.n / 705) & 1) ? 1 : .08f; break;
    case FX_TAPE: { float r = .36f + .75f * (VX.n / 9500.f); VX.acc += r; while (VX.acc >= 1) { VX.acc -= 1; VX.ph = VX.hold; VX.hold = raw(); } s = VX.ph + (VX.hold - VX.ph) * VX.acc; break; }
    case FX_DEEP: s = raw(); VX.acc += 58.f / SR; if (VX.acc >= 1) VX.acc -= 1; s = s * (.35f + 1.1f * ast(VX.acc)); break;
    default: s = raw();
    }
    if (VX.fx && --VX.n <= 0) VX.fx = FX_NO;
    if (eff > 7) { float e = (eff - 7) / 3.f; static float rp, h; static int hc; rp += 86.f / SR; if (rp >= 1) rp -= 1; s = s * (1 - .6f * e) + s * ast(rp) * 1.25f * e; if (--hc <= 0) { hc = 1 + (int)(e * 3.4f); h = s; } s = h; }        /* more tin than he was built with */
    return s;
}
static void audio_cb(void *u, Uint8 *st, int len)
{
    static u32 rs = 12345; static float h1, lv; int16_t *o = (int16_t *)st; int i, k, n = len / 2; (void)u;
    for (i = 0; i < n; i++) {
        float s = 0, v = 0, w; rs = rs * 1664525u + 1013904223u; w = (int)(rs >> 16) * (1.f / 32768) - 1;
        h1 += 100.f / SR; if (h1 >= 1) h1 -= 1; s = ast(h1) * .004f + ast(h1 * 3) * .003f;
        for (k = 0; k < 12; k++) if (bl[k].on) { Blip *b = &bl[k]; b->p += b->dp; if (b->p >= 1) b->p -= fli(b->p); b->dp *= b->slide; s += (b->kind == 0 ? (b->p < .5f ? .6f : -.6f) : b->kind == 1 ? ast(b->p) : w) * b->env; b->env *= b->dec; if (b->env < .0006f || b->dp > .45f) b->on = 0; }
        if (VX.on) v = voice(w);
        lv += (absf(v) - lv) * (absf(v) > lv ? .02f : .0016f); s += v * vgain; if (i & 1) { vring[vri & 1023] = v; vri++; }
        s = s > 1.5f ? 1.f : s < -1.5f ? -1.f : s - s * s * s * .148f; o[i] = (int16_t)(s * 30000);
    }
    vlev = lv; cbs++;
}
