// scenes3d.h: eleven music scenes for the 16x16 LED matrix (MUSIC STUDIO):
//   SYNTHWAVE  neon hills fly at you; the letters raise the hills, the sun swells on the beat
//   HYPERCUBE  a 4D cube that folds inside out on every beat
//   HELIX      a DNA twist, one rung for every letter, a pulse climbs it on the beat
//   GLOBE      the word wraps round a spinning planet, its air glows on the beat
//   ATOM       the letter is the nucleus, an electron for every letter, a quantum leap every bar
//   CASSETTE   the tape runs from the left reel to the right one as the song plays
//   VINYL      a record on a deck; the arm moves in from the edge as the song plays
//   SPIRO      a spirograph whose wheels change by rule: the shapes never repeat
//   QUASI      waves from many directions add up to a quasicrystal that never repeats
//   WHIRL      polygons inside polygons, each turned a little: spirals that keep changing
//   RULES      a cellular automaton; the rule changes every bar, the letters seed it
// Draws into a 16x16 RGB float picture (0..255, row by row, y down): s3dDraw(which, S, state, picture).
// The letters come as the sketch's glyphs; the sketch gives them as 5x7 (s3dGlyph5) and as a code (s3dCode),
// and its colours through s3dPal. What a scene keeps between frames is in S3DState (all zero = a fresh start).
#pragma once
#include <math.h>
#include <string.h>
#include <stdint.h>

#define S3D_COUNT 11

struct S3D {
  float t, dt;          // time and frame time (s)
  float bpm;            // tempo
  float bp;             // where in the beat (0 on the beat .. 1)
  uint32_t beat;        // beats so far
  float kick;           // 1 on the beat, fading to 0
  float vol;            // how wild: loudness 0..1
  float prog;           // how far the song is (0..1)
  const int16_t* word;  // the word now: its letters (glyphs)
  int n;                // how many
  int16_t letter;       // the letter now (-1: between words)
};
// what each scene keeps between frames (one at a time)
union S3DState {
  struct { float z; } sw;
  struct { float spin, climb; } hx;
  struct { float rot; } gl;
  struct { float t; } at;
  struct { float l, r; } cs;
  struct { float a; } vy;
  struct { float a, k, d; uint16_t trail[16 * 16 * 3]; } sp;   // the trail, x128
  struct { float p; } qs;
  struct { float a; } wh;
  struct { int32_t step; uint8_t rule, started; uint16_t rows[16]; float age[16]; } rl;
};
// the small 5x7 letters for A-Z, 0-9 (and À-Ý as their plain letter); 0 for anything else
static const uint8_t* s3dAscii5(uint16_t cp) {
  static const uint8_t F[36][5] = {
    {0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},{0x7F,0x41,0x41,0x22,0x1C},
    {0x7F,0x49,0x49,0x49,0x41},{0x7F,0x09,0x09,0x09,0x01},{0x3E,0x41,0x49,0x49,0x7A},{0x7F,0x08,0x08,0x08,0x7F},
    {0x00,0x41,0x7F,0x41,0x00},{0x20,0x40,0x41,0x3F,0x01},{0x7F,0x08,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},
    {0x7F,0x02,0x0C,0x02,0x7F},{0x7F,0x04,0x08,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},{0x7F,0x09,0x09,0x09,0x06},
    {0x3E,0x41,0x51,0x21,0x5E},{0x7F,0x09,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},{0x01,0x01,0x7F,0x01,0x01},
    {0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,0x08,0x14,0x63},
    {0x07,0x08,0x70,0x08,0x07},{0x61,0x51,0x49,0x45,0x43},
    {0x3E,0x51,0x49,0x45,0x3E},{0x00,0x42,0x7F,0x40,0x00},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},
    {0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36},{0x06,0x49,0x49,0x29,0x1E}};
  static const char LAT[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUY";   // U+00C0 .. U+00DD
  if (cp >= 'a' && cp <= 'z') cp -= 32;
  if (cp >= 0xC0 && cp <= 0xDD && LAT[cp - 0xC0] != 'x') cp = (uint8_t)LAT[cp - 0xC0];
  if (cp >= 'A' && cp <= 'Z') return F[cp - 'A'];
  if (cp >= '0' && cp <= '9') return F[26 + cp - '0'];
  return 0;
}
// from the sketch
static void s3dGlyph5(int16_t g, uint8_t* cols);    // a letter as 5 columns of 7 rows (bit r = row r); g < 0: blank
static uint16_t s3dCode(int16_t g);                 // its code (colours, seeds)

