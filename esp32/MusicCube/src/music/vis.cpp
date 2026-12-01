// vis.cpp: MUSIC-CUBE's picture of the sound. soundUpdate() listens to what the speaker plays (512 samples, an FFT,
// 32 bands, a beat finder, VU meters); the visualizers and the screensavers draw from it.
// Two kinds of drawing: straight onto the screen (bars, rings, the horizon, the meters), or into the glow buffer
// (ink, 240 x 240, faded each frame, shown 2x through a colour theme): trails, sparks, smoke.
#include "music.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef ARDUINO
#include <esp_heap_caps.h>
static void* psram(size_t n) { void* p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT); return p ? p : malloc(n); }
#else
static void* psram(size_t n) { return malloc(n); }
#endif

SoundNow sn;
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float frand() { return (rnd() & 0xFFFF) / 65535.0f; }

// ------------------------------------------------------------------ listening
static float re_[512], im_[512], win_[512];
static int edge[33];
static bool fftReady = false;
static void fftInit() {
  for (int n = 0; n < 512; n++) win_[n] = 0.5f - 0.5f * cosf(6.2831853f * n / 511);
  // 32 bands from bin 1 (86 Hz... the lowest bins together) to bin 190 (16 kHz), log spaced, at least a bin each
  edge[0] = 1;
  for (int b = 1; b <= 32; b++) { int e = (int)roundf(1.0f * powf(190.0f, b / 32.0f)); edge[b] = e > edge[b - 1] ? e : edge[b - 1] + 1; }
  fftReady = true;
}
static void fft(float* re, float* im, int n) {
  for (int i = 1, j = 0; i < n; i++) {
    int bit = n >> 1;
    for (; j & bit; bit >>= 1) j ^= bit;
    j ^= bit;
    if (i < j) { float t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; }
  }
  for (int len = 2; len <= n; len <<= 1) {
    float ang = -6.2831853f / len, wr = cosf(ang), wi = sinf(ang);
    for (int i = 0; i < n; i += len) {
      float cr = 1, ci = 0;
      for (int k = 0; k < len / 2; k++) {
        int a = i + k, b = a + len / 2;
        float tr = re[b] * cr - im[b] * ci, ti = re[b] * ci + im[b] * cr;
        re[b] = re[a] - tr; im[b] = im[a] - ti; re[a] += tr; im[a] += ti;
        float nr = cr * wr - ci * wi; ci = cr * wi + ci * wr; cr = nr;
      }
    }
  }
}
static float bassAvg = 0.1f; static uint32_t beatAt = 0;
static float rmsDb(const int16_t* s, int n) {
  float sum = 0; for (int i = 0; i < n; i++) sum += (float)s[i] * s[i];
  float db = 20 * log10f(sqrtf(sum / n) / 32767.0f + 1e-6f);
  return clampf((db + 42) / 42, 0, 1);                // -42 dB .. 0 dB -> 0..1
}
void soundUpdate(bool playing) {
  if (!fftReady) fftInit();
  sn.playing = playing;
  if (playing) { sndMediaWave(sn.wave, 512); sndMediaWaveLR(sn.L, sn.R, 256); }
  else for (int i = 0; i < 512; i++) sn.wave[i] = sn.wave[i] * 7 / 8;
  for (int n = 0; n < 512; n++) { re_[n] = sn.wave[n] * win_[n]; im_[n] = 0; }
  fft(re_, im_, 512);
  float lv = 0;
  for (int b = 0; b < 32; b++) {
    float m = 0;
    for (int k = edge[b]; k < edge[b + 1] && k < 256; k++) { float v = re_[k] * re_[k] + im_[k] * im_[k]; if (v > m) m = v; }
    float db = 10 * log10f(m + 1e-3f) - 10 * log10f(128.0f * 32767.0f * 128.0f * 32767.0f) + b * 0.45f;   // + a bit per band: the highs show too
    float e = clampf((db + 54) / 54, 0, 1);
    if (!playing) e = 0;
    sn.band[b] = e > sn.band[b] ? sn.band[b] + (e - sn.band[b]) * 0.75f : sn.band[b] * 0.86f + e * 0.14f;
    sn.peak[b] = fmaxf(sn.band[b], sn.peak[b] - 0.012f);
    lv += sn.band[b];
  }
  float L = playing ? rmsDb(sn.L, 256) : 0, R = playing ? rmsDb(sn.R, 256) : 0;
  sn.vuL += (L - sn.vuL) * (L > sn.vuL ? 0.35f : 0.08f); sn.vuR += (R - sn.vuR) * (R > sn.vuR ? 0.35f : 0.08f);
  sn.pkL = fmaxf(sn.vuL, sn.pkL - 0.01f); sn.pkR = fmaxf(sn.vuR, sn.pkR - 0.01f);
  float b = 0, m = 0, h = 0;
  for (int i = 0; i < 5; i++) b += sn.band[i];
  for (int i = 5; i < 19; i++) m += sn.band[i];
  for (int i = 19; i < 32; i++) h += sn.band[i];
  sn.bass = b / 5; sn.mid = m / 14; sn.high = h / 13; sn.level = lv / 32;
  // a beat: the bass jumps above where it has been lately
  uint32_t now = msNow();
  if (playing && sn.bass > bassAvg * 1.28f + 0.04f && now - beatAt > 260) { sn.beat = 1; sn.beats++; beatAt = now; }
  else sn.beat *= 0.86f;
  bassAvg = bassAvg * 0.94f + sn.bass * 0.06f;
}

