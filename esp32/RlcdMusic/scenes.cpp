#include "scenes.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "font.h"
#include "gfx.h"
#include "parts.h"
#include "battery.h"
#ifdef ARDUINO
#include <esp_heap_caps.h>
static void* bigAlloc(size_t n) {
  void* p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM);
  return p ? p : malloc(n);
}
#else
static void* bigAlloc(size_t n) { return malloc(n); }
#endif

using namespace gfx;

static const char* const NAMES[SC_COUNT] = {"NOW PLAYING", "WORD ART", "WATER", "LEAVES", "SWARM", "FIREWORKS", "EQUALIZER",
                                            "PULSAR", "SYNTHWAVE", "TUNNEL", "GLOBE", "CASSETTE", "VINYL", "FIRE", "RADAR",
                                            "LIFE", "SPIROGRAPH", "KALEIDOSCOPE", "HOURGLASS", "CODE RAIN", "HYPERSPACE",
                                            "HYPERCUBE", "PLINKO", "SCOPE"};
const char* sceneName(int s) { return (s >= 0 && s < SC_COUNT) ? NAMES[s] : "?"; }

static const float PI_F = 3.14159265f;
static uint32_t rng = 0x2545F491u;
static uint32_t rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static float rndf() { return (rnd() & 0xFFFFFF) / 16777216.0f; }
static float rr(float a, float b) { return a + (b - a) * rndf(); }
static inline float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
static inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

static float SINT[1024];
static bool sinReady = false;
static inline float fsin(float x) { return SINT[(int)(x * (1024.0f / (2 * PI_F))) & 1023]; }

float trackProgress(const Track& tr, float t) {
  if (tr.duration > 1) return clamp01(tr.elapsed / tr.duration);
  return fmodf(t, 240.0f) / 240.0f;
}

static float bandAt(const AudioFrame& a, float p) {
  float x = clamp01(p) * (AudioFrame::BANDS - 1);
  int i = (int)x;
  if (i >= AudioFrame::BANDS - 1) return a.band[AudioFrame::BANDS - 1];
  float f = x - i;
  return a.band[i] + (a.band[i + 1] - a.band[i]) * f;
}

static Parts parts;

// ================================================================ the title (word art source)

static TextBitmap tbS, tbW;          // the title on one line / broken into two lines
static TextBitmap* T = &tbS;          // the one the word art uses right now
static char shown[160] = "";
static uint32_t thash = 1, songNo = 0;
static uint8_t *ltrS = nullptr, *ltrW = nullptr;               // column (and line) -> letter number (255 = none)
static float lb[TextBitmap::MAXL], lv[TextBitmap::MAXL];       // each letter's bounce (text px, + = up) and its speed

static const char* titleOf(const Track& tr) { return tr.title[0] ? tr.title : "RLCD MUSIC"; }

static void letterMap(const TextBitmap& t, uint8_t* L) {
  memset(L, 255, 2 * TextBitmap::MAXW);
  for (int i = 0; i < t.n; i++)
    for (int x = t.lx[i]; x < t.lx[i] + t.lw[i] && x < TextBitmap::MAXW; x++) L[t.ly[i] * TextBitmap::MAXW + x] = (uint8_t)i;
}

static void titleUpdate(const Track& tr) {
  const char* s = titleOf(tr);
  if (tbS.bits && !strcmp(s, shown)) return;
  strncpy(shown, s, sizeof shown - 1);
  shown[sizeof shown - 1] = 0;
  tbBuild(tbS, FONT_BIG, shown, false);
  tbBuild(tbW, FONT_BIG, shown, true);
  if (!ltrS) { ltrS = (uint8_t*)bigAlloc(2 * TextBitmap::MAXW); ltrW = (uint8_t*)bigAlloc(2 * TextBitmap::MAXW); }
  letterMap(tbS, ltrS);
  letterMap(tbW, ltrW);
  thash = 2166136261u;
  for (const char* p = shown; *p; p++) thash = (thash ^ (uint8_t)*p) * 16777619u;
  memset(lb, 0, sizeof lb);
  memset(lv, 0, sizeof lv);
  songNo++;
}

// one line or two, whichever comes out bigger in maxW x maxH; returns the scale
static float pickText(float maxW, float maxH, float maxScale) {
  float s1 = tbFit(tbS, maxW, maxH, maxScale);
  float s2 = tbW.lines == 2 ? tbFit(tbW, maxW, maxH, maxScale) : 0;
  T = s2 > s1 * 1.12f ? &tbW : &tbS;
  return T == &tbW ? s2 : s1;
}

static void lettersStep(float dt) {
  for (int i = 0; i < tbS.n; i++) {
    lv[i] += (-150 * lb[i] - 8 * lv[i]) * dt;
    lb[i] += lv[i] * dt;
  }
}
static void letterKick(int i, float v) {
  if (i >= 0 && i < tbS.n) lv[i] += v;
}
static inline int letterAtUV(float u, float v) {
  int x = (int)u;
  if ((unsigned)x >= (unsigned)T->w) return -1;
  const uint8_t* L = T == &tbW ? ltrW : ltrS;
  int row = (T->lines == 2 && v >= T->lineH) ? 1 : 0;
  uint8_t k = L[row * TextBitmap::MAXW + x];
  return k == 255 ? -1 : k;
}
static inline float bumpAt(float u, float v) {
  int k = letterAtUV(u, v);
  return k < 0 ? 0 : lb[k];
}

// ================================================================ word art: the title mapped onto the screen

static uint8_t M[H * STRIDE];  // the word art's own 1-bit picture (same layout as gfx::fb)
static int mbx0, mby0, mbx1, mby1;
static inline void mSet(int x, int y) {
  M[y * STRIDE + (x >> 3)] |= 0x80 >> (x & 7);
  if (x < mbx0) mbx0 = x;
  if (x > mbx1) mbx1 = x;
  if (y < mby0) mby0 = y;
  if (y > mby1) mby1 = y;
}
static inline bool mGet(int x, int y) {
  if ((unsigned)x >= (unsigned)W || (unsigned)y >= (unsigned)H) return false;
  return M[y * STRIDE + (x >> 3)] & (0x80 >> (x & 7));
}
static void mClear() {
  memset(M, 0, sizeof M);
  mbx0 = W; mby0 = H; mbx1 = -1; mby1 = -1;
}

struct WA {
  float cx = 200, cy = 150, scale = 0.5f;
  float yaw = 0, pitch = 0, roll = 0;   // radians; pitch < 0 leans the top away
  float wave = 0, waveK = 0.03f, wavePh = 0;  // bend along a sine (text px)
  float arc = 0;                         // > 0: round a circle of this radius (screen px), bulging up
};
static WA lastWA;
static float Hm[9];  // screen -> text for lastWA (no arc)

static void waForward(const WA& w, float* F) {  // text (u, v, 1) -> screen (homogeneous)
  const float D = 700, f = 700;
  float cyw = cosf(w.yaw), syw = sinf(w.yaw), cp = cosf(w.pitch), sp = sinf(w.pitch), cr = cosf(w.roll), sr = sinf(w.roll);
  float r1[3] = {cr * cyw - sr * sp * syw, sr * cyw + cr * sp * syw, -cp * syw};
  float r2[3] = {-sr * cp, cr * cp, sp};
  float s = w.scale, hw = T->w * 0.5f, hh = T->h * 0.5f, U[3], V[3], T[3];
  for (int i = 0; i < 3; i++) { U[i] = s * r1[i]; V[i] = s * r2[i]; T[i] = -hw * U[i] - hh * V[i]; }
  T[2] += D;
  F[0] = f * U[0] + w.cx * U[2]; F[1] = f * V[0] + w.cx * V[2]; F[2] = f * T[0] + w.cx * T[2];
  F[3] = f * U[1] + w.cy * U[2]; F[4] = f * V[1] + w.cy * V[2]; F[5] = f * T[1] + w.cy * T[2];
  F[6] = U[2]; F[7] = V[2]; F[8] = T[2];
}

static void inv3(const float* m, float* o) {
  float a = m[0], b = m[1], c = m[2], d = m[3], e = m[4], f = m[5], g = m[6], h = m[7], i = m[8];
  float A = e * i - f * h, B = -(d * i - f * g), C = d * h - e * g;
  float det = a * A + b * B + c * C;
  if (fabsf(det) < 1e-12f) det = 1e-12f;
  float k = 1.0f / det;
  o[0] = A * k; o[1] = -(b * i - c * h) * k; o[2] = (b * f - c * e) * k;
  o[3] = B * k; o[4] = (a * i - c * g) * k;  o[5] = -(a * f - c * d) * k;
  o[6] = C * k; o[7] = -(a * h - b * g) * k; o[8] = (a * e - b * d) * k;
}

// screen -> text; false when outside the text plane
static bool waToText(float x, float y, float& u, float& v) {
  const WA& w = lastWA;
  if (w.arc > 0) {
    float dx = x - w.cx, dy = y - (w.cy + w.arc);
    float r = sqrtf(dx * dx + dy * dy), ang = atan2f(dx, -dy);
    u = T->w * 0.5f + ang * w.arc / w.scale;
    v = T->h * 0.5f + (w.arc - r) / w.scale;
  } else {
    float nw = Hm[6] * x + Hm[7] * y + Hm[8];
    if (nw <= 1e-6f) return false;
    u = (Hm[0] * x + Hm[1] * y + Hm[2]) / nw;
    v = (Hm[3] * x + Hm[4] * y + Hm[5]) / nw;
  }
  return u >= 0 && u < T->w;
}
static int waLetterAt(float x, float y) {
  float u, v;
  if (!waToText(x, y, u, v)) return -1;
  return letterAtUV(u, v);
}

static void waMask(const WA& w) {
  mClear();
  lastWA = w;
  if (T->w <= 0 || w.scale <= 0.01f) return;
  const float step = 1.0f / w.scale, tw = (float)T->w, th = (float)T->h;
  float maxBump = 0;
  for (int i = 0; i < T->n; i++) maxBump = fmaxf(maxBump, fabsf(lb[i]));
  const float margin = (fabsf(w.wave) + maxBump) * w.scale + 4;
  const float tap = w.scale < 0.45f ? step : 1.0f;  // smoothing only when the text is shrunk a lot
  int x0, y0, x1, y1;
  if (w.arc > 0) {
    const float R = w.arc, ccx = w.cx, ccy = w.cy + R;
    float half = tw * 0.5f * w.scale / R + 0.05f;
    if (half > PI_F) half = PI_F;
    float outer = R + th * 0.5f * w.scale + margin, inner = R - th * 0.5f * w.scale - margin;
    if (inner < 0) inner = 0;
    float sx = half < PI_F / 2 ? sinf(half) : 1.0f;
    x0 = (int)(ccx - outer * sx) - 1; x1 = (int)(ccx + outer * sx) + 1;
    y0 = (int)(ccy - outer) - 1;
    y1 = (int)(ccy - fminf(inner * cosf(half), outer * cosf(half))) + 1;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > W - 1) x1 = W - 1;
    if (y1 > H - 1) y1 = H - 1;
    for (int y = y0; y <= y1; y++) {
      float dy = y + 0.5f - ccy;
      for (int x = x0; x <= x1; x++) {
        float dx = x + 0.5f - ccx;
        float r = sqrtf(dx * dx + dy * dy);
        float u = tw * 0.5f + atan2f(dx, -dy) * R * step;
        if (u < 0 || u >= tw) continue;
        float v = th * 0.5f + (R - r) * step;
        if (w.wave != 0) v += w.wave * fsin(u * w.waveK + w.wavePh);
        v += bumpAt(u, v);
        if (v < 0 || v >= th) continue;
        if (tbCover(*T, u, v, tap) >= 0.5f) mSet(x, y);
      }
    }
    return;
  }
  float F[9];
  waForward(w, F);
  inv3(F, Hm);
  {  // make w > 0 in front of the camera
    float c = Hm[6] * w.cx + Hm[7] * w.cy + Hm[8];
    if (c < 0) for (int i = 0; i < 9; i++) Hm[i] = -Hm[i];
  }
  float minx = 1e9f, maxx = -1e9f, miny = 1e9f, maxy = -1e9f;
  const float cu[4] = {0, tw, 0, tw}, cv[4] = {0, 0, th, th};
  bool behind = false;
  for (int k = 0; k < 4; k++) {
    float X = F[0] * cu[k] + F[1] * cv[k] + F[2], Y = F[3] * cu[k] + F[4] * cv[k] + F[5], Z = F[6] * cu[k] + F[7] * cv[k] + F[8];
    if (Z < 20) { behind = true; break; }
    X /= Z; Y /= Z;
    minx = fminf(minx, X); maxx = fmaxf(maxx, X); miny = fminf(miny, Y); maxy = fmaxf(maxy, Y);
  }
  if (behind) { x0 = 0; y0 = 0; x1 = W - 1; y1 = H - 1; }
  else {
    x0 = (int)(minx - margin); x1 = (int)(maxx + margin); y0 = (int)(miny - margin); y1 = (int)(maxy + margin);
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > W - 1) x1 = W - 1;
    if (y1 > H - 1) y1 = H - 1;
  }
  for (int y = y0; y <= y1; y++) {
    const float fy = y + 0.5f;
    for (int xs = x0; xs <= x1; xs += 8) {
      int xe = xs + 8 <= x1 + 1 ? xs + 8 : x1 + 1;
      float ax = xs + 0.5f, bx = xe + 0.5f;
      float wa = Hm[6] * ax + Hm[7] * fy + Hm[8], wb = Hm[6] * bx + Hm[7] * fy + Hm[8];
      if (wa <= 1e-6f || wb <= 1e-6f) continue;
      float ua = (Hm[0] * ax + Hm[1] * fy + Hm[2]) / wa, va = (Hm[3] * ax + Hm[4] * fy + Hm[5]) / wa;
      float ub = (Hm[0] * bx + Hm[1] * fy + Hm[2]) / wb, vb = (Hm[3] * bx + Hm[4] * fy + Hm[5]) / wb;
      float du = (ub - ua) / (xe - xs), dvv = (vb - va) / (xe - xs);
      if ((ua < 0 && ub < 0) || (ua >= tw && ub >= tw)) continue;
      float u = ua, v0 = va;
      for (int x = xs; x < xe; x++, u += du, v0 += dvv) {
        if (u < 0 || u >= tw) continue;
        float v = v0;
        if (w.wave != 0) v += w.wave * fsin(u * w.waveK + w.wavePh);
        v += bumpAt(u, v);
        if (v < 0 || v >= th) continue;
        if (tbCover(*T, u, v, tap) >= 0.5f) mSet(x, y);
      }
    }
  }
}

template <class F>
static void forMask(F fn) {
  if (mbx1 < mbx0) return;
  for (int y = mby0; y <= mby1; y++) {
    const uint8_t* row = &M[y * STRIDE];
    for (int bx = mbx0 >> 3; bx <= (mbx1 >> 3); bx++) {
      uint8_t b = row[bx];
      if (!b) continue;
      for (int i = 0; i < 8; i++)
        if (b & (0x80 >> i)) fn(bx * 8 + i, y);
    }
  }
}

// ---- whole bytes at a time (8 pixels): the word art is composed with these, it is the busiest part of a frame

static const uint8_t ZERO_ROW[STRIDE] = {};
static inline const uint8_t* mRow(int y) { return (unsigned)y < (unsigned)H ? &M[y * STRIDE] : ZERO_ROW; }

// the 8 pixels of a dither pattern for brightness v on row y (the Bayer matrix repeats every 8 pixels)
static uint8_t patByte(int y, float v) {
  uint8_t b = 0;
  for (int i = 0; i < 8; i++)
    if (dith(i, y, v)) b |= 0x80 >> i;
  return b;
}

// dst = src moved right by s pixels (left if s < 0)
static void shiftRow(const uint8_t* src, uint8_t* dst, int s) {
  int q = s >= 0 ? s / 8 : -((-s + 7) / 8), r = s - q * 8;
  for (int j = 0; j < STRIDE; j++) {
    int a = j - q, b = a - 1;
    uint8_t A = (unsigned)a < (unsigned)STRIDE ? src[a] : 0, B = (unsigned)b < (unsigned)STRIDE ? src[b] : 0;
    dst[j] = r ? (uint8_t)((A >> r) | (B << (8 - r))) : A;
  }
}