// colour scheme: u = where in the scheme (0..1 wraps), v = brightness (0..1); out 0..255.
// The default is a hue sweep from s3dHue; the sketch points this at its own colours.
static void s3dHsv(float h, float s, float v, float* o) {
  h -= floorf(h); int i = (int)(h * 6.f); float f = h * 6.f - i;
  float p = v * (1 - s), q = v * (1 - f * s), t = v * (1 - (1 - f) * s), r, g, b;
  switch (i % 6) { case 0: r = v; g = t; b = p; break; case 1: r = q; g = v; b = p; break; case 2: r = p; g = v; b = t; break;
                   case 3: r = p; g = q; b = v; break; case 4: r = t; g = p; b = v; break; default: r = v; g = p; b = q; }
  o[0] = r * 255.f; o[1] = g * 255.f; o[2] = b * 255.f;
}
static float s3dHue = 0;
static void s3dPalHsv(float u, float v, float* o) { s3dHsv(s3dHue + u * 0.35f, 0.85f, v, o); }
static void (*s3dPal)(float u, float v, float* o) = s3dPalHsv;
static float* s3dFb;

namespace s3d {
static const float C = 7.5f, PI_ = 3.14159265f, TAU = 6.2831853f;
static uint8_t wc[24][5], lc[5];                      // this frame: the word's letters and the letter, as 5x7
static uint16_t wcode[24];
static int wn;
static inline bool cbit(const uint8_t* g, int c, int r) { return c >= 0 && c < 5 && r >= 0 && r < 7 && ((g[c] >> r) & 1); }
static inline float fract(float x) { return x - floorf(x); }
static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float mixf(float a, float b, float u) { return a + (b - a) * u; }
static inline float chHue(uint16_t code) { return fract(((int)code - 65) * 0.137f); }

static inline void put(int x, int y, float r, float g, float b) {
  if ((unsigned)x > 15 || (unsigned)y > 15) return;
  float* p = s3dFb + (y * 16 + x) * 3; p[0] = r; p[1] = g; p[2] = b;
}
static inline void add(int x, int y, float r, float g, float b) {
  if ((unsigned)x > 15 || (unsigned)y > 15) return;
  float* p = s3dFb + (y * 16 + x) * 3; p[0] += r; p[1] += g; p[2] += b;
}
static inline void blend(int x, int y, float r, float g, float b, float a) {   // paint over with coverage a
  if ((unsigned)x > 15 || (unsigned)y > 15 || a <= 0) return;
  float* p = s3dFb + (y * 16 + x) * 3; p[0] = mixf(p[0], r, a); p[1] = mixf(p[1], g, a); p[2] = mixf(p[2], b, a);
}
static void splat(float fx, float fy, float r, float g, float b) {   // a dot between pixels, shared over the 4 around it
  int x0 = (int)floorf(fx), y0 = (int)floorf(fy); float ax = fx - x0, ay = fy - y0;
  float w00 = (1 - ax) * (1 - ay), w10 = ax * (1 - ay), w01 = (1 - ax) * ay, w11 = ax * ay;
  add(x0, y0, r * w00, g * w00, b * w00); add(x0 + 1, y0, r * w10, g * w10, b * w10);
  add(x0, y0 + 1, r * w01, g * w01, b * w01); add(x0 + 1, y0 + 1, r * w11, g * w11, b * w11);
}
static void line(float x0, float y0, float x1, float y1, float r, float g, float b) {   // soft: a dot every half pixel
  int n = (int)ceilf(hypotf(x1 - x0, y1 - y0) * 2); if (n < 1) n = 1; if (n > 80) n = 80;
  for (int i = 0; i <= n; i++) { float u = (float)i / n; splat(x0 + (x1 - x0) * u, y0 + (y1 - y0) * u, r * 0.5f, g * 0.5f, b * 0.5f); }
}

// ---------- SYNTHWAVE ----------
static float swProf(int col) {                                      // how tall a column of the letters is (0..1)
  int ci = col / 6, cc = col % 6; if (cc == 5) return 0;
  uint8_t g = wc[ci % wn][cc]; if (!g) return 0;
  int top = 0; while (top < 7 && !((g >> top) & 1)) top++;
  return (7 - top) / 7.f;
}
static void synthwave(const S3D& S, S3DState& st) {
  const int HOR = 8; float c[3];
  st.sw.z += S.dt * (S.bpm / 60.f) * (1.1f + S.kick * 0.8f);
  if (st.sw.z > 6000.f) st.sw.z -= 6000.f;
  for (int y = 0; y < HOR; y++) {                                   // sky: deep at the top, glowing at the horizon
    float u = (y + 1) / (float)HOR; s3dPal(0.6f + u * 0.4f, 0.02f + u * u * 0.22f, c);
    for (int x = 0; x < 16; x++) put(x, y, c[0], c[1], c[2]);
  }
  float R = 4.9f + S.kick * 0.6f, cy = HOR + 0.2f;                  // the sun swells on the beat
  for (int y = 0; y < HOR; y++) for (int x = 0; x < 16; x++) {
    float d = hypotf(x - C, y - cy); if (d > R + 0.5f) continue;
    float a = clampf(R + 0.5f - d, 0, 1), u = (y - (cy - R)) / R;
    float r = 255, g = 220 - u * 190, b = 40 + u * 120;
    if (y >= HOR - 3 && fract(y * 0.5f - S.t * 0.6f) < 0.45f) { r *= 0.15f; g *= 0.15f; b *= 0.15f; }   // the bands
    float* p = s3dFb + (y * 16 + x) * 3, k = a * (0.8f + S.kick * 0.2f);
    p[0] = p[0] * (1 - a) + r * k; p[1] = p[1] * (1 - a) + g * k; p[2] = p[2] * (1 - a) + b * k;
  }
  float hill = 0.7f + S.vol * 1.4f, camH = 0.9f, F = 6;
  float cg[3], ch[3]; s3dPal(0, 1, cg); s3dPal(0.3f, 1, ch);
  for (int x = 0; x < 16; x++) {                                    // voxel space: hills beside a flat road, a neon grid
    int yb = 16;
    for (float z = 0.6f; z < 30; z *= 1.045f) {
      float wx = (x - C) / C * z * 0.8f, wz = z + st.sw.z, h = 0, e = fabsf(wx) - 1.4f;
      if (e > 0) { int col = (int)floorf(wz * 1.6f + (wx < 0 ? 0 : 3)); h = swProf(col) * hill * fminf(1, e * 0.9f); }
      int sy = (int)ceilf(HOR + (camH - h) / z * F);
      if (sy >= yb) continue;
      float wl = 0.07f + z * 0.03f;                                 // lines thicken with distance: no flicker
      float gz = clampf(1 - (0.5f - fabsf(fract(wz) - 0.5f)) / wl, 0, 1);
      float gx = clampf(1 - (0.5f - fabsf(fract(wx + 0.5f) - 0.5f)) / wl, 0, 1);
      float fog = clampf(1.15f - z / 26, 0, 1);
      float grid = fmaxf(gz, gx) * fog * (0.7f + S.kick * 0.6f);
      bool hl = h > 0.05f; float* cc = hl ? ch : cg; float k = (hl ? 0.2f * fog : 0.05f) + grid;
      for (int y = sy < 0 ? 0 : sy; y < yb; y++) put(x, y, cc[0] * k, cc[1] * k, cc[2] * k);
      yb = sy < 0 ? 0 : sy; if (yb <= 0) break;
    }
  }
}

// ---------- HYPERCUBE ----------
static void hypercube(const S3D& S) {
  float u = S.bp * 2.2f, ease = u < 1 ? 1 - (1 - u) * (1 - u) * (1 - u) : 1;
  float fold = ((S.beat & 3) + ease) * PI_ / 2;                     // a quarter turn through the 4th dimension per beat
  float a2 = S.t * 0.23f, b3 = S.t * 0.41f, c3 = 0.5f + sinf(S.t * 0.17f) * 0.3f;
  float sc = 13.f * (1 + S.kick * 0.10f + S.vol * 0.08f);
  float cf = cosf(fold), sf = sinf(fold), ca = cosf(a2), sa = sinf(a2), cb = cosf(b3), sb = sinf(b3), cc = cosf(c3), sc3 = sinf(c3);
  float P[16][4];
  for (int i = 0; i < 16; i++) {
    float x = i & 1 ? 1 : -1, y = i & 2 ? 1 : -1, z = i & 4 ? 1 : -1, w = i & 8 ? 1 : -1, q;
    q = x * cf - w * sf; w = x * sf + w * cf; x = q;                // XW: the fold
    q = y * ca - w * sa; w = y * sa + w * ca; y = q;                // YW: slow drift
    float k4 = 1 / (3 - w); x *= k4; y *= k4; z *= k4;              // 4D -> 3D
    q = x * cb - z * sb; z = x * sb + z * cb; x = q;                // 3D tumble
    q = y * cc - z * sc3; z = y * sc3 + z * cc; y = q;
    float k3 = 1 / (2.2f - z);
    P[i][0] = C + x * k3 * sc; P[i][1] = C + y * k3 * sc; P[i][2] = z; P[i][3] = w;
  }
  float c[3];
  for (int i = 0; i < 16; i++) for (int k = 0; k < 4; k++) {
    int j = i ^ (1 << k); if (j < i) continue;
    float inner = (P[i][3] + P[j][3]) * 0.5f;                       // which cube the edge belongs to
    float depth = clampf(0.45f + (P[i][2] + P[j][2]) * 0.6f, 0.25f, 1);
    s3dPal(clampf(0.15f + inner * 0.5f, 0, 1), 1, c);
    float v = depth * (0.6f + S.kick * 0.4f) * 1.1f;
    line(P[i][0], P[i][1], P[j][0], P[j][1], c[0] * v, c[1] * v, c[2] * v);
  }
  float v = (0.6f + S.kick * 0.6f) * 127.f;                         // the corners sparkle
  for (int i = 0; i < 16; i++) splat(P[i][0], P[i][1], v, v, v);
}

// ---------- HELIX ----------
static void helix(const S3D& S, S3DState& st) {
  float bps = S.bpm / 60.f;
  st.hx.spin += S.dt * bps * (0.9f + S.kick * 1.5f); if (st.hx.spin > 1000 * TAU) st.hx.spin -= 1000 * TAU;
  st.hx.climb += S.dt * bps * 0.9f; if (st.hx.climb > 96000) st.hx.climb -= 96000;
  float R = 3.6f + S.vol * 1.2f + S.kick * 0.5f, tilt = 0.22f + sinf(S.t * 0.21f) * 0.1f, twist = 0.36f;
  float ct = cosf(tilt), st_ = sinf(tilt), spin = st.hx.spin;
  auto proj = [&](float s, float a, float* o) {
    float x = cosf(a) * R, z0 = sinf(a) * R, y = s * ct - z0 * st_, z = s * st_ + z0 * ct, k = 11 / (11 + z);
    o[0] = C + x * k; o[1] = C + y * k; o[2] = z;
  };
  auto shade = [&](float z) { return clampf(0.85f - z / R * 0.6f, 0.2f, 1.3f); };
  float c[3], p[3], q[3];
  for (int n = -5; n <= 5; n++) {                                   // the rungs: a letter each, a pulse climbs them
    int idx = (int)floorf(st.hx.climb) + n; float s = (n - fract(st.hx.climb)) * 2.5f;
    float a = s * twist + spin; proj(s, a, p); proj(s, a + PI_, q);
    s3dPal(fract(chHue(wcode[((idx % wn) + wn) % wn]) * 1.4f), 1, c);
    float d = (5 - n) / 10.f - S.bp, wave = expf(-d * d * 40);
    float v = (0.22f + wave * 0.9f) * shade((p[2] + q[2]) / 2) * 0.8f;
    line(p[0], p[1], q[0], q[1], c[0] * v, c[1] * v, c[2] * v);
  }
  float c0[3], c1[3]; s3dPal(0, 1, c0); s3dPal(0.55f, 1, c1);
  for (float s = -11; s <= 11; s += 0.2f) for (int k = 0; k < 2; k++) {   // the two strands
    proj(s, s * twist + spin + k * PI_, p);
    float* cc = k ? c1 : c0; float v = shade(p[2]) * (0.6f + S.kick * 0.3f);
    splat(p[0], p[1], cc[0] * v, cc[1] * v, cc[2] * v);
  }
}

// ---------- GLOBE ----------
static void globe(const S3D& S, S3DState& st) {
  st.gl.rot += S.dt * (S.bpm / 60.f) * 0.55f * (1 + S.kick * 1.2f); if (st.gl.rot > 1000 * TAU) st.gl.rot -= 1000 * TAU;
  float R = 6.7f + S.kick * 0.45f, tilt = sinf(S.t * 0.4f) * 0.25f, ct = cosf(tilt), st_ = sinf(tilt);
  int L = wn + 2, TW = L * 6 > 44 ? L * 6 : 44;                     // the word and two spaces, round the equator
  const float lx = -0.45f, ly = -0.55f, lz = 0.70f;
  float c[3];
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
    float wob = 1 + S.vol * 0.06f * sinf(atan2f(y - C, x - C) * 3 + S.t * 3);
    float dx = (x - C) / (R * wob), dy = (y - C) / (R * wob), d2 = dx * dx + dy * dy;
    if (d2 > 1) {                                                   // a thin atmosphere that glows on the beat
      float g = clampf(1 - (sqrtf(d2) - 1) * 5, 0, 1) * (0.25f + S.kick * 0.75f);
      if (g > 0) { s3dPal(0.5f, fminf(1, g * 0.6f), c); add(x, y, c[0], c[1], c[2]); }
      continue;
    }
    float nz = sqrtf(1 - d2), y2 = dy * ct - nz * st_, z2 = dy * st_ + nz * ct;
    float lon = atan2f(dx, z2) + st.gl.rot;
    int col = (int)floorf(fract(lon / TAU) * TW), row = (int)lroundf(y2 * R + 3);
    float light = 0.22f + 0.9f * fmaxf(0, dx * lx + dy * ly + nz * lz);
    int ci = col / 6;
    if (ci < wn && cbit(wc[ci], col % 6, row)) {
      float k = clampf(light * (1.1f + S.kick * 0.5f), 0, 1);
      put(x, y, 255 * k, (200 + 55 * fminf(S.kick, 1)) * k, 120 * k);
    } else {
      bool mer = fract(lon / TAU * 12) < 0.12f || (fabsf(y2 * R) > 5.2f && fract(y2 * 3) < 0.25f);
      s3dPal(0.6f, light * (mer ? 0.34f : 0.16f), c); put(x, y, c[0], c[1], c[2]);
    }
  }
}