// ------------------------------------------------------------------ helpers
static uint16_t pal[256]; static int palTh = -1;
static const uint16_t* palette(int th) { if (th != palTh) { mPalette(th, pal); palTh = th; } return pal; }
static float bandAt(float x) {                        // 0..1 across the bands, smooth
  float p = clampf(x, 0, 1) * 31; int i = (int)p; float f = p - i;
  return i >= 31 ? sn.band[31] : sn.band[i] * (1 - f) + sn.band[i + 1] * f;
}
static int lastVis = -1, lastY0 = -1, lastY1 = -1;
static float T() { return msNow() / 1000.0f; }

// ------------------------------------------------------------------ the visualizers
static const char* const VIS_NAMES[] = {"Spectrum", "Mirror", "Halo", "Scope", "Orbit", "Waterfall", "Sparks", "Warp", "Tunnel", "Horizon", "Plasma", "Meters"};
static const int VIS_TH[] = {TH_NEON, TH_AURORA, TH_SUNSET, TH_ICE, TH_NEON, TH_FIRE, TH_SUNSET, TH_ICE, TH_AURORA, TH_SUNSET, TH_NEON, TH_FIRE};
static const int N_VIS = sizeof(VIS_NAMES) / sizeof(VIS_NAMES[0]);
int visCount() { return N_VIS; }
const char* visName(int i) { return VIS_NAMES[((i % N_VIS) + N_VIS) % N_VIS]; }
int visTheme(int i) { return VIS_TH[((i % N_VIS) + N_VIS) % N_VIS]; }
void visReset() { inkClear(); lastVis = -1; }

