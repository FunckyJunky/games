/* audio.h - wind, sea, the lamp's clockwork, the horn, and voices on the radio. Mono, 22050 Hz. */
#define SR 22050
#include "voices.h"
__asm__(".section .rodata\n.global vox_data\n.balign 4\nvox_data:\n.incbin \"voices.bin\"\n.byte 128\n.previous\n"); extern const uint8_t vox_data[];
typedef struct { float p, dp, m, dm, env, dec, idx, idec; int on; } Bell;
static Bell bells[14]; static int bell_n; static int16_t ulaw[256];
static struct { volatile float wind, sea, dread, turn, steps, horn, music, master, buzz, rain, thunder, dawn; volatile int on; } A;
static struct { volatile int id, on; volatile float pos, rate, crackle; } VX_;
static float ast(float p) { int i; float f; p -= fli(p); p *= 1024; i = (int)p; f = p - i; i &= 1023; return sintab[i] + (sintab[i + 1] - sintab[i]) * f; }
static void audio_init(void) { int i, k; for (i = 0; i < 256; i++) { int m = i - 128, a = m < 0 ? -m : m; double v = 1; for (k = 0; k < a; k++) v *= 1.0446319; /* 256^(1/127) */ v = (v - 1) / 255; ulaw[i] = (int16_t)((m < 0 ? -v : v) * 32000); } }
static void bell_raw(float f, float vol, float decs, float ratio, float idx) { Bell *b = &bells[bell_n = (bell_n + 1) % 14]; b->on = 0; b->p = b->m = 0; b->dp = f / SR; b->dm = f * ratio / SR; b->env = vol; b->dec = 1 - 4.6f / (decs * SR); b->idx = idx; b->idec = 1 - 9.f / (decs * SR); b->on = 1; }
static void sfx(float f, float vol, float decs, float ratio, float idx) { SDL_LockAudio(); bell_raw(f, vol, decs, ratio, idx); SDL_UnlockAudio(); }
static void vox(int id, float rate) { SDL_LockAudio(); VX_.id = id; VX_.pos = 0; VX_.rate = rate; VX_.on = 1; SDL_UnlockAudio(); }
static void vox_stop(void) { VX_.on = 0; }
static void audio_cb(void *ud, Uint8 *st, int len)
{
    static float w1, w2, w3, w4, lp, hp, sw, g[12], hph[4], tk, stp, dr1, dr2, crk, mus, dc, vlp, gm; static u32 rs = 99991; static int mi; static float dl[8192]; static int di;
    static const float N[10] = { 146.83f, 0, 174.61f, 220.f, 0, 261.63f, 207.65f, 0, 293.66f, 233.08f }, ND[8] = { 293.66f, 369.99f, 440.f, 587.33f, 493.88f, 440.f, 369.99f, 659.26f };
    int16_t *o = (int16_t *)st; int i, k, n = len / 2; (void)ud;
    for (i = 0; i < n; i++) {
        float s = 0, w, x; rs = rs * 1664525u + 1013904223u; w = (int32_t)rs * (1.f / 2147483648.f);
#define SM(j, v) g[j] += ((v) - g[j]) * .002f
        if (!(i & 15)) { SM(0, A.wind); SM(1, A.sea); SM(2, A.dread); SM(3, A.turn); SM(4, A.steps); g[5] += (A.horn - g[5]) * .02f; SM(6, A.music); SM(7, A.rain); SM(8, A.buzz); gm += (A.master - gm) * .01f; if (A.thunder > 0) A.thunder -= 16.f / SR / 3.2f; }
        sw += .061f / SR; if (sw >= 64) sw -= 64;
        w1 += (w - w1) * .06f; w2 += (w1 - w2) * (.05f + .035f * ast(sw * 2.3f)); s += (w1 - w2) * g[0] * (.8f + .55f * ast(sw * 3.1f + .3f));
        w3 += (w - w3) * .022f; w4 += (w3 - w4) * .012f; s += (w3 - w4 * .5f) * g[1] * (.7f + .6f * ast(sw * 2) * ast(sw * 1.37f + .2f)) * 1.5f;
        s += (w - w1) * g[7] * .045f; if (A.thunder > 0) s += w3 * 6.5f * A.thunder * A.thunder * (.6f + .4f * ast(sw * 47));
        /* dread: two notes that do not like each other */
        dr1 += (110.f + 1.5f * ast(sw * 5)) / SR; dr2 += (116.8f + g[2] * 5) / SR; if (dr1 > 1) dr1 -= 1; if (dr2 > 1) dr2 -= 1; if (g[2] > .01f) { x = ast(dr1) + ast(dr2) + .5f * ast(dr1 * 2) + .5f * ast(dr2 * 3); s += x * .055f * g[2]; }
        if (g[3] > .02f) { tk += (3 + g[3] * 20) / SR; if (tk >= 1) { tk -= 1; bell_raw(1150 + (rs & 127), .035f, .03f, 1.41f, .6f); } s += (w1 - w2) * g[3] * .25f; }
        if (g[4] > .02f) { stp += 1.35f / SR; if (stp >= 1) { stp -= 1; bell_raw(118 + (rs >> 27), .5f * g[4], .16f, 1.3f, 1.4f); bell_raw(1900, .03f * g[4], .05f, 1.7f, .8f); } }
        if (g[5] > .004f) { static const float HF[3] = { 174.6f, 207.6f, 87.3f }; for (k = 0; k < 3; k++) { hph[k] += HF[k] / SR; if (hph[k] > 1) hph[k] -= 1; x = hph[k] * 2 - 1; s += (x * .55f + ast(hph[k]) * .5f) * g[5] * .16f; } s += w1 * g[5] * .5f; }
        if (g[8] > .01f) { crk += 100.f / SR; if (crk > 1) crk -= 1; s += (crk < .12f ? 1 : -.13f) * .1f * g[8] * ((rs >> 30) ? 1 : 0); }
        if (g[6] > .01f) { mus += (A.dawn > .3f ? 1.5f : .42f) / SR; if (mus >= 1) { mus -= 1; mi++; if (A.dawn > .3f) bell_raw(ND[(mi * 3 + (mi >> 3)) & 7], .13f * g[6], 2.8f, 2, .25f); else { x = N[(mi * 7 + (mi >> 2)) % 10]; if (x > 0) { bell_raw(x * 2, .10f * g[6], 4.5f, 2.005f, .35f); if (mi % 3 == 0) bell_raw(x, .12f * g[6], 5, 1.003f, .5f); } } } }
        for (k = 0; k < 14; k++) if (bells[k].on) { Bell *b = &bells[k]; b->m += b->dm; if (b->m >= 1) b->m -= fli(b->m); b->p += b->dp; if (b->p >= 1) b->p -= 1; s += ast(b->p + b->idx * ast(b->m)) * b->env; b->env *= b->dec; b->idx *= b->idec; if (b->env < .0004f) b->on = 0; }
        x = dl[di]; lp += (x - lp) * .3f; dl[di] = s * .35f + lp * .45f; di = (di + 1) & 8191; s += lp * .35f;
        if (VX_.on) { int id = VX_.id, L = VO[id].len, p = (int)VX_.pos; if (p >= L - 1) VX_.on = 0; else { const uint8_t *d = vox_data + VO[id].off; float f = VX_.pos - p, v = (ulaw[d[p]] + (ulaw[d[p + 1]] - ulaw[d[p]]) * f) * (1.f / 32000);
            VX_.pos += .5f * VX_.rate; s *= .36f; if (VO[id].keeper && VX_.crackle < .01f) s += v * .95f; else { float cr = .5f + VX_.crackle; v = clf(v * 1.35f, -.7f, .7f); if ((rs >> 22) < 3) vlp = .5f; vlp *= .996f; s += v * .92f * (1 - .5f * vlp * cr) + (w - w1) * .055f * cr + ((rs >> 23) == 1 ? w * .4f * cr : 0); } } }
        s *= gm; dc += (s - dc) * .02f; s -= dc * .8f; hp = s * 1.9f; hp = hp > 1.5f ? 1.f : hp < -1.5f ? -1.f : hp - hp * hp * hp * .148f; o[i] = (int16_t)(hp * 30000);
    }
}