enum { FACE_SOLID, FACE_GRADIENT, FACE_CHROME, FACE_HOLLOW, FACE_DOTS };
struct WAStyle {
  int depth = 6;              // extrusion layers
  float ex = 1, ey = 1;       // extrusion step per layer (px)
  float side = 0.45f;         // how light the sides are
  uint8_t face = FACE_GRADIENT;
  bool keyline = true;        // a dark ring round the letters
};

static void waDraw(const WAStyle& st) {
  if (mbx1 < mbx0) return;
  static uint8_t tmp[STRIDE];
  // extrusion, back to front
  for (int k = st.depth; k >= 1; k--) {
    const int ox = (int)lroundf(st.ex * k), oy = (int)lroundf(st.ey * k);
    const bool back = k == st.depth;
    const float v = st.side * (0.75f + 0.25f * (1 - (float)k / st.depth));
    for (int y = mby0; y <= mby1; y++) {
      int Y = y + oy;
      if ((unsigned)Y >= (unsigned)H) continue;
      shiftRow(&M[y * STRIDE], tmp, ox);
      const uint8_t pat = back ? 0xFF : patByte(Y, v);
      uint8_t* f = &fb[Y * STRIDE];
      for (int j = 0; j < STRIDE; j++)
        if (uint8_t d = tmp[j]) f[j] = (uint8_t)((f[j] & ~d) | (d & pat));
    }
  }
  // keyline: the ring just outside the letters goes dark
  if (st.keyline)
    for (int y = mby0 - 1; y <= mby1 + 1; y++) {
      if ((unsigned)y >= (unsigned)H) continue;
      const uint8_t *r = mRow(y), *u = mRow(y - 1), *d = mRow(y + 1);
      uint8_t* f = &fb[y * STRIDE];
      for (int j = 0; j < STRIDE; j++) {
        uint8_t l = (uint8_t)((r[j] >> 1) | (j ? r[j - 1] << 7 : 0));               // from the pixel on the left
        uint8_t rr2 = (uint8_t)((r[j] << 1) | (j < STRIDE - 1 ? r[j + 1] >> 7 : 0));  // from the pixel on the right
        uint8_t ring = (uint8_t)((l | rr2 | u[j] | d[j]) & ~r[j]);
        f[j] &= (uint8_t)~ring;
      }
    }
  // face and its edge
  const float span = (float)(mby1 - mby0 + 1);
  uint8_t face = st.face;
  if (span < 70 && (face == FACE_GRADIENT || face == FACE_DOTS)) face = FACE_SOLID;  // small letters stay crisp
  for (int y = mby0; y <= mby1; y++) {
    const float fr = (y - mby0) / span;
    uint8_t pat;
    switch (face) {
      case FACE_SOLID: pat = 0xFF; break;
      case FACE_GRADIENT: pat = patByte(y, 1.0f - 0.7f * fr); break;
      case FACE_CHROME: pat = fr < 0.47f ? patByte(y, 1.0f - fr * 0.9f) : (fr < 0.55f ? 0 : (((y - mby0) % 3) ? 0xFF : 0)); break;
      case FACE_HOLLOW: pat = 0; break;
      default: pat = patByte(y, 0.5f); break;
    }
    const uint8_t *r = mRow(y), *u = mRow(y - 1), *d = mRow(y + 1);
    uint8_t* f = &fb[y * STRIDE];
    for (int j = mbx0 >> 3; j <= (mbx1 >> 3); j++) {
      uint8_t m = r[j];
      if (!m) continue;
      uint8_t l = (uint8_t)((m >> 1) | (j ? r[j - 1] << 7 : 0x80));
      uint8_t rr2 = (uint8_t)((m << 1) | (j < STRIDE - 1 ? r[j + 1] >> 7 : 1));
      uint8_t inner = (uint8_t)(m & l & rr2 & u[j] & d[j]);
      uint8_t edge = (uint8_t)(m & ~inner);
      f[j] = (uint8_t)((f[j] & ~m) | (m & pat) | edge);
    }
  }
}

// sparks and drops that hit the word art nudge the letter they hit
static void hitsToLetters(float strength) {
  for (int i = 0; i < parts.nHits; i++) {
    int k = waLetterAt(parts.hitX[i], parts.hitY[i]);
    if (k >= 0) letterKick(k, -strength);
  }
}

// ================================================================ small shared pieces

static void progLine(float prog) {
  int w = (int)(prog * W);
  fill(0, H - 3, w, 3, true);
  for (int x = w; x < W; x += 4) px(x, H - 2, true);
}

static void timeText(char* out, int n, const Track& tr) {
  char a[12], b[12];
  fmtTime(a, sizeof a, tr.elapsed);
  if (tr.duration > 1) { fmtTime(b, sizeof b, tr.duration); snprintf(out, n, "%s / %s", a, b); }
  else snprintf(out, n, "%s", a);
}

static void dimRect(int x0, int y0, int w, int h, float keep) {  // thins out what is lit there
  for (int y = y0; y < y0 + h; y++)
    for (int x = x0; x < x0 + w; x++)
      if (get(x, y) && !dith(x, y, keep)) px(x, y, false);
}

static void glyphOutlined(const FtFont& f, uint32_t cp, float cx, float cy, float ang, float sc) {
  ftGlyphRot(f, cp, cx - 2, cy, ang, sc, false);
  ftGlyphRot(f, cp, cx + 2, cy, ang, sc, false);
  ftGlyphRot(f, cp, cx, cy - 2, ang, sc, false);
  ftGlyphRot(f, cp, cx, cy + 2, ang, sc, false);
  ftGlyphRot(f, cp, cx, cy, ang, sc, true);
}

// ================================================================ frame state

static float prog = 0;
static bool onBeat = false;
static uint32_t beatCount = 0;
static bool entered = false;

// ================================================================ 1 NOW PLAYING

static void scNow(const AudioFrame& a, const Track& tr, float t, float dt) {
  const char* st = tr.link == 2 ? (tr.playing ? "\x10 PLAYING" : "|| PAUSED") : (tr.link == 1 ? "PAIRING..." : "NO PHONE");
  textPx(8, 4, st);
  if (tr.app[0]) {
    char s[44];
    snprintf(s, sizeof s, "%.20s", tr.app);
    for (char* p = s; *p; p++) if ((uint8_t)*p >= 0x80) *p = '?';
    textPx(W - 3 - battery::width(2) - 8 - 8 * (int)strlen(s), 4, s);  // left of the battery
  }
  // title (two lines if that is bigger; a long one runs past)
  WA w;
  w.cy = 84;
  w.scale = pickText(368, 100, 0.72f);
  if (w.scale < 0.36f) {
    T = &tbS;
    w.scale = 0.4f;
    float total = tbS.w * w.scale, room = 384, travel = total - room;
    float ph = fmodf(t * 45.0f, travel + 180.0f);
    float shift = clampf(ph - 90.0f, 0, travel);
    w.cx = 8 + total * 0.5f - shift;
  }
  w.yaw = sinf(t * 0.7f) * 0.1f;
  w.scale *= 1 + a.beat * 0.03f;
  waMask(w);
  WAStyle s;
  s.depth = 5; s.face = FACE_GRADIENT;
  waDraw(s);
  solidMask(M);
  // artist, album
  if (tr.artist[0]) ftDrawFit(FONT_SMALL, 200, 138, 384, tr.artist, true, 0);
  else if (tr.link != 2) ftDrawFit(FONT_SMALL, 200, 138, 384, "Pair: iPhone Settings > Bluetooth", true, 0);
  if (tr.album[0]) { ftDrawFit(FONT_SMALL, 200, 170, 360, tr.album, true, 0); dimRect(0, 170, W, 36, 0.55f); }
  else if (tr.link != 2) { ftDrawFit(FONT_SMALL, 200, 170, 384, "> RLCD MUSIC > Pair", true, 0); dimRect(0, 170, W, 36, 0.55f); }
  // mini spectrum
  for (int i = 0; i < AudioFrame::BANDS; i++) {
    int h = (int)(a.band[i] * 36), x = 8 + i * 8;
    if (h < 1) h = 1;
    for (int y = 246 - h; y < 246; y++)
      for (int k = 0; k < 6; k++) px(x + k, y, y < 246 - h + 2 || dith(x + k, y, 0.4f));
  }
  // progress bar and times
  rect(16, 250, 368, 12, true);
  int pw = (int)(364 * prog);
  fill(18, 252, pw, 8, true);
  char tm[12];
  fmtTime(tm, sizeof tm, tr.elapsed);
  if (tr.link == 2) textPx(16, 266, tm);
  if (tr.link == 2 && tr.duration > 1) {
    char rem[14];
    fmtTime(tm, sizeof tm, tr.duration - tr.elapsed);
    snprintf(rem, sizeof rem, "-%s", tm);
    textPx(384 - 8 * (int)strlen(rem), 266, rem);
  }
  // sparks off the head of the bar
  if (tr.playing || tr.link != 2) {
    int n = onBeat ? 10 : (rndf() < 0.4f ? 1 : 0);
    for (int i = 0; i < n; i++) parts.add(PK_SPARK, 18 + pw, 249, rr(-50, 50), rr(-160, -40), rr(0.8f, 1.6f));
  }
  parts.step(dt, 380, 0);
  hitsToLetters(40);
  parts.draw();
}

// ================================================================ 2 WORD ART

static void scWordArt(const AudioFrame& a, float t, float dt) {
  int style = (int)((thash + beatCount / 16) % 4);
  // sunburst behind it
  float base = t * 0.12f;
  for (int i = 0; i < 20; i++) {
    float an = base + i * (2 * PI_F / 20);
    line(200, 150, 200 + (int)(cosf(an) * 520), 150 + (int)(sinf(an) * 520), true);
  }
  WA w;
  WAStyle s;
  switch (style) {
    case 0:  // turning, deep extrusion
      w.scale = pickText(330, 150, 0.95f);
      w.yaw = sinf(t * 0.6f) * 0.45f; w.pitch = sinf(t * 0.37f) * 0.22f; w.roll = sinf(t * 0.23f) * 0.05f;
      s.depth = 12; s.ex = -sinf(w.yaw) * 1.3f; s.ey = 0.8f; s.face = FACE_GRADIENT;
      break;
    case 1:  // waving flag
      w.scale = pickText(360, 118, 0.85f);
      w.wave = 16 + a.bass * 22; w.waveK = 0.022f; w.wavePh = t * 3.2f;
      s.depth = 7; s.ex = 1; s.ey = 1; s.face = FACE_CHROME;
      break;
    case 2:  // arch
      w.scale = pickText(350, 110, 0.8f);
      w.arc = 230; w.cy = 150;
      s.depth = 8; s.ex = 0; s.ey = 1; s.face = FACE_SOLID;
      break;
    default:  // leaning back into the distance
      w.scale = pickText(320, 130, 0.95f);
      w.pitch = -0.78f + sinf(t * 0.5f) * 0.1f; w.yaw = sinf(t * 0.3f) * 0.18f; w.cy = 160;
      s.depth = 6; s.ex = 0; s.ey = -1; s.face = FACE_DOTS;
      break;
  }
  w.scale *= 1 + a.beat * 0.06f;
  if (onBeat) for (int i = 0; i < tbS.n; i++) if ((i + beatCount) % 2 == 0) letterKick(i, 120 + a.bass * 200);
  waMask(w);
  waDraw(s);
  solidMask(M);
  if (onBeat) {
    int n = 6 + (int)(a.bass * 26);
    for (int i = 0; i < n; i++) parts.add(PK_SPARK, rr(0, W), -2, rr(-20, 20), rr(0, 80), 3.5f);
  }
  parts.step(dt, 330, sinf(t * 0.4f) * 30);
  hitsToLetters(70);
  parts.draw();
  progLine(prog);
}

// ================================================================ 3 WATER: the song fills the screen with water

static const int WC = 101;
static float wh[WC], wvel[WC];
static float surf[W];

static void scWater(const AudioFrame& a, const Track& tr, float t, float dt) {
  const float level = 254 - prog * 194;  // water line, low at the start, near the top at the end
  // the surface: a wave equation on 101 columns, 4 px apart
  for (int it = 0; it < 2; it++) {
    float h = dt * 0.5f;
    for (int i = 0; i < WC; i++) {
      float l = wh[i > 0 ? i - 1 : 0], r = wh[i < WC - 1 ? i + 1 : WC - 1];
      wvel[i] += ((l + r - 2 * wh[i]) * 380 - wh[i] * 5 - wvel[i] * 1.6f) * h;
    }
    for (int i = 0; i < WC; i++) wh[i] += wvel[i] * h;
  }
  const float amb = 2.0f + a.bass * 3.0f;
  for (int x = 0; x < W; x++) {
    float c = x / 4.0f;
    int i = (int)c;
    float f = c - i, hh = wh[i] + (wh[i < WC - 1 ? i + 1 : i] - wh[i]) * f;
    surf[x] = level - hh - amb * (sinf(x * 0.035f + t * 1.6f) * 0.7f + sinf(x * 0.083f - t * 2.4f) * 0.3f);
  }
  // the title floats on the water, tilted with the waves under it
  WA w;
  w.scale = pickText(330, 92, 0.72f);
  float hh = T->h * w.scale;
  w.cy = surf[200] - hh * 0.17f;
  if (w.cy < hh * 0.5f + 6) w.cy = hh * 0.5f + 6;
  w.roll = atanf((surf[270] - surf[130]) / 140.0f) * 0.9f;
  if (onBeat) {  // the title dips on the beat and pushes the water away
    for (int i = 40; i <= 60; i++) wvel[i] -= 12 + a.bass * 40;
    for (int i = 0; i < tbS.n; i++) letterKick(i, (i % 2 ? 60 : -40) * (0.5f + a.bass));
  }
  waMask(w);
  WAStyle s;
  s.depth = 4; s.face = FACE_GRADIENT;
  waDraw(s);
  solidMask(M);
  // rain on the beat, a drizzle with the treble, bubbles from the bottom
  if (onBeat) for (int i = 0; i < 3 + (int)(a.bass * 10); i++) parts.add(PK_DROP, rr(0, W), -4, 0, rr(120, 200), -1);
  if (rndf() < a.treble * 0.6f) parts.add(PK_DROP, rr(0, W), -4, 0, rr(120, 200), -1);
  if (rndf() < 0.12f + a.mid * 0.5f) {
    Particle* b = parts.add(PK_BUBBLE, rr(8, W - 8), H + 2, 0, -rr(25, 60), -1);
    if (b) b->tag = (uint16_t)(rnd() & 0xFF);
  }
  parts.step(dt, 420, 0);
  hitsToLetters(50);
  // what reaches the water
  for (int i = 0; i < parts.n; i++) {
    Particle& q = parts.p[i];
    int x = (int)clampf(q.x, 0, W - 1);
    if ((q.kind == PK_DROP || q.kind == PK_SPARK) && q.y >= surf[x]) {
      int c = x / 4;
      wvel[c] -= fminf(60, fabsf(q.vy) * 0.15f);
      if (q.kind == PK_DROP)
        for (int k = 0; k < 3; k++) parts.add(PK_SPARK, q.x, surf[x] - 2, rr(-50, 50), -rr(60, 140), rr(0.3f, 0.6f));
      q.life = 0.001f;
    } else if (q.kind == PK_BUBBLE && q.y <= surf[x] + 3) {
      wvel[x / 4] += 6;
      q.life = 0.001f;
    }
  }
  // the water: everything under the surface wobbles and gets a ripple texture (built a byte at a time)
  static uint8_t row[STRIDE];
  static float colC[W], colD[W];
  for (int x = 0; x < W; x++) { colC[x] = 0.07f * fsin(x * 0.06f + t * 1.3f); colD[x] = 0.25f / (H - surf[x] + 1.0f); }
  int top = (int)level - 30;
  if (top < 0) top = 0;
  for (int y = top; y < H; y++) {
    memcpy(row, &fb[y * STRIDE], STRIDE);
    const int off = (int)(sinf(y * 0.13f + t * 3.1f) * 2.2f);
    const float cy = fsin(y * 0.08f - t * 1.7f);
    const uint8_t* B = nullptr;
    uint8_t* f = &fb[y * STRIDE];
    for (int j = 0; j < STRIDE; j++) {
      uint8_t out = f[j];
      for (int i = 0; i < 8; i++) {
        const int x = j * 8 + i;
        if (y <= surf[x] + 1) continue;
        const int sx = x + off;
        const bool src = (unsigned)sx < (unsigned)W && (row[sx >> 3] & (0x80 >> (sx & 7)));
        const float v = src ? 0.8f : 0.1f + (y - surf[x]) * colD[x] + colC[x] * cy;
        const uint8_t m = 0x80 >> i;
        if (v * 64.0f > bayer(x, y) + 0.5f) out |= m; else out &= (uint8_t)~m;
      }
      f[j] = out;
    }
    (void)B;
  }
  for (int x = 0; x < W; x++) {
    int y = (int)surf[x];
    px(x, y, true); px(x, y + 1, true);
    if (x > 0 && fabsf(surf[x] - surf[x - 1]) > 1.2f) px(x, y - 1, true);  // foam on the steep bits
  }
  parts.draw();
  // a gauge on the right: one mark a minute
  if (tr.duration > 1) {
    for (int m = 0; m * 60 <= tr.duration; m++) {
      int y = (int)(254 - (m * 60 / tr.duration) * 194);
      fill(W - 8, y, 8, 1, true);
      char s2[16];
      snprintf(s2, sizeof s2, "%d:00", m);
      textSmall(W - 12 - 8 * (int)strlen(s2), y - 4, s2, true);
    }
  }
  char tm[32];
  timeText(tm, sizeof tm, tr);
  textSmall(4, (int)level - 14 > 2 ? (int)level - 14 : 2, tm, true);
}