// 0 SPECTRUM: 32 bars in the theme's light, peak caps, a reflection
static void vSpectrum(int y0, int y1, int th) {
  fillRect(0, y0, SCR_W, y1 - y0, M_BG);
  int H = y1 - y0, base = y1 - H / 5, top = y0 + 14, n = 32, x0 = 44, bw = (SCR_W - 2 * x0) / n;
  for (int i = 0; i < n; i++) {
    float v = sn.band[i]; int h = 3 + (int)(v * (base - top)), x = x0 + i * bw;
    uint16_t cTop = mThemeCol(th, 150 + (int)(v * 100)), cBot = mThemeCol(th, 70);
    mBar(x + 1, base - h, bw - 3, h, cTop, cBot);
    int py = base - 3 - (int)(sn.peak[i] * (base - top));
    mRound(x + 1, py - 3, bw - 3, 3, 1, mThemeCol(th, 235));
    int rh = h / 3; if (rh > y1 - base - 2) rh = y1 - base - 2;        // the reflection
    for (int j = 0; j < rh; j++) hline(x + 1, base + 2 + j, bw - 3, mDim(cBot, 90 - j * 90 / (rh + 1)));
  }
}
// 1 MIRROR: thin rounded bars from a middle line, up and down, the colours across the theme
static void vMirror(int y0, int y1, int th) {
  fillRect(0, y0, SCR_W, y1 - y0, M_BG);
  int mid = (y0 + y1) / 2, n = 48, x0 = 36, step = (SCR_W - 2 * x0) / n, Hh = (y1 - y0) / 2 - 10;
  for (int i = 0; i < n; i++) {
    float u = (float)i / (n - 1), v = bandAt(fabsf(u - 0.5f) * 2 * 0.85f);    // the lows in the middle
    int h = 2 + (int)(v * Hh), x = x0 + i * step;
    uint16_t c = mThemeCol(th, 120 + (int)(fabsf(u - 0.5f) * 220)), c2 = mThemeCol(th, 60);
    mBar(x + 1, mid - h, step - 3, h, c, c2); mBar(x + 1, mid, step - 3, h, c2, mDim(c, 140));
  }
  hline(x0, mid, SCR_W - 2 * x0, mThemeCol(th, 200));
}
// 2 HALO: 64 rays around a breathing ring
static void vHalo(int y0, int y1, int th) {
  fillRect(0, y0, SCR_W, y1 - y0, M_BG);
  float cx = SCR_W / 2.0f, cy = (y0 + y1) / 2.0f, R = fminf(SCR_W, y1 - y0) / 2.0f;
  float r0 = R * 0.34f + sn.bass * R * 0.08f + sn.beat * 6, rot = T() * 0.15f;
  clipSet(0, y0, SCR_W, y1 - y0);
  mDisc(cx, cy, r0 - 4, mThemeCol(th, 40 + (int)(sn.beat * 40)));
  mCircle(cx, cy, r0 - 4, 2, mThemeCol(th, 200));
  for (int i = 0; i < 64; i++) {
    int b = i < 32 ? i : 63 - i;
    float v = sn.band[b], a = rot + i * 6.2831853f / 64, len = 4 + v * (R - r0 - 8);
    float ca = cosf(a), sa = sinf(a);
    mThick(cx + ca * (r0 + 2), cy + sa * (r0 + 2), cx + ca * (r0 + 2 + len), cy + sa * (r0 + 2 + len), 4, mThemeCol(th, 120 + (int)(v * 130)));
  }
  clipReset();
}
// 3 SCOPE (ink): the wave itself, glowing, with trails
static void vScope(int y0, int y1, int th) {
  int iy0 = y0 / 2, iy1 = y1 / 2, mid = (iy0 + iy1) / 2; float amp = (iy1 - iy0) * 0.42f;
  inkFade(170);
  float px = 0, py = mid;
  for (int x = 0; x < INK_W; x++) {
    float s = sn.wave[x * 2] / 32768.0f, y = mid + s * amp * 1.6f;
    y = clampf(y, iy0 + 1, iy1 - 2);
    if (x) inkLine(px, py, x, y, 150);
    px = x; py = y;
  }
  inkShow(palette(th), y0, y1);
}
// 4 ORBIT (ink): the wave around a circle, turning
static void vOrbit(int y0, int y1, int th) {
  int iy0 = y0 / 2, iy1 = y1 / 2; float cx = INK_W / 2.0f, cy = (iy0 + iy1) / 2.0f, R = (iy1 - iy0) * 0.28f + sn.bass * 10;
  inkFade(200);
  float rot = T() * 0.6f, px = 0, py = 0;
  for (int i = 0; i <= 256; i++) {
    int k = i & 255; float a = rot + i * 6.2831853f / 256, r = R + sn.wave[k * 2] / 32768.0f * R * 0.9f;
    float x = cx + cosf(a) * r, y = clampf(cy + sinf(a) * r, iy0, iy1 - 1);
    if (i) inkLine(px, py, x, y, 110);
    px = x; py = y;
  }
  if (sn.beat > 0.9f) inkRing(cx, cy, R * 1.6f, 160);
  inkShow(palette(th), y0, y1);
}
// 5 WATERFALL (ink): the spectrum running up the screen, the newest at the bottom
static void vWaterfall(int y0, int y1, int th) {
  int iy0 = y0 / 2, iy1 = y1 / 2;
  if (iy1 - iy0 > 1) memmove(ink + iy0 * INK_W, ink + (iy0 + 1) * INK_W, (iy1 - iy0 - 1) * INK_W);
  uint8_t* row = ink + (iy1 - 1) * INK_W;
  for (int x = 0; x < INK_W; x++) { float v = bandAt(x / (float)(INK_W - 1)); row[x] = (uint8_t)clampf(v * v * 290, 0, 255); }
  inkShow(palette(th), y0, y1);
}
// 6 SPARKS (ink): bursts from the middle on the beat, a glow that breathes with the level
struct Spark { float x, y, vx, vy, life; };
static Spark* sparks = nullptr; static const int NSPARK = 420;
static void vSparks(int y0, int y1, int th) {
  if (!sparks) { sparks = (Spark*)psram(sizeof(Spark) * NSPARK); if (!sparks) return; memset(sparks, 0, sizeof(Spark) * NSPARK); }
  int iy0 = y0 / 2, iy1 = y1 / 2; float cx = INK_W / 2.0f, cy = (iy0 + iy1) / 2.0f;
  inkFade(190);
  int want = (int)(sn.level * 6) + (sn.beat > 0.95f ? 60 : 0);
  for (int i = 0; i < NSPARK && want > 0; i++) if (sparks[i].life <= 0) {
    float a = frand() * 6.2831853f, s = 0.6f + frand() * (1.2f + sn.bass * 4);
    sparks[i] = {cx, cy, cosf(a) * s, sinf(a) * s, 1}; want--;
  }
  for (int i = 0; i < NSPARK; i++) {
    Spark& p = sparks[i]; if (p.life <= 0) continue;
    float ox = p.x, oy = p.y;
    p.x += p.vx; p.y += p.vy; p.vx *= 0.985f; p.vy *= 0.985f; p.life -= 0.012f;
    if (p.y < iy0 || p.y >= iy1 || p.x < 0 || p.x >= INK_W) { p.life = 0; continue; }
    inkLine(ox, oy, p.x, p.y, (int)(p.life * 140));
  }
  inkBlob(cx, cy, 10 + sn.level * 26 + sn.beat * 8, 60 + (int)(sn.level * 120));
  inkShow(palette(th), y0, y1);
}
// 7 WARP (ink): flying through stars, faster when it's loud
struct Star { float x, y, z; };
static Star* stars = nullptr; static const int NSTAR = 260;
static void starNew(Star& s, bool far) { s.x = (frand() - 0.5f) * 2; s.y = (frand() - 0.5f) * 2; s.z = far ? 1 + frand() * 0.2f : 0.1f + frand(); }
static void vWarp(int y0, int y1, int th, float speedScale = 1) {
  if (!stars) { stars = (Star*)psram(sizeof(Star) * NSTAR); if (!stars) return; for (int i = 0; i < NSTAR; i++) starNew(stars[i], false); }
  int iy0 = y0 / 2, iy1 = y1 / 2; float cx = INK_W / 2.0f, cy = (iy0 + iy1) / 2.0f, k = INK_W * 0.35f;
  inkFade(speedScale < 1 ? 120 : 150);
  float sp = (0.004f + sn.level * 0.03f + sn.beat * 0.025f) * speedScale;
  for (int i = 0; i < NSTAR; i++) {
    Star& s = stars[i];
    float ox = cx + s.x / s.z * k, oy = cy + s.y / s.z * k;
    s.z -= sp;
    if (s.z < 0.05f) { starNew(s, true); continue; }
    float x = cx + s.x / s.z * k, y = cy + s.y / s.z * k;
    if (x < 0 || x >= INK_W || y < iy0 || y >= iy1) { starNew(s, true); continue; }
    inkLine(ox, oy, x, y, (int)clampf((1.2f - s.z) * 200, 30, 255));
  }
  inkShow(palette(th), y0, y1);
}
// 8 TUNNEL (ink): rings that fly out on the beat, wobbling with the bands
static float rings[16]; static float ringV[16];
static uint32_t ringAt = 0;
static void vTunnel(int y0, int y1, int th) {
  int iy0 = y0 / 2, iy1 = y1 / 2; float cx = INK_W / 2.0f, cy = (iy0 + iy1) / 2.0f, maxR = INK_W * 0.75f;
  inkFade(175);
  uint32_t now = msNow();
  if ((sn.beat > 0.95f || (sn.level > 0.08f && now - ringAt > 700)) && now - ringAt > 180) {
    for (int i = 0; i < 16; i++) if (rings[i] <= 0) { rings[i] = 3; ringV[i] = 120 + sn.bass * 135; break; }
    ringAt = now;
  }
  float rot = T() * 0.4f;
  for (int i = 0; i < 16; i++) {
    if (rings[i] <= 0) continue;
    float r = rings[i]; int n = 64; float px = 0, py = 0;
    for (int k = 0; k <= n; k++) {
      float a = rot + k * 6.2831853f / n, rr = r * (1 + bandAt((k % (n / 2)) / (float)(n / 2)) * 0.18f);
      float x = cx + cosf(a) * rr, y = cy + sinf(a) * rr;
      if (k && y >= iy0 && y < iy1 && py >= iy0 && py < iy1) inkLine(px, py, x, y, (int)ringV[i] / 2);
      px = x; py = y;
    }
    rings[i] *= 1.045f + sn.level * 0.05f;
    if (rings[i] > maxR) rings[i] = 0;
  }
  for (int s = 0; s < 6; s++) {                         // the spokes, turning slowly
    float a = -rot * 0.5f + s * 1.0472f;
    inkLine(cx + cosf(a) * 6, cy + sinf(a) * 6, cx + cosf(a) * maxR * 0.6f, clampf(cy + sinf(a) * maxR * 0.6f, iy0, iy1 - 1), 14);
  }
  inkBlob(cx, cy, 6 + sn.bass * 10, 120);
  inkShow(palette(th), y0, y1);
}
// 9 HORIZON: a sun going down behind mountains made of the spectrum, a grid flying under you
static float hist[24][32]; static int histN = 0; static uint32_t histAt = 0;
static void vHorizon(int y0, int y1, int th) {
  int H = y1 - y0, hz = y0 + H * 56 / 100;
  for (int y = y0; y < hz; y++) hline(0, y, SCR_W, mThemeCol(th, 10 + (y - y0) * 70 / (hz - y0)));        // the sky
  fillRect(0, hz, SCR_W, y1 - hz, mThemeCol(th, 8));                                                     // the ground
  // the sun: stripes cut out of its lower half
  float sr = H * 0.26f + sn.bass * 8, scx = SCR_W / 2.0f, scy = hz - sr * 0.35f;
  clipSet(0, y0, SCR_W, hz - y0);
  for (int y = (int)(scy - sr); y < (int)(scy + sr); y++) {
    float dy = y + 0.5f - scy; float w = sqrtf(fmaxf(0, sr * sr - dy * dy));
    float rel = (y - (scy - sr)) / (2 * sr);
    if (rel > 0.5f && fmodf(y - scy, 9.0f) < 2 + (rel - 0.5f) * 8) continue;
    hline((int)(scx - w), y, (int)(w * 2), mThemeCol(th, 255 - (int)(rel * 120)));
  }
  // mountains: the spectrum, mirrored, now and a few frames back behind it
  uint32_t now = msNow();
  if (now - histAt > 120) { histAt = now; memmove(hist[1], hist[0], sizeof(float) * 32 * 23); memcpy(hist[0], sn.band, sizeof(float) * 32); if (histN < 24) histN++; }
  for (int layer = 2; layer >= 0; layer--) {
    float* b = hist[layer * 4 < histN ? layer * 4 : 0];
    uint16_t c = mThemeCol(th, 25 + layer * 10);
    for (int x = 0; x < SCR_W; x += 2) {
      float u = fabsf(x - SCR_W / 2.0f) / (SCR_W / 2.0f); int bi = (int)(u * 31);
      int h = (int)(b[bi] * H * (0.42f - layer * 0.08f) * (0.5f + u * 0.7f)) + 2;
      fillRect(x, hz - h, 2, h, c);
    }
  }
  clipReset();
  // the grid: lines to the vanishing point, and rows coming closer
  clipSet(0, hz, SCR_W, y1 - hz);
  uint16_t gc = mThemeCol(th, 170);
  for (int k = -10; k <= 10; k++) mLineAA(SCR_W / 2.0f + k * 14, hz, SCR_W / 2.0f + k * 90, y1, gc, 20);
  float sp = fmodf(T() * (0.6f + sn.level * 2.5f), 1.0f);
  for (int r = 0; r < 9; r++) {
    float z = (r + 1 - sp) / 9.0f; if (z <= 0) continue;
    int y = hz + (int)((y1 - hz) * (z * z));
    hline(0, y, SCR_W, mDim(gc, (int)(60 + z * 196)));
  }
  clipReset();
  hline(0, hz, SCR_W, mThemeCol(th, 230));
}
// 10 PLASMA (ink): a moving colour field; the bass pushes it, the highs make it fine
static uint8_t* distT = nullptr; static int8_t SIN[256];
static void vPlasma(int y0, int y1, int th, float dim = 1, float speed = 1) {
  if (!distT) {
    distT = (uint8_t*)psram(INK_W * INK_H); if (!distT) return;
    for (int y = 0; y < INK_H; y++) for (int x = 0; x < INK_W; x++) distT[y * INK_W + x] = (uint8_t)(sqrtf((x - 120.0f) * (x - 120.0f) + (y - 120.0f) * (y - 120.0f)) * 1.6f);
    for (int i = 0; i < 256; i++) SIN[i] = (int8_t)(sinf(i * 6.2831853f / 256) * 127);
  }
  static float ph1 = 0, ph2 = 0, ph3 = 0;
  ph1 += (0.02f + sn.bass * 0.06f) * speed; ph2 += (0.013f + sn.mid * 0.04f) * speed; ph3 += 0.03f * speed;
  int a1 = (int)(ph1 * 40), a2 = (int)(ph2 * 40), a3 = (int)(ph3 * 40);
  int f = 2 + (int)(sn.high * 3);
  float g = dim * (0.45f + sn.level * 0.75f + sn.beat * 0.2f);
  int gain = (int)(g * 256);
  for (int y = y0 / 2; y < y1 / 2; y++) {
    uint8_t* row = ink + y * INK_W; const uint8_t* dr = distT + y * INK_W;
    int sy = SIN[(uint8_t)(y * 2 + a2)];
    for (int x = 0; x < INK_W; x++) {
      int v = SIN[(uint8_t)(x * f + a1)] + sy + SIN[(uint8_t)((x + y) + a3)] + SIN[(uint8_t)(dr[x] - a1 * 2)];
      v = (v + 508) * gain >> 11;                      // 0 .. about 255
      row[x] = v > 255 ? 255 : v;
    }
  }
  inkShow(palette(th), y0, y1);
}
// 11 METERS: two analog VU meters, left and right
static void meter(int x, int y, int w, int h, float v, float pk, const char* lab, int th) {
  mRound(x, y, w, h, 14, rgb(0xe9dfc7));                // the face
  mRoundLine(x, y, w, h, 14, rgb(0x6b5e46));
  float cx = x + w / 2.0f, cy = y + h * 0.92f, R = h * 0.72f;
  const float A0 = -2.3f, A1 = -0.84f;                 // the arc, left to right
  for (int i = 0; i <= 20; i++) {                       // the scale: -20 .. +3 dB, red from 0
    float u = i / 20.0f, a = A0 + (A1 - A0) * u; bool red = u > 0.78f;
    float r1 = R * (i % 5 ? 0.92f : 0.86f);
    mThick(cx + cosf(a) * r1, cy + sinf(a) * r1, cx + cosf(a) * R, cy + sinf(a) * R, i % 5 ? 1.5f : 2.5f, red ? rgb(0xc0392b) : rgb(0x2b2620));
  }
  for (int i = 0; i < 30; i++) { float u = 0.78f + i * 0.22f / 30, a = A0 + (A1 - A0) * u; mDisc(cx + cosf(a) * R * 1.02f, cy + sinf(a) * R * 1.02f, 1.6f, rgb(0xc0392b)); }
  mText("VU", (int)cx, y + h / 2 - 6, rgb(0x2b2620), MF_SEMI, 1);
  mText(lab, x + 16, y + 10, rgb(0x6b5e46), MF_SMALL, 0);
  float u = clampf(v * 1.02f, 0, 1), a = A0 + (A1 - A0) * u;
  mThick(cx, cy, cx + cosf(a) * R * 0.98f, cy + sinf(a) * R * 0.98f, 2.2f, rgb(0x141210));
  mDisc(cx, cy, 7, rgb(0x2b2620));
  bool hot = pk > 0.9f;                                  // the peak lamp
  mDisc(x + w - 22, y + 18, 6, hot ? rgb(0xff3b2f) : rgb(0x5a1a14));
  (void)th;
}
static void vMeters(int y0, int y1, int th) {
  fillRect(0, y0, SCR_W, y1 - y0, M_BG);
  int H = y1 - y0, h = H - 40 < 170 ? H - 40 : 170, w = 196, y = y0 + (H - h) / 2;
  meter(240 - w - 6, y, w, h, sn.vuL, sn.pkL, "L", th);
  meter(246, y, w, h, sn.vuR, sn.pkR, "R", th);
}

