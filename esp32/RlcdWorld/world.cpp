// WORLD.EXE's world (see world.h). Everything is worked out in the planet's own frame (the city is built there); the
// camera is a free one (where it is over the planet, how high, which way it looks), its path planned from the score.
#include "world.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "font.h"
#include "gfx.h"
#include "notes.h"
#ifdef ARDUINO
#include <esp_heap_caps.h>
#endif

using namespace gfx;
using score::Score;

static const float PI = 3.14159265f, PI2 = 6.2831853f, DEG = 0.0174533f;
static inline float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static inline float ease(float v) { v = clamp01(v); return 1 - (1 - v) * (1 - v); }
static inline float easeInOut(float v) { v = clamp01(v); return v * v * (3 - 2 * v); }
static inline float easeIn3(float v) { v = clamp01(v); return v * v * v; }
static inline float wrapPi(float a) { while (a > PI) a -= PI2; while (a < -PI) a += PI2; return a; }
static inline uint32_t hash2(int x, int y) {
  uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return h ^ (h >> 16);
}
static inline float rnd01(int x, int y) { return (hash2(x, y) & 0xFFFF) / 65535.0f; }
static inline void pset(int x, int y, bool lit) {  // (inside the screen)
  uint8_t m = 0x80 >> (x & 7);
  uint8_t& b = fb[y * STRIDE + (x >> 3)];
  if (lit) b |= m;
  else b &= ~m;
}
static inline void dpx(int x, int y, float v) { if ((unsigned)x < (unsigned)W && (unsigned)y < (unsigned)H) pset(x, y, dith(x, y, v)); }
static inline void lpx(int x, int y) { if ((unsigned)x < (unsigned)W && (unsigned)y < (unsigned)H) pset(x, y, true); }
static inline void xpx(int x, int y) { if ((unsigned)x < (unsigned)W && (unsigned)y < (unsigned)H) pset(x, y, !get(x, y)); }
static void* big(size_t n) {
#ifdef ARDUINO
  void* p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM);
  if (p) return p;