// ================================================================ 4 LEAVES: a tree that drops its leaves over the song

struct Seg { int16_t x0, y0, x1, y1; uint8_t w; };
static const int MAXSEG = 1200, MAXLEAF = 230, MAXCAND = 1600;
static Seg* segs = nullptr;
static int nSegs = 0, nLeaves = 0, nCand = 0;
static int16_t leafX[MAXLEAF], leafY[MAXLEAF];
static int16_t *candX = nullptr, *candY = nullptr;
static float leafA[MAXLEAF];
static bool leafGone[MAXLEAF];
static uint32_t treeFor = 0;
static float lastLeafProg = 0;
static uint8_t* M2 = nullptr;  // H * STRIDE: what the falling leaves land on: the title, the ground, the leaves already down

static float groundY(int x) { return 278 + 5 * sinf(x * 0.021f) + 3 * sinf(x * 0.053f + 1.0f); }

static uint32_t trng;
static float trf() { trng ^= trng << 13; trng ^= trng >> 17; trng ^= trng << 5; return (trng & 0xFFFF) / 65536.0f; }

static void addCand(float x, float y) {
  if (nCand >= MAXCAND || y > 200 || x < 4 || x > W - 4) return;
  candX[nCand] = (int16_t)x; candY[nCand] = (int16_t)y; nCand++;
}

static void branch(float x, float y, float ang, float len, int depth) {
  float x1 = x + cosf(ang) * len, y1 = y + sinf(ang) * len;
  if (nSegs < MAXSEG) segs[nSegs++] = {(int16_t)x, (int16_t)y, (int16_t)x1, (int16_t)y1, (uint8_t)(depth > 0 ? depth : 1)};
  if (depth <= 2) addCand((x + x1) * 0.5f + trf() * 8 - 4, (y + y1) * 0.5f + trf() * 8 - 4);
  if (depth <= 0 || len < 5) {
    addCand(x1, y1);
    addCand(x1 + trf() * 10 - 5, y1 + trf() * 10 - 5);
    return;
  }
  int kids = 2 + (trf() < 0.35f);
  float spread = 0.42f + trf() * 0.2f;
  for (int k = 0; k < kids; k++) {
    float a = ang + (k - (kids - 1) * 0.5f) * spread + (trf() - 0.5f) * 0.25f;
    branch(x1, y1, a, len * (0.7f + trf() * 0.1f), depth - 1);
  }
}

static void treeBuild() {
  if (!segs) {
    segs = (Seg*)bigAlloc(MAXSEG * sizeof(Seg));
    candX = (int16_t*)bigAlloc(MAXCAND * 2 * sizeof(int16_t));
    candY = candX + MAXCAND;
    M2 = (uint8_t*)bigAlloc(H * STRIDE);
  }
  nSegs = 0; nLeaves = 0; nCand = 0;
  trng = thash | 1;
  float gx = 200 + (trf() - 0.5f) * 40;
  branch(gx, groundY((int)gx), -PI_F / 2 + (trf() - 0.5f) * 0.15f, 56 + trf() * 8, 6);
  // pick the leaves evenly from all the places they could grow; the order they are picked in is the order they fall
  for (int i = 0; i < nCand && nLeaves < MAXLEAF; i++) {
    int j = i + (int)(trf() * (nCand - i));
    int16_t tx = candX[i]; candX[i] = candX[j]; candX[j] = tx;
    int16_t ty = candY[i]; candY[i] = candY[j]; candY[j] = ty;
    leafX[nLeaves] = candX[i]; leafY[nLeaves] = candY[i]; leafA[nLeaves] = trf() * 6.28f; nLeaves++;
  }
  memset(leafGone, 0, sizeof leafGone);
  parts.clear(PK_LEAF);
}

static inline void m2Set(int x, int y) {
  if ((unsigned)x < (unsigned)W && (unsigned)y < (unsigned)H) M2[y * STRIDE + (x >> 3)] |= 0x80 >> (x & 7);
}

static void scLeaves(const AudioFrame& a, const Track& tr, float t, float dt) {
  if (treeFor != songNo || entered) { treeBuild(); treeFor = songNo; }
  if (prog < lastLeafProg - 0.03f) {  // went back in the song: the leaves grow back
    memset(leafGone, 0, sizeof leafGone);
    parts.clear(PK_LEAF);
  }
  lastLeafProg = prog;
  const float wind = sinf(t * 0.35f) * 22 + a.bass * 40 * (sinf(t * 0.9f) > 0 ? 1 : -1) + (onBeat ? rr(-30, 30) : 0);
  int attached = (int)lroundf((1 - prog) * nLeaves);
  for (int k = attached; k < nLeaves; k++)
    if (!leafGone[k]) {
      leafGone[k] = true;
      Particle* p = parts.add(PK_LEAF, leafX[k], leafY[k], rr(-10, 10), 0, -1);
      if (p) { p->tag = (uint16_t)k; p->a = leafA[k]; }
    }
  // tree (behind everything)
  for (int i = 0; i < nSegs; i++) {
    const Seg& s = segs[i];
    float dx = s.x1 - s.x0, dy = s.y1 - s.y0, l = sqrtf(dx * dx + dy * dy) + 0.01f;
    float nx = -dy / l, ny = dx / l;
    int wv = s.w >= 5 ? s.w + 1 : s.w;
    for (int o = -wv / 2; o <= wv / 2; o++)
      line(s.x0 + (int)lroundf(nx * o), s.y0 + (int)lroundf(ny * o), s.x1 + (int)lroundf(nx * o), s.y1 + (int)lroundf(ny * o), true);
  }
  for (int k = 0; k < nLeaves; k++)
    if (!leafGone[k]) {
      float sway = sinf(t * 1.7f + k) * (1 + fabsf(wind) * 0.05f);
      drawLeaf(leafX[k] + (int)sway, leafY[k], leafA[k] + sway * 0.2f);
    }
  // the title stands in front; the leaves land on it
  WA w;
  w.scale = pickText(360, 74, 0.6f);
  w.cy = 232 + sinf(t * 0.8f) * 2;
  w.roll = sinf(t * 0.5f) * 0.02f;
  waMask(w);
  WAStyle s;
  s.depth = 5; s.face = FACE_GRADIENT;
  waDraw(s);
  // ground
  for (int x = 0; x < W; x++) {
    int gy = (int)groundY(x);
    px(x, gy, true); px(x, gy + 1, true);
    for (int y = gy + 2; y < H; y++) px(x, y, dith(x, y, 0.3f));
  }
  // what the leaves can land on (not the tree, they start in it)
  memcpy(M2, M, H * STRIDE);
  for (int x = 0; x < W; x++) for (int y = (int)groundY(x); y < H; y++) m2Set(x, y);
  for (int i = 0; i < parts.n; i++)
    if (parts.p[i].kind == PK_LEAF && parts.p[i].rest)
      for (int dy = -1; dy <= 1; dy++) for (int dx = -3; dx <= 3; dx++) m2Set((int)parts.p[i].x + dx, (int)parts.p[i].y + dy);
  solidMask(M2, true);
  if (onBeat && rndf() < 0.5f) parts.add(PK_SPARK, rr(0, W), -2, rr(-10, 10), rr(0, 40), 2.5f);  // the odd seed
  parts.step(dt, 140, wind);
  parts.draw();
  char tm[32];
  timeText(tm, sizeof tm, tr);
  textSmall(4, 4, tm, true);
}

// ================================================================ 5 SWARM: the title assembles itself as the song plays

static const int SW_N = 1100;
static float *swx, *swy, *swvx, *swvy;
static int16_t *shx, *shy;
static int swN = 0;
static uint32_t swFor = 0;
static WA swWA;

static void swarmBuild() {
  if (!swx) {
    swx = (float*)bigAlloc(SW_N * 4 * sizeof(float));
    swy = swx + SW_N; swvx = swy + SW_N; swvy = swvx + SW_N;
    shx = (int16_t*)bigAlloc(SW_N * 2 * sizeof(int16_t));
    shy = shx + SW_N;
  }
  swWA = WA();
  swWA.scale = pickText(380, 150, 0.9f);
  waMask(swWA);
  int total = 0;
  forMask([&](int, int) { total++; });
  int stride = total / SW_N + 1, k = 0, n = 0;
  int old = swN;
  // columns left to right, so the homes are sorted by x
  for (int x = mbx0; x <= mbx1 && n < SW_N; x++)
    for (int y = mby0; y <= mby1 && n < SW_N; y++)
      if (mGet(x, y) && (k++ % stride) == 0) {
        shx[n] = (int16_t)x; shy[n] = (int16_t)y;
        if (n >= old) { swx[n] = rr(0, W); swy[n] = rr(0, H); swvx[n] = swvy[n] = 0; }
        n++;
      }
  swN = n;
}

static void scSwarm(const AudioFrame& a, const Track& tr, float t, float dt) {
  if (swFor != songNo || entered) { swarmBuild(); swFor = songNo; }
  const float edge = mbx0 + prog * (mbx1 - mbx0 + 2);
  // a faint ghost of the part still to come
  for (int y = mby0; y <= mby1; y++)
    for (int x = (int)edge; x <= mbx1; x++)
      if (mGet(x, y) && (!mGet(x - 1, y) || !mGet(x, y - 1) || !mGet(x + 1, y) || !mGet(x, y + 1)) && ((x + y) & 3) == 0)
        px(x, y, true);
  // the scan line
  for (int y = 0; y < H; y += 3) px((int)edge, y, true);
  float blast = onBeat ? 90 + a.bass * 260 : 0;
  for (int i = 0; i < swN; i++) {
    float ax, ay;
    if (shx[i] <= edge) {
      ax = (shx[i] - swx[i]) * 38 - swvx[i] * 7.5f;
      ay = (shy[i] - swy[i]) * 38 - swvy[i] * 7.5f;
    } else {  // not there yet: a flock that drifts ahead of the line
      ax = fsin(swy[i] * 0.031f + t * 0.9f) * 70 - swvx[i] * 1.2f + (edge + 70 - swx[i]) * 0.25f;
      ay = fsin(swx[i] * 0.027f - t * 0.7f + 1.3f) * 70 - swvy[i] * 1.2f + (150 - swy[i]) * 0.15f;
    }
    if (blast > 0) {
      float dx = swx[i] - 200, dy = swy[i] - 150, d = sqrtf(dx * dx + dy * dy) + 1;
      float k = blast * rr(0.4f, 1.0f) / d;
      swvx[i] += dx * k; swvy[i] += dy * k;
    }
    swvx[i] += ax * dt; swvy[i] += ay * dt;
    swx[i] += swvx[i] * dt; swy[i] += swvy[i] * dt;
    if (swx[i] < 0) { swx[i] = 0; swvx[i] = -swvx[i] * 0.5f; }
    if (swx[i] > W - 2) { swx[i] = W - 2; swvx[i] = -swvx[i] * 0.5f; }
    if (swy[i] < 0) { swy[i] = 0; swvy[i] = -swvy[i] * 0.5f; }
    if (swy[i] > H - 2) { swy[i] = H - 2; swvy[i] = -swvy[i] * 0.5f; }
    int x = (int)swx[i], y = (int)swy[i];
    if (shx[i] <= edge) fill(x, y, 2, 2, true);
    else px(x, y, true);
  }
  char tm[32];
  timeText(tm, sizeof tm, tr);
  int tx = (int)edge + 4;
  if (tx > W - 8 * (int)strlen(tm) - 2) tx = (int)edge - 4 - 8 * (int)strlen(tm);
  textSmall(tx, 4, tm, true);
  (void)a;
}

// ================================================================ 6 FIREWORKS: rockets burst into the title's letters

struct Rocket { float x, y, vx, vy; bool on; };
static Rocket rockets[6];
static int nextLetter = 0;

static void burstLetter(float x, float y) {
  if (tbS.n <= 0) return;
  int k = -1;
  for (int tries = 0; tries < tbS.n; tries++) {
    int c = (nextLetter++) % tbS.n;
    if (tbS.lcp[c] != ' ' && tbS.lw[c] > 8) { k = c; break; }
  }
  if (k < 0) return;
  int pts = 0;
  for (int v = 4; v < tbS.h; v += 4)
    for (int u = tbS.lx[k]; u < tbS.lx[k] + tbS.lw[k]; u += 4)
      if (tbS.get(u, v)) pts++;
  int stride = pts / 190 + 1, c = 0;
  float cu = tbS.lx[k] + tbS.lw[k] * 0.5f, cv = tbS.base * 0.62f;
  for (int v = 4; v < tbS.h; v += 4)
    for (int u = tbS.lx[k]; u < tbS.lx[k] + tbS.lw[k]; u += 4)
      if (tbS.get(u, v) && (c++ % stride) == 0)
        parts.add(PK_DOT, x, y, (u - cu) * 3.0f + rr(-2, 2), (v - cv) * 3.0f + rr(-2, 2), rr(2.6f, 3.0f));
  for (int i = 0; i < 20; i++) {  // and a ring round it
    float an = i * (2 * PI_F / 20);
    parts.add(PK_DOT, x, y, cosf(an) * 260, sinf(an) * 260, rr(1.6f, 2.0f));
  }
}