void visDraw(int i, int y0, int y1, int th) {
  i = ((i % N_VIS) + N_VIS) % N_VIS;
  if (!inkReady()) { fillRect(0, y0, SCR_W, y1 - y0, M_BG); return; }
  if (i != lastVis || y0 != lastY0 || y1 != lastY1) { inkClear(); lastVis = i; lastY0 = y0; lastY1 = y1; }
  switch (i) {
    case 0: vSpectrum(y0, y1, th); break;
    case 1: vMirror(y0, y1, th); break;
    case 2: vHalo(y0, y1, th); break;
    case 3: vScope(y0, y1, th); break;
    case 4: vOrbit(y0, y1, th); break;
    case 5: vWaterfall(y0, y1, th); break;
    case 6: vSparks(y0, y1, th); break;
    case 7: vWarp(y0, y1, th); break;
    case 8: vTunnel(y0, y1, th); break;
    case 9: vHorizon(y0, y1, th); break;
    case 10: vPlasma(y0, y1, th); break;
    default: vMeters(y0, y1, th); break;
  }
}

// ------------------------------------------------------------------ screensavers (the whole screen; slow; nothing stays in one place)
static const char* const SAVER_NAMES[] = {"Clock", "Stars", "Lava", "Drift", "Aurora"};
static const int N_SAVER = 5;
int saverCount() { return N_SAVER; }
const char* saverName(int i) { return SAVER_NAMES[((i % N_SAVER) + N_SAVER) % N_SAVER]; }
static int lastSaver = -1;
void saverReset() { lastSaver = -1; inkClear(); }
static void nowLine(int cx, int y, const char* title, const char* artist, uint16_t c, int alpha) {
  if (!title || !title[0]) return;
  char t[160]; snprintf(t, sizeof(t), "%s%s%s", title, artist && artist[0] ? "  ·  " : "", artist ? artist : "");
  mFit(t, MF_BODY, 360);
  int w = mWidth(t, MF_BODY);
  iconEq(cx - w / 2 - 18, y + 12, 14, c, msNow(), sn.playing);
  mText(t, cx - w / 2 + 2, y, c, MF_BODY, 0, alpha);
}
static void sClock(const char* title, const char* artist, uint32_t ms, int th) {
  gfxClearTo(M_BG);
  struct tm t; char hm[8] = "--:--", d[40] = "";
  if (sysLocalTime(t)) {
    snprintf(hm, sizeof(hm), "%02d:%02d", t.tm_hour, t.tm_min);
    static const char* WD[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
    static const char* MO[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
    snprintf(d, sizeof(d), "%s %d %s", WD[t.tm_wday], t.tm_mday, MO[t.tm_mon]);
  }
  float s = ms / 1000.0f;                                 // it wanders a little (the screen keeps no ghost of it)
  int cx = 240 + (int)(sinf(s / 53) * 34), cy = 196 + (int)(cosf(s / 41) * 40);
  uint16_t c = mThemeCol(th, 215);
  mText(hm, cx, cy - mAsc(MF_CLOCK) / 2 - 10, c, MF_CLOCK, 1);
  mText(d, cx, cy + 62, M_DIM, MF_SEMI, 1);
  nowLine(cx, cy + 100, title, artist, mThemeCol(th, 160), 26);
}
static void sStars(const char* title, const char* artist, uint32_t ms, int th) {
  vWarp(0, SCR_H, th, 0.25f);
  float s = ms / 1000.0f; int y = 380 + (int)(sinf(s / 37) * 30);
  int a = (int)(20 + 12 * sinf(s / 6));
  nowLine(240 + (int)(sinf(s / 29) * 20), y, title, artist, M_FG, a);
}
static void sLava(const char* title, const char* artist, uint32_t ms, int th) {
  vPlasma(0, SCR_H, th, 0.8f, 0.35f);
  float s = ms / 1000.0f;
  nowLine(240 + (int)(sinf(s / 31) * 30), 210 + (int)(cosf(s / 23) * 120), title, artist, M_FG, 24);
}
static float dX = 90, dY = 120, dvx = 0.9f, dvy = 0.7f;
static void sDrift(const char* title, const char* artist, uint32_t ms, int th) {
  gfxClearTo(M_BG);
  const int W = 300, H = 150;
  dX += dvx; dY += dvy;
  if (dX < 30 || dX > SCR_W - 30 - W) { dvx = -dvx; dX += dvx * 2; }
  if (dY < 30 || dY > SCR_H - 30 - H) { dvy = -dvy; dY += dvy * 2; }
  int x = (int)dX, y = (int)dY;
  mRound(x, y, W, H, 20, M_CARD);
  for (int i = 0; i < 24; i++) {                         // a little spectrum inside
    int bh = 4 + (int)(bandAt(i / 23.0f) * 54);
    mRound(x + 22 + i * 11, y + H - 22 - bh, 7, bh, 3, mThemeCol(th, 120 + i * 5));
  }
  char t[96]; snprintf(t, sizeof(t), "%s", title && title[0] ? title : "MUSIC-CUBE"); mFit(t, MF_SEMI, W - 40);
  mText(t, x + 20, y + 16, M_FG, MF_SEMI);
  char a[96]; snprintf(a, sizeof(a), "%s", artist ? artist : ""); mFit(a, MF_SMALL, W - 40);
  mText(a, x + 20, y + 46, M_DIM, MF_SMALL);
  (void)ms;
}
static void sAurora(const char* title, const char* artist, uint32_t ms, int th) {
  float t = ms / 1000.0f;
  inkFade(228);
  for (int layer = 0; layer < 2; layer++)                // two curtains of light, hanging in rays, moving slowly
    for (int x = 0; x < INK_W; x++) {
      float u = x / (float)INK_W, ph = t * (0.22f + layer * 0.09f);
      float top = 34 + layer * 46 + 20 * sinf(u * 4.1f + ph + layer) + 9 * sinf(u * 13.7f - ph * 1.9f);
      float len = 56 + 26 * sinf(u * 2.3f - ph * 0.8f + layer * 2) + sn.level * 30;
      float band = 0.5f + 0.5f * sinf(u * 5.9f + ph * 1.4f + layer * 1.7f);
      float ray = 0.55f + 0.45f * sinf(u * 71.0f + t * 0.9f + layer * 3) * sinf(u * 23.0f - t * 0.6f);
      float b = band * band * ray * (0.6f + sn.level * 0.7f) * (layer ? 0.7f : 1.0f);
      if (b < 0.03f) continue;
      for (int k = 0; k < (int)len; k += 1) {
        int y = (int)top + k; if (y < 0 || y >= INK_H) continue;
        float f = k / len, v = b * (f < 0.12f ? f / 0.12f : (1 - f) * (1 - f) / 0.77f) * 28;
        inkAdd(x, y, (int)v);
      }
    }
  inkShow(palette(th));
  nowLine(240 + (int)(sinf(t / 33) * 24), 400 + (int)(cosf(t / 27) * 16), title, artist, M_FG, 22);
}
int saverTheme(int i) { static const int T[] = {-1, TH_ICE, TH_SUNSET, -1, TH_AURORA}; return T[((i % N_SAVER) + N_SAVER) % N_SAVER]; }
void saverDraw(int i, const char* title, const char* artist, uint32_t ms, int th) {
  i = ((i % N_SAVER) + N_SAVER) % N_SAVER;
  if (!inkReady()) { gfxClearTo(M_BG); return; }
  if (i != lastSaver) { inkClear(); lastSaver = i; lastVis = -1; }
  switch (i) {
    case 0: sClock(title, artist, ms, th); break;
    case 1: sStars(title, artist, ms, th); break;
    case 2: sLava(title, artist, ms, th); break;
    case 3: sDrift(title, artist, ms, th); break;
    default: sAurora(title, artist, ms, th); break;
  }
}
