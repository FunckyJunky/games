/* audio.h - Sjaak's voice, a few blips, room hum.  Mono, 22050 Hz. */
#define SR 22050
#include "voices.h"
__asm__(".section .rodata\n.global vox_data\n.balign 4\nvox_data:\n.incbin \"voices.bin\"\n.byte 0\n.previous\n"); extern const uint8_t vox_data[];
typedef struct { float p, dp, env, dec, slide; int kind, on; } Blip;             /* kind 0 square, 1 sine, 2 noise */
static Blip bl[12]; static int bl_n; static volatile float vgain = 1;
static struct { volatile int id, on, pos; int pred, idx; float fr, cur, nxt; } VX; static volatile float vlev; static float vring[1024]; static volatile int vri;
static float ast(float p) { int i; float f; p -= fli(p); p *= 1024; i = (int)p; f = p - i; i &= 1023; return sintab[i] + (sintab[i + 1] - sintab[i]) * f; }
static void blip(int kind, float f, float vol, float secs, float slide)
{
    Blip *b; SDL_LockAudio(); b = &bl[bl_n = (bl_n + 1) % 12]; b->kind = kind; b->p = 0; b->dp = f / SR; b->env = vol; b->dec = 1 - 5.f / (secs * SR); b->slide = 1 + slide / SR; b->on = 1; SDL_UnlockAudio();
}
static void vox(int id) { SDL_LockAudio(); VX.id = id; VX.pos = 0; VX.pred = VX.idx = 0; VX.fr = 0; VX.cur = VX.nxt = 0; VX.on = 1; SDL_UnlockAudio(); }
static void vox_stop(void) { SDL_LockAudio(); VX.on = 0; SDL_UnlockAudio(); }
static float vox_next(void)
{
    static const int8_t IX[8] = { -1, -1, -1, -1, 2, 4, 6, 8 }; int p = VX.pos, c, st, d;
    if (p >= VO[VX.id].len) { VX.on = 0; return 0; }
    c = vox_data[VO[VX.id].off + (p >> 1)]; c = p & 1 ? c >> 4 : c & 15; st = ima_st[VX.idx]; d = (st >> 3) + (c & 4 ? st : 0) + (c & 2 ? st >> 1 : 0) + (c & 1 ? st >> 2 : 0);
    VX.pred += c & 8 ? -d : d; if (VX.pred > 32767) VX.pred = 32767; if (VX.pred < -32768) VX.pred = -32768; VX.idx += IX[c & 7]; if (VX.idx < 0) VX.idx = 0; if (VX.idx > 88) VX.idx = 88; VX.pos = p + 1; return VX.pred * (1.f / 32768);
}
static void audio_cb(void *u, Uint8 *st, int len)
{
    static u32 rs = 12345; static float h1, lv; int16_t *o = (int16_t *)st; int i, k, n = len / 2; (void)u;
    for (i = 0; i < n; i++) {
        float s = 0, v = 0, w; rs = rs * 1664525u + 1013904223u; w = (int)(rs >> 16) * (1.f / 32768) - 1;
        h1 += 100.f / SR; if (h1 >= 1) h1 -= 1; s = ast(h1) * .004f + ast(h1 * 3) * .003f;
        for (k = 0; k < 12; k++) if (bl[k].on) { Blip *b = &bl[k]; b->p += b->dp; if (b->p >= 1) b->p -= fli(b->p); b->dp *= b->slide; s += (b->kind == 0 ? (b->p < .5f ? .6f : -.6f) : b->kind == 1 ? ast(b->p) : w) * b->env; b->env *= b->dec; if (b->env < .0006f || b->dp > .45f) b->on = 0; }
        if (VX.on) { VX.fr += 1; if (VX.fr >= 1) { VX.fr -= 1; VX.cur = VX.nxt; VX.nxt = vox_next(); } v = VX.cur + (VX.nxt - VX.cur) * VX.fr; }
        lv += (absf(v) - lv) * (absf(v) > lv ? .02f : .0016f); s += v * vgain; if (i & 1) { vring[vri & 1023] = v; vri++; }
        s = s > 1.5f ? 1.f : s < -1.5f ? -1.f : s - s * s * s * .148f; o[i] = (int16_t)(s * 30000);
    }
    vlev = lv;
}