static void scFireworks(const AudioFrame& a, const Track& tr, float t, float dt) {
  // stars
  uint32_t s = 1234567;
  for (int i = 0; i < 60; i++) {
    s = s * 1664525u + 1013904223u;
    int x = (s >> 8) % W, y = (s >> 18) % 180;
    if (fsin(t * 2 + i) > -0.3f) px(x, y, true);
  }
  WA w;
  w.scale = pickText(360, 78, 0.68f);
  w.cy = 232;
  w.pitch = -0.25f;
  waMask(w);
  WAStyle st;
  st.depth = 6; st.face = FACE_GRADIENT;
  waDraw(st);
  solidMask(M);
  // the fuse burns along the bottom with the song
  int fx = 6 + (int)(prog * 388);
  for (int x = fx; x < 394; x++) { px(x, 291, (x & 3) != 0); px(x, 292, (x & 3) != 2); }
  for (int x = 6; x < fx; x += 7) px(x, 292, true);
  if (tr.playing || tr.link != 2) {
    for (int i = 0; i < 2; i++) parts.add(PK_SPARK, fx, 289, rr(-40, 40), rr(-90, -30), rr(0.2f, 0.5f));
  }
  // rockets
  if (onBeat)
    for (Rocket& r : rockets)
      if (!r.on) {
        r = {rr(50, 350), (float)H - 10, rr(-25, 25), -rr(250, 320), true};
        break;
      }
  for (Rocket& r : rockets) {
    if (!r.on) continue;
    r.vy += 160 * dt;
    r.x += r.vx * dt; r.y += r.vy * dt;
    parts.add(PK_SPARK, r.x, r.y + 4, rr(-8, 8), rr(10, 40), 0.12f);
    fill((int)r.x, (int)r.y, 2, 4, true);
    if (r.vy > -35) { r.on = false; burstLetter(r.x, r.y); }
  }
  // burst dots slow down and hold the letter's shape, then fall as sparks onto the title
  const float drag = expf(-2.4f * dt);
  for (int i = 0; i < parts.n; i++) {
    Particle& q = parts.p[i];
    if (q.kind != PK_DOT) continue;
    q.vx *= drag; q.vy *= drag; q.vy += 6 * dt;
    if (q.life < 1.3f) { q.kind = PK_SPARK; q.vx *= 0.3f; q.vy = rr(0, 20); }
  }
  parts.step(dt, 120, sinf(t * 0.2f) * 10);
  hitsToLetters(60);
  parts.draw();
  (void)a;
}

// ================================================================ 7 EQUALIZER: the letters ride on the bars

static const int EQ_N = 40;
static float eqH[EQ_N], eqPk[EQ_N], eqPv[EQ_N], eqPrev[EQ_N];
static float lY[TextBitmap::MAXL], lVY[TextBitmap::MAXL];
static uint32_t eqFor = 0;

static void scEq(const AudioFrame& a, const Track& tr, float t, float dt) {
  const int floorY = 282;
  for (int i = 0; i < EQ_N; i++) {
    float v = bandAt(a, i / (float)(EQ_N - 1)) * 165;
    eqPrev[i] = eqH[i];
    eqH[i] += (v - eqH[i]) * fminf(1, dt * (v > eqH[i] ? 30 : 8));
    if (eqH[i] > eqPk[i]) { eqPk[i] = eqH[i]; eqPv[i] = 0; }
    else { eqPv[i] += 260 * dt; eqPk[i] -= eqPv[i] * dt; }
    int x = i * 10 + 1, top = floorY - (int)eqH[i];
    for (int y = top; y < floorY; y++)
      for (int k = 0; k < 8; k++) px(x + k, y, y < top + 2 || k == 0 || k == 7 || dith(x + k, y, 0.3f));
    fill(x, floorY - (int)eqPk[i] - 4, 8, 2, true);
    if (onBeat && eqH[i] > 70 && rndf() < 0.5f)
      parts.add(PK_SPARK, x + 4, floorY - eqPk[i] - 8, rr(-40, 40), -rr(100, 200), 1.6f);
  }
  // letters
  if (eqFor != songNo || entered) {
    for (int k = 0; k < TextBitmap::MAXL; k++) { lY[k] = floorY; lVY[k] = 0; }
    eqFor = songNo;
  }
  float s = fminf(0.5f, 384.0f / (tbS.w + 1));
  float left = 200 - tbS.w * s * 0.5f;
  for (int k = 0; k < tbS.n; k++) {
    const FtGlyph* g = ftFind(FONT_BIG, tbS.lcp[k]);
    if (!g->w) continue;
    float gw = g->w * s, gh = g->h * s;
    float cx = left + (tbS.lx[k] + g->ox + g->w * 0.5f) * s;
    int b0 = (int)((cx - gw * 0.4f) / 10), b1 = (int)((cx + gw * 0.4f) / 10);
    float top = floorY, rise = 0;
    for (int b = b0; b <= b1; b++) {
      if (b < 0 || b >= EQ_N) continue;
      float tp = floorY - eqH[b] - 3;
      if (tp < top) { top = tp; rise = (eqH[b] - eqPrev[b]) / fmaxf(dt, 0.001f); }
    }
    lVY[k] += 900 * dt;
    lY[k] += lVY[k] * dt;
    if (lY[k] > top) {
      lY[k] = top;
      if (lVY[k] > 0) lVY[k] = -lVY[k] * 0.2f;
      if (rise > 0 && -rise < lVY[k]) lVY[k] = -fminf(rise * 0.5f, 190.0f);
    }
    float topMost = gh + 26;
    if (lY[k] < topMost) { lY[k] = topMost; if (lVY[k] < 0) lVY[k] = 0; }
    float tilt = clampf(lVY[k] * 0.0012f, -0.3f, 0.3f) * ((k & 1) ? 1 : -1);
    glyphOutlined(FONT_BIG, tbS.lcp[k], cx, lY[k] - gh * 0.5f - 2, tilt, s);
  }
  fill(0, floorY + 2, W, 1, true);
  fill(0, floorY + 4, (int)(prog * W), 4, true);
  char tm[32];
  timeText(tm, sizeof tm, tr);
  textSmall(W - 4 - 8 * (int)strlen(tm), 289, tm, true);
  parts.step(dt, 380, 0);
  for (int i = 0; i < parts.nHits; i++) {  // a spark landing on a letter knocks it down a little
    for (int k = 0; k < tbS.n; k++) {
      float cx = left + (tbS.lx[k] + tbS.lw[k] * 0.5f) * s;
      if (fabsf(parts.hitX[i] - cx) < tbS.lw[k] * s * 0.5f && parts.hitY[i] < lY[k] && parts.hitY[i] > lY[k] - tbS.h * s) lVY[k] += 25;
    }
  }
  parts.draw();
  (void)t;
}

// ================================================================ 8 PULSAR: ridgelines with the title pressed up through them

static const int PL = 36, PC = 101;
static float (*pRows)[PC] = nullptr;
static int pHead = 0;
static float pAcc = 0;

static void scPulsar(const AudioFrame& a, float t, float dt) {
  if (!pRows) {
    pRows = (float(*)[PC])bigAlloc(sizeof(float) * PL * PC);
    memset(pRows, 0, sizeof(float) * PL * PC);
  }
  pAcc += dt;
  if (pAcc > 0.045f) {
    pAcc = 0;
    pHead = (pHead + 1) % PL;
    for (int c = 0; c < PC; c++) {
      float d = fabsf(c - 50) / 50.0f, env = expf(-d * d * 3.5f);
      pRows[pHead][c] = env * (0.12f + bandAt(a, d * 0.85f) * 0.88f) * rr(0.65f, 1.0f) + rndf() * 0.03f;
    }
  }
  static uint8_t* relief = nullptr;  // PL x W, how far the title lifts each line (0..255)
  static uint32_t reliefFor = 0;
  if (!relief) relief = (uint8_t*)bigAlloc(PL * W);
  if (reliefFor != songNo) {
    reliefFor = songNo;
    const float s = pickText(370, 150, 0.62f), tcy = 158;
    const TextBitmap& R = *T;
    for (int k = 0; k < PL; k++) {
      const float v = (44 + k * 6.9f - tcy) / s + R.h * 0.5f;
      for (int x = 0; x < W; x++) {
        float u = (x - 200) / s + R.w * 0.5f, rel = 0;
        if (u >= 0 && u < R.w && v >= 0 && v < R.h) rel = tbCover(R, u, v, 1.0f / s);
        relief[k * W + x] = (uint8_t)(rel * 255);
      }
    }
  }
  for (int k = 0; k < PL; k++) {
    const float* row = pRows[(pHead - (PL - 1 - k) + PL * 2) % PL];
    const float base = 44 + k * 6.9f;
    const uint8_t* rl = &relief[k * W];
    int py = 0;
    for (int x = 0; x < W; x++) {
      float c = x / 4.0f;
      int i = (int)c;
      float f = c - i, r = row[i] + (row[i < PC - 1 ? i + 1 : i] - row[i]) * f;
      float rel = rl[x] * (1.0f / 255);
      int y = (int)(base - r * 58 - rel * 17 * (1 + a.beat * 0.4f));
      const uint8_t bit = 0x80 >> (x & 7);
      for (int yy = y + 1 < 0 ? 0 : y + 1, ye = (int)base + 3 < H ? (int)base + 3 : H - 1; yy <= ye; yy++) fb[yy * STRIDE + (x >> 3)] &= (uint8_t)~bit;
      int y0 = x > 0 ? (py < y ? py : y) : y, y1 = x > 0 ? (py > y ? py : y) : y;
      for (int yy = y0 < 0 ? 0 : y0; yy <= y1 && yy < H; yy++) fb[yy * STRIDE + (x >> 3)] |= bit;
      if (rel > 0.5f) px(x, y + 1, true);
      py = y;
    }
  }
  progLine(prog);
  (void)t;
}

// ================================================================ 9 SYNTHWAVE: the sun sets as the song goes

static void scSynth(const AudioFrame& a, const Track& tr, float t, float dt) {
  static float scroll = 0;
  scroll += dt * (0.8f + a.bass * 1.6f + a.beat * 1.5f);
  const int hz = 168;
  uint32_t s = 99991;
  for (int i = 0; i < 50; i++) {
    s = s * 1664525u + 1013904223u;
    int x = (s >> 8) % W, y = (s >> 18) % (hz - 10);
    if (fsin(t * 1.5f + i * 1.7f) > 0) px(x, y, true);
  }
  // sun, sinking with the song
  const float R = 72, scy = hz - 34 + prog * 112;
  for (int y = (int)(scy - R); y < hz && y <= scy + R; y++) {
    if (y < 0) continue;
    float dy = y - scy, hw = sqrtf(fmaxf(0, R * R - dy * dy));
    float below = (y - (scy - 12)) / R;
    if (below > 0) {
      float gap = below * 7;
      if (fmodf(y + scroll * 10, 11.0f) < gap) continue;
    }
    float g = 0.95f - (y - (scy - R)) / (2 * R) * 0.45f;
    for (int x = (int)(200 - hw); x <= (int)(200 + hw); x++) px(x, y, dith(x, y, g));
  }
  // mountains from the spectrum
  for (int x = 0; x < W; x++) {
    float d = x < 200 ? (200 - x) / 200.0f : (x - 200) / 200.0f;
    if (d < 0.35f) continue;
    float m = (d - 0.35f) / 0.65f;
    float h = m * (22 + bandAt(a, 0.15f + 0.7f * fabsf(fsin(x * 0.013f))) * 46) * (0.7f + 0.3f * fsin(x * 0.07f));
    int y = hz - (int)h;
    for (int yy = y + 1; yy < hz; yy++) px(x, yy, false);
    px(x, y, true);
  }
  // title on the horizon, chrome
  WA w;
  w.scale = pickText(380, 88, 0.72f);
  float hh = T->h * w.scale;
  w.cy = hz - 6 - hh * 0.5f + 0.0f;
  w.pitch = 0.12f;
  if (onBeat) for (int i = 0; i < tbS.n; i++) letterKick(i, 80 + 160 * a.bass * ((i * 7 + beatCount) % 3 == 0));
  waMask(w);
  WAStyle st;
  st.depth = 6; st.ex = 0; st.ey = 1; st.face = FACE_CHROME;
  waDraw(st);
  solidMask(M);
  // its reflection in the floor
  for (int y = hz + 1; y < hz + 90 && y < H; y++) {
    int sy = 2 * hz - y + (int)(fsin(y * 0.35f + t * 5) * 1.5f);
    float fade = 0.45f * (1 - (y - hz) / 90.0f);
    int wob = (int)(fsin(y * 0.5f + t * 3) * 2);
    for (int x = 0; x < W; x++) if (mGet(x + wob, sy) && dith(x, y, fade)) px(x, y, true);
  }
  // the grid
  fill(0, hz, W, 1, true);
  for (int i = 0; i < 14; i++) {
    float z = (i + 1 - fmodf(scroll, 1.0f)) * 0.7f;
    int y = hz + (int)(60.0f / z);
    if (y < H) for (int x = 0; x < W; x++) px(x, y, true);
  }
  for (int k = -14; k <= 14; k++) line(200 + k * 6, hz, 200 + k * 64, H - 1, true);
  if (onBeat) for (int i = 0; i < 3; i++) parts.add(PK_SPARK, rr(0, 160), -2, rr(60, 140), rr(20, 60), 2.0f);
  parts.step(dt, 120, 0);
  hitsToLetters(50);
  parts.draw();
  char tm[32];
  timeText(tm, sizeof tm, tr);
  textSmall(4, 4, tm, true);
}

// ================================================================ 10 TUNNEL: the title wrapped round the walls

static uint8_t *tAng = nullptr, *tDep = nullptr, *tSh = nullptr;
static const int TLW = 300, TLH = 225;

static void scTunnel(const AudioFrame& a, float t, float dt) {
  static float move = 0, turn = 0;
  if (!tAng) {
    tAng = (uint8_t*)bigAlloc(TLW * TLH);
    tDep = (uint8_t*)bigAlloc(TLW * TLH);
    tSh = (uint8_t*)bigAlloc(TLW * TLH);
    if (!tAng || !tDep || !tSh) return;
    for (int y = 0; y < TLH; y++)
      for (int x = 0; x < TLW; x++) {
        float dx = x - TLW / 2.0f, dy = y - TLH / 2.0f, r = sqrtf(dx * dx + dy * dy) + 0.5f;
        tAng[y * TLW + x] = (uint8_t)(int)((atan2f(dy, dx) / (2 * PI_F) + 0.5f) * 256.0f);
        tDep[y * TLW + x] = (uint8_t)(int)fminf(255, 2600.0f / r);
        tSh[y * TLW + x] = (uint8_t)(clamp01((r - 6) / 110.0f) * 255);
      }
  }
  move += dt * (40 + a.level * 90 + a.beat * 80);
  turn += dt * (8 + a.bass * 30);
  // text across the walls: u round the tunnel (repeats so the letters keep their shape), v along it
  static int16_t uLut[256];
  static int16_t vLut[256];
  int reps = (int)clampf(roundf(620.0f / (tbS.w * 0.45f + 1)), 1, 5);
  for (int i = 0; i < 256; i++) {
    uLut[i] = (int16_t)((i * reps * tbS.w / 256) % (tbS.w > 0 ? tbS.w : 1));
    int d = i % 64;
    vLut[i] = d < 46 ? (int16_t)(d * tbS.h / 46) : -1;
  }
  const int w = 200, h = 150;
  int ox = (TLW - w) / 2 + (int)(sinf(t * 0.6f) * 40), oy = (TLH - h) / 2 + (int)(cosf(t * 0.47f) * 28);
  int mv = (int)move, tn = (int)turn;
  for (int y = 0; y < h; y++) {
    const int base = (y + oy) * TLW + ox;
    for (int x = 0; x < w; x++) {
      int i = base + x;
      int u = (tAng[i] + tn) & 255, dv = (tDep[i] + mv) & 255;
      int vv = vLut[dv];
      bool ink = vv >= 0 && tbS.get(uLut[u], vv);
      bool seam = (dv % 64) == 52;
      float f = (ink ? 0.95f : (seam ? 0.5f : 0.06f)) * (tSh[i] / 255.0f);
      int X = x * 2, Y = y * 2;
      px(X, Y, dith(X, Y, f)); px(X + 1, Y, dith(X + 1, Y, f));
      px(X, Y + 1, dith(X, Y + 1, f)); px(X + 1, Y + 1, dith(X + 1, Y + 1, f));
    }
  }
  // the light at the end grows as the song ends
  int cx = (TLW / 2 - ox) * 2, cy = (TLH / 2 - oy) * 2;
  int r = 3 + (int)(prog * 34);
  fillCircle(cx, cy, r, true);
  circle(cx, cy, r + 3, false);
  if (onBeat)
    for (int i = 0; i < 24; i++) {
      float an = rr(0, 2 * PI_F), v = rr(80, 200);
      parts.add(PK_DOT, cx, cy, cosf(an) * v, sinf(an) * v, 1.5f);
    }
  for (int i = 0; i < parts.n; i++) { parts.p[i].vx *= 1 + dt * 1.5f; parts.p[i].vy *= 1 + dt * 1.5f; }
  parts.step(dt, 0, 0);
  parts.draw();
  progLine(prog);
}