#endif
  return malloc(n);
}
static inline float dot3(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static inline void dirOf(float lat, float lon, float* d) { d[0] = cosf(lat) * cosf(lon); d[1] = sinf(lat); d[2] = cosf(lat) * sinf(lon); }

// ================================================================ the camera
static const float R = 60, F = 430, CX = 200, CY = 150, NEAR = 0.8f;
struct Cam { float lat, lon, alt, head, tilt, roll; };  // over (lat, lon), alt above the ground; head 0 = north
static float M[3][3];    // planet frame -> view (rows: right, up, forward)
static float E[3];       // the eye (planet frame)
static float PW[3][3];   // planet -> world (the planet turns under the sky)
static float sunP[3], sunV[3];
static float camAlt = 270;

static void setCam(const Cam& c, float planetYaw) {
  float n[3], e[3], u[3];
  dirOf(c.lat, c.lon, n);
  e[0] = -sinf(c.lon); e[1] = 0; e[2] = cosf(c.lon);
  u[0] = -sinf(c.lat) * cosf(c.lon); u[1] = cosf(c.lat); u[2] = -sinf(c.lat) * sinf(c.lon);
  float h[3], f[3], r[3], up[3];
  for (int q = 0; q < 3; q++) h[q] = cosf(c.head) * u[q] + sinf(c.head) * e[q];
  for (int q = 0; q < 3; q++) f[q] = cosf(c.tilt) * h[q] + sinf(c.tilt) * n[q];
  r[0] = h[1] * n[2] - h[2] * n[1]; r[1] = h[2] * n[0] - h[0] * n[2]; r[2] = h[0] * n[1] - h[1] * n[0];
  up[0] = r[1] * f[2] - r[2] * f[1]; up[1] = r[2] * f[0] - r[0] * f[2]; up[2] = r[0] * f[1] - r[1] * f[0];
  float cr = cosf(c.roll), sr = sinf(c.roll);
  for (int q = 0; q < 3; q++) {
    M[0][q] = r[q] * cr + up[q] * sr;
    M[1][q] = up[q] * cr - r[q] * sr;
    M[2][q] = f[q];
  }
  for (int q = 0; q < 3; q++) E[q] = n[q] * (R + c.alt);
  camAlt = c.alt;
  float cp = cosf(planetYaw), sp = sinf(planetYaw);
  float P[3][3] = {{cp, 0, -sp}, {0, 1, 0}, {sp, 0, cp}};
  memcpy(PW, P, sizeof PW);
}
static inline void vdir(const float* d, float* v) {  // a direction (planet frame) into view
  v[0] = M[0][0] * d[0] + M[0][1] * d[1] + M[0][2] * d[2];
  v[1] = M[1][0] * d[0] + M[1][1] * d[1] + M[1][2] * d[2];
  v[2] = M[2][0] * d[0] + M[2][1] * d[1] + M[2][2] * d[2];
}
static inline void vpt(const float* p, float* v) {  // a point (planet frame) into view
  float d[3] = {p[0] - E[0], p[1] - E[1], p[2] - E[2]};
  vdir(d, v);
}
static inline void w2p(const float* w, float* p) {  // world -> planet frame
  p[0] = PW[0][0] * w[0] + PW[1][0] * w[1] + PW[2][0] * w[2];
  p[1] = PW[0][1] * w[0] + PW[1][1] * w[1] + PW[2][1] * w[2];
  p[2] = PW[0][2] * w[0] + PW[1][2] * w[1] + PW[2][2] * w[2];
}
static inline bool proj(const float* v, float& sx, float& sy) {
  if (v[2] < NEAR) return false;
  float s = F / v[2];
  sx = CX + v[0] * s;
  sy = CY - v[1] * s;
  return sx > -2000 && sx < 2400 && sy > -2000 && sy < 2300;
}
static bool behindPlanet(const float* p) {  // does the planet stand between the eye and p?
  float d[3] = {p[0] - E[0], p[1] - E[1], p[2] - E[2]};
  float a = dot3(d, d), b = dot3(E, d), c = dot3(E, E) - R * R;
  float disc = b * b - a * c;
  if (disc <= 0 || b >= 0) return false;
  float t = (-b - sqrtf(disc)) / a;
  return t > 0 && t < 1;
}

// ================================================================ built once (worldBegin)
static const int CM = 64;
static uint8_t* cube = nullptr;
static float vnoise(float x, float y, float z) {
  int xi = (int)floorf(x), yi = (int)floorf(y), zi = (int)floorf(z);
  float fx = x - xi, fy = y - yi, fz = z - zi;
  fx = fx * fx * (3 - 2 * fx);
  fy = fy * fy * (3 - 2 * fy);
  fz = fz * fz * (3 - 2 * fz);
  auto h = [&](int a, int b, int c) { return (hash2(a * 73 + c * 151, b * 197 + c * 31) & 0xFFFF) / 65535.0f; };
  float c00 = h(xi, yi, zi) + (h(xi + 1, yi, zi) - h(xi, yi, zi)) * fx;
  float c10 = h(xi, yi + 1, zi) + (h(xi + 1, yi + 1, zi) - h(xi, yi + 1, zi)) * fx;
  float c01 = h(xi, yi, zi + 1) + (h(xi + 1, yi, zi + 1) - h(xi, yi, zi + 1)) * fx;
  float c11 = h(xi, yi + 1, zi + 1) + (h(xi + 1, yi + 1, zi + 1) - h(xi, yi + 1, zi + 1)) * fx;
  float c0 = c00 + (c10 - c00) * fy, c1 = c01 + (c11 - c01) * fy;
  return c0 + (c1 - c0) * fz;
}
static float landNoise(float x, float y, float z) {
  return 0.72f * vnoise(x * 1.7f + 7, y * 1.7f + 3, z * 1.7f + 11) + 0.28f * vnoise(x * 4.1f + 1, y * 4.1f + 9, z * 4.1f + 5);
}
static inline int cubeIdx(float x, float y, float z) {
  float ax = fabsf(x), ay = fabsf(y), az = fabsf(z), u, v;
  int f;
  if (ax >= ay && ax >= az) { f = x > 0 ? 0 : 1; float k = 1 / ax; u = z * k; v = y * k; }
  else if (ay >= az) { f = y > 0 ? 2 : 3; float k = 1 / ay; u = x * k; v = z * k; }
  else { f = z > 0 ? 4 : 5; float k = 1 / az; u = x * k; v = y * k; }
  int iu = (int)((u + 1) * (0.5f * CM)), iv = (int)((v + 1) * (0.5f * CM));
  if (iu > CM - 1) iu = CM - 1;
  if (iv > CM - 1) iv = CM - 1;
  if (iu < 0) iu = 0;
  if (iv < 0) iv = 0;
  return (f * CM + iv) * CM + iu;
}
static void buildCube() {
  for (int f = 0; f < 6; f++)
    for (int iv = 0; iv < CM; iv++)
      for (int iu = 0; iu < CM; iu++) {
        float u = (iu + 0.5f) / CM * 2 - 1, v = (iv + 0.5f) / CM * 2 - 1, d[3];
        switch (f) {
          case 0: d[0] = 1; d[1] = v; d[2] = u; break;
          case 1: d[0] = -1; d[1] = v; d[2] = u; break;
          case 2: d[0] = u; d[1] = 1; d[2] = v; break;
          case 3: d[0] = u; d[1] = -1; d[2] = v; break;
          case 4: d[0] = u; d[1] = v; d[2] = 1; break;
          default: d[0] = u; d[1] = v; d[2] = -1; break;
        }
        float l = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        float n = landNoise(d[0] / l, d[1] / l, d[2] / l);
        int q = (int)((n - 0.5f) * 2.2f * 127 + 128);
        cube[(f * CM + iv) * CM + iu] = (uint8_t)(q < 0 ? 0 : q > 255 ? 255 : q);
      }
}
static inline bool isLandDir(float x, float y, float z) { return cube[cubeIdx(x, y, z)] > 128; }

// the plots: NLAT x NLON (street = meridian j, row = latitude i, -60..+60 degrees), each built once in the planet frame
static const int NLAT = 14, NLON = 36;
static const float LAT0 = -60 * DEG, LAT1 = 60 * DEG, HMAX = 24;
struct Cell {
  float b[4][3];  // the foundation's corners: -e-u, +e-u, -e+u, +e+u
  float n[3], e[3], u[3];
  float hr;
  bool land, board;  // board: its walls are LED screens (a live spectrum)
};
static Cell* plots = nullptr;
static float stars[180][3];
static bool begun = false;
static inline float latOf(int i) { return LAT0 + (i + 0.5f) * (LAT1 - LAT0) / NLAT; }
static inline float lonOf(int j) { return (j + 0.5f) * PI2 / NLON; }
static inline int groupOf(int i) {
  float d = fabsf(i - (NLAT - 1) * 0.5f);
  int g = (int)((d - 0.5f) / 6.0f * 15.0f + 0.5f);
  return g < 0 ? 0 : g > 15 ? 15 : g;
}
static void buildCells() {
  plots = (Cell*)big(sizeof(Cell) * NLAT * NLON);
  const float dLat = (LAT1 - LAT0) / NLAT, dLon = PI2 / NLON;
  for (int i = 0; i < NLAT; i++)
    for (int j = 0; j < NLON; j++) {
      Cell& c = plots[i * NLON + j];
      float phi = latOf(i), lam = lonOf(j);
      dirOf(phi, lam, c.n);
      c.e[0] = -sinf(lam); c.e[1] = 0; c.e[2] = cosf(lam);
      c.u[0] = -sinf(phi) * cosf(lam); c.u[1] = cosf(phi); c.u[2] = -sinf(phi) * sinf(lam);
      float we = 0.40f * dLon * R * cosf(phi) * (0.8f + 0.4f * rnd01(i, j));
      float wn = 0.36f * dLat * R * (0.75f + 0.25f * rnd01(j, i + 50));  // (the equator stays open: a street to fly down)
      for (int k = 0; k < 4; k++) {
        float se = (k & 1) ? 1 : -1, sn = (k & 2) ? 1 : -1;
        for (int q = 0; q < 3; q++) c.b[k][q] = c.n[q] * (R - 0.4f) + c.e[q] * we * se + c.u[q] * wn * sn;
      }
      c.hr = 0.65f + 0.7f * rnd01(i * 7 + 3, j * 13 + 1);
      c.land = isLandDir(c.n[0], c.n[1], c.n[2]);
      c.board = rnd01(i * 3 + 11, j * 5 + 7) < 0.35f;
    }
}
void worldBegin() {
  if (begun) return;
  cube = (uint8_t*)big(6 * CM * CM);
  buildCube();
  buildCells();
  for (int k = 0; k < 180; k++) {
    float u = rnd01(k, 1) * 2 - 1, an = rnd01(k, 2) * PI2, rr = sqrtf(1 - u * u);
    stars[k][0] = rr * cosf(an);
    stars[k][1] = u;
    stars[k][2] = rr * sinf(an);
  }
  begun = true;
}

// ================================================================ the plan: streets
enum Mach : uint8_t { MA_NONE, MA_MAST, MA_PUMP, MA_TURBINE, MA_RADAR };
struct Street {
  bool known = false;
  float h[NLAT];
  uint8_t mach = MA_NONE, mrow = 0;
  int beats = 0;
  float level = 0;
};
static Street street[NLON];
static const Score* sc = nullptr;
static uint32_t scGen = 0xFFFFFFFF;
static float planDur = 0, planScanned = -1;
static float* cumE = nullptr;
static int cumN = 0;
static float liveH[NLAT];
static int liveStreet = -1;
void worldSetScore(const Score* s) { sc = s; }

static float songLen(const WorldInfo& w) {
  if (sc && sc->done) return sc->duration;
  float d = w.duration;
  if (sc && sc->scanned > d) d = sc->scanned + 5;
  return d > 5 ? d : 240;
}
static void planStreet(int j) {
  Street& s = street[j];
  const float t0 = j * planDur / NLON, t1 = (j + 1) * planDur / NLON;
  int f0 = (int)(t0 * score::FPS), f1 = (int)(t1 * score::FPS);
  if (f1 > sc->nFrames) f1 = sc->nFrames;
  float sum[score::BANDS] = {}, lv = 0;
  int n = 0;
  for (int f = f0; f < f1; f++, n++) {
    const score::Frame& fr = sc->frame[f];
    for (int g = 0; g < score::BANDS; g++) sum[g] += fr.band[g];
    lv += fr.level;
  }
  float m[score::BANDS];
  for (int g = 0; g < score::BANDS; g++) m[g] = n ? sum[g] / (255.0f * n) : 0;
  s.level = n ? lv / (255.0f * n) : 0;
  // the bands are gained to fill their scale; the loudness is not: a quiet part builds low
  const float loud = 0.25f + 0.75f * clamp01((s.level - 0.40f) / 0.50f);
  for (int i = 0; i < NLAT; i++) {
    int g = groupOf(i);
    float v = 0.5f * m[g] + 0.25f * m[g > 0 ? g - 1 : g] + 0.25f * m[g < 15 ? g + 1 : g];
    float k = clamp01((v - 0.18f) / 0.55f);
    s.h[i] = HMAX * (0.10f + 0.90f * powf(k, 1.3f)) * loud;
  }
  s.beats = sc->beatsUpTo(t1) - sc->beatsUpTo(t0);
  float bass = (m[0] + m[1] + m[2] + m[3]) / 4, mid = (m[5] + m[6] + m[7] + m[8] + m[9]) / 5, tre = (m[11] + m[12] + m[13] + m[14] + m[15]) / 5;
  float beatRate = s.beats / fmaxf(0.5f, t1 - t0);
  s.mach = MA_NONE;
  if (rnd01(j, 777) < 0.55f && n > 0) {
    float sc4[5] = {0, beatRate * 0.22f, bass, mid * 1.05f, tre * 1.15f};
    int best = 1;
    for (int q = 2; q < 5; q++) if (sc4[q] > sc4[best]) best = q;
    int want = best == MA_PUMP ? 9 : best == MA_TURBINE ? 3 : best == MA_RADAR ? 1 : 11;
    int row = -1;
    for (int d = 0; d < NLAT && row < 0; d++)
      for (int sgn = -1; sgn <= 1 && row < 0; sgn += 2) {
        int i = want + sgn * d;
        if (rnd01(j, 31) < 0.5f) i = NLAT - 1 - i;
        if (i >= 0 && i < NLAT && i != 6 && i != 7 && plots[i * NLON + j].land) row = i;  // (not by the equator's street)
      }
    if (row >= 0) { s.mach = (uint8_t)best; s.mrow = (uint8_t)row; }
  }
  s.known = true;
}

// ================================================================ the plan: moments and the camera's shots
// Moments are found in the song's loudness (from the score): DROPS (it gets much louder at once), BREAKS (much quieter),
// and the CLIMAX (the drop with the loudest seconds after it). Each gets a shot: the camera dives in during the build
// before a drop and is low over the city on it; on the climax it flies down the equator's street between the
// buildings; on a break it pulls back wide; at the end it leaves the finished planet.
enum Shot : uint8_t { S_FAR, S_ORBIT, S_WIDE, S_SWEEP, S_FLY, S_RUN };
enum Mom : uint8_t { M_DROP, M_BREAK, M_CLIMAX };
struct ShotK { float t0, pre, post; uint8_t type; bool easeIn; float latC, dir, alt; };
struct Moment { float t; uint8_t kind; float power; };
static ShotK shots[48];
static int nShots = 0;
static Moment moms[16];
static int nMom = 0;
static bool shotsDone = false;

static float avgE(float a, float b) {  // the song's mean loudness from a to b (0..1)
  if (!cumE || cumN < 2) return 0.4f;
  int ia = (int)(a * score::FPS), ib = (int)(b * score::FPS);
  if (ia < 0) ia = 0;
  if (ib > cumN) ib = cumN;
  if (ib <= ia) return 0;
  return (cumE[ib] - cumE[ia]) * score::FPS / (ib - ia);
}
static float cumAt(float t) {
  if (!cumE || cumN < 1) return t * 0.4f;
  float f = t * score::FPS;
  if (f <= 0) return 0;
  if (f >= cumN) return cumE[cumN] + (t - (float)cumN / score::FPS) * 0.4f;
  int i = (int)f;
  return cumE[i] + (cumE[i + 1] - cumE[i]) * (f - i);
}
static float snapBeat(float t) {
  if (!sc || !sc->nBeats) return t;
  int i = sc->beatsUpTo(t);
  float best = t, bd = 1e9f;
  for (int q = i - 1; q <= i; q++)
    if (q >= 0 && q < sc->nBeats && fabsf(sc->beat[q] - t) < bd) { bd = fabsf(sc->beat[q] - t); best = sc->beat[q]; }
  return bd < 0.6f ? best : t;
}
static void addShot(float t0, uint8_t type, float pre, float post, bool easeIn, float latC = 0, float dir = -1, float alt = 0) {
  if (nShots >= 48) return;
  if (nShots) {  // its transition must not start before the last one has finished
    const ShotK& p = shots[nShots - 1];
    float room = t0 - (p.t0 + p.post) - 0.2f;
    if (room < 0.3f) { if (t0 - p.t0 < 1.0f) return; pre = 0.3f; }
    else if (pre > room) pre = room;
  }
  shots[nShots++] = {t0, pre, post, type, easeIn, latC, dir, alt};
}
// a flight's path: dir -1 west / +1 east along latitude latC from lonA to lonB, or dir 0: north along longitude lonA,
// from latitude latC to latC + span. How much city it passes (the plots near the path, their planned heights) and the
// tallest building under it.
static void flyRate(float dir, float latC, float lonA, float lonB, float span, float& score, float& top) {
  score = 0;
  top = 6;
  for (int j = 0; j < NLON; j++) {
    if (!street[j].known) continue;
    float lj = lonOf(j);
    bool inside;
    if (dir == 0) inside = fabsf(wrapPi(lj - lonA)) < 0.75f * PI2 / NLON;
    else {
      float a = wrapPi(lj - lonA), b = wrapPi(lonB - lonA);
      inside = b >= 0 ? (a >= -0.2f && a <= b + 0.2f) : (a <= 0.2f && a >= b - 0.2f);
    }
    if (!inside) continue;
    for (int i = 0; i < NLAT; i++) {
      const Cell& c = plots[i * NLON + j];
      if (!c.land) continue;
      float li = latOf(i);
      bool near = dir == 0 ? (li >= latC - 0.1f && li <= latC + span + 0.1f) : fabsf(li - latC) < 12 * DEG;
      if (!near) continue;
      float h = street[j].h[i] * c.hr;
      score += h;
      top = fmaxf(top, h);
    }
  }
}
static void planShots() {
  nShots = 0;
  nMom = 0;
  const float D = planDur;
  addShot(0, S_FAR, 0, 0, false);
  addShot(1.0f, S_ORBIT, 0, 5.5f, false);
  if (!sc || !sc->done || cumN < 40 || D < 20) { shotsDone = sc && sc->done; return; }
  // loudness: the song's mean and top, the jump at each moment (2 s after against 2 s before)
  float mean = avgE(0, D), top = 0;
  for (float t = 1; t < D - 1; t += 0.5f) top = fmaxf(top, avgE(t - 1, t + 1));
  const float thr = fmaxf(0.05f, 0.30f * (top - mean));
  struct Cand { float t, j; };
  static Cand up[96], dn[96];
  int nu = 0, nd = 0;
  float prevJ = 0, prev2 = 0;
  for (float t = 2; t < D - 2 && (nu < 96 && nd < 96); t += 0.25f) {
    float j = avgE(t, t + 2) - avgE(t - 2, t);
    if (prevJ > prev2 && prevJ >= j && prevJ > thr && avgE(t, t + 3) > mean * 0.95f) up[nu++] = {t - 0.25f, prevJ};
    if (prevJ < prev2 && prevJ <= j && prevJ < -thr && avgE(t, t + 3) < mean) dn[nd++] = {t - 0.25f, -prevJ};
    prev2 = prevJ;
    prevJ = j;
  }
  auto pick = [&](Cand* c, int n, uint8_t kind, int maxN, float gap) {
    for (int a = 1; a < n; a++) for (int b = a; b > 0 && c[b].j > c[b - 1].j; b--) { Cand x = c[b]; c[b] = c[b - 1]; c[b - 1] = x; }
    int got = 0;
    for (int a = 0; a < n && got < maxN && nMom < 16; a++) {
      float t = snapBeat(c[a].t);
      if (t < 5 || t > D - 12) continue;
      bool near = false;
      for (int q = 0; q < nMom; q++) if (fabsf(moms[q].t - t) < gap) near = true;
      if (near) continue;
      moms[nMom++] = {t, kind, c[a].j};
      got++;
    }
  };
  pick(up, nu, M_DROP, 6, 15);
  pick(dn, nd, M_BREAK, 4, 12);
  for (int a = 1; a < nMom; a++) for (int b = a; b > 0 && moms[b].t < moms[b - 1].t; b--) { Moment x = moms[b]; moms[b] = moms[b - 1]; moms[b - 1] = x; }
  int climax = -1;
  float best = -1;
  for (int q = 0; q < nMom; q++)
    if (moms[q].kind == M_DROP) { float v = avgE(moms[q].t, moms[q].t + 8); if (v > best) { best = v; climax = q; } }
  if (climax >= 0) moms[climax].kind = M_CLIMAX;
  // the shots, in time
  int flyVariant = 0;  // (the last flight's kind, + 3 once there was one)
  float lastEnd = 6.5f;
  for (int q = 0; q < nMom; q++) {
    const Moment& m = moms[q];
    float next = q + 1 < nMom ? moms[q + 1].t : D - 9;
    if (lastEnd < m.t - 34) {  // a long stretch with nothing: a sweep over the city, for a change
      float ts = snapBeat((lastEnd + m.t) * 0.5f - 5);
      addShot(ts, S_SWEEP, 3, 3, false);
      addShot(ts + 10, S_ORBIT, 0, 3.5f, false);
    }
    if (m.kind == M_BREAK) {
      addShot(m.t, S_WIDE, 0.5f, 4, false);
      float e = fminf(next - 1, m.t + 12);
      addShot(e, S_ORBIT, 0, 3, false);
      lastEnd = e;
      continue;
    }
    // a drop: the dive takes the build before it (up to 6 s), it arrives on the drop
    float len = 6;
    while (len < 14 && m.t + len < next - 2 && avgE(m.t + len, m.t + len + 1) > mean * 0.95f) len += 1;
    if (m.t + len > D - 10) len = fmaxf(3, D - 10 - m.t);
    float pre = 6;
    if (m.kind == M_CLIMAX) {
      addShot(m.t, S_RUN, pre, 0.25f, true);
    } else {
      // the flight over the most city: along a latitude (west over what is built, east over the plan), or north
      // over the streets being built; not the same kind twice in a row
      float l0 = PI2 * m.t / D, bestS = -1, bestLat = 20 * DEG, bestDir = -1, bestTop = 20;
      for (int dk = 0; dk < 3; dk++) {
        float dir = dk == 0 ? -1.0f : dk == 1 ? 1.0f : 0.0f;
        if (flyVariant >= 3 && dk == flyVariant % 3) continue;
        for (int lk = 0; lk < (dir == 0 ? 1 : 9); lk++) {
          float latC = dir == 0 ? -0.65f : (-40 + 10 * lk) * DEG;
          float lonA, lonB, span = 0;
          if (dir == 0) { lonA = lonOf((int)(m.t / D * NLON)) - 0.5f * PI2 / NLON; lonB = lonA; span = 0.11f * len; }
          else { lonA = l0 + (dir < 0 ? 0.08f : -0.12f); lonB = lonA + dir * 0.085f * len; }
          if (fabsf(latC) < 6 * DEG) continue;  // (the equator's street is for the climax)
          float scr, top;
          flyRate(dir, latC, lonA, lonB, span, scr, top);
          if (dir == 0) scr *= 1.4f;  // (flying over the building going on: worth more)
          if (dir > 0) scr *= 0.6f;   // (the plan is only outlines)
          if (scr > bestS) { bestS = scr; bestLat = latC; bestDir = dir; bestTop = top; }
        }
      }
      flyVariant = bestDir < 0 ? 0 : bestDir > 0 ? 1 : 2;
      flyVariant += 3;
      addShot(m.t, S_FLY, pre, 0.25f, true, bestLat, bestDir, bestTop + 7);
    }
    addShot(m.t + len, S_ORBIT, 0, 3.5f, false);
    lastEnd = m.t + len;
  }
  if (lastEnd < D - 9 - 34) {
    float ts = snapBeat((lastEnd + D - 9) * 0.5f - 5);
    addShot(ts, S_SWEEP, 3, 3, false);
    addShot(ts + 10, S_ORBIT, 0, 3.5f, false);
  }
  addShot(fmaxf(D - 9, lastEnd + 1.5f), S_FAR, 0, 8, false);
  shotsDone = true;
}

static float lamNow(float T) { return PI2 * T / (planDur > 0 ? planDur : 240); }
static Cam shotCam(const ShotK& s, float T) {
  const float ln = lamNow(T);
  Cam c = {0.30f + 0.06f * sinf(T * 0.09f), ln - 40 * DEG, 270, 0, -PI / 2, 0};
  switch (s.type) {
    case S_ORBIT: break;
    case S_FAR: c.lat = 0.42f; c.alt = 620; break;
    case S_WIDE: c.lat = 0.52f + 0.06f * sinf(T * 0.07f); c.lon += 0.03f * (T - s.t0); c.alt = 390; break;
    case S_SWEEP: c.lat = 0.30f; c.lon = ln - 25 * DEG - 0.035f * (T - s.t0); c.alt = 70; c.head = -PI / 2; c.tilt = -1.2f; break;
    case S_FLY: {
      float u = T - s.t0, l0 = lamNow(s.t0);
      if (s.dir == 0) {  // north, between the street being built and the one before it
        int nowJ = (int)(s.t0 / (planDur > 0 ? planDur : 240) * NLON);
        c.lon = lonOf(nowJ) - 0.5f * PI2 / NLON + 0.02f * sinf(0.6f * u);
        c.lat = s.latC + 0.11f * u;
        c.head = 0.02f * 0.6f * cosf(0.6f * u) * 8;
        c.roll = -c.head * 0.8f;
        c.alt = s.alt + 2 * sinf(0.8f * u);
        c.tilt = -(acosf(R / (R + c.alt)) + 0.06f);  // (the planet is small: its horizon is far down; look at it)
        break;
      }
      c.lon = l0 + (s.dir < 0 ? 0.08f : -0.12f) + s.dir * 0.085f * u;
      c.lat = s.latC + 0.09f * sinf(0.55f * u);
      float dlat = 0.09f * 0.55f * cosf(0.55f * u), dlon = 0.085f * cosf(c.lat);
      float phi = atan2f(dlat, dlon);
      c.head = s.dir < 0 ? -PI / 2 + phi : PI / 2 - phi;
      c.roll = -0.9f * phi * (s.dir < 0 ? 1 : -1);
      c.alt = s.alt + 2 * sinf(0.8f * u);
      c.tilt = -(acosf(R / (R + c.alt)) + 0.06f);
      break;
    }
    case S_RUN: {
      float u = T - s.t0, l0 = lamNow(s.t0);
      c.lat = 0;
      c.lon = l0 + 0.10f - 0.10f * u;
      c.alt = 3.4f;
      c.head = -PI / 2;
      c.tilt = -(acosf(R / (R + c.alt)) - 0.04f);
      c.roll = 0;
      break;
    }
  }
  return c;
}
static Cam mixCam(const Cam& a, const Cam& b, float w, float wp) {  // wp: for where it is (w: how high, how it looks)
  Cam c;
  c.lat = a.lat + (b.lat - a.lat) * wp;
  c.lon = a.lon + wrapPi(b.lon - a.lon) * wp;
  c.alt = expf(logf(fmaxf(a.alt, 0.5f)) + (logf(fmaxf(b.alt, 0.5f)) - logf(fmaxf(a.alt, 0.5f))) * w);
  c.head = a.head + wrapPi(b.head - a.head) * wp;
  c.tilt = a.tilt + (b.tilt - a.tilt) * w;
  c.roll = a.roll + (b.roll - a.roll) * w;
  return c;
}
static float diveAmt = 0;  // how far into a dive (0..1), for the shake
static Cam camAt(float T) {
  diveAmt = 0;
  if (nShots == 0) { ShotK o = {0, 0, 0, S_ORBIT, false, 0, 0, 0}; return shotCam(o, T); }
  int k = 0;
  while (k + 1 < nShots && T >= shots[k + 1].t0 - shots[k + 1].pre) k++;
  const ShotK& s = shots[k];
  Cam c = shotCam(s, T);
  if (k > 0 && T < s.t0 + s.post) {
    float span = s.pre + s.post;
    float w0 = span > 0 ? (T - (s.t0 - s.pre)) / span : 1;
    float w = s.easeIn ? easeIn3(w0) : easeInOut(w0);
    float wp = s.easeIn ? easeInOut(w0 * 1.5f) : w;  // a dive: over the place first, then down
    if (s.easeIn) diveAmt = clamp01((T - (s.t0 - s.pre)) / fmaxf(0.01f, s.pre));
    c = mixCam(shotCam(shots[k - 1], T), c, w, wp);
  }
  return c;
}

static void planUpdate(const WorldInfo& w) {
  if (!sc) {
    if (scGen != 0xFFFFFFFEu) {
      scGen = 0xFFFFFFFEu;
      for (int j = 0; j < NLON; j++) street[j].known = false;
      cumN = 0;
      liveStreet = -1;
      nShots = 0;
      nMom = 0;
      shotsDone = false;
    }
    planDur = songLen(w);
    if (nShots == 0) planShots();
    return;
  }
  bool fresh = sc->gen != scGen;
  float dur = songLen(w);
  if (fresh || fabsf(dur - planDur) > 0.5f) {
    scGen = sc->gen;
    planDur = dur;
    for (int j = 0; j < NLON; j++) street[j].known = false;
    planScanned = -1;
    cumN = 0;
    liveStreet = -1;
    nShots = 0;
    shotsDone = false;
  }
  if (!cumE) cumE = (float*)big(sizeof(float) * (score::MAX_FRAMES + 1));
  if (cumE) {
    const int nf = sc->nFrames;
    if (cumN == 0) cumE[0] = 0;
    // the song's drive: its loudness and its bass (a drop is mostly the kick and the bass coming in)
    for (; cumN < nf; cumN++)
      cumE[cumN + 1] = cumE[cumN] + (0.4f * sc->frame[cumN].level + 0.6f * sc->frame[cumN].bass) / 255.0f / score::FPS;
  }
  if (sc->scanned != planScanned) {
    planScanned = sc->scanned;
    for (int j = 0; j < NLON; j++)
      if (!street[j].known && (sc->done || sc->scanned >= (j + 1) * planDur / NLON)) planStreet(j);
  }
  if (!shotsDone || nShots == 0) planShots();
}

// ================================================================ the live spectrum, filtered (the textures)
// smooth: fast up, slow down; peak: holds a moment, then falls; hist: a spectrogram, 64 columns of 16 bands
static float smooth[48], peak[48], peakHold[48];
static const int HISTN = 64;
static uint8_t hist[HISTN][16];
static int histHead = 0;
static float histT = 0;
static void liveUpdate(const AudioFrame& a, bool on, float dt) {
  for (int b = 0; b < 48; b++) {
    float v = on ? a.band[b] : 0;
    smooth[b] += (v - smooth[b]) * (v > smooth[b] ? fminf(1, dt * 30) : fminf(1, dt * 5));
    if (smooth[b] >= peak[b]) { peak[b] = smooth[b]; peakHold[b] = 0.35f; }
    else if ((peakHold[b] -= dt) < 0) peak[b] = fmaxf(0, peak[b] - dt * 0.7f);
  }
  histT += dt;
  if (histT >= 0.1f) {
    histT = 0;
    histHead = (histHead + 1) % HISTN;
    for (int g = 0; g < 16; g++) hist[histHead][g] = (uint8_t)(255 * clamp01(fmaxf(smooth[3 * g], smooth[3 * g + 1])));
  }
}

// ================================================================ drawing
// the dither patterns: for each row of the 8x8 Bayer matrix and each of 65 levels, the 8 pixels as one byte
static uint8_t patT[8][65];
static bool patReady = false;
static void makePat() {
  for (int r = 0; r < 8; r++)
    for (int L = 0; L <= 64; L++) {
      uint8_t p = 0;
      for (int i = 0; i < 8; i++) if (bayer(i, r) < L) p |= 0x80 >> i;
      patT[r][L] = p;
    }
  patReady = true;
}
static inline void span(int y, int xa, int xb, uint8_t pat) {  // pixels xa..xb of row y, in a pattern
  uint8_t* row = fb + y * STRIDE;
  int b0 = xa >> 3, b1 = xb >> 3;
  uint8_t m0 = 0xFF >> (xa & 7), m1 = (uint8_t)(0xFF << (7 - (xb & 7)));
  if (b0 == b1) { uint8_t m = m0 & m1; row[b0] = (row[b0] & ~m) | (pat & m); return; }
  row[b0] = (row[b0] & ~m0) | (pat & m0);
  for (int k = b0 + 1; k < b1; k++) row[k] = pat;
  row[b1] = (row[b1] & ~m1) | (pat & m1);
}
static void tri(float ax, float ay, float bx, float by, float cx, float cy, float v) {
  float area = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
  if (fabsf(area) < 0.2f) return;
  if (area < 0) { float t = bx; bx = cx; cx = t; t = by; by = cy; cy = t; }
  int y0 = (int)floorf(fminf(ay, fminf(by, cy))), y1 = (int)ceilf(fmaxf(ay, fmaxf(by, cy)));
  if (y0 < 0) y0 = 0;
  if (y1 > H - 1) y1 = H - 1;
  if (y0 > y1) return;
  if (!patReady) makePat();
  int L = (int)(v * 64 + 0.5f);
  if (L < 0) L = 0;
  if (L > 64) L = 64;
  // the three edges (inside: A*(x - x0) + B*(y - y0) >= 0); for each row, where each lets the pixels start or stop
  const float ex[3] = {ax, bx, cx}, ey[3] = {ay, by, cy};
  float A[3], B[3];
  for (int k = 0; k < 3; k++) {
    int n = (k + 1) % 3;
    A[k] = -(ey[n] - ey[k]);
    B[k] = ex[n] - ex[k];
  }
  for (int y = y0; y <= y1; y++) {
    float py = y + 0.5f, lo = 0, hi = W - 1;
    bool none = false;
    for (int k = 0; k < 3 && !none; k++) {
      float c = B[k] * (py - ey[k]);
      if (A[k] > 1e-6f) { float x = ex[k] - c / A[k] - 0.5f; if (x > lo) lo = x; }       // x + 0.5 >= ex - c / A
      else if (A[k] < -1e-6f) { float x = ex[k] - c / A[k] - 0.5f; if (x < hi) hi = x; }
      else if (c < 0) none = true;
    }
    if (none) continue;
    int xa = (int)ceilf(lo), xb = (int)floorf(hi);
    if (xa < 0) xa = 0;
    if (xb > W - 1) xb = W - 1;
    if (xa > xb) continue;
    span(y, xa, xb, patT[y & 7][L]);
  }
}
// a polygon in view space, cut at the near plane, filled
static void fillPoly(const float (*v)[3], int n, float val) {
  float c[12][3];
  int m = 0;
  for (int i = 0; i < n && m < 11; i++) {
    const float* a = v[i];
    const float* b = v[(i + 1) % n];
    bool ina = a[2] >= NEAR, inb = b[2] >= NEAR;
    if (ina) { memcpy(c[m++], a, sizeof c[0]); }
    if (ina != inb) {
      float t = (NEAR - a[2]) / (b[2] - a[2]);
      for (int q = 0; q < 3; q++) c[m][q] = a[q] + (b[q] - a[q]) * t;
      m++;
    }
  }
  if (m < 3) return;
  float sx[12], sy[12];
  for (int i = 0; i < m; i++) { float s = F / c[i][2]; sx[i] = CX + c[i][0] * s; sy[i] = CY - c[i][1] * s; }
  for (int i = 1; i + 1 < m; i++) tri(sx[0], sy[0], sx[i], sy[i], sx[i + 1], sy[i + 1], val);
}
static bool clipSeg(float* a, float* b) {  // a segment in view space, cut at the near plane
  bool ina = a[2] >= NEAR, inb = b[2] >= NEAR;
  if (!ina && !inb) return false;
  if (ina && inb) return true;
  float t = (NEAR - a[2]) / (b[2] - a[2]);
  float* o = ina ? b : a;
  for (int q = 0; q < 3; q++) o[q] = a[q] + (b[q] - a[q]) * t;
  return true;
}
static void disc(float cx, float cy, float r, float v) {
  for (int y = (int)(cy - r - 1); y <= (int)(cy + r + 1); y++)
    for (int x = (int)(cx - r - 1); x <= (int)(cx + r + 1); x++) {
      float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
      if (dx * dx + dy * dy <= r * r) dpx(x, y, v);
    }
}
static void lineS(float x0, float y0, float x1, float y1, int mode, int every = 1, int ph = 0) {
  // mode 0: light, 1: outlined (light with a dark edge), 2: inverted
  float dx = x1 - x0, dy = y1 - y0, len = fmaxf(fabsf(dx), fabsf(dy));
  if (len > 1200) return;
  int n = (int)len;
  for (int pass = mode == 1 ? 0 : 1; pass < 2; pass++)
    for (int k = 0; k <= n; k++) {
      if (every > 1 && (k + ph) % every) continue;
      float a = n ? (float)k / n : 0;
      int x = (int)(x0 + dx * a), y = (int)(y0 + dy * a);
      if (pass == 0) {
        for (int q = 0; q < 4; q++) {
          int xx = x + (q == 0) - (q == 1), yy = y + (q == 2) - (q == 3);
          if ((unsigned)xx < (unsigned)W && (unsigned)yy < (unsigned)H) pset(xx, yy, false);
        }
      } else if ((unsigned)x < (unsigned)W && (unsigned)y < (unsigned)H) {
        if (mode == 2) pset(x, y, !get(x, y));
        else pset(x, y, true);
      }
    }
}
static void line3(const float* pa, const float* pb, int mode, int every = 1, int ph = 0) {  // planet-frame points
  float a[3], b[3], ax, ay, bx, by;
  vpt(pa, a);
  vpt(pb, b);
  if (!clipSeg(a, b)) return;
  if (!proj(a, ax, ay) || !proj(b, bx, by)) return;
  lineS(ax, ay, bx, by, mode, every, ph);
}

// ================================================================ the planet (a ray for each pixel)
static void drawPlanet(float T) {
  const bool half = camAlt < 150;
  const int st = half ? 2 : 1;
  const float c = dot3(E, E) - R * R, E2 = dot3(E, E);
  const float* r = M[0];
  const float* up = M[1];
  const float* f = M[2];
  const float ln = lamNow(T);
  for (int y = 0; y < H; y += st) {
    float Y = y + 0.5f * st - CY, X = 0.5f * st - CX;
    float d[3] = {f[0] * F + r[0] * X - up[0] * Y, f[1] * F + r[1] * X - up[1] * Y, f[2] * F + r[2] * X - up[2] * Y};
    const float sx = r[0] * st, sy = r[1] * st, sz = r[2] * st;
    for (int x = 0; x < W; x += st, d[0] += sx, d[1] += sy, d[2] += sz) {
      float b = E[0] * d[0] + E[1] * d[1] + E[2] * d[2];
      if (b >= 0) continue;
      float a = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
      float disc = b * b - a * c;
      float v;
      if (disc < 0) {  // past the planet: the atmosphere's glow near its edge
        float dmin2 = E2 - b * b / a;
        float dm = sqrtf(dmin2) - R;
        if (dm > 7) continue;
        float tq = -b / a, q[3] = {E[0] + tq * d[0], E[1] + tq * d[1], E[2] + tq * d[2]};
        float s = dot3(q, sunP) / sqrtf(dmin2);
        v = (1 - dm / 7) * (0.12f + 0.5f * clamp01(s + 0.3f));
        if (v < 0.03f) continue;
      } else {
        float t = (-b - sqrtf(disc)) / a;
        float n[3] = {(E[0] + t * d[0]) * (1 / R), (E[1] + t * d[1]) * (1 / R), (E[2] + t * d[2]) * (1 / R)};
        float lit = dot3(n, sunP);
        int l = cube[cubeIdx(n[0], n[1], n[2])];
        if (lit > 0) {
          if (l > 128) v = (l < 134 ? 0.55f : 0.24f) + 0.22f * lit;
          else {
            // the sea: a live texture, the spectrogram of the last seconds running west from the street being built
            float lon = atan2f(n[2], n[0]);
            float back = wrapPi(ln - lon);
            float s = 0;
            if (back > 0 && back < PI / 2) {
              int col = (int)(back / (PI / 2) * HISTN);
              int g = (int)(fabsf(n[1]) * 1.15f * 16);
              if (g > 15) g = 15;
              s = hist[(histHead - col + HISTN * 2) % HISTN][g] / 255.0f * (1 - back / (PI / 2));
            }
            v = 0.05f + 0.12f * lit + 0.5f * lit * s;
          }
        } else {
          v = l > 128 ? 0.03f : 0.0f;
        }
      }
      if (half) {
        for (int yy = y; yy < y + 2 && yy < H; yy++)
          for (int xx = x; xx < x + 2 && xx < W; xx++) pset(xx, yy, dith(xx, yy, v));
      } else {
        pset(x, y, dith(x, y, v));
      }
    }
  }
}

// ================================================================ buildings and machines
struct Item { float d; int16_t i, j; uint8_t kind; };  // kind 0 building, 1 blueprint, 2 machine, 3 plot
static Item items[NLAT * NLON + NLON];
static float dropGlow = 0;

static void cellCorners(const Cell& c, float h, float v[8][3]) {
  for (int k = 0; k < 4; k++) {
    float top[3] = {c.b[k][0] + c.n[0] * h, c.b[k][1] + c.n[1] * h, c.b[k][2] + c.n[2] * h};
    vpt(c.b[k], v[k]);
    vpt(top, v[k + 4]);
  }
}
static inline bool faceSeen(const float* nP, const float* ctrV) {
  float nv[3];
  vdir(nP, nv);
  return dot3(nv, ctrV) < 0;
}
static void quadV(const float* a, const float* b, const float* c, const float* d, float val) {
  float q[4][3];
  memcpy(q[0], a, 12); memcpy(q[1], b, 12); memcpy(q[2], c, 12); memcpy(q[3], d, 12);
  fillPoly(q, 4, val);
}
static void quadP(const float (*p)[3], float val) {  // four planet-frame points
  float v[4][3];
  for (int k = 0; k < 4; k++) vpt(p[k], v[k]);
  fillPoly(v, 4, val);
}

static void drawBuilding(int i, int j, float h, float liveBand, float t, float beatK) {
  const Cell& c = plots[i * NLON + j];
  float v[8][3];
  cellCorners(c, h, v);
  bool any = false;
  for (int k = 0; k < 8; k++) if (v[k][2] >= NEAR) any = true;
  if (!any) return;
  const float day = dot3(c.n, sunP);
  static const int WB[4][2] = {{1, 3}, {2, 0}, {3, 2}, {0, 1}};
  for (int f = 0; f < 4; f++) {
    float nf[3];
    const float* base = (f == 0 || f == 1) ? c.e : c.u;
    float sg = (f == 0 || f == 2) ? 1.0f : -1.0f;
    for (int q = 0; q < 3; q++) nf[q] = base[q] * sg;
    int a = WB[f][0], b = WB[f][1];
    float ctr[3];
    for (int q = 0; q < 3; q++) ctr[q] = (v[a][q] + v[b][q] + v[a + 4][q] + v[b + 4][q]) * 0.25f;
    if (!faceSeen(nf, ctr)) continue;
    float lit = dot3(nf, sunP);
    float val = day > 0.04f ? (lit > 0.12f ? 0.35f + 0.45f * lit : 0.0f) : 0.0f;
    float sa0, sa1, sb0, sb1, wallPx = 0;  // how big the wall is on the screen
    if (proj(v[a], sa0, sa1) && proj(v[a + 4], sb0, sb1)) wallPx = fabsf(sb1 - sa1) + fabsf(sb0 - sa0);
    else if (v[a + 4][2] >= NEAR || v[b + 4][2] >= NEAR) wallPx = 400;
    const bool board = c.board && h > 13 && wallPx > 22;
    quadV(v[a], v[b], v[b + 4], v[a + 4], board ? 0.0f : val);
    if (board) {
      // an LED wall: the spectrum, live, its peaks held (bass on the left)
      const int NB = 10;
      for (int k = 0; k < NB; k++) {
        float s0 = (k + 0.15f) / NB, s1 = (k + 0.85f) / NB;
        int band = (int)((k + 0.5f) * 48 / NB);
        float lv = clamp01(smooth[band] * 1.1f), pk = clamp01(peak[band] * 1.1f);
        float z1 = 0.10f + 0.82f * lv, zp = 0.10f + 0.82f * pk;
        float wa[3], wb[3], p[4][3];
        for (int q = 0; q < 3; q++) {
          wa[q] = c.b[a][q] + (c.b[b][q] - c.b[a][q]) * s0 + nf[q] * 0.08f;
          wb[q] = c.b[a][q] + (c.b[b][q] - c.b[a][q]) * s1 + nf[q] * 0.08f;
        }
        if (lv > 0.02f) {
          for (int q = 0; q < 3; q++) {
            p[0][q] = wa[q] + c.n[q] * h * 0.10f; p[1][q] = wb[q] + c.n[q] * h * 0.10f;
            p[2][q] = wb[q] + c.n[q] * h * z1; p[3][q] = wa[q] + c.n[q] * h * z1;
          }
          quadP(p, 1.0f);
        }
        for (int q = 0; q < 3; q++) {
          p[0][q] = wa[q] + c.n[q] * h * zp; p[1][q] = wb[q] + c.n[q] * h * zp;
          p[2][q] = wb[q] + c.n[q] * h * (zp + 0.03f); p[3][q] = wa[q] + c.n[q] * h * (zp + 0.03f);
        }
        quadP(p, 1.0f);
      }
      continue;
    }
    // windows: lit at night as loud as their band is now (all of them just after a drop); dark by day
    int floors = (int)(h / 3.4f);
    if (floors > 7) floors = 7;
    int cols = wallPx > 60 ? 3 : 2;
    const bool night = day <= 0.04f;
    for (int fl = 0; fl < floors; fl++)
      for (int cc = 0; cc < cols; cc++) {
        if (night) {
          float r = rnd01(i * 97 + j * 13 + f * 5 + cc, fl * 31 + (int)(t * 0.25f + rnd01(i, j) * 9));
          if (!(r < 0.06f + 0.6f * liveBand * liveBand + dropGlow)) continue;
        } else if (lit <= 0.12f) continue;
        float s = (cc + 0.5f) / cols, z = (fl + 0.55f) / (floors + 0.3f) * h;
        if (wallPx > 45) {  // near: real windows
          float ws = 0.28f / cols, wz = 0.9f, p[4][3];
          for (int q = 0; q < 3; q++) {
            float b0 = c.b[a][q] + (c.b[b][q] - c.b[a][q]) * (s - ws) + nf[q] * 0.06f;
            float b1 = c.b[a][q] + (c.b[b][q] - c.b[a][q]) * (s + ws) + nf[q] * 0.06f;
            p[0][q] = b0 + c.n[q] * (z - wz); p[1][q] = b1 + c.n[q] * (z - wz);
            p[2][q] = b1 + c.n[q] * (z + wz); p[3][q] = b0 + c.n[q] * (z + wz);
          }
          quadP(p, night ? 1.0f : 0.0f);
        } else {
          float p[3], pv[3], sx, sy;
          for (int q = 0; q < 3; q++) p[q] = c.b[a][q] + (c.b[b][q] - c.b[a][q]) * s + c.n[q] * z + nf[q] * 0.05f;
          vpt(p, pv);
          if (proj(pv, sx, sy) && (unsigned)sx < (unsigned)W && (unsigned)sy < (unsigned)H) pset((int)sx, (int)sy, night);
        }
      }
  }
  // the roof
  float ctr[3];
  for (int q = 0; q < 3; q++) ctr[q] = (v[4][q] + v[5][q] + v[6][q] + v[7][q]) * 0.25f;
  if (faceSeen(c.n, ctr)) {
    float val = day > 0.04f ? 0.7f + 0.5f * clamp01(day) : 0.0f;
    quadV(v[4], v[5], v[7], v[6], val);
    if (day > 0.04f) {
      static const int RG[5] = {4, 5, 7, 6, 4};
      for (int k = 0; k < 4; k++) {
        float a2[3], b2[3], ax, ay, bx, by;
        memcpy(a2, v[RG[k]], 12);
        memcpy(b2, v[RG[k + 1]], 12);
        if (clipSeg(a2, b2) && proj(a2, ax, ay) && proj(b2, bx, by) && fabsf(ax - bx) + fabsf(ay - by) < 1000)
          line((int)ax, (int)ay, (int)bx, (int)by, false);
      }
    }
  }
  // a tall one has a light on its roof that flashes on the beat
  if (h > 19 && beatK > 0.05f) {
    float p[3], pv[3], sx, sy;
    for (int q = 0; q < 3; q++) p[q] = (c.b[0][q] + c.b[3][q]) * 0.5f + c.n[q] * (h + 0.6f);
    vpt(p, pv);
    if (proj(pv, sx, sy)) disc(sx, sy, 0.8f + 2.2f * beatK * fminf(3.0f, 20.0f / fmaxf(pv[2], 1)), 1.0f);
  }
}

static void drawShadow(int i, int j, float h) {
  const Cell& c = plots[i * NLON + j];
  float day = dot3(c.n, sunP);
  if (day < 0.08f) return;
  float L = h / fmaxf(day, 0.45f);
  float base[4][3], sh[4][3];
  for (int k = 0; k < 4; k++) {
    float top[3];
    for (int q = 0; q < 3; q++) top[q] = c.b[k][q] + c.n[q] * h - sunP[q] * L;
    vpt(c.b[k], base[k]);
    vpt(top, sh[k]);
  }
  static const int RING[4] = {0, 1, 3, 2};
  const float SH = 0.07f;  // (a dark dither, not black: the ground still shows)
  for (int q = 0; q < 4; q++) {
    int a = RING[q], b = RING[(q + 1) % 4];
    quadV(base[a], base[b], sh[b], sh[a], SH);
  }
  quadV(sh[0], sh[1], sh[3], sh[2], SH);
}

static void drawBlueprint(int i, int j, float h, int ph) {
  const Cell& c = plots[i * NLON + j];
  float top[4][3];
  for (int k = 0; k < 4; k++) for (int q = 0; q < 3; q++) top[k][q] = c.b[k][q] + c.n[q] * h;
  int nearK = 0;
  float bd = 1e9f;
  for (int k = 0; k < 4; k++) {
    float d[3] = {c.b[k][0] - E[0], c.b[k][1] - E[1], c.b[k][2] - E[2]};
    float dd = dot3(d, d);
    if (dd < bd) { bd = dd; nearK = k; }
  }
  line3(c.b[nearK], top[nearK], 0, 3, ph);
  line3(top[0], top[1], 0, 2, ph);
  line3(top[1], top[3], 0, 2, ph);
  line3(top[3], top[2], 0, 2, ph);
  line3(top[2], top[0], 0, 2, ph);
}
static void drawPlot(int i, int j) {
  const Cell& c = plots[i * NLON + j];
  float ctr[3] = {(c.b[0][0] + c.b[3][0]) * 0.5f, (c.b[0][1] + c.b[3][1]) * 0.5f, (c.b[0][2] + c.b[3][2]) * 0.5f}, v[3], sx, sy;
  vpt(ctr, v);
  if (proj(v, sx, sy)) xpx((int)sx, (int)sy);
}

static float machPh[NLON];
static const float MS = 1.5f;
static void machLine(const Cell& c, const float* o, const float* a, const float* b, float g) {
  float pa[3], pb[3];
  for (int q = 0; q < 3; q++) {
    pa[q] = o[q] + MS * (c.e[q] * a[0] + c.u[q] * a[1] + c.n[q] * a[2] * g);
    pb[q] = o[q] + MS * (c.e[q] * b[0] + c.u[q] * b[1] + c.n[q] * b[2] * g);
  }
  line3(pa, pb, 1);
}
static bool machPoint(const Cell& c, const float* o, const float* a, float g, float& sx, float& sy, float* depth) {
  float p[3], v[3];
  for (int q = 0; q < 3; q++) p[q] = o[q] + MS * (c.e[q] * a[0] + c.u[q] * a[1] + c.n[q] * a[2] * g);
  vpt(p, v);
  *depth = v[2];
  return proj(v, sx, sy);
}
static void drawMachine(int j, float g, const AudioFrame& a) {
  const Street& s = street[j];
  const Cell& c = plots[s.mrow * NLON + j];
  float o[3] = {(c.b[0][0] + c.b[3][0]) * 0.5f, (c.b[0][1] + c.b[3][1]) * 0.5f, (c.b[0][2] + c.b[3][2]) * 0.5f};
  const float ph = machPh[j];
  switch (s.mach) {
    case MA_MAST: {
      const float Ht = 24;
      float l0[3] = {-1.6f, 0, 0}, l1[3] = {1.6f, 0, 0}, top[3] = {0, 0, Ht};
      machLine(c, o, l0, top, g);
      machLine(c, o, l1, top, g);
      for (int k = 0; k < 6; k++) {
        float h0 = k * Ht / 7, h1 = (k + 1) * Ht / 7, w0 = 1.6f * (1 - h0 / Ht), w1 = 1.6f * (1 - h1 / Ht);
        float p0[3] = {-w0, 0, h0}, p1[3] = {w1, 0, h1}, p2[3] = {-w1, 0, h1};
        machLine(c, o, p0, p1, g);
        machLine(c, o, p1, p2, g);
      }
      float sx, sy, dz;
      if (g > 0.95f && machPoint(c, o, top, g, sx, sy, &dz)) {
        float k = fmaxf(1, fminf(3.0f, 60.0f / fmaxf(dz, 1)));
        disc(sx, sy, (a.beat > 0.35f ? 2.6f : 1.0f) * k, 1.0f);
        if (a.beat > 0.6f) { lineS(sx - 6 * k, sy, sx + 6 * k, sy, 2); lineS(sx, sy - 6 * k, sx, sy + 6 * k, 2); }
      }
      break;
    }
    case MA_PUMP: {
      float th = 0.42f * sinf(ph);
      float apex[3] = {0, 0, 6}, f0[3] = {0, -1.8f, 0}, f1[3] = {0, 1.8f, 0};
      machLine(c, o, f0, apex, g);
      machLine(c, o, f1, apex, g);
      float ce = cosf(th) * 5.5f, cn = sinf(th) * 5.5f;
      float front[3] = {ce, 0, 6 + cn}, back[3] = {-ce, 0, 6 - cn};
      machLine(c, o, back, front, g);
      float head[3] = {ce + 0.6f, 0, 6 + cn - 2.2f};
      machLine(c, o, front, head, g);
      float rod[3] = {ce + 0.3f, 0, 0.3f};
      machLine(c, o, head, rod, g);
      float crank[3] = {-4.5f + 1.2f * cosf(ph), 0, 1.6f + 1.2f * sinf(ph)};
      machLine(c, o, back, crank, g);
      float base0[3] = {-6, 0, 0}, base1[3] = {6, 0, 0};
      machLine(c, o, base0, base1, 1);
      break;
    }
    case MA_TURBINE: {
      float b0[3] = {-0.7f, 0, 0}, b1[3] = {0.7f, 0, 0}, hub[3] = {0, 0, 18};
      machLine(c, o, b0, hub, g);
      machLine(c, o, b1, hub, g);
      if (g > 0.95f)
        for (int k = 0; k < 3; k++) {
          float an = ph + k * PI2 / 3;
          float tip[3] = {cosf(an) * 8.5f, 0.4f, 18 + sinf(an) * 8.5f};
          machLine(c, o, hub, tip, 1);
        }
      break;
    }
    case MA_RADAR: {
      float p0[3] = {0, 0, 0}, p1[3] = {0, 0, 5};
      machLine(c, o, p0, p1, g);
      if (g < 0.95f) break;
      float de = cosf(ph), dn = sinf(ph), pe = -dn, pn = de;
      const float tilt = 0.55f, rr = 3.6f;
      float fe = de * cosf(tilt), fn = dn * cosf(tilt), fu = sinf(tilt);
      float ue = -de * sinf(tilt), un = -dn * sinf(tilt), uu = cosf(tilt);
      float prev[3];
      for (int k = 0; k <= 10; k++) {
        float be = -1.2f + 2.4f * k / 10, cup = 0.9f * (1 - cosf(be));
        float q[3] = {rr * (cosf(be) * pe + sinf(be) * ue) + fe * cup, rr * (cosf(be) * pn + sinf(be) * un) + fn * cup,
                      7 + rr * sinf(be) * uu + fu * cup};
        if (k) machLine(c, o, prev, q, 1);
        memcpy(prev, q, sizeof prev);
      }
      float ctr[3] = {0, 0, 7}, feed[3] = {fe * 3.2f, fn * 3.2f, 7 + fu * 3.2f};
      machLine(c, o, p1, ctr, 1);
      machLine(c, o, ctr, feed, 1);
      break;
    }
  }
}

// ================================================================ the sky: satellites (the notes), the moon, rings, auroras
static const float LEAD = 1.5f, STAY = 3.5f, FALL = 1.3f;
struct SatK { float r, incl, node, w, ph0; };
static SatK satOf(const score::Note& n) {
  int pc = notes::pitchClass(n.k), oct = notes::octave(n.k);
  SatK s;
  s.r = R * (1.30f + 0.17f * (oct - 2));
  s.w = 0.9f * powf(R * 1.30f / s.r, 1.5f);
  s.incl = (16 + (pc % 4) * 17) * DEG;
  s.node = pc * 30 * DEG;
  s.ph0 = (hash2(n.k * 131 + (int)(n.t0 * 100), 9) % 628) / 100.0f;
  return s;
}
static void orbitPointW(const SatK& s, float ph, float r, float* w) {
  float x = r * cosf(ph), z = r * sinf(ph);
  float y1 = -z * sinf(s.incl), z1 = z * cosf(s.incl);
  float cn = cosf(s.node), sn = sinf(s.node);
  w[0] = x * cn - z1 * sn;
  w[1] = y1;
  w[2] = x * sn + z1 * cn;
}
static bool satAtP(const score::Note& n, const SatK& k, float u, float* p) {
  const float tL = n.t0 - LEAD, tEnd = n.t1 + STAY;
  if (u < tL || u > tEnd + FALL) return false;
  float r = k.r;
  if (u < n.t0) r = R + (k.r - R) * ease((u - tL) / LEAD);
  else if (u > tEnd) r = k.r - (k.r - R) * clamp01((u - tEnd) / FALL);
  float w[3];
  orbitPointW(k, k.ph0 + k.w * (u - n.t0), r, w);
  w2p(w, p);
  return true;
}
static bool ptScreen(const float* p, float& sx, float& sy, float* dz = nullptr) {  // a planet-frame point, if seen
  float v[3];
  vpt(p, v);
  if (dz) *dz = v[2];
  if (!proj(v, sx, sy)) return false;
  if (sx < 0 || sy < 0 || sx >= W || sy >= H) return false;
  return !behindPlanet(p);
}
static int satCount = 0;
static const int MAXSAT = 10;
static int satList[MAXSAT];
static void pickSats(float T) {
  satCount = 0;
  if (!sc) return;
  int lo = 0, hi2 = sc->nNotes;
  while (lo < hi2) { int m = (lo + hi2) / 2; if (sc->note[m].t0 <= T + LEAD) lo = m + 1; else hi2 = m; }
  for (int q = lo - 1; q >= 0 && satCount < MAXSAT; q--) {
    const score::Note& n = sc->note[q];
    if (n.t0 < T - 40) break;
    if (n.t1 + STAY + FALL < T) continue;
    if (n.s < 140 || n.t1 - n.t0 < 0.14f) continue;
    satList[satCount++] = q;
  }
}
static void drawSat(int q, float T, bool labels) {
  const score::Note& n = sc->note[q];
  SatK k = satOf(n);
  float p[3], sx, sy;
  float len = T < n.t0 ? T - (n.t0 - LEAD) : fminf(2.4f, fminf(T, n.t1) - n.t0);
  if (len > 0.04f) {
    int steps = (int)(len / 0.04f);
    if (steps > 60) steps = 60;
    for (int s = 1; s <= steps; s++) {
      float u = T - len * s / steps;
      if (!satAtP(n, k, u, p) || !ptScreen(p, sx, sy)) continue;
      if (T < n.t0 ? (s & 1) : (s < steps * 0.5f || !(s & 1))) pset((int)sx, (int)sy, true);
    }
  }
  if (!satAtP(n, k, T, p)) return;
  float dz;
  if (!ptScreen(p, sx, sy, &dz)) return;
  int x = (int)sx, y = (int)sy;
  if (T > n.t1 + STAY) { disc(sx, sy, 1.2f + 3.2f * clamp01((T - n.t1 - STAY) / FALL), 0.7f); return; }
  if (T < n.t0) { fill(x - 1, y - 1, 2, 3, true); return; }
  int z = dz < 60 ? 2 : 1;  // bigger when it is near
  fill(x - z, y - z, 2 * z + 1, 2 * z + 1, true);
  line(x - 6 * z, y, x - 3 * z, y, true);
  line(x + 3 * z, y, x + 6 * z, y, true);
  line(x - 6 * z, y - 1, x - 3 * z, y - 1, true);
  line(x + 3 * z, y - 1, x + 6 * z, y - 1, true);
  if (T <= n.t1) {
    px(x, y - 3 * z, true);
    px(x, y - 4 * z, true);
    if (labels) { char b[8]; notes::name(n.k, b); textSmall(x + 8 * z, y - 4, b, true); }
  }
}
static void orbitRing(const SatK& s) {
  for (int k = 0; k < 160; k += 4) {
    float w[3], p[3], sx, sy;
    orbitPointW(s, k * PI2 / 160, s.r, w);
    w2p(w, p);
    if (ptScreen(p, sx, sy)) pset((int)sx, (int)sy, true);
  }
}
static void drawMoon(float ang) {
  float w[3] = {cosf(ang) * R * 2.15f, sinf(ang) * R * 0.40f, sinf(ang) * R * 2.15f}, p[3], v[3], sx, sy;
  w2p(w, p);
  vpt(p, v);
  if (!proj(v, sx, sy) || behindPlanet(p)) return;
  float rr = 6.5f * F / v[2];
  if (rr > 60) return;
  for (int y = (int)(sy - rr - 1); y <= (int)(sy + rr + 1); y++)
    for (int x = (int)(sx - rr - 1); x <= (int)(sx + rr + 1); x++) {
      float dx = (x + 0.5f - sx) / rr, dy = -(y + 0.5f - sy) / rr, d2 = dx * dx + dy * dy;
      if (d2 > 1) continue;
      float nz = -sqrtf(1 - d2);
      float lit = dx * sunV[0] + dy * sunV[1] + nz * sunV[2];
      float crater = rnd01((int)(dx * 4 + 9), (int)(dy * 4 + 9)) > 0.75f ? 0.7f : 1.0f;
      dpx(x, y, lit > 0 ? (0.25f + 0.75f * lit) * crater : 0.02f);
    }
}
static void ringAt(float rad, int skip) {  // a beat's ring, in the equator's plane (world)
  for (int k = 0; k < 180; k += skip) {
    float an = k * PI2 / 180, w[3] = {cosf(an) * rad, 0, sinf(an) * rad}, p[3], sx, sy;
    w2p(w, p);
    if (ptScreen(p, sx, sy)) pset((int)sx, (int)sy, true);
  }
}
static void drawZodiac(float yaw, bool labels, const bool* on) {
  static const char* const PCN[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
  const float rr = R * 2.55f, tilt = 0.30f;
  for (int q = 0; q < 12; q++) {
    float an = yaw + q * 30 * DEG, x = rr * cosf(an), z = rr * sinf(an);
    float w[3] = {x, -z * sinf(tilt) + 14, z * cosf(tilt)}, p[3], sx, sy;
    w2p(w, p);
    if (!ptScreen(p, sx, sy)) continue;
    int xi = (int)sx, yi = (int)sy;
    if (on[q]) {
      disc(xi + 0.5f, yi + 0.5f, 3, 1.0f);
      line(xi - 7, yi, xi + 7, yi, true);
      line(xi, yi - 7, xi, yi + 7, true);
      if (labels) textSmall(xi - (int)strlen(PCN[q]) * 4, yi + 6, PCN[q], true);
    } else {
      pset(xi, yi, true);
    }
  }
}
// the auroras: curtains of light round the poles, the spectrum live (north: its peaks; south: mirrored, smoothed)
static void drawAurora(float t) {
  for (int pole = 0; pole < 2; pole++) {
    const float lat = (pole ? -1 : 1) * 71 * DEG;
    for (int k = 0; k < 48; k++) {
      float lon = k * PI2 / 48 + 0.05f * t * (pole ? -1 : 1);
      int band = pole ? (k < 24 ? k * 2 : (47 - k) * 2) : k;
      float lv = pole ? smooth[band] : peak[band];
      if (lv < 0.08f) continue;
      float n[3];
      dirOf(lat + 0.02f * sinf(t * 1.3f + k), lon, n);
      float base[3] = {n[0] * (R + 3), n[1] * (R + 3), n[2] * (R + 3)};
      float top[3] = {n[0] * (R + 3 + 26 * lv), n[1] * (R + 3 + 26 * lv), n[2] * (R + 3 + 26 * lv)};
      if (behindPlanet(top) && behindPlanet(base)) continue;
      float va[3], vb[3], ax, ay, bx, by;
      vpt(base, va);
      vpt(top, vb);
      if (!clipSeg(va, vb) || !proj(va, ax, ay) || !proj(vb, bx, by)) continue;
      lineS(ax, ay, bx, by, 0, 2, k);
    }
  }
}
// a note seen from low down: a beam of light from a roof near where the camera was when the note started
static void drawBeams(float T) {
  if (!sc || camAlt > 80) return;
  int lo = 0, hi2 = sc->nNotes;
  while (lo < hi2) { int m = (lo + hi2) / 2; if (sc->note[m].t0 <= T) lo = m + 1; else hi2 = m; }
  int drawn = 0;
  for (int q = lo - 1; q >= 0 && drawn < 8; q--) {
    const score::Note& n = sc->note[q];
    if (n.t0 < T - 6) break;
    if (n.t1 + 0.5f < T || n.s < 120) continue;
    Cam c0 = camAt(n.t0);
    float dirLon = sinf(c0.head) >= 0 ? 1.0f : -1.0f;  // which way it was flying (east / west)
    int pc = notes::pitchClass(n.k), oct = notes::octave(n.k);
    float lon = c0.lon + dirLon * (2.5f + (q % 4)) * (PI2 / NLON);
    int j = ((int)floorf(lon / (PI2 / NLON)) % NLON + NLON) % NLON;
    int i = 1 + pc;
    if (i == 6 || i == 7) i = pc < 6 ? 5 : 8;
    const Cell& cl = plots[i * NLON + j];
    float h = cl.land && street[j].known ? street[j].h[i] * cl.hr : 0;
    float rise = ease((T - n.t0) / 0.3f), H2 = (14 + 9 * (oct - 2)) * rise;
    float base[3], top[3];
    for (int k = 0; k < 3; k++) {
      base[k] = (cl.b[0][k] + cl.b[3][k]) * 0.5f + cl.n[k] * h;
      top[k] = base[k] + cl.n[k] * H2;
    }
    bool ended = T > n.t1;
    line3(base, top, ended ? 0 : 1, ended ? 3 : 1);
    float sx, sy, dz;
    if (!ended && ptScreen(top, sx, sy, &dz)) disc(sx, sy, fminf(5, 1.5f + 40 / fmaxf(dz, 1)), 1.0f);
    drawn++;
  }
}
// a drop's shockwave: a ring running out over the ground from under the camera
static void drawShock(float T) {
  for (int q = 0; q < nMom; q++) {
    if (moms[q].kind == M_BREAK) continue;
    float age = T - moms[q].t;
    if (age < 0 || age > 1.8f) continue;
    Cam c0 = camAt(moms[q].t);
    float ctr[3], a[3], b[3];
    dirOf(c0.lat, c0.lon, ctr);
    a[0] = -sinf(c0.lon); a[1] = 0; a[2] = cosf(c0.lon);
    b[0] = ctr[1] * a[2] - ctr[2] * a[1]; b[1] = ctr[2] * a[0] - ctr[0] * a[2]; b[2] = ctr[0] * a[1] - ctr[1] * a[0];
    float th = 0.03f + 0.85f * ease(age / 1.8f);
    for (int k = 0; k < 120; k++) {
      float ph = k * PI2 / 120, p[3], sx, sy;
      for (int i = 0; i < 3; i++) p[i] = (cosf(th) * ctr[i] + sinf(th) * (cosf(ph) * a[i] + sinf(ph) * b[i])) * (R + 0.8f);
      if (dot3(p, E) < R * R * 0.999f) continue;  // round the back
      if (!ptScreen(p, sx, sy)) continue;
      int x = (int)sx, y = (int)sy;
      pset(x, y, true);
      if (age < 0.9f && x + 1 < W) pset(x + 1, y, true);
    }
  }
}

// ================================================================ the frame
static uint32_t population = 0;
static int nBuild = 0, nMach = 0;

void worldDraw(const WorldInfo& w, const AudioFrame& a, float T, float t, float dt) {
  if (!begun) worldBegin();
  const bool on = w.playing && !w.paused && a.live;
  planUpdate(w);
  const float D = planDur > 0 ? planDur : songLen(w);
  if (T < 0) T = 0;
  if (T > D) T = D;
  const float scanned = sc ? (sc->done ? D : sc->scanned) : 0;
  const float per = sc ? sc->period() : 0.5f;
  liveUpdate(a, on, dt);

  // ---- the beat: where in it we are (from the score)
  float bp = sc && sc->nBeats ? sc->beatPos(T) : T / per;
  float frac = bp - floorf(bp);
  float beatK = bp >= 0 ? expf(-frac * 7) : 0;

  // ---- the camera: the planned shot (and the rhythm when it is low)
  Cam cam = camAt(T);
  const float low = clamp01((90 - cam.alt) / 70);
  cam.alt += low * 1.1f * beatK * (cam.alt < 8 ? 0.4f : 1);
  cam.roll += low * 0.045f * sinf(PI * bp);
  if (diveAmt > 0) cam.roll += 0.035f * diveAmt * diveAmt * sinf(T * 47);  // the build shakes
  const float ln = lamNow(T);
  setCam(cam, -ln - 0.035f * T - 0.12f * cumAt(T));
  dirOf(17 * DEG, ln + 25 * DEG, sunP);  // the sun: over the streets to come
  vdir(sunP, sunV);
  int now = (int)(T / D * NLON);
  if (now >= NLON) now = NLON - 1;
  dropGlow = 0;
  for (int q = 0; q < nMom; q++)
    if (moms[q].kind != M_BREAK && T >= moms[q].t && T < moms[q].t + 2.5f) dropGlow = fmaxf(dropGlow, 0.7f * (1 - (T - moms[q].t) / 2.5f));

  // ---- the street being built, beat by beat
  float t0s = now * D / NLON, t1s = (now + 1) * D / NLON, grow;
  if (sc && sc->nBeats > 0) {
    int b0 = sc->beatsUpTo(t0s), b1 = sc->beatsUpTo(t1s), bn = sc->beatsUpTo(T);
    int total = b1 - b0, done = bn - b0;
    if (total <= 0) grow = (T - t0s) / (t1s - t0s);
    else {
      float last = done > 0 ? sc->beat[bn - 1] : t0s;
      grow = (done - 1 + ease((T - last) / 0.16f)) / total;
      if (done == 0) grow = 0.04f;
    }
  } else grow = (T - t0s) / (t1s - t0s);
  grow = clamp01(grow);
  if (!street[now].known) {
    if (liveStreet != now) { liveStreet = now; for (auto& h : liveH) h = 0; }
    if (on)
      for (int i = 0; i < NLAT; i++) {
        int g = groupOf(i);
        float v = fmaxf(a.band[3 * g], a.band[3 * g + 1]);
        float k = clamp01((v - 0.25f) / 0.6f);
        float h = HMAX * (0.10f + 0.90f * powf(k, 1.3f));
        if (h > liveH[i]) liveH[i] = h;
      }
  }
  for (int j = 0; j < NLON; j++) {
    float sp = 0;
    switch (street[j].mach) {
      case MA_PUMP: sp = 0.8f + 9 * a.bass * a.bass; break;
      case MA_TURBINE: sp = 0.4f + 11 * a.mid; break;
      case MA_RADAR: sp = 0.3f + 6 * a.treble; break;
    }
    if (on) machPh[j] += sp * dt;
  }

  // ---- what stands, is being built, is planned; far ones first
  int n = 0;
  population = 0;
  nBuild = 0;
  nMach = 0;
  const int ahead = 4;
  for (int j = 0; j < NLON; j++) {
    const Street& st = street[j];
    int rel = (j - now + NLON) % NLON;
    bool cur = j == now, fut = j > now;
    if (fut && !st.known) continue;
    for (int i = 0; i < NLAT; i++) {
      const Cell& c = plots[i * NLON + j];
      if (!c.land) continue;
      if (st.mach && st.mrow == i) continue;
      float h = (st.known ? st.h[i] : liveH[i]) * c.hr * (cur ? grow : 1);
      if (!fut) {
        if (h >= 0.5f) { nBuild++; population += (uint32_t)(h * h * 160 + 300); }
        else continue;
      }
      float d[3] = {c.n[0] * R - E[0], c.n[1] * R - E[1], c.n[2] * R - E[2]};
      if (dot3(c.n, d) > (fut ? 0.0f : h * 0.7f)) continue;  // over the horizon
      float v[3];
      vdir(d, v);
      if (v[2] < -40) continue;  // well behind the camera
      items[n++] = {dot3(d, d), (int16_t)i, (int16_t)j, (uint8_t)(fut ? (rel <= ahead ? 1 : 3) : 0)};
    }
    if (st.mach && !(fut && rel > ahead)) {
      const Cell& c = plots[st.mrow * NLON + j];
      float d[3] = {c.n[0] * R - E[0], c.n[1] * R - E[1], c.n[2] * R - E[2]};
      if (dot3(c.n, d) <= 30) items[n++] = {dot3(d, d), (int16_t)st.mrow, (int16_t)j, 2};
      if (!fut) nMach++;
    }
  }
  for (int p = 1; p < n; p++)
    for (int q = p; q > 0 && items[q].d > items[q - 1].d; q--) { Item x = items[q]; items[q] = items[q - 1]; items[q - 1] = x; }

  float moon = PI2 * bp / 8;
  pickSats(T);
  bool pcOn[12] = {};
  if (sc)
    for (int q = 0; q < satCount; q++) {
      const score::Note& nn = sc->note[satList[q]];
      if (nn.t0 <= T && nn.t1 >= T) pcOn[notes::pitchClass(nn.k)] = true;
    }

  // ---- draw
  clear(false);
  for (int k = 0; k < 180; k++) {
    float p[3], v[3];
    w2p(stars[k], p);
    vdir(p, v);
    if (v[2] < 0.2f) continue;
    float sx = CX + v[0] / v[2] * F, sy = CY - v[1] / v[2] * F;
    if ((hash2(k, (int)(t * 3)) & 15) == 0) continue;
    int x = (int)sx, y = (int)sy;
    if ((unsigned)x < (unsigned)W && (unsigned)y < (unsigned)H) {
      pset(x, y, true);
      if (k % 23 == 0 && x + 1 < W && y + 1 < H) { pset(x + 1, y, true); pset(x, y + 1, true); }
    }
  }
  drawPlanet(T);
  if (sc && !sc->done && scanned > T) {  // the survey line: how far round the scan has got
    float lam = PI2 * scanned / D;
    for (int k = 0; k <= 60; k += 2) {
      float p[3], sx, sy;
      dirOf(LAT0 + (LAT1 - LAT0) * k / 60, lam, p);
      for (int q = 0; q < 3; q++) p[q] *= R + 0.3f;
      if (dot3(p, E) > R * R && ptScreen(p, sx, sy)) xpx((int)sx, (int)sy);
    }
  }
  if (camAlt > 150) {  // the front, from afar: where the building is
    float lam = lonOf(now) + 0.5f * PI2 / NLON;
    for (int k = 0; k <= 48; k += 2) {
      float p[3], sx, sy;
      dirOf(LAT0 + (LAT1 - LAT0) * k / 48, lam, p);
      for (int q = 0; q < 3; q++) p[q] *= R + 0.5f;
      if (dot3(p, E) > R * R && ptScreen(p, sx, sy)) xpx((int)sx, (int)sy);
    }
  }
  for (int q = 0; q < n; q++) {  // the shadows first
    const Item& it = items[q];
    if (it.kind) continue;
    const Street& st = street[it.j];
    drawShadow(it.i, it.j, (st.known ? st.h[it.i] : liveH[it.i]) * plots[it.i * NLON + it.j].hr * (it.j == now ? grow : 1));
  }
  drawShock(T);
  for (int q = 0; q < n; q++) {
    const Item& it = items[q];
    const Street& st = street[it.j];
    const Cell& c = plots[it.i * NLON + it.j];
    int g = groupOf(it.i);
    float live = on ? fmaxf(smooth[3 * g], smooth[3 * g + 2]) : 0;
    if (it.kind == 0) drawBuilding(it.i, it.j, (st.known ? st.h[it.i] : liveH[it.i]) * c.hr * (it.j == now ? grow : 1), live, t, beatK);
    else if (it.kind == 1) drawBlueprint(it.i, it.j, st.h[it.i] * c.hr, (int)(t * 4));
    else if (it.kind == 3) drawPlot(it.i, it.j);
    else drawMachine(it.j, it.j == now ? grow : (it.j > now ? 0.15f : 1), a);
  }
  drawAurora(t);
  drawBeams(T);
  if (camAlt > 40 && sc && sc->nBeats) {  // a ring on every beat
    int bi = sc->beatsUpTo(T);
    for (int q = bi - 1, k = 0; q >= 0 && k < 4 && T - sc->beat[q] < 0.9f; q--, k++) {
      float age = T - sc->beat[q];
      ringAt(R * (1.05f + 1.8f * age / 0.9f), age < 0.4f ? 2 : 4);
    }
  }
  drawMoon(moon);
  for (int q = 0; q < satCount; q++) {
    const score::Note& nn = sc->note[satList[q]];
    if (nn.t0 <= T && T <= nn.t1) orbitRing(satOf(nn));
  }
  for (int q = 0; q < satCount; q++) drawSat(satList[q], T, w.labels);
  drawZodiac(0.04f * t, w.labels, pcOn);
  // a drop: the screen flashes
  for (int q = 0; q < nMom; q++)
    if (moms[q].kind != M_BREAK && T >= moms[q].t && T < moms[q].t + 0.07f)
      for (int k = 0; k < H * STRIDE; k++) fb[k] = ~fb[k];
}

uint32_t worldPopulation() { return population; }
int worldBuildings() { return nBuild; }
int worldSatellites() { return satCount; }
int worldMachines() { return nMach; }
int worldMoments(float* t, int* kind, int max) {
  int k = 0;
  for (int q = 0; q < nMom && k < max; q++, k++) { t[k] = moms[q].t; kind[k] = moms[q].kind; }
  return k;
}
const char* worldShotName(float T) {
  static const char* const N[] = {"FAR", "ORBIT", "WIDE", "SWEEP", "FLY", "RUN"};
  if (!nShots) return "ORBIT";
  int k = 0;
  while (k + 1 < nShots && T >= shots[k + 1].t0) k++;
  return N[shots[k].type];
}