// ---------- ATOM ----------
static void atom(const S3D& S, S3DState& st) {
  st.at.t += S.dt * (S.bpm / 60.f) * 1.4f; if (st.at.t > 96000) st.at.t -= 96000;
  int n = wn < 3 ? 3 : wn > 8 ? 8 : wn;
  float leap = expf(-((S.beat & 3) + S.bp) * 1.6f);                // a quantum leap at the start of each bar
  float c[3]; s3dPal(0.1f, clampf(0.55f + S.kick * 0.45f, 0, 1), c); float w = clampf(S.kick * 0.6f, 0, 1);
  if (S.letter >= 0)                                                // the nucleus, white-hot on the beat
    for (int r = 0; r < 7; r++) for (int cc = 0; cc < 5; cc++) if (cbit(lc, cc, r))
      put(5 + cc, 4 + r, c[0] + (255 - c[0]) * w, c[1] + (255 - c[1]) * w, c[2] + (255 - c[2]) * w);
  const float tx_ = 1.15f, ctx = cosf(tx_), stx = sinf(tx_);
  for (int i = 0; i < n; i++) {
    float rz = i * PI_ / n + S.t * 0.15f, crz = cosf(rz), srz = sinf(rz);   // each orbit its own plane
    float r = 6.3f + leap * 1.4f + S.vol * 0.4f;
    auto pos = [&](float th, float* o) {
      float x = cosf(th) * r, y = sinf(th) * r * ctx, z = sinf(th) * r * stx;
      o[0] = C + x * crz - y * srz; o[1] = C + x * srz + y * crz; o[2] = z;
    };
    float hc[3], p[3]; s3dPal(fract(chHue(wcode[i % wn]) * 1.7f), 1, hc);
    float ov = 0.07f + leap * 0.15f;
    for (int k = 0; k < 28; k++) { pos(k / 28.f * TAU, p); splat(p[0], p[1], hc[0] * ov, hc[1] * ov, hc[2] * ov); }
    float th = st.at.t * (1 + i * 0.13f) + i * 2.3f;
    for (int k = 6; k >= 0; k--) {                                  // the electron with its tail
      pos(th - k * 0.09f, p);
      bool behind = p[2] > 0 && p[0] > 4.5f && p[0] < 10.5f && p[1] > 3.5f && p[1] < 11.5f;
      float v = (k == 0 ? 1.4f : 0.5f * (1 - k / 7.f)) * (behind ? 0.3f : 1);
      splat(p[0], p[1], hc[0] * v, hc[1] * v, hc[2] * v);
    }
  }
}