// ================================================================ 11 GLOBE: the title orbits a globe that fills up

static void scGlobe(const AudioFrame& a, const Track& tr, float t, float dt) {
  static float rot = 0;
  rot += dt * (0.4f + a.bass * 1.2f);
  const float cx = 200, cy = 146, tilt = 0.4f, D = 520, ct = cosf(tilt), st = sinf(tilt);
  const float R = 88 * (1 + a.beat * 0.05f);
  auto proj = [&](float X, float Y, float Z, float& sx, float& sy, float& sz) {
    float y2 = Y * ct - Z * st, z2 = Y * st + Z * ct, k = D / (D + z2);
    sx = cx + X * k; sy = cy + y2 * k; sz = z2;
  };
  const float Rr = R * 1.45f, total = tbS.w * 1.3f + 1;
  const float sc = fminf(0.36f, 2 * PI_F * Rr / total * 0.95f);
  auto letters = [&](bool front) {
    for (int k = 0; k < tbS.n; k++) {
      if (tbS.lcp[k] == ' ') continue;
      float th = -rot * 0.7f + (tbS.lx[k] + tbS.lw[k] * 0.5f) / total * 2 * PI_F;
      float X = Rr * sinf(th), Z = -Rr * cosf(th), sx, sy, sz;
      proj(X, 0, Z, sx, sy, sz);
      if ((sz < 0) != front) continue;
      float k2 = D / (D + sz), roll = atanf(-sinf(th) * st / (cosf(th) + (cosf(th) >= 0 ? 1e-3f : -1e-3f)));
      float lift = lb[k] * sc;
      if (front) glyphOutlined(FONT_BIG, tbS.lcp[k], sx, sy - tbS.h * sc * 0.25f * k2 - lift, roll, sc * k2);
      else ftGlyphRot(FONT_BIG, tbS.lcp[k], sx, sy - tbS.h * sc * 0.25f * k2 - lift, roll, sc * k2, true);
    }
  };
  if (onBeat) for (int i = 0; i < tbS.n; i++) letterKick(i, 60 + a.bass * 180);
  letters(false);
  fillCircle((int)cx, (int)cy, (int)R + 2, false);
  // the globe fills from the south pole with the song
  const float lvl = -1 + 2 * prog;
  for (int y = (int)(cy - R); y <= (int)(cy + R); y++)
    for (int x = (int)(cx - R); x <= (int)(cx + R); x++) {
      float X = x - cx, Y = y - cy, q = R * R - X * X - Y * Y;
      if (q < 0) continue;
      float Z = -sqrtf(q);
      float Yw = Y * ct + Z * st;  // back to the globe's own axis
      float lat = -Yw / R + 0.03f * fsin(X * 0.09f + t * 3);
      if (lat < lvl) px(x, y, dith(x, y, 0.3f + 0.25f * (Z / -R)));
      else if (lat < lvl + 0.025f) px(x, y, true);
    }
  // wireframe, front half
  for (int m = 0; m < 12; m++) {
    float ph = rot + m * PI_F / 6;
    float px0 = 0, py0 = 0;
    bool have = false;
    for (int j = 0; j <= 30; j++) {
      float la = -PI_F / 2 + j * PI_F / 30;
      float X = R * cosf(la) * sinf(ph), Y = -R * sinf(la), Z = -R * cosf(la) * cosf(ph), sx, sy, sz;
      proj(X, Y, Z, sx, sy, sz);
      if (sz < 0) { if (have) line((int)px0, (int)py0, (int)sx, (int)sy, true); have = true; }
      else have = false;
      px0 = sx; py0 = sy;
    }
  }
  for (int p = -2; p <= 2; p++) {
    float la = p * PI_F / 6;
    float px0 = 0, py0 = 0;
    bool have = false;
    for (int j = 0; j <= 48; j++) {
      float ph = j * 2 * PI_F / 48;
      float X = R * cosf(la) * sinf(ph), Y = -R * sinf(la), Z = -R * cosf(la) * cosf(ph), sx, sy, sz;
      proj(X, Y, Z, sx, sy, sz);
      if (sz < 0) { if (have) line((int)px0, (int)py0, (int)sx, (int)sy, true); have = true; }
      else have = false;
      px0 = sx; py0 = sy;
    }
  }
  circle((int)cx, (int)cy, (int)R, true);
  circle((int)cx, (int)cy, (int)R + 1, true);
  letters(true);
  // sparks off the surface on the beat
  if (onBeat)
    for (int i = 0; i < 14; i++) {
      float an = rr(0, 2 * PI_F);
      parts.add(PK_SPARK, cx + cosf(an) * (R + 3), cy + sinf(an) * (R + 3), cosf(an) * rr(60, 140), sinf(an) * rr(60, 140), 1.2f);
    }
  parts.step(dt, 60, 0);
  parts.draw();
  char tm[32];
  timeText(tm, sizeof tm, tr);
  textSmall(4, 4, tm, true);
}

// ================================================================ 12 CASSETTE: the tape winds from one reel to the other

static void reel(int cx, int cy, float r, float ang) {
  for (int y = (int)-r; y <= (int)r; y++)
    for (int x = (int)-r; x <= (int)r; x++) {
      float d2 = (float)(x * x + y * y);
      if (d2 <= r * r && d2 >= 13 * 13) px(cx + x, cy + y, dith(cx + x, cy + y, 0.28f + 0.1f * ((int)sqrtf(d2) % 3 == 0)));
    }
  circle(cx, cy, (int)r, true);
  fillCircle(cx, cy, 12, false);
  circle(cx, cy, 12, true);
  circle(cx, cy, 5, true);
  for (int k = 0; k < 6; k++) {
    float an = ang + k * PI_F / 3;
    line(cx + (int)(cosf(an) * 5), cy + (int)(sinf(an) * 5), cx + (int)(cosf(an) * 11), cy + (int)(sinf(an) * 11), true);
  }
}

static void scCassette(const AudioFrame& a, const Track& tr, float t, float dt) {
  static float angL = 0, angR = 0;
  const float rMin = 13, rMax = 44;
  float rL = sqrtf(rMin * rMin + (1 - prog) * (rMax * rMax - rMin * rMin));
  float rR = sqrtf(rMin * rMin + prog * (rMax * rMax - rMin * rMin));
  if (tr.playing || tr.link != 2) { angL += dt * 48 / rL; angR += dt * 48 / rR; }
  // shell
  rect(24, 34, 352, 236, true);
  rect(26, 36, 348, 232, true);
  for (int i = 0; i < 4; i++) {
    int sx = i % 2 ? 360 : 40, sy = i / 2 ? 252 : 50;
    circle(sx, sy, 5, true);
    line(sx - 3, sy, sx + 3, sy, true);
  }
  // label with the title
  rect(46, 48, 308, 108, true);
  for (int y = 50; y < 154; y++) for (int x = 48; x < 352; x++) if (y == 120 || y == 150) px(x, y, (x & 1) == 0);
  textPx(52, 52, "A");
  WA w;
  w.scale = pickText(280, 58, 0.5f);
  w.cy = 86;
  w.roll = -0.02f;
  waMask(w);
  WAStyle st;
  st.depth = 3; st.face = FACE_SOLID; st.ex = 1; st.ey = 1;
  waDraw(st);
  if (tr.artist[0]) ftDrawFit(FONT_SMALL, 200, 118, 280, tr.artist, true, 0);
  // window with the reels
  rect(96, 162, 208, 62, true);
  reel(150, 193, rL, angL);
  reel(250, 193, rR, angR);
  for (int y = 163; y < 223; y++) { px(97, y, true); px(302, y, true); }
  // the tape running out at the bottom
  line(150 - (int)rL + 2, 193, 112, 246, true);
  line(112, 246, 288, 246, true);
  line(288, 246, 250 + (int)rR - 2, 193, true);
  line(96, 268, 116, 236, true); line(116, 236, 284, 236, true); line(284, 236, 304, 268, true);
  circle(140, 254, 5, true); circle(260, 254, 5, true);
  fill(190, 250, 20, 10, true);
  // counter
  char tm[12];
  fmtTime(tm, sizeof tm, tr.elapsed);
  rect(310, 176, 58, 24, true);
  textPx(314, 180, tm);
  // levels
  int lA = (int)(a.levelA * 40), lB2 = (int)(a.levelB * 40);
  fill(316, 206, lA, 3, true);
  fill(316, 212, lB2, 3, true);
  // a few sparks fly off the tape head on the beat
  if (onBeat) for (int i = 0; i < 6; i++) parts.add(PK_SPARK, 200, 248, rr(-80, 80), -rr(40, 110), 0.8f);
  parts.step(dt, 300, 0);
  parts.draw();
  (void)t;
}

// ================================================================ 13 VINYL: the arm moves in with the song

static void scVinyl(const AudioFrame& a, const Track& tr, float t, float dt) {
  static float ang = 0;
  if (tr.playing || tr.link != 2) ang += dt * 3.49f;  // 33 1/3 rpm
  const int cx = 178, cy = 150;
  const float R = 138, rLabel = 46;
  const float rN = 132 - prog * (132 - 54);
  static uint8_t* disc = nullptr;  // the grooves and the shine never change: drawn once, copied every frame
  if (!disc) {
    disc = (uint8_t*)bigAlloc(H * STRIDE);
    clear(false);
    for (int y = cy - (int)R; y <= cy + (int)R; y++)
      for (int x = cx - (int)R; x <= cx + (int)R; x++) {
        float dx = (float)(x - cx), dy = (float)(y - cy), r2 = dx * dx + dy * dy;
        if (r2 > R * R || r2 < rLabel * rLabel) continue;
        float r = sqrtf(r2);
        int ri = (int)r;
        bool gap = (ri >= 72 && ri < 74) || (ri >= 98 && ri < 100) || (ri >= 120 && ri < 122);
        float v = gap ? 0 : ((ri % 3 == 0) ? 0.42f : 0.06f);
        float d = fabsf(dy * 0.8f - dx * 0.6f);  // the shine, along one line through the middle
        if (d < r * 0.22f && !gap) v += 0.4f * (1 - d / (r * 0.22f));
        px(x, y, dith(x, y, v));
      }
    memcpy(disc, fb, H * STRIDE);
  }
  memcpy(fb, disc, H * STRIDE);
  circle(cx, cy, (int)rN, true);  // the groove the needle is in
  circle(cx, cy, (int)R, true);
  // label: the title round the edge, turning with the record
  fillCircle(cx, cy, (int)rLabel, true);
  circle(cx, cy, (int)rLabel - 3, false);
  int tw = ftWidth(FONT_SMALL, shown) + 20;
  float s = fminf(0.7f, (2 * PI_F * 31) / tw);
  if (s < 0.38f) s = 0.38f;
  float pos = 0;
  const char* p = shown;
  while (uint32_t c = utf8Next(p)) {
    const FtGlyph* g = ftFind(FONT_SMALL, c);
    float th = ang + (pos + g->adv * 0.5f) * s / 31.0f;
    if ((pos + g->adv) * s / 31.0f > 2 * PI_F - 0.2f) break;
    float gx = cx + sinf(th) * 31, gy = cy - cosf(th) * 31;
    ftGlyphRot(FONT_SMALL, c, gx, gy, th, s, false);
    pos += g->adv;
  }
  fillCircle(cx, cy, 4, false);
  circle(cx, cy, 6, false);
  // tone arm: pivot top right, needle on the circle of radius rN
  const float pvx = 352, pvy = 40, L = 196;
  float dx = cx - pvx, dy = cy - pvy, d = sqrtf(dx * dx + dy * dy);
  float aa = (L * L - rN * rN + d * d) / (2 * d), hh = sqrtf(fmaxf(0, L * L - aa * aa));
  float mx = pvx + aa * dx / d, my = pvy + aa * dy / d;
  float nx = mx + hh * dy / d, ny = my - hh * dx / d;
  float ux = (nx - pvx) / L, uy = (ny - pvy) / L;
  fillCircle((int)pvx, (int)pvy, 16, false);
  circle((int)pvx, (int)pvy, 15, true);
  fillCircle((int)pvx, (int)pvy, 6, true);
  fill((int)(pvx - ux * 34) - 7, (int)(pvy - uy * 34) - 7, 14, 14, true);  // counterweight
  for (int o = -1; o <= 1; o++) line((int)pvx + o, (int)pvy, (int)(nx - ux * 18) + o, (int)(ny - uy * 18), true);
  float qx = -uy, qy = ux;  // headshell across the end
  for (int k = -7; k <= 7; k++)
    line((int)(nx - ux * 18 + qx * k * 0.6f), (int)(ny - uy * 18 + qy * k * 0.6f), (int)(nx + qx * k * 0.4f), (int)(ny + qy * k * 0.4f), true);
  // right column
  textSmall(326, 260, "33 1/3", true);
  char tm[32];
  timeText(tm, sizeof tm, tr);
  textSmall(W - 4 - 8 * (int)strlen(tm), 276, tm, true);
  // dust crackle
  if (onBeat) for (int i = 0; i < 5; i++) { float an = rr(0, 6.28f), r = rr(50, 135); fill(cx + (int)(cosf(an) * r), cy + (int)(sinf(an) * r), 2, 2, true); }
  (void)dt;
}

// ================================================================ 14 FIRE: the title burns from left to right with the song

static uint8_t* fireB = nullptr;  // 200 x 150 heat (2 x 2 px cells)

static void scFire(const AudioFrame& a, const Track& tr, float t, float dt) {
  const int FW = 200, FH = 150;
  if (!fireB) { fireB = (uint8_t*)bigAlloc(FW * FH); memset(fireB, 0, FW * FH); }
  if (entered) memset(fireB, 0, FW * FH);
  WA w;
  w.scale = pickText(370, 96, 0.75f);
  w.cy = 212;
  w.roll = sinf(t * 0.7f) * 0.015f;
  waMask(w);
  // the letters' top edges feed the fire; what the song has reached burns hard, the rest smoulders at the front
  const float edgeX = mbx0 + prog * (mbx1 - mbx0 + 1);
  const int hot = (int)(170 + 85 * fminf(1, a.bass * 1.3f + a.beat * 0.6f));
  for (int y = mby0; y <= mby1; y += 2)
    for (int x = mbx0; x <= mbx1; x += 2) {
      if (!mGet(x, y) || mGet(x, y - 3)) continue;
      int h = x < edgeX ? hot : (x < edgeX + 14 ? hot - 40 : 0);
      if (h > 0 && (rnd() & 3)) {
        uint8_t& c = fireB[(y / 2) * FW + x / 2];
        if (h > c) c = (uint8_t)(h > 255 ? 255 : h);
      }
    }
  // up it goes (each cell takes its heat from the one below, a little to the side, a little cooler)
  const int cool = 3 + (int)((1 - fminf(1, a.level * 1.5f)) * 3);
  const int wind = (int)(sinf(t * 0.6f) * 1.2f);
  for (int y = 1; y < FH; y++)
    for (int x = 0; x < FW; x++) {
      int src = fireB[y * FW + x];
      int dx = x - (int)(rnd() % 3) + 1 + wind;
      if (dx < 0) dx = 0;
      if (dx >= FW) dx = FW - 1;
      int v = src - (int)(rnd() % cool);
      fireB[(y - 1) * FW + dx] = (uint8_t)(v < 0 ? 0 : v);
    }
  for (int y = 0; y < FH; y++)
    for (int x = 0; x < FW; x++) {
      float v = fireB[y * FW + x] / 255.0f;
      if (v < 0.04f) continue;
      int X = x * 2, Y = y * 2;
      px(X, Y, dith(X, Y, v)); px(X + 1, Y, dith(X + 1, Y, v));
      px(X, Y + 1, dith(X, Y + 1, v)); px(X + 1, Y + 1, dith(X + 1, Y + 1, v));
    }
  WAStyle s;
  s.depth = 4; s.face = FACE_SOLID; s.ey = 1; s.ex = 0;
  waDraw(s);
  // burnt letters are charred; the burning edge glows
  for (int y = mby0; y <= mby1; y++)
    for (int x = mbx0; x < (int)edgeX && x <= mbx1; x++)
      if (mGet(x, y)) px(x, y, (mGet(x - 1, y) && mGet(x + 1, y) && mGet(x, y - 1) && mGet(x, y + 1)) ? dith(x, y, 0.3f) : true);
  for (int y = mby0 - 4; y <= mby1 + 4; y++) { px((int)edgeX, y, true); px((int)edgeX + 1, y, (y & 1)); }
  solidMask(M);
  // embers float up
  for (int i = 0; i < 2 + (int)(a.bass * 6) + (onBeat ? 10 : 0); i++) {
    float x = mbx0 + rndf() * fmaxf(1, edgeX - mbx0);
    parts.add(PK_SPARK, x, mby0 - 2, rr(-20, 20), -rr(40, 110), rr(0.6f, 1.6f));
  }
  parts.step(dt, -40, wind * 15.0f);
  parts.draw();
  char tm[32];
  timeText(tm, sizeof tm, tr);
  textSmall(4, H - 10, tm, true);
}

