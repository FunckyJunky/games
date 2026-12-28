/* audio.h - a night train (rails, rain, wind), a small piano with a warm pad that plays Nora's tune, notes for the drops, and the voices.  Mono, 22050 Hz. */
#define SR 22050
#include "voices.h"
__asm__(".section .rodata\n.global vox_data\n.balign 4\nvox_data:\n.incbin \"voices.bin\"\n.byte 0\n.previous\n"); extern const uint8_t vox_data[];
typedef struct { float p, dp, m, dm, env, dec, idx, idec; int on; } Bell;
#define NB 30
static Bell bells[NB]; static int bell_n;
typedef struct { float p, dp, gl, env, dec; int on, sh; } Swp; static Swp swp[5]; static int swp_n;       /* a tone that slides: boing, bark, whoosh */
typedef struct { float env, dec, lp, k, hp; int on; } Nz; static Nz nzs[5]; static int nz_n;                /* a burst of noise: smash, splash, brush */
static struct { volatile float music, master, rain, wind, roll, water, rails, speed; volatile int song, bpm, voice; } A;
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
enum { SG_NONE, SG_NIGHT, SG_RACE, SG_TUNNEL, SG_CHASE, SG_SEA, SG_SUMMER, SG_DAWN, SG_TRAILER };
/* Nora's tune: sixteen bars of eight (0 = hold) */
static const uint8_t TUNE[128] = {
    78,0,0,76,74,0,69,0, 71,0,0,74,69,0,0,0, 67,0,0,69,71,0,74,0, 73,0,0,69,64,0,0,0, 78,0,0,76,74,0,81,0, 79,0,0,78,74,0,0,0, 71,0,0,74,76,0,73,0, 74,0,0,0,0,0,0,0,
    83,0,0,81,79,0,78,0, 81,0,0,78,74,0,0,0, 79,0,0,78,76,0,74,0, 76,0,0,73,69,0,0,0, 78,0,0,76,74,0,69,0, 71,0,0,74,79,0,0,0, 78,0,0,74,76,0,73,0, 74,0,0,0,0,0,0,0 };
static const uint8_t CHD[16][4] = { { 50, 57, 62, 66 }, { 47, 54, 59, 62 }, { 43, 55, 59, 62 }, { 45, 52, 57, 61 }, { 50, 57, 62, 66 }, { 55, 59, 62, 67 }, { 52, 55, 59, 64 }, { 50, 57, 62, 66 },
    { 43, 55, 59, 62 }, { 50, 57, 62, 66 }, { 52, 55, 59, 67 }, { 45, 52, 57, 61 }, { 47, 54, 59, 62 }, { 43, 55, 59, 62 }, { 45, 57, 61, 64 }, { 50, 57, 62, 66 } };