// ---------- CASSETTE ----------
static void csReel(const S3D& S, float cx, float cy, float rp, float rot) {
  const float hub = 1.25f, tape[3] = {200, 105, 40};
  float h[3]; s3dPal(0.15f, 0.85f + fminf(S.kick, 1) * 0.15f, h);
  for (int k = 0; k < 3; k++) h[k] = mixf(h[k], 255, 0.6f);
  for (int y = 3; y < 13; y++) for (int x = 0; x < 16; x++) {
    int tp = 0, hb = 0, sp = 0;
    for (int sy = 0; sy < 2; sy++) for (int sx = 0; sx < 2; sx++) {   // 2x2 samples a pixel: smooth edges
      float px = x + 0.25f + sx * 0.5f - cx, py = y + 0.25f + sy * 0.5f - cy, d = hypotf(px, py);
      if (d <= hub) { float a = atan2f(py, px) + rot; if (d > 0.55f && fract(a / TAU * 3) < 0.5f) sp++; else hb++; }
      else if (d <= rp) tp++;
    }
    if (tp) { float k = 0.7f + 0.3f * sinf(hypotf(x + 0.5f - cx, y + 0.5f - cy) * 5); blend(x, y, tape[0] * k, tape[1] * k, tape[2] * k, tp / 4.f); }
    if (hb) blend(x, y, h[0], h[1], h[2], hb / 4.f);
    if (sp) blend(x, y, 0, 0, 0, sp / 4.f);
  }
}
static void cassette(const S3D& S, S3DState& st) {
  float c[3]; s3dPal(0.6f, 0.03f, c);
  for (int i = 0; i < 256; i++) { s3dFb[i * 3] = c[0]; s3dFb[i * 3 + 1] = c[1]; s3dFb[i * 3 + 2] = c[2]; }
  const int top = 2, bot = 13;
  float shell[3], rim[3], la[3], lb[3]; s3dPal(0.05f, 0.07f, shell); s3dPal(0.05f, 0.38f, rim);
  s3dPal(0.35f, clampf(0.55f + S.kick * 0.35f, 0, 1), la); s3dPal(0.7f, 0.45f, lb);
  for (int y = top; y <= bot; y++) for (int x = 0; x < 16; x++) {   // the shell, its corners cut
    if ((x == 0 || x == 15) && (y == top || y == bot)) continue;
    float* cc = (x == 0 || x == 15 || y == top || y == bot) ? rim : shell; put(x, y, cc[0], cc[1], cc[2]);
  }
  for (int x = 1; x < 15; x++) {                                    // the label; its bottom stripe fills up
    put(x, top + 1, la[0], la[1], la[2]);
    float k = (x - 1) / 14.f < S.prog ? 1 : 0.2f; put(x, top + 2, lb[0] * k, lb[1] * k, lb[2] * k);
  }
  // tape moves at a steady speed, so the small reel spins fast and the full one slow, like a real tape
  const float hub = 1.25f, full = 3.05f, area = full * full - hub * hub;
  float rl = sqrtf(hub * hub + area * (1 - S.prog)), rr = sqrtf(hub * hub + area * S.prog);
  float speed = 2.2f * (S.bpm / 120.f) * (1 + S.kick * 0.6f);
  st.cs.l += S.dt * speed / fmaxf(rl, hub);
  st.cs.r += S.dt * speed / fmaxf(rr, hub);
  if (st.cs.l > 1000 * TAU) st.cs.l -= 1000 * TAU;
  if (st.cs.r > 1000 * TAU) st.cs.r -= 1000 * TAU;
  float bounce = fminf(S.kick, 1) * 0.35f;
  csReel(S, 4.5f, 7.5f + bounce, rl, st.cs.l); csReel(S, 11.5f, 7.5f + bounce, rr, st.cs.r);
  for (int x = 3; x <= 12; x++) put(x, 11, 160, 84, 32);            // the tape past the head
  float hd[3]; s3dPal(0.1f, clampf(0.5f + S.kick * 0.5f, 0, 1), hd);
  for (int x = 4; x <= 11; x++) { bool h = x == 7 || x == 8; put(x, 12, h ? hd[0] : rim[0] * 0.6f, h ? hd[1] : rim[1] * 0.6f, h ? hd[2] : rim[2] * 0.6f); }
}

