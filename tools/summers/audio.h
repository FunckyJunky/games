/* audio.h - everything you hear is computed here: a chord bed that belongs to the year, the song
 * whose notes are the voices found so far, bells (FM), wind, water, fire and the wheel's ratchet. */
#define SR 22050
typedef struct { float p, dp, m, dm, env, dec, idx, idec, lp; int on; } Bell;
static Bell bells[14];
static struct { volatile float T, vel, wind, water, fire, hum, bright, music, master; volatile int voices, full; } A;
static int bell_n;
static float ast(float p) { int i; float f; p -= fli(p); p *= 1024; i = (int)p; f = p - i; i &= 1023; return sintab[i] + (sintab[i + 1] - sintab[i]) * f; }
/* D dorian pentatonic-ish, chosen so any subset of notes sounds right; within reach of the small speaker */
static const float NOTE[8] = { 293.66f, 440.f, 392.f, 523.25f, 587.33f, 349.23f, 659.26f, 880.f };
static void bell_raw(float f, float vol, float decs, float ratio, float idx)
{
    Bell *b = &bells[bell_n = (bell_n + 1) % 14];
    b->on = 0; b->p = b->m = 0; b->dp = f / SR; b->dm = f * ratio / SR; b->env = vol; b->dec = 1 - 4.6f / (decs * SR); b->idx = idx; b->idec = 1 - 9.f / (decs * SR); b->on = 1;
}
static void sfx(float f, float vol, float decs, float ratio, float idx) { SDL_LockAudio(); bell_raw(f, vol, decs, ratio, idx); SDL_UnlockAudio(); }
static void ringme(int n, float v) { sfx(NOTE[n & 7], v, 2.6f, 3.51f, .32f); }
static float dl[8192]; static int dli;
static void audio_cb(void *ud, Uint8 *st, int len)
{
    static float ph[8], amp[8], nz, n2, n3, sw, tick, tph, stepT, lpf, cr, wv, fv, hv, fdc, gm; static u32 rs = 1234567; static int step, chord, inited;
    static const float CH[5][4] = { { 146.83f, 220.f, 293.66f, 349.23f }, { 130.81f, 196.f, 261.63f, 329.63f }, { 174.61f, 220.f, 261.63f, 349.23f }, { 196.f, 246.94f, 293.66f, 392.f }, { 220.f, 261.63f, 329.63f, 392.f } };
    static const int8_t SEQ[16] = { 0, -1, 1, 2, 3, -1, 4, -1, 5, 1, -1, 6, 3, -1, 0, -1 };
    int16_t *o = (int16_t *)st; int i, k, n = len / 2; (void)ud;
    if (!inited) { inited = 1; for (k = 0; k < 8; k++) ph[k] = k * .13f; }
    for (i = 0; i < n; i++) {
        float s = 0, w, x;
        rs = rs * 1664525u + 1013904223u; w = (int32_t)rs * (1.f / 2147483648.f);
        if (!(i & 31)) { wv += (A.wind - wv) * .004f; fv += (A.water - fv) * .004f; hv += (A.hum - hv) * .004f; gm += (A.master - gm) * .01f; cr = CH[chord][0]; }
        /* chord bed: eight soft detuned partials */
        sw += .07f / SR; if (sw >= 1) sw -= 1;
        for (k = 0; k < 8; k++) {
            float f = CH[chord][k & 3] * (k > 3 ? 2.004f : 1.f); float tg = (k > 3 ? .018f * (.3f + A.bright) : .04f) * A.music;
            amp[k] += (tg - amp[k]) * .00012f; ph[k] += f / SR; if (ph[k] >= 1) ph[k] -= 1;
            x = ast(ph[k]); s += (x + .25f * x * x * x) * amp[k] * (1 + .35f * ast(sw * (1 + k % 3) + k * .2f));
        }
        /* the song: one rhythm, a note for each voice; silent where one is missing */
        stepT += (A.full ? 3.6f : 2.4f) / SR;
        if (stepT >= 1) { int q; stepT -= 1; step = (step + 1) & 63; if (!(step & 15)) { chord = (chord + 1 + (step >> 4) % 2) % 5; } q = SEQ[step & 15];
            if (q >= 0 && (A.voices >> q & 1) && absf(A.vel) < 200) bell_raw(NOTE[q] * ((step & 16) && A.full ? 2.f : 1.f), .10f * A.music, 1.6f, 3.0f, .16f); }
        (void)cr;
        for (k = 0; k < 14; k++) if (bells[k].on) {
            Bell *b = &bells[k]; b->m += b->dm; if (b->m >= 1) b->m -= fli(b->m);
            b->p += b->dp; if (b->p >= 1) b->p -= 1;
            s += ast(b->p + b->idx * ast(b->m)) * b->env; b->env *= b->dec; b->idx *= b->idec; if (b->env < .0004f) b->on = 0;
        }
        /* weather */
        nz += (w - nz) * .05f; n2 += (nz - n2) * (.05f + .04f * ast(sw * 3)); s += (nz - n2) * wv * .9f * (1 + .5f * ast(sw * 2 + .3f));
        n3 += (w - n3) * .018f; s += n3 * fv * 1.1f * (1 + .4f * ast(sw * 5));
        if (hv > .001f) { tph += 110.f / SR; if (tph >= 1) tph -= 1; s += (ast(tph) + .6f * ast(tph * 2) + .4f * ast(tph * 3 + sw)) * hv * .05f; }
        if (A.fire > .01f && (rs >> 20) < 3) { bell_raw(900 + (rs & 1023), A.fire * .10f, .03f, 1.7f, .5f); }
        /* the wheel */
        { float v = absf(A.vel); if (v > 8) { tick += (6 + v * .028f) / SR; if (tick >= 1) { tick -= 1; bell_raw((A.vel > 0 ? 1500 : 1150) + v * .6f, .055f, .035f, 1.41f, .5f); } s += (nz - n2) * minf(v * .0012f, 1.1f); } }
        x = dl[dli]; lpf += (x - lpf) * .35f; dl[dli] = s * .5f + lpf * .52f; dli = (dli + 1) & 8191; s += lpf * .45f + dl[(dli + 3301) & 8191] * .18f;
        s *= gm; fdc += (s - fdc) * .02f; s -= fdc * .8f;                     /* spare the tiny speaker the deep end */
        s *= 2.3f; s = s > 1.5f ? 1.f : s < -1.5f ? -1.f : s - s * s * s * .148f;
        o[i] = (int16_t)(s * 30000);
    }
}