static const int8_t KEY_[9] = { 0, 0, 0, -5, 2, -3, 3, 0, 0 };                    /* every kind of place has its own key */
static volatile int mu_i = -1; static float mu_t = 1; static struct { float p, dp, tgt, env, tg; } pad[3];
static void pad_note(int k, float f, float v) { pad[k].tgt = f / SR; if (pad[k].env < .004f) pad[k].dp = pad[k].tgt; pad[k].tg = v; }
static void keyn(int n, float v, float d) { bell_raw(mf[n], v, d, 1.f, 1.5f); bell_raw(mf[n] * 1.003f, v * .35f, d * .7f, 3.f, .5f); }   /* a soft piano */
static int now_bar(void) { return mu_i < 0 ? 0 : (mu_i >> 3) & 15; }
/* the note a drop makes when it is eaten: always in the chord that sounds now, higher with every drop in a row */
static void drop_note(int combo, float vol) { const uint8_t *c = CHD[now_bar()]; int o = combo % 9, n = c[1 + o % 3] + 12 + 12 * (o / 3) + KEY_[A.song]; SDL_LockAudio(); bell_raw(mf[n > 100 ? n - 12 : n], vol, .55f, 3.5f, .7f); bell_raw(mf[n > 100 ? n - 12 : n] * 2, vol * .3f, .12f, 1.41f, 1.2f); SDL_UnlockAudio(); }
static void music_step(int i, float g)
{
    int bar = (i >> 3) & 15, s = i & 7, k, tr = KEY_[A.song], n = TUNE[i & 127]; const uint8_t *c = CHD[bar]; static const uint8_t AR[8] = { 0, 1, 2, 3, 2, 3, 1, 2 };
    if (n) n += tr;
    switch (A.song) {
    case SG_NIGHT: if (n && !((i >> 7) & 1 && s > 3)) keyn(n, .13f * g, 2.4f); if (s == 0) keyn(c[0] + tr, .17f * g, 2.6f); if (s == 3 || s == 6) keyn(c[s == 3 ? 1 : 2] + tr, .06f * g, 1.8f); if (s == 0) for (k = 0; k < 3; k++) pad_note(k, mf[c[k + 1] + tr], .030f * g); break;
    case SG_RACE: case SG_SEA: { int full = (i >> 7) & 1 || A.song == SG_SEA;
        keyn(c[AR[s]] + 12 + tr, (s == 0 ? .085f : .055f) * g, .5f); if (s == 0 || s == 3 || s == 6) keyn(c[0] + tr, (s ? .12f : .20f) * g, .5f); if (n && full) keyn(n, .13f * g, 1.0f); if (s == 0) for (k = 0; k < 3; k++) pad_note(k, mf[c[k + 1] + tr], (full ? .034f : .024f) * g);
        nz_raw((s & 3) == 2 ? .075f * g : .022f * g, (s & 3) == 2 ? .09f : .03f, .8f, .7f); if (s == 0 || (A.song == SG_SEA && s == 4)) { bell_raw(52, .34f * g, .22f, 1, 3.f); } } break;
    case SG_TUNNEL: if (s == 0) { keyn(c[0] + tr, .2f * g, 1.6f); for (k = 0; k < 3; k++) pad_note(k, mf[c[k + 1] + tr] * .5f * (k == 1 ? 2 : 1), .045f * g); } if (n && (bar & 1)) bell_raw(mf[n + 12], .05f * g, 2.8f, 2.76f, .5f); if (s == 0 || s == 1) bell_raw(48, .26f * g, .2f, 1, 3); break;
    case SG_CHASE: keyn(c[s & 1 ? 1 + (s >> 1) % 3 : 0] + (s & 1 ? 12 : 0) + tr, (s & 1 ? .07f : .19f) * g, .22f); if (n) { bell_raw(mf[n], .12f * g, .28f, 2, 1.8f); bell_raw(mf[n - 12], .07f * g, .22f, 3, 1.6f); } nz_raw(s & 1 ? .08f * g : .03f * g, .05f, .85f, .75f); if (s == 0 || s == 4) bell_raw(56, .32f * g, .16f, 1, 3); if (s == 0) for (k = 0; k < 3; k++) pad[k].tg = 0; break;
    case SG_SUMMER: if (n) { bell_raw(mf[n + 12], .075f * g, 1.5f, 3.98f, .35f); keyn(n, .055f * g, 1.0f); } if (!(s & 1)) keyn(c[AR[s]] + 12 + tr, .055f * g, .8f); if (s == 0) keyn(c[0] + 12 + tr, .12f * g, 1.0f); if (s == 4) keyn(c[1] + tr, .09f * g, .8f); if (s == 0) for (k = 0; k < 3; k++) pad_note(k, mf[c[k + 1] + tr], .016f * g); break;
    case SG_DAWN: if (n) { keyn(n, .15f * g, 1.8f); keyn(n - 12, .06f * g, 1.6f); if ((i >> 7) & 1) bell_raw(mf[n + 12], .05f * g, 1.6f, 3.98f, .4f); } keyn(c[AR[s]] + 12 + tr, .055f * g, .9f); if (s == 0 || s == 4) keyn(c[s ? 1 : 0] + tr, .18f * g, 1.4f); if (s == 0) for (k = 0; k < 3; k++) pad_note(k, mf[c[k + 1] + tr], .044f * g); break;
    default: break; }
}
static void audio_cb(void *ud, Uint8 *st, int len)
{
    static float w1, w2, w3, lp, dc, g[7], sw, dl[7000], gm, duck = 1, vib; static u32 rs = 99991; static int di;
    int16_t *o = (int16_t *)st; int i, k, n = len / 2; (void)ud;
    for (i = 0; i < n; i++) {
        float s = 0, w, x; rs = rs * 1664525u + 1013904223u; w = (int32_t)rs * (1.f / 2147483648.f);
        if (!(i & 15)) { g[1] += (A.rain - g[1]) * .01f; g[2] += (A.wind - g[2]) * .02f; g[3] += (A.roll - g[3]) * .03f; g[4] += (A.water - g[4]) * .01f; g[5] += (A.music - g[5]) * .02f; g[6] += (A.rails - g[6]) * .006f; gm += (A.master - gm) * .02f; duck += ((VX_.on ? .32f : 1) - duck) * .02f; }
        if (A.song && A.song != SG_TRAILER) { float need = 1; mu_t += A.bpm / 30.f / SR; if (mu_t >= need) { mu_t -= need; mu_i++; music_step(mu_i, g[5]); } }
        sw += .07f / SR; if (sw >= 64) sw -= 64;
        w1 += (w - w1) * .07f; w2 += (w1 - w2) * (.04f + .03f * ast(sw * 2.1f)); w3 += (w - w3) * .02f;
        s += (w1 - w2) * g[2] * (.6f + .5f * ast(sw * 3.3f)) * .9f + (w - w1) * g[1] * .06f + w3 * g[3] * (1.4f + ast(sw * 90)) * .9f + (w1 - w2) * g[4] * .5f * (.6f + .4f * ast(sw * 5.1f));
        /* the rails: ta-dam ... ta-dam */
        if (g[6] > .01f) { static float rt_, cl; static int rn; rt_ -= 1.f / SR; if (rt_ <= 0) { static const float GP[4] = { .13f, .62f, .13f, .78f }; rt_ += GP[rn] / (A.speed > .3f ? A.speed : .3f); rn = (rn + 1) & 3; cl = 1; } cl *= .9988f; s += ((w1 - w2) * 1.5f + w3 * 2.6f) * cl * cl * g[6] * .85f; }
        for (k = 0; k < NB; k++) if (bells[k].on) { Bell *b = &bells[k]; b->m += b->dm; if (b->m >= 1) b->m -= fli(b->m); b->p += b->dp; if (b->p >= 1) b->p -= 1; s += ast(b->p + b->idx * .159f * ast(b->m)) * b->env; b->env *= b->dec; b->idx *= b->idec; if (b->env < .0004f) b->on = 0; }
        vib += 4.6f / SR; if (vib > 1) vib -= 1;
        for (k = 0; k < 3; k++) { pad[k].env += (pad[k].tg - pad[k].env) * .00012f; if (!A.song) pad[k].tg = 0; if (pad[k].env > .0008f) { pad[k].dp += (pad[k].tgt - pad[k].dp) * .0009f; pad[k].p += pad[k].dp * (1 + .003f * ast(vib + k * .3f)); if (pad[k].p >= 1) pad[k].p -= 1; x = pad[k].p; s += (ast(x) + .5f * ast(x * 2) + .28f * ast(x * 3) + .13f * ast(x * 4)) * pad[k].env; } }
        for (k = 0; k < 5; k++) { if (swp[k].on > 0) { Swp *q = &swp[k]; q->on--; q->dp += q->gl; q->p += q->dp; if (q->p >= 1) q->p -= 1; x = ast(q->p); s += (q->sh ? x + .5f * ast(q->p * 2) + .3f * ast(q->p * 3) : x) * q->env; q->env *= q->dec; } if (nzs[k].on) { Nz *q = &nzs[k]; q->lp += (w - q->lp) * q->k; s += (q->lp - w * 0 - q->hp * q->lp * 0 - q->hp * w3) * q->env; q->env *= q->dec; if (q->env < .0005f) q->on = 0; } }
        x = dl[di]; lp += (x - lp) * .35f; dl[di] = s * .28f + lp * .40f; if (++di >= 7000) di = 0; s = (s + lp * .36f) * duck;
        if (VX_.on) { VX_.fr += 16000.f / SR; if (VX_.fr >= 1) { VX_.fr -= 1; VX_.cur = VX_.nxt; VX_.nxt = vox_next(); } s += (VX_.cur + (VX_.nxt - VX_.cur) * VX_.fr) * (A.voice == 1 ? .5f : A.voice == 2 ? .8f : 1.15f); }
        s *= gm; dc += (s - dc) * .045f; s -= dc * .85f; s *= 1.6f; s = s > 1.5f ? 1.f : s < -1.5f ? -1.f : s - s * s * s * .148f; o[i] = (int16_t)(s * 30000);
    }
}