// ---------- VINYL ----------
static void vinyl(const S3D& S, S3DState& st) {
  st.vy.a += S.dt * TAU * (S.bpm / 240.f); if (st.vy.a > 1000 * TAU) st.vy.a -= 1000 * TAU;   // one turn a bar
  const float rim = 7.55f, rec = 6.85f, lab = 2.45f, g0 = 6.5f, g1 = 2.9f;
  float rn = mixf(g0, g1, S.prog), va = st.vy.a, kk = fminf(S.kick, 1);   // where the needle is
  float l1[3], l2[3], dn[3]; s3dPal(0.2f, 0.75f + kk * 0.25f, l1); s3dPal(0.65f, 0.65f + kk * 0.2f, l2); s3dPal(0.45f, 1, dn);
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
    float r = 0, g = 0, b = 0;
    for (int sy = 0; sy < 2; sy++) for (int sx = 0; sx < 2; sx++) {
      float px = x + 0.25f + sx * 0.5f - C, py = y + 0.25f + sy * 0.5f - C, d = hypotf(px, py), a = atan2f(py, px), c0, c1, c2;
      if (d > rim) { c0 = 6; c1 = 6; c2 = 8; }
      else if (d > rec) {                                           // the platter edge with its strobe dots
        bool dot = fract((a + va) / TAU * 18) < 0.4f; float k = kk * 100;
        if (dot) { c0 = 150 + k; c1 = 150 + k; c2 = 160 + kk * 90; } else { c0 = 45; c1 = 45; c2 = 52; }
      } else if (d > lab) {
        float e = fract((a + 2.36f) / PI_) - 0.5f, sheen = expf(-e * e * 40);   // light from two sides
        float groove = 0.75f + 0.25f * sinf(d * 11), gap = fabsf(fract(d / 1.15f) - 0.5f) < 0.06f ? 0.4f : 1;   // gaps between songs
        float v = (10 + sheen * 70 * groove) * gap; c0 = v; c1 = v; c2 = v * 1.15f;
        if (d > rn && d < g0 + 0.2f) { float k = 0.18f + sheen * 0.2f; c0 += dn[0] * k; c1 += dn[1] * k; c2 += dn[2] * k; }   // played
      } else if (d > 0.45f) { float* l = fract((a + va) / TAU) < 0.5f ? l1 : l2; c0 = l[0]; c1 = l[1]; c2 = l[2]; }   // the label turns
      else { c0 = c1 = c2 = 220; }
      r += c0; g += c1; b += c2;
    }
    put(x, y, r / 4, g / 4, b / 4);
  }
  // the tone arm: from its post (top right) to the needle, on the circle of radius rn
  const float px = 15.6f, py = 0.4f, L = 9.2f, dx = px - C, dy = py - C, d = hypotf(dx, dy);
  float a = (rn * rn - L * L + d * d) / (2 * d), h = sqrtf(fmaxf(0, rn * rn - a * a));
  float mx = C + dx * a / d, my = C + dy * a / d, nx = mx + h * dy / d, ny = my - h * dx / d;
  line(px, py, nx, ny, 190, 190, 200); line(px - 0.3f, py + 0.3f, nx, ny, 70, 70, 80);
  float nc[3]; s3dPal(0.45f, 1, nc); float k = 1 + kk; splat(nx, ny, nc[0] * k, nc[1] * k, nc[2] * k);
  splat(px - 0.4f, py + 0.4f, 120, 120, 130);
}