// ================================================================ 15 RADAR: a sweep paints the title round the scope; the song comes in to land

static uint8_t *radAng = nullptr, *radP = nullptr;  // 265 x 265: angle of each pixel (255 = outside), phosphor glow
struct Blip { int16_t x, y; float life; };
static Blip blips[24];
static int nBlips = 0;

static void scRadar(const AudioFrame& a, const Track& tr, float t, float dt) {
  const int CX = 200, CY = 158, RR = 132, D = 2 * RR + 1;
  static float sweep = 0;
  if (!radAng) {
    radAng = (uint8_t*)bigAlloc(D * D);
    radP = (uint8_t*)bigAlloc(D * D);
    for (int y = 0; y < D; y++)
      for (int x = 0; x < D; x++) {
        float dx = (float)(x - RR), dy = (float)(y - RR);
        if (dx * dx + dy * dy > (float)RR * RR) { radAng[y * D + x] = 255; continue; }
        float an = atan2f(dx, -dy);  // 0 = north, clockwise
        if (an < 0) an += 2 * PI_F;
        radAng[y * D + x] = (uint8_t)((int)(an / (2 * PI_F) * 255.0f) % 255);
      }
    memset(radP, 0, D * D);
  }
  if (entered) memset(radP, 0, D * D);
  // what the sweep can find: the title round the scope, blips on the beat, the aircraft
  clear(false);
  const float s = fminf(0.2f, (2 * PI_F * 0.85f * 100) / (tbS.w + 1));
  const float span = tbS.w * s / 100.0f;
  for (int k = 0; k < tbS.n; k++) {
    if (tbS.lcp[k] == ' ') continue;
    float th = -span / 2 + (tbS.lx[k] + tbS.lw[k] * 0.5f) * s / 100.0f;
    ftGlyphRot(FONT_BIG, tbS.lcp[k], CX + sinf(th) * 100, CY - cosf(th) * 100, th, s, true);
  }
  if (onBeat)
    for (int i = 0; i < 1 + (int)(a.bass * 3) && nBlips < 24; i++) {
      float an = rr(0, 2 * PI_F), r = rr(20, 125);
      blips[nBlips++] = {(int16_t)(CX + sinf(an) * r), (int16_t)(CY - cosf(an) * r), 3.0f};
    }
  for (int i = 0; i < nBlips;) {
    blips[i].life -= dt;
    if (blips[i].life <= 0) { blips[i] = blips[--nBlips]; continue; }
    fill(blips[i].x - 1, blips[i].y - 1, 3, 3, true);
    i++;
  }
  const float bear = (thash % 360) * PI_F / 180;  // it comes in on one bearing and lands at the end of the song
  const float rA = 6 + (RR - 10) * (1 - prog);
  const int ax = CX + (int)(sinf(bear) * rA), ay = CY - (int)(cosf(bear) * rA);
  fill(ax - 2, ay - 2, 5, 5, true);
  memcpy(M, fb, sizeof M);
  clear(false);
  // the sweep: everything it passes lights up and then fades
  const float a0 = sweep;
  sweep += dt * (2 * PI_F / 3.2f) * (1 + a.beat * 0.4f);
  if (sweep > 2 * PI_F) sweep -= 2 * PI_F;
  const int s0 = (int)(a0 / (2 * PI_F) * 255), s1 = (int)(sweep / (2 * PI_F) * 255);
  const int decay = (int)(256 * expf(-dt / 1.4f));
  for (int y = 0; y < D; y++) {
    const int Y = CY - RR + y;
    if ((unsigned)Y >= (unsigned)H) continue;
    for (int x = 0; x < D; x++) {
      const int i = y * D + x;
      const int an = radAng[i];
      if (an == 255) continue;
      const int X = CX - RR + x;
      bool inSweep = s1 >= s0 ? (an > s0 && an <= s1) : (an > s0 || an <= s1);
      int p = (radP[i] * decay) >> 8;
      if (inSweep) p = mGet(X, Y) ? 255 : (p > 46 ? p : 46);
      radP[i] = (uint8_t)p;
      if (p > 4) px(X, Y, dith(X, Y, p / 255.0f));
    }
  }
  // the scope's furniture
  for (int r = 44; r <= RR; r += 44)
    for (int k = 0; k < 180; k++) { float an = k * 2 * PI_F / 180; px(CX + (int)(sinf(an) * r), CY - (int)(cosf(an) * r), true); }
  for (int k = 0; k < 36; k++) {
    float an = k * 2 * PI_F / 36;
    int l = k % 9 == 0 ? 10 : 4;
    line(CX + (int)(sinf(an) * RR), CY - (int)(cosf(an) * RR), CX + (int)(sinf(an) * (RR - l)), CY - (int)(cosf(an) * (RR - l)), true);
  }
  for (int r = 0; r < RR; r += 3) { px(CX + r, CY, true); px(CX - r, CY, true); px(CX, CY + r, true); px(CX, CY - r, true); }
  line(CX, CY, CX + (int)(sinf(sweep) * RR), CY - (int)(cosf(sweep) * RR), true);
  line(CX + 1, CY, CX + 1 + (int)(sinf(sweep) * RR), CY - (int)(cosf(sweep) * RR), true);
  textSmall(CX - 4, CY - RR - 10, "N", true);
  // the aircraft's label (callsign from the title) and its height coming down with the song
  char cs[16] = "";
  int k2 = 0;
  for (const char* p = shown; *p && k2 < 3; p++)
    if ((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z')) cs[k2++] = (char)(*p & ~0x20);
  while (k2 < 3) cs[k2++] = 'X';
  snprintf(cs + 3, sizeof cs - 3, "%03u", (unsigned)(thash % 1000));
  char fl[12];
  snprintf(fl, sizeof fl, "FL%03d", (int)(350 * (1 - prog)));
  int lx = ax + 8 > W - 56 ? ax - 60 : ax + 8;
  textSmall(lx, ay - 10, cs, true);
  textSmall(lx, ay, fl, true);
  line(ax, ay, lx - 2, ay - 4, true);
  char tm[32];
  timeText(tm, sizeof tm, tr);
  textSmall(4, H - 10, tm, true);
  textSmall(4, 4, "RANGE 40NM", true);
  textSmall(W - 60, H - 10, prog > 0.98f ? "LANDED" : "INBOUND", true);
}

// ================================================================ 16 LIFE: Conway's game of life, seeded with the title

static const int LW = 100, LH = 75;
static uint8_t *lifeA = nullptr, *lifeB = nullptr, *lifeAge = nullptr;
static uint32_t lifeGen = 0;

static void lifeSeed(bool edgesOnly) {
  WA w;
  w.scale = pickText(384, 160, 0.95f);
  waMask(w);
  for (int y = 0; y < LH; y++)
    for (int x = 0; x < LW; x++) {
      int X = x * 4 + 2, Y = y * 4 + 2;
      bool in = mGet(X, Y);
      if (edgesOnly) in = in && (!mGet(X - 4, Y) || !mGet(X + 4, Y) || !mGet(X, Y - 4) || !mGet(X, Y + 4));
      if (in) lifeA[y * LW + x] = 1;
    }
}

static void scLife(const AudioFrame& a, const Track& tr, float t, float dt) {
  static float acc = 0;
  static uint32_t lifeFor = 0;
  if (!lifeA) {
    lifeA = (uint8_t*)bigAlloc(LW * LH); lifeB = (uint8_t*)bigAlloc(LW * LH); lifeAge = (uint8_t*)bigAlloc(LW * LH);
    memset(lifeA, 0, LW * LH); memset(lifeAge, 255, LW * LH);
  }
  if (entered || lifeFor != songNo) { memset(lifeA, 0, LW * LH); lifeSeed(false); lifeGen = 0; lifeFor = songNo; acc = 0; }
  if (onBeat && beatCount % 8 == 0) lifeSeed(true);  // the title's outline comes back every 8 beats
  acc += dt * (6 + a.level * 10) + (onBeat ? 1 : 0);
  int steps = 0;
  while (acc >= 1 && steps < 3) {
    acc -= 1;
    steps++;
    for (int y = 0; y < LH; y++)
      for (int x = 0; x < LW; x++) {
        int n = 0;
        for (int dy = -1; dy <= 1; dy++)
          for (int dx = -1; dx <= 1; dx++)
            if (dx || dy) n += lifeA[((y + dy + LH) % LH) * LW + (x + dx + LW) % LW];
        uint8_t c = lifeA[y * LW + x];
        uint8_t nc = (n == 3 || (c && n == 2)) ? 1 : 0;
        lifeB[y * LW + x] = nc;
        if (c && !nc) lifeAge[y * LW + x] = 0;
        else if (!nc && lifeAge[y * LW + x] < 255) lifeAge[y * LW + x]++;
      }
    uint8_t* sw = lifeA; lifeA = lifeB; lifeB = sw;
    lifeGen++;
  }
  // a faint ghost of the title under it all
  for (int y = mby0; y <= mby1; y++)
    for (int x = mbx0; x <= mbx1; x++)
      if (mGet(x, y) && (!mGet(x - 1, y) || !mGet(x, y - 1)) && ((x * 3 + y) % 4) == 0) px(x, y, true);
  int alive = 0;
  for (int y = 0; y < LH; y++)
    for (int x = 0; x < LW; x++) {
      int i = y * LW + x;
      if (lifeA[i]) { fill(x * 4, y * 4, 3, 3, true); alive++; }
      else if (lifeAge[i] < 3) px(x * 4 + 1, y * 4 + 1, true);
    }
  if (alive < 40) lifeSeed(false);  // it died out: start again from the title
  char s[40];
  snprintf(s, sizeof s, " GEN %lu  CELLS %d ", (unsigned long)lifeGen, alive);
  fill(2, 2, 8 * (int)strlen(s), 10, false);
  textSmall(2, 3, s, true);
  progLine(prog);
  (void)t; (void)tr;
}

// ================================================================ 17 SPIRO: a spirograph that is finished when the song is

static uint8_t* spBuf = nullptr;  // the curve so far (same layout as gfx::fb)
static float spTh = 0, spPeriod = 1, spr = 0.3f, spd = 0.3f, spScale = 100;
static uint32_t spFor = 0;

static void spPoint(float th, float& x, float& y) {
  const float Rr = 1 - spr;
  x = 200 + (Rr * cosf(th) + spd * cosf(Rr / spr * th)) * spScale;
  y = 150 + (Rr * sinf(th) - spd * sinf(Rr / spr * th)) * spScale;
}

static void scSpiro(const AudioFrame& a, const Track& tr, float t, float dt) {
  if (!spBuf) spBuf = (uint8_t*)bigAlloc(H * STRIDE);
  if (entered || spFor != songNo || spTh > prog * spPeriod + 0.5f) {
    spFor = songNo;
    static const int Q[] = {9, 11, 13, 15, 17, 19};
    int q = Q[thash % 6], p = 2 + (int)((thash >> 5) % (q - 3));
    int g = 1;
    for (int i = 1; i <= p; i++) if (p % i == 0 && q % i == 0) g = i;
    p /= g; q /= g;
    spr = (float)p / q;
    spd = spr * (0.55f + ((thash >> 9) % 60) / 100.0f);
    spPeriod = 2 * PI_F * p;
    spScale = 132 / (1 - spr + spd);
    spTh = 0;
    memset(spBuf, 0, H * STRIDE);
  }
  // draw on from where it was to where the song is (into its own picture)
  memcpy(fb, spBuf, H * STRIDE);
  const float target = prog * spPeriod;
  int n = 0;
  float px0, py0;
  spPoint(spTh, px0, py0);
  while (spTh < target && n < 3000) {
    spTh += 0.012f;
    float x, y;
    spPoint(spTh, x, y);
    line((int)px0, (int)py0, (int)x, (int)y, true);
    if (a.level > 0.35f) line((int)px0 + 1, (int)py0, (int)x + 1, (int)y, true);
    px0 = x; py0 = y;
    n++;
  }
  memcpy(spBuf, fb, H * STRIDE);
  // the gears: the big ring, the little wheel rolling in it, the pen
  const float Rr = 1 - spr;
  const float th = spTh;
  for (int k = 0; k < 240; k += 2) { float an = k * 2 * PI_F / 240; px(200 + (int)(cosf(an) * spScale), 150 + (int)(sinf(an) * spScale), true); }
  int wx = 200 + (int)(Rr * cosf(th) * spScale), wy = 150 + (int)(Rr * sinf(th) * spScale);
  circle(wx, wy, (int)(spr * spScale), true);
  float pxe, pye;
  spPoint(th, pxe, pye);
  line(wx, wy, (int)pxe, (int)pye, true);
  fillCircle((int)pxe, (int)pye, 3 + (int)(a.beat * 2), true);
  if (onBeat) for (int i = 0; i < 10; i++) parts.add(PK_SPARK, pxe, pye, rr(-90, 90), rr(-110, 30), 0.9f);
  // the title in the middle
  WA w;
  w.scale = pickText(170, 70, 0.4f);
  waMask(w);
  WAStyle s;
  s.depth = 3; s.face = FACE_SOLID;
  waDraw(s);
  solidMask(M);
  parts.step(dt, 300, 0);
  parts.draw();
  char tm[32];
  timeText(tm, sizeof tm, tr);
  textSmall(4, H - 10, tm, true);
  (void)t;
}

// ================================================================ 18 KALEIDO: the word art in a kaleidoscope that gains mirrors as the song goes

static uint16_t *kAng = nullptr, *kRad = nullptr;  // 200 x 150 (half size): angle 0..1023, radius in px
static uint8_t* kSrc = nullptr;

static void scKaleido(const AudioFrame& a, const Track& tr, float t, float dt) {
  const int KW = 200, KH = 150;
  static float spin = 0;
  if (!kAng) {
    kAng = (uint16_t*)bigAlloc(KW * KH * 2); kRad = (uint16_t*)bigAlloc(KW * KH * 2); kSrc = (uint8_t*)bigAlloc(H * STRIDE);
    for (int y = 0; y < KH; y++)
      for (int x = 0; x < KW; x++) {
        float dx = x * 2 + 1 - 200.0f, dy = y * 2 + 1 - 150.0f;
        float an = atan2f(dy, dx);
        if (an < 0) an += 2 * PI_F;
        kAng[y * KW + x] = (uint16_t)((int)(an / (2 * PI_F) * 1024) & 1023);
        kRad[y * KW + x] = (uint16_t)sqrtf(dx * dx + dy * dy);
      }
  }
  spin += dt * (0.25f + a.bass * 0.8f);
  // the picture it looks at: the word art (rocking), a ring of the spectrum, sparks
  clear(false);
  WA w;
  w.scale = pickText(300, 130, 0.8f);
  w.cx = 270; w.cy = 150;
  w.yaw = sinf(t * 0.7f) * 0.35f; w.wave = 8 + a.bass * 14; w.waveK = 0.03f; w.wavePh = t * 2;
  waMask(w);
  WAStyle s;
  s.depth = 5; s.face = FACE_GRADIENT;
  waDraw(s);
  for (int i = 0; i < AudioFrame::BANDS; i++) {
    float an = i * 2 * PI_F / AudioFrame::BANDS;
    float r0 = 30, r1 = 30 + a.band[i] * 60;
    line(200 + (int)(cosf(an) * r0), 150 + (int)(sinf(an) * r0), 200 + (int)(cosf(an) * r1), 150 + (int)(sinf(an) * r1), true);
  }
  memcpy(kSrc, fb, H * STRIDE);
  // fold every angle into one wedge (mirrored), look the pixel up there
  const int N = 3 + (int)(prog * 9.99f);  // 3 mirrors at the start, 12 at the end
  const int seg = 1024 / (2 * N);
  const int rot = (int)(spin * 1024 / (2 * PI_F));
  const float zoom = 1.0f / (1 + a.beat * 0.15f);
  clear(false);
  for (int y = 0; y < KH; y++)
    for (int x = 0; x < KW; x++) {
      int i = y * KW + x;
      int an = (kAng[i] + rot) & 1023;
      an %= 2 * seg;
      if (an > seg) an = 2 * seg - an;
      float r = kRad[i] * zoom;
      int sx = 200 + (int)(SINT[(an + 256) & 1023] * r), sy = 150 + (int)(SINT[an & 1023] * r);
      if ((unsigned)sx >= (unsigned)W || (unsigned)sy >= (unsigned)H) continue;
      if (kSrc[sy * STRIDE + (sx >> 3)] & (0x80 >> (sx & 7))) fill(x * 2, y * 2, 2, 2, true);
    }
  char b[24];
  snprintf(b, sizeof b, " x%d ", N);
  fill(W - 8 * (int)strlen(b) - 2, 2, 8 * (int)strlen(b), 10, false);
  textSmall(W - 8 * (int)strlen(b) - 2, 3, b, true);
  progLine(prog);
  (void)tr;
}

// ================================================================ 19 HOURGLASS: real falling sand; the song empties the top

static const int HGW = 72, HGH = 130, HG_X = 236, HG_Y = 20;  // cells of 2 x 2 px
static uint8_t* hg = nullptr;  // 0 empty, 1 sand, 2 glass (outside)
static int hgTotal = 0;
static uint32_t hgFor = 0;
static float hgLast = 0;

static float hgHalf(int row) {
  float d = fabsf(row / (float)(HGH - 1) - 0.5f) * 2;  // 0 at the neck, 1 at the ends
  return 1.6f + 31.0f * powf(1 - powf(1 - d, 2.2f), 0.8f);
}

static void scHourglass(const AudioFrame& a, const Track& tr, float t, float dt) {
  const int neck = HGH / 2;
  if (!hg) hg = (uint8_t*)bigAlloc(HGW * HGH);
  if (entered || hgFor != songNo || prog < hgLast - 0.03f) {
    hgFor = songNo;
    hgTotal = 0;
    for (int y = 0; y < HGH; y++)
      for (int x = 0; x < HGW; x++) hg[y * HGW + x] = fabsf(x - HGW / 2 + 0.5f) > hgHalf(y) ? 2 : 0;
    // the top bulb, filled from the neck up
    for (int y = neck - 1; y >= 4 && hgTotal < 1700; y--)
      for (int x = 0; x < HGW && hgTotal < 1700; x++)
        if (!hg[y * HGW + x]) { hg[y * HGW + x] = 1; hgTotal++; }
    // as much as the song has already let through
    int already = (int)(prog * hgTotal);
    for (int y = HGH - 2; y > neck && already > 0; y--)
      for (int x = 0; x < HGW && already > 0; x++)
        if (!hg[y * HGW + x]) { hg[y * HGW + x] = 1; already--; }
    int remove = (int)(prog * hgTotal);
    for (int y = 4; y < neck && remove > 0; y++)
      for (int x = 0; x < HGW && remove > 0; x++)
        if (hg[y * HGW + x] == 1) { hg[y * HGW + x] = 0; remove--; }
  }
  hgLast = prog;
  int below = 0;
  for (int y = neck + 1; y < HGH; y++)
    for (int x = 0; x < HGW; x++) below += hg[y * HGW + x] == 1;
  const int target = (int)(prog * hgTotal) + 2;
  // shake on the beat
  if (onBeat)
    for (int k = 0; k < 20 + (int)(a.bass * 40); k++) {
      int x = rnd() % HGW, y = 4 + rnd() % (neck - 4);
      if (hg[y * HGW + x] == 1 && y > 2 && !hg[(y - 2) * HGW + x]) { hg[y * HGW + x] = 0; hg[(y - 2) * HGW + x] = 1; }
    }
  for (int pass = 0; pass < 2; pass++)
    for (int y = HGH - 2; y >= 0; y--) {
      bool ltr = ((y + pass) & 1) != 0;
      for (int k = 0; k < HGW; k++) {
        int x = ltr ? k : HGW - 1 - k;
        int i = y * HGW + x;
        if (hg[i] != 1) continue;
        if (y == neck && below >= target) continue;  // the neck lets through only as much as the song says
        int dn = i + HGW;
        if (!hg[dn]) { hg[dn] = 1; hg[i] = 0; if (y == neck) below++; continue; }
        int d1 = (rnd() & 1) ? -1 : 1;
        if (x + d1 >= 0 && x + d1 < HGW && !hg[dn + d1]) { hg[dn + d1] = 1; hg[i] = 0; if (y == neck) below++; continue; }
        if (x - d1 >= 0 && x - d1 < HGW && !hg[dn - d1]) { hg[dn - d1] = 1; hg[i] = 0; if (y == neck) below++; }
      }
    }
  // glass, sand, frame
  for (int y = 0; y < HGH; y++) {
    float hw = hgHalf(y);
    int xl = HG_X + (int)((HGW / 2 - hw) * 2) - 2, xr = HG_X + (int)((HGW / 2 + hw) * 2) + 1;
    int Y = HG_Y + y * 2;
    px(xl, Y, true); px(xl, Y + 1, true); px(xr, Y, true); px(xr, Y + 1, true);
    px(xl - 1, Y, true); px(xr + 1, Y + 1, true);
    for (int x = 0; x < HGW; x++)
      if (hg[y * HGW + x] == 1) {
        int X = HG_X + x * 2;
        fill(X, Y, 2, 2, true);
        if (((x * 7 + y * 13) % 5) == 0) px(X, Y, false);
      }
  }
  fill(HG_X - 8, HG_Y - 8, HGW * 2 + 16, 6, true);
  fill(HG_X - 8, HG_Y + HGH * 2 + 2, HGW * 2 + 16, 6, true);
  for (int k = 0; k < 2; k++) {
    int x = k ? HG_X + HGW * 2 + 4 : HG_X - 8;
    fill(x, HG_Y - 2, 4, HGH * 2 + 4, true);
  }
  // the title on the left
  WA w;
  w.scale = pickText(215, 180, 0.62f);
  w.cx = 112; w.cy = 128;
  w.yaw = sinf(t * 0.4f) * 0.12f;
  waMask(w);
  WAStyle s;
  s.depth = 5; s.face = FACE_GRADIENT;
  waDraw(s);
  if (tr.artist[0]) ftDrawFit(FONT_SMALL, 112, 236, 215, tr.artist, true, 0);
  char tm[32];
  timeText(tm, sizeof tm, tr);
  textSmall(112 - 4 * (int)strlen(tm), H - 14, tm, true);
}

// ================================================================ 20 RAIN: falling code; where it runs over the title, the title stays

static const int RCOLS = 50, RROWS = 37;
static float rHead[RCOLS], rSpeed[RCOLS];
static uint8_t rLen[RCOLS];
static uint8_t* rGlyph = nullptr;  // RCOLS x RROWS
static float* rShow = nullptr;     // how lit each title cell still is
static uint8_t* rTitle = nullptr;  // 1 = a cell of the title
static uint32_t rFor = 0;

static void scRain(const AudioFrame& a, const Track& tr, float t, float dt) {
  static const char CH[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ@#$%&*+=<>?:";
  if (!rGlyph) {
    rGlyph = (uint8_t*)bigAlloc(RCOLS * RROWS); rShow = (float*)bigAlloc(RCOLS * RROWS * sizeof(float)); rTitle = (uint8_t*)bigAlloc(RCOLS * RROWS);
    for (int i = 0; i < RCOLS * RROWS; i++) rGlyph[i] = CH[rnd() % (sizeof CH - 1)];
    for (int c = 0; c < RCOLS; c++) { rHead[c] = -rr(0, 40); rSpeed[c] = rr(8, 22); rLen[c] = (uint8_t)(6 + rnd() % 14); }
  }
  if (entered || rFor != songNo) {
    rFor = songNo;
    WA w;
    w.scale = pickText(392, 190, 1.0f);
    waMask(w);
    for (int r = 0; r < RROWS; r++)
      for (int c = 0; c < RCOLS; c++) {
        int n = 0;
        for (int y = 0; y < 8; y += 2) for (int x = 0; x < 8; x += 2) n += mGet(c * 8 + x, 2 + r * 8 + y);
        rTitle[r * RCOLS + c] = n >= 7;
        rShow[r * RCOLS + c] = 0;
      }
  }
  const float rate = 1 + a.bass * 1.5f + (onBeat ? 0.5f : 0);
  for (int c = 0; c < RCOLS; c++) {
    rHead[c] += rSpeed[c] * rate * dt;
    if (rHead[c] - rLen[c] > RROWS) { rHead[c] = -rr(0, 20); rSpeed[c] = rr(8, 22); rLen[c] = (uint8_t)(6 + rnd() % 14); }
  }
  if (onBeat) for (int k = 0; k < 4; k++) { int c = rnd() % RCOLS; if (rHead[c] < 0) rHead[c] = 0; }
  for (int i = 0; i < 30; i++) rGlyph[rnd() % (RCOLS * RROWS)] = CH[rnd() % (sizeof CH - 1)];
  const int locked = (int)(prog * RCOLS);  // the song locks the title in from the left
  char g[2] = {0, 0};
  for (int c = 0; c < RCOLS; c++) {
    int head = (int)rHead[c];
    for (int r = 0; r < RROWS; r++) {
      int i = r * RCOLS + c, x = c * 8, y = 2 + r * 8;
      int d = head - r;
      bool inTrail = d >= 0 && d < rLen[c];
      if (rTitle[i]) {
        if (inTrail) rShow[i] = 1;
        else rShow[i] = fmaxf(0, rShow[i] - dt / 7);
        if (c < locked) rShow[i] = fmaxf(rShow[i], 0.85f);
        if (rShow[i] > 0.05f) {  // a title cell: a block (solid when fresh, then thinning out)
          if (rShow[i] > 0.5f) fill(x, y, 7, 7, true);
          else for (int yy = y; yy < y + 7; yy++) for (int xx = x; xx < x + 7; xx++) px(xx, yy, dith(xx, yy, rShow[i] * 1.4f));
          if (inTrail && d == 0) { g[0] = (char)rGlyph[i]; textSmall(x, y, g, false); }
          continue;
        }
      }
      if (!inTrail) continue;
      g[0] = (char)rGlyph[i];
      if (d == 0) { fill(x, y, 8, 8, true); textSmall(x, y, g, false); }
      else {
        textSmall(x, y, g, true);
        if (d > rLen[c] / 2) dimRect(x, y, 8, 8, 0.45f);
      }
    }
  }
  progLine(prog);
  (void)tr; (void)t;
}

// ================================================================ 21 HYPERSPACE: stars stream past, the title's letters fly at you, the destination grows

struct Star { float x, y, z; };
static Star stars[260];
struct FlyLetter { uint32_t cp; float x, y, z; };
static FlyLetter flyL[12];
static int nFly = 0, flyNext = 0;

static void scHyper(const AudioFrame& a, const Track& tr, float t, float dt) {
  static bool init = false;
  if (!init) { for (Star& s : stars) s = {rr(-1, 1), rr(-1, 1), rr(0.05f, 1)}; init = true; }
  const float speed = 0.18f + a.level * 0.7f + a.beat * 1.2f;
  // the destination: a planet in the middle that grows with the song (and has rings if the title says so)
  const int pr = 4 + (int)(prog * 72);
  for (int y = -pr; y <= pr; y++)
    for (int x = -pr; x <= pr; x++) {
      float d2 = (float)(x * x + y * y);
      if (d2 > pr * pr) continue;
      float z = sqrtf(pr * pr - d2) / pr;
      float lam = clamp01((-x * 0.5f - y * 0.6f) / pr + z * 0.6f);
      px(200 + x, 150 + y, dith(200 + x, 150 + y, 0.1f + lam * 0.85f));
    }
  if (thash & 1)
    for (int k = 0; k < 200; k++) {
      float an = k * 2 * PI_F / 200, rx = pr * 1.8f, ry = pr * 0.45f;
      int x = 200 + (int)(cosf(an) * rx), y = 150 + (int)(sinf(an) * ry);
      if (sinf(an) < 0 && (x - 200) * (x - 200) + (y - 150) * (y - 150) < pr * pr) continue;  // behind the planet
      px(x, y, true);
    }
  // stars
  for (Star& s : stars) {
    float z0 = s.z;
    s.z -= speed * dt;
    if (s.z <= 0.04f) { s = {rr(-1, 1), rr(-1, 1), 1}; continue; }
    int x0 = 200 + (int)(s.x / z0 * 110), y0 = 150 + (int)(s.y / z0 * 110);
    int x1 = 200 + (int)(s.x / s.z * 110), y1 = 150 + (int)(s.y / s.z * 110);
    line(x0, y0, x1, y1, true);
    if (s.z < 0.25f) line(x0 + 1, y0, x1 + 1, y1, true);
  }
  // the next letter of the title on every beat
  if (onBeat && tbS.n > 0 && nFly < 12) {
    for (int tries = 0; tries < tbS.n; tries++) {
      int k = (flyNext++) % tbS.n;
      if (tbS.lcp[k] == ' ') continue;
      float an = k * 2.4f;
      flyL[nFly++] = {tbS.lcp[k], cosf(an) * 0.35f, sinf(an) * 0.28f, 1.0f};
      break;
    }
  }
  for (int i = 0; i < nFly;) {
    FlyLetter& f = flyL[i];
    f.z -= speed * 0.6f * dt;
    if (f.z < 0.12f) { flyL[i] = flyL[--nFly]; continue; }
    float sc = fminf(1.3f, 0.07f / f.z);
    glyphOutlined(FONT_BIG, f.cp, 200 + f.x / f.z * 110, 150 + f.y / f.z * 110, 0, sc);
    i++;
  }
  ftDrawFit(FONT_SMALL, 200, H - 40, 380, shown, true, 0);
  progLine(prog);
  (void)tr; (void)t;
}

// ================================================================ 22 HYPERCUBE: a tesseract turning round the word art; its edges are built by the song

static void scHypercube(const AudioFrame& a, const Track& tr, float t, float dt) {
  static float a1 = 0, a2 = 0, a3 = 0;
  a1 += dt * (0.45f + a.bass * 1.5f + a.beat * 2.0f);
  a2 += dt * 0.31f;
  a3 += dt * 0.17f;
  WA w;
  w.scale = pickText(260, 100, 0.6f);
  w.yaw = sinf(a2) * 0.5f; w.pitch = sinf(a3 * 1.3f) * 0.25f;
  waMask(w);
  WAStyle st;
  st.depth = 6; st.face = FACE_GRADIENT; st.ex = -sinf(w.yaw) * 1.2f; st.ey = 0.8f;
  waDraw(st);
  float sx[16], sy[16], sz[16];
  const float c1 = cosf(a1), s1 = sinf(a1), c2 = cosf(a2), s2 = sinf(a2), c3 = cosf(a3), s3 = sinf(a3);
  const float scale = 74 * (1 + a.beat * 0.06f);
  for (int v = 0; v < 16; v++) {
    float x = (v & 1) ? 1 : -1, y = (v & 2) ? 1 : -1, z = (v & 4) ? 1 : -1, ww = (v & 8) ? 1 : -1;
    float x1 = x * c1 - ww * s1, w1 = x * s1 + ww * c1;  // XW
    float y1 = y * c2 - z * s2, z1 = y * s2 + z * c2;    // YZ
    float x2 = x1 * c3 - y1 * s3, y2 = x1 * s3 + y1 * c3; // XY
    float k4 = 2.6f / (2.6f - w1 * 0.8f);
    float X = x2 * k4, Y = y2 * k4, Z = z1 * k4;
    float k3 = 5.0f / (5.0f + Z);
    sx[v] = 200 + X * scale * k3; sy[v] = 150 + Y * scale * k3; sz[v] = Z;
  }
  int e = 0;
  const int solid = (int)ceilf(prog * 32);
  for (int v = 0; v < 16; v++)
    for (int b = 0; b < 4; b++) {
      int u = v ^ (1 << b);
      if (u < v) continue;
      bool on = e < solid;
      e++;
      if (on) {
        line((int)sx[v], (int)sy[v], (int)sx[u], (int)sy[u], true);
        if (sz[v] + sz[u] < 0) line((int)sx[v] + 1, (int)sy[v], (int)sx[u] + 1, (int)sy[u], true);
      } else {
        int n = (int)(fmaxf(fabsf(sx[u] - sx[v]), fabsf(sy[u] - sy[v])) / 4);
        for (int k = 0; k <= n; k++) {
          float f = n ? (float)k / n : 0;
          px((int)(sx[v] + (sx[u] - sx[v]) * f), (int)(sy[v] + (sy[u] - sy[v]) * f), true);
        }
      }
    }
  for (int v = 0; v < 16; v++) fillCircle((int)sx[v], (int)sy[v], 2 + (sz[v] < 0) + (int)(a.beat * 2), true);
  if (onBeat)
    for (int k = 0; k < 6; k++) {
      int v = rnd() % 16;
      float dx = sx[v] - 200, dy = sy[v] - 150, d = sqrtf(dx * dx + dy * dy) + 1;
      parts.add(PK_SPARK, sx[v], sy[v], dx / d * rr(60, 150), dy / d * rr(60, 150) - 40, 1.4f);
    }
  solidMask(M);
  parts.step(dt, 200, 0);
  hitsToLetters(50);
  parts.draw();
  char s[24];
  snprintf(s, sizeof s, "EDGES %d/32", solid > 32 ? 32 : solid);
  textSmall(4, 4, s, true);
  char tm[32];
  timeText(tm, sizeof tm, tr);
  textSmall(4, H - 10, tm, true);
}

// ================================================================ 23 PLINKO: balls bounce down through the title and pegs into bins that fill with the song

struct Ball { float x, y, vx, vy; bool on; int8_t dir; };
static Ball balls[160];
static int binCount[20];
static int released = 0, binTotal = 0;
static uint32_t plFor = 0;

static void scPlinko(const AudioFrame& a, const Track& tr, float t, float dt) {
  const int BIN_TOP = 240, TOTAL = 420;
  if (entered || plFor != songNo || released > prog * TOTAL + 60) {
    plFor = songNo;
    memset(balls, 0, sizeof balls);
    memset(binCount, 0, sizeof binCount);
    released = binTotal = 0;
  }
  // the title (the first row of pegs), then pegs, then the bins
  WA w;
  w.scale = pickText(380, 104, 0.75f);
  w.cy = 76;
  waMask(w);
  WAStyle s;
  s.depth = 4; s.face = FACE_SOLID;
  waDraw(s);
  for (int r = 0; r < 6; r++)
    for (int c = 0; c < 21; c++) {
      int x = 10 + c * 19 + (r & 1) * 9, y = 150 + r * 14;
      if (x < W - 4) fill(x - 1, y - 1, 3, 3, true);
    }
  for (int b = 0; b <= 20; b++) fill(b * 20 - 1, BIN_TOP, 2, H - BIN_TOP, true);
  int maxC = 1;
  for (int b = 0; b < 20; b++) maxC = binCount[b] > maxC ? binCount[b] : maxC;
  const float per = fminf(3.0f, 54.0f / maxC);
  for (int b = 0; b < 20; b++) {
    int h = (int)(binCount[b] * per);
    for (int k = 0; k < h; k += 3)
      for (int j = 0; j < 3; j++) fillCircle(b * 20 + 4 + j * 6, H - 3 - k, 1, true);
  }
  // let balls go: as many as the song says (a beat lets a few early)
  int want = (int)(prog * TOTAL) + (onBeat ? 3 : 0);
  for (int k = 0; k < 3 && released < want; k++)
    for (Ball& b : balls)
      if (!b.on) { b = {rr(30, 370), 2, rr(-25, 25), rr(0, 30), true, (int8_t)((rnd() & 1) ? 1 : -1)}; released++; break; }
  for (Ball& b : balls) {
    if (!b.on) continue;
    b.vy += 420 * dt;
    float nx = b.x + b.vx * dt, ny = b.y + b.vy * dt;
    if (solidAt((int)nx, (int)ny + 2) || solidAt((int)nx, (int)ny - 2) || solidAt((int)nx + 2, (int)ny) || solidAt((int)nx - 2, (int)ny)) {
      bool hx = solidAt((int)nx + (b.vx > 0 ? 2 : -2), (int)b.y);
      if (hx) b.vx = -b.vx * 0.6f;
      else { b.vy = -fabsf(b.vy) * 0.4f; b.vx = b.dir * rr(50, 110); if (rndf() < 0.3f) b.dir = (int8_t)-b.dir; }
      if (fabsf(b.vy) < 20 && !hx) b.vy = -30;  // never rests: it rolls off to its side
    } else { b.x = nx; b.y = ny; }
    if (b.x < 3) { b.x = 3; b.vx = fabsf(b.vx); }
    if (b.x > W - 4) { b.x = W - 4; b.vx = -fabsf(b.vx); }
    int bin = (int)(b.x / 20);
    if (bin > 19) bin = 19;
    if (b.y > BIN_TOP && b.y > H - 4 - binCount[bin] * per) { binCount[bin]++; binTotal++; b.on = false; continue; }
    fillCircle((int)b.x, (int)b.y, 2, true);
  }
  char s2[32];
  snprintf(s2, sizeof s2, "%d / %d", binTotal, TOTAL);
  textSmall(W - 8 * (int)strlen(s2) - 4, 132, s2, true);
  char tm[32];
  timeText(tm, sizeof tm, tr);
  textSmall(4, 132, tm, true);
  (void)t;
}

// ================================================================ 24 SCOPE: a vector oscilloscope writes the title and draws the sound (with afterglow)

static uint8_t* scP = nullptr;   // W x H afterglow
static int16_t* scOut = nullptr; // the title's outline points, in drawing order
static int nOut = 0, outPos = 0;
static uint32_t scFor = 0;

static inline void glow(int x, int y, int v) {
  if ((unsigned)x >= (unsigned)W || (unsigned)y >= (unsigned)H) return;
  int p = scP[y * W + x] + v;
  scP[y * W + x] = (uint8_t)(p > 255 ? 255 : p);
}
static void glowLine(int x0, int y0, int x1, int y1, int v) {
  int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy;
  for (int n = 0; n < 900; n++) {
    glow(x0, y0, v);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

static void scScope(const AudioFrame& a, const Track& tr, float t, float dt) {
  if (!scP) { scP = (uint8_t*)bigAlloc(W * H); memset(scP, 0, W * H); scOut = (int16_t*)bigAlloc(4000 * 2 * sizeof(int16_t)); }
  if (entered || scFor != songNo) {
    scFor = songNo;
    WA w;
    w.scale = pickText(330, 110, 0.7f);
    w.cy = 92;
    waMask(w);
    nOut = 0;
    for (int x = mbx0; x <= mbx1 && nOut < 4000; x++)  // column by column: the beam writes left to right
      for (int y = mby0; y <= mby1 && nOut < 4000; y++)
        if (mGet(x, y) && (!mGet(x - 1, y) || !mGet(x + 1, y) || !mGet(x, y - 1) || !mGet(x, y + 1))) {
          scOut[nOut * 2] = (int16_t)x; scOut[nOut * 2 + 1] = (int16_t)y; nOut++;
        }
    outPos = 0;
  }
  // fade
  const int k = (int)(256 * expf(-dt / 0.35f));
  for (int i = 0; i < W * H; i++) scP[i] = (uint8_t)((scP[i] * k) >> 8);
  // the beam writes the title, a stretch at a time
  for (int n = 0; n < 700 && nOut; n++) {
    int i = outPos++ % nOut;
    int jx = (int)(a.wave[(i * 7) % AudioFrame::WAVE] * 3);
    glow(scOut[i * 2] + jx, scOut[i * 2 + 1], 200);
  }
  // the sound against itself a moment later: a Lissajous figure
  const float g = 1.0f;
  int px0 = 0, py0 = 0;
  for (int i = 0; i < AudioFrame::WAVE - 40; i += 2) {
    int x = 200 + (int)(a.wave[i] * 120 * g), y = 210 - (int)(a.wave[i + 37] * 70 * g);
    if (i) glowLine(px0, py0, x, y, 70);
    px0 = x; py0 = y;
  }
  // to the screen
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      int v = scP[y * W + x];
      if ((v >> 2) > bayer(x, y)) px(x, y, true);
    }
  // graticule and bezel
  for (int gx = 0; gx <= 10; gx++) for (int y = 20; y <= 280; y += 4) px(20 + gx * 36, y, true);
  for (int gy = 0; gy <= 8; gy++) for (int x = 20; x <= 380; x += 4) px(x, 20 + gy * 32 + (gy == 8 ? 0 : 0), true);
  rect(16, 16, 368, 268, true);
  rect(14, 14, 372, 272, true);
  int cx = 20 + (int)(prog * 360);
  for (int y = 20; y <= 280; y += 2) px(cx, y, true);
  char tm[32];
  timeText(tm, sizeof tm, tr);
  textSmall(22, 287, "CH1 0.5V/DIV  XY", true);
  textSmall(W - 22 - 8 * (int)strlen(tm), 287, tm, true);
  (void)t;
}

// ================================================================ drawing a frame

void sceneDraw(int scene, const AudioFrame& a0, const Track& tr, float t, float dt) {
  static int last = -1;
  static uint32_t lastBeats = 0, lastSong = 0;
  static float pseudoT = 0;
  static AudioFrame a;
  if (!sinReady) {
    for (int i = 0; i < 1024; i++) SINT[i] = sinf(i * 2 * PI_F / 1024);
    sinReady = true;
  }
  if (!parts.p) parts.p = (Particle*)bigAlloc(Parts::MAX * sizeof(Particle));
  if (dt > 0.2f) dt = 0.2f;
  a = a0;
  // a quiet room (headphones on the phone) still gets a beat: 120 bpm while something plays
  onBeat = a.beats != lastBeats;
  lastBeats = a.beats;
  bool quiet = !a.live || a.level < 0.04f;
  if (quiet && (tr.playing || tr.link != 2)) {
    pseudoT += dt;
    if (pseudoT >= 0.5f) { pseudoT -= 0.5f; onBeat = true; }
    float env = expf(-pseudoT * 7);
    a.beat = fmaxf(a.beat, env);
    a.bass = fmaxf(a.bass, 0.35f * env);
    if (!a.live)
      for (int i = 0; i < AudioFrame::BANDS; i++)
        a.band[i] = fmaxf(a.band[i], (0.35f + 0.3f * fsin(t * 1.3f + i * 0.4f)) * (0.5f + 0.5f * env) * (1 - i / 70.0f));
  }
  if (onBeat) beatCount++;
  titleUpdate(tr);
  prog = trackProgress(tr, t);
  entered = scene != last;
  if (entered || songNo != lastSong) {
    if (entered) parts.clear();
    last = scene;
    lastSong = songNo;
  }
  lettersStep(dt);
  solidMask(nullptr);
  clear(false);
  switch (scene) {
    case SC_NOW: scNow(a, tr, t, dt); break;
    case SC_WORDART: scWordArt(a, t, dt); break;
    case SC_WATER: scWater(a, tr, t, dt); break;
    case SC_LEAVES: scLeaves(a, tr, t, dt); break;
    case SC_SWARM: scSwarm(a, tr, t, dt); break;
    case SC_FIREWORKS: scFireworks(a, tr, t, dt); break;
    case SC_EQ: scEq(a, tr, t, dt); break;
    case SC_PULSAR: scPulsar(a, t, dt); break;
    case SC_SYNTH: scSynth(a, tr, t, dt); break;
    case SC_TUNNEL: scTunnel(a, t, dt); break;
    case SC_GLOBE: scGlobe(a, tr, t, dt); break;
    case SC_CASSETTE: scCassette(a, tr, t, dt); break;
    case SC_VINYL: scVinyl(a, tr, t, dt); break;
    case SC_FIRE: scFire(a, tr, t, dt); break;
    case SC_RADAR: scRadar(a, tr, t, dt); break;
    case SC_LIFE: scLife(a, tr, t, dt); break;
    case SC_SPIRO: scSpiro(a, tr, t, dt); break;
    case SC_KALEIDO: scKaleido(a, tr, t, dt); break;
    case SC_HOURGLASS: scHourglass(a, tr, t, dt); break;
    case SC_RAIN: scRain(a, tr, t, dt); break;
    case SC_HYPER: scHyper(a, tr, t, dt); break;
    case SC_HYPERCUBE: scHypercube(a, tr, t, dt); break;
    case SC_PLINKO: scPlinko(a, tr, t, dt); break;
    default: scScope(a, tr, t, dt); break;
  }
  solidMask(nullptr);
  entered = false;
}

// ================================================================ overlays

// the battery, always on: top right (in NOW PLAYING's top line, as big as its text); in the HUD bar while that shows
void batteryDraw(int scene) {
  if (scene == SC_NOW) battery::drawRight(W - 3, 5, px, true, 2);
  else battery::drawRight(W - 3, 2, px, true, 1);
}

void hudDraw(const HudInfo& hd) {
  bar(0, true);
  char s[48];
  snprintf(s, sizeof s, "\xF0 %02d/%02d %s", hd.scene + 1, SC_COUNT, sceneName(hd.scene));
  text(1, 0, s, true);
  const char* bt = hd.link == 2 ? "BT:OK" : (hd.link == 1 ? "BT:.." : "BT:--");
  int bx = battery::drawRight((COLS - 1) * 8 - 2, TOP + 1, px, false, 2);  // dark on the light bar
  int c = bx / 8 - 2 - 7;
  if (hd.micOk) {
    cell(c, 0, '[', true);
    int n = (int)(hd.level * 6 + 0.5f);
    for (int i = 0; i < 6; i++) cell(c + 1 + i, 0, i < n ? 0xFE : '-', true);
    cell(c + 7, 0, ']', true);
  } else {
    text(c + 1, 0, "NO MIC", true);
  }
  text(c - 6, 0, bt, true);
  if (hd.autoOn && 1 + textLen(s) < c - 11) text(c - 11, 0, "AUTO", true);  // when there is room
}

void toastDraw(const Track& tr, float age) {
  if (age < 0 || age > 5 || !tr.title[0]) return;
  float in = clamp01(age * 4) * clamp01((5 - age) * 4);
  int h = 74, y = H - 4 - (int)(h * in);
  fill(8, y, 384, h + 4, false);
  rect(8, y, 384, h, true);
  rect(10, y + 2, 380, h - 4, true);
  ftDrawFit(FONT_SMALL, 200, y + 4, 364, tr.title, true, 0);
  if (tr.artist[0]) {
    ftDrawFit(FONT_SMALL, 200, y + 36, 364, tr.artist, true, 0);
    dimRect(12, y + 36, 376, 34, 0.6f);
  }
}