// ---------- SPIRO ----------
static void spiro(const S3D& S, S3DState& st) {
  auto& sp_ = st.sp;
  uint32_t seg = S.beat / 16;                                       // new wheels every 4 bars, by the golden ratio
  float tk = 0.18f + 0.64f * fract(seg * 0.618034f + 0.3f), td = 0.35f + 0.6f * fract(seg * 0.414214f + 0.1f);
  if (sp_.k <= 0) { sp_.k = tk; sp_.d = td; }
  float u = fminf(1, S.dt * 0.8f); sp_.k += (tk - sp_.k) * u; sp_.d += (td - sp_.d) * u;
  float fade = 0.965f - S.vol * 0.02f;                              // the trail fades
  for (int i = 0; i < 768; i++) sp_.trail[i] = (uint16_t)(sp_.trail[i] * fade);
  const int steps = 60; float spd = S.dt * (S.bpm / 60.f) * (4 + S.kick * 6);
  float r = sp_.k, dd = sp_.d * r, sc = 7.2f / (1 - r + dd), rot = S.t * 0.1f, cr = cosf(rot), sr = sinf(rot), v = 0.09f * (1 + S.kick * 0.8f) * 128;
  for (int i = 0; i < steps; i++) {
    sp_.a += spd / steps; if (sp_.a > 20000) sp_.a -= 20000;
    float t = sp_.a * 3, x = (1 - r) * cosf(t) + dd * cosf((1 - r) / r * t), y = (1 - r) * sinf(t) - dd * sinf((1 - r) / r * t);
    float q = x * cr - y * sr; y = x * sr + y * cr; x = q;
    float c[3]; s3dPal(fract(sp_.a * 0.05f) * 1.7f + sinf(t * 0.5f) * 0.23f, 1, c);
    float fx = C + x * sc, fy = C + y * sc; int x0 = (int)floorf(fx), y0 = (int)floorf(fy); float ax = fx - x0, ay = fy - y0;
    for (int k = 0; k < 4; k++) {
      int X = x0 + (k & 1), Y = y0 + (k >> 1); if ((unsigned)X > 15 || (unsigned)Y > 15) continue;
      float w = (k & 1 ? ax : 1 - ax) * (k >> 1 ? ay : 1 - ay) * v; uint16_t* p = sp_.trail + (Y * 16 + X) * 3;
      for (int j = 0; j < 3; j++) { float nv = p[j] + c[j] * w; p[j] = nv > 42000 ? 42000 : (uint16_t)nv; }
    }
  }
  for (int i = 0; i < 768; i++) s3dFb[i] = sp_.trail[i] / 128.f;
}

// ---------- QUASI ----------
static void quasi(const S3D& S, S3DState& st) {
  static const uint8_t seq[8] = {5, 7, 3, 9, 6, 11, 4, 8};
  int n = seq[(S.beat / 16) % 8] + (wn & 1);
  st.qs.p += S.dt * (S.bpm / 60.f) * (1.2f + S.kick * 3); if (st.qs.p > 1000 * TAU) st.qs.p -= 1000 * TAU;
  float f = 1.0f + 0.3f * sinf(S.t * 0.13f) + S.vol * 0.25f, rot = S.t * 0.05f;
  float dx[12], dy[12], ph[12];
  for (int k = 0; k < n; k++) { float a = k * PI_ / n + rot; dx[k] = cosf(a) * f; dy[k] = sinf(a) * f; ph[k] = st.qs.p * (1 + k * 0.37f / n) + k * S.t * 0.11f; }
  float c[3];
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
    float v = 0, px = x - C, py = y - C;
    for (int k = 0; k < n; k++) v += cosf(px * dx[k] + py * dy[k] + ph[k]);
    v = v / n * 0.5f + 0.5f;
    float k = clampf((v - 0.25f) * 1.6f, 0, 1), kk = k * k * (3 - 2 * k) * (0.8f + fminf(S.kick, 1.2f) * 0.3f);
    s3dPal(fract(v * 1.2f + S.t * 0.03f), fminf(1, kk), c); put(x, y, c[0], c[1], c[2]);
  }
}

// ---------- WHIRL ----------
static void whirl(const S3D& S, S3DState& st) {
  int m = 3 + (S.beat / 8) % 6;                                     // 3..8 sides, new every 2 bars
  st.wh.a += S.dt * (S.bpm / 60.f) * (0.35f + S.kick * 1.2f) * (((S.beat / 32) & 1) ? -1 : 1);
  if (fabsf(st.wh.a) > 1000 * TAU) st.wh.a = 0;
  float f = 0.13f + 0.12f * (0.5f + 0.5f * sinf(S.t * 0.37f)) + S.vol * 0.05f;   // how far along each edge the next polygon sits
  float P[8][2], Q[8][2], R0 = 7.6f * (1 + fminf(S.kick, 1.2f) * 0.06f);
  for (int i = 0; i < m; i++) { float a = st.wh.a + i * TAU / m; P[i][0] = C + cosf(a) * R0; P[i][1] = C + sinf(a) * R0; }
  int beatq = (int)floorf(S.bp * 4);
  for (int layer = 0; layer < 16; layer++) {
    float c[3]; s3dPal(fract(layer * 0.2f + S.t * 0.11f), 1, c);
    float v = (0.42f + ((layer & 3) == beatq ? S.kick * 0.5f : 0)) * (1 - layer * 0.03f);
    for (int i = 0; i < m; i++) { int j = (i + 1) % m; line(P[i][0], P[i][1], P[j][0], P[j][1], c[0] * v, c[1] * v, c[2] * v); }
    for (int i = 0; i < m; i++) { int j = (i + 1) % m; Q[i][0] = mixf(P[i][0], P[j][0], f); Q[i][1] = mixf(P[i][1], P[j][1], f); }
    memcpy(P, Q, sizeof(P));
    if (hypotf(P[0][0] - C, P[0][1] - C) < 1.0f) break;
  }
}

// ---------- RULES ----------
static void rules(const S3D& S, S3DState& st) {
  static const uint8_t RL[18] = {30, 90, 110, 150, 45, 73, 105, 54, 60, 126, 57, 22, 18, 182, 129, 225, 86, 89};
  auto& rl = st.rl;
  int32_t step = (int32_t)floorf((S.beat + S.bp) * 2);              // a new row every half beat
  if (step != rl.step || !rl.started) {
    bool first = !rl.started; rl.started = 1; rl.step = step;
    uint32_t bar = S.beat / 4;
    rl.rule = RL[(bar + (wcode[0] & 0xFF)) % 18];
    uint16_t cur = first ? (1 << 8) : rl.rows[0], nx = 0;
    if (first || cur == 0 || cur == 0xFFFF || (step % 32) == 0) {  // seed from the letters
      uint16_t cd = wcode[bar % wn]; cur ^= (uint16_t)(((cd ^ (cd >> 8)) & 0xFF) << 4);
    }
    for (int x = 0; x < 16; x++) {
      int l = (cur >> ((x + 15) & 15)) & 1, c = (cur >> x) & 1, r = (cur >> ((x + 1) & 15)) & 1;
      if ((rl.rule >> ((l << 2) | (c << 1) | r)) & 1) nx |= 1 << x;
    }
    memmove(rl.rows + 1, rl.rows, 15 * sizeof(uint16_t)); rl.rows[0] = nx;
    memmove(rl.age + 1, rl.age, 15 * sizeof(float)); rl.age[0] = 0;
  }
  for (int i = 0; i < 16; i++) rl.age[i] += S.dt;
  float hr = fract(rl.rule * 0.0137f), c[3];
  for (int y = 0; y < 16; y++) {
    s3dPal(fract(hr + y * 0.03f), 1, c); float v = 0.35f + 0.65f * (1 - y / 18.f);
    float fr = expf(-rl.age[y] * 3) * clampf(0.5f + S.kick * 0.5f, 0, 1);
    for (int x = 0; x < 16; x++) {
      if (!((rl.rows[y] >> x) & 1)) continue;
      put(x, y, mixf(c[0] * v, 255, fr), mixf(c[1] * v, 255, fr), mixf(c[2] * v, 255, fr));
    }
  }
}
}  // namespace s3d

// Draw scene which (0..S3D_COUNT-1) into fb (16x16x3 floats, 0..255).
static void s3dDraw(int which, const S3D& S, S3DState& st, float* fb) {
  using namespace s3d;
  s3dFb = fb;
  memset(fb, 0, 16 * 16 * 3 * sizeof(float));
  wn = 0;                                                           // the word's letters as 5x7, once a frame
  for (int i = 0; i < S.n && wn < 24; i++) { if (S.word[i] < 0) continue; s3dGlyph5(S.word[i], wc[wn]); wcode[wn] = s3dCode(S.word[i]); wn++; }
  if (!wn) { memset(wc[0], 0, 5); wcode[0] = 'A'; wn = 1; }
  if (S.letter >= 0) s3dGlyph5(S.letter, lc); else memset(lc, 0, 5);
  switch (which) {
    case 0: synthwave(S, st); break;
    case 1: hypercube(S); break;
    case 2: helix(S, st); break;
    case 3: globe(S, st); break;
    case 4: atom(S, st); break;
    case 5: cassette(S, st); break;
    case 6: vinyl(S, st); break;
    case 7: spiro(S, st); break;
    case 8: quasi(S, st); break;
    case 9: whirl(S, st); break;
    default: rules(S, st); break;
  }
}
