#include "world.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "battery.h"
#include "font.h"
#include "gfx.h"
#include "notes.h"
#ifdef ARDUINO
#include <esp_heap_caps.h>
#endif

using namespace gfx;
using score::Score;

static const float PI2 = 6.2831853f, DEG = 0.0174533f;
static inline float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static inline float ease(float v) { v = clamp01(v); return 1 - (1 - v) * (1 - v); }
static inline uint32_t hash2(int x, int y) {
  uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return h ^ (h >> 16);
}
static inline float rnd01(int x, int y) { return (hash2(x, y) & 0xFFFF) / 65535.0f; }
static inline void dpx(int x, int y, float v) { if ((unsigned)x < (unsigned)W && (unsigned)y < (unsigned)H) px(x, y, dith(x, y, v)); }
static inline void xpx(int x, int y) { if ((unsigned)x < (unsigned)W && (unsigned)y < (unsigned)H) px(x, y, !get(x, y)); }
static void* big(size_t n) {
#ifdef ARDUINO
  void* p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM);
  if (p) return p;
#endif
  return malloc(n);
}

// ================================================================ the camera
// world: the planet at the origin, y up. View: the camera at the origin looking along +z, the planet DIST ahead.
// The planet turns (planet frame -> world: yaw P about y); the camera goes round it (yaw) and looks down (pitch).
static const float R = 60;
static const float DIST = 330, F = 430, CX = 200, CY = 150;
static float V[3][3];        // world -> view
static float M[3][3];        // planet -> view
static float sunV[3];        // the sunlight's direction, in view
static float discR = 0;
// the sun stands to the right, a little in front (fixed to the camera): the streets still to come turn into the day
// on the right, the built city goes into the night on the left, its windows lit
static const float SUNV[3] = {0.86f, 0.30f, -0.41f};

static inline void mul(const float A[3][3], const float* p, float* o) {
  o[0] = A[0][0] * p[0] + A[0][1] * p[1] + A[0][2] * p[2];
  o[1] = A[1][0] * p[0] + A[1][1] * p[1] + A[1][2] * p[2];
  o[2] = A[2][0] * p[0] + A[2][1] * p[1] + A[2][2] * p[2];
}
static inline void viewOf(const float A[3][3], const float* p, float* v) { mul(A, p, v); v[2] += DIST; }
static inline bool proj(const float* v, float& sx, float& sy) {
  if (v[2] < 20) return false;
  float s = F / v[2];
  sx = CX + v[0] * s;
  sy = CY - v[1] * s;
  return true;
}
static inline bool hidden(const float* v, float sx, float sy) {  // behind the planet
  if (v[2] < DIST) return false;
  float dx = sx - CX, dy = sy - CY;
  return dx * dx + dy * dy < discR * discR;
}
static void setCamera(float yaw, float pitch, float planetYaw) {
  float cY = cosf(yaw), sY = sinf(yaw), cP = cosf(pitch), sP = sinf(pitch);
  float Vm[3][3] = {{cY, 0, -sY}, {-sY * sP, cP, -cY * sP}, {sY * cP, sP, cY * cP}};
  memcpy(V, Vm, sizeof V);
  float c = cosf(planetYaw), s = sinf(planetYaw);
  float Pm[3][3] = {{c, 0, -s}, {0, 1, 0}, {s, 0, c}};
  for (int r = 0; r < 3; r++)
    for (int k = 0; k < 3; k++) M[r][k] = V[r][0] * Pm[0][k] + V[r][1] * Pm[1][k] + V[r][2] * Pm[2][k];
  memcpy(sunV, SUNV, sizeof sunV);
}

// ================================================================ built once (worldBegin)
// the continents: smooth 3D noise on a cube map (6 x 64 x 64), looked up by direction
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
  if (ax >= ay && ax >= az) { f = x > 0 ? 0 : 1; u = z / ax; v = y / ax; }
  else if (ay >= az) { f = y > 0 ? 2 : 3; u = x / ay; v = z / ay; }
  else { f = z > 0 ? 4 : 5; u = x / az; v = y / az; }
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

// the sphere on the screen: for every pixel of the planet's disc, its surface normal (in view: the camera never comes
// nearer or goes further, so this never changes); around it, the atmosphere's glow
struct Px4 { int8_t x, y, z; uint8_t glow; };
static Px4* sph = nullptr;
static int sphR = 0, sphW = 0;
static void buildSphere() {
  discR = F * R / sqrtf(DIST * DIST - R * R);
  sphR = (int)discR + 7;
  sphW = 2 * sphR;
  sph = (Px4*)big(sizeof(Px4) * sphW * sphW);
  const float C2 = DIST * DIST - R * R;
  for (int yy = 0; yy < sphW; yy++)
    for (int xx = 0; xx < sphW; xx++) {
      Px4& p = sph[yy * sphW + xx];
      p = {0, 0, 127, 0};
      float sx = (int)CX - sphR + xx + 0.5f, sy = (int)CY - sphR + yy + 0.5f;
      float dx = (sx - CX) / F, dy = -(sy - CY) / F, inv = 1.0f / sqrtf(dx * dx + dy * dy + 1);
      float d[3] = {dx * inv, dy * inv, inv};
      float b = d[2] * DIST, disc = b * b - C2;
      float rr = sqrtf((sx - CX) * (sx - CX) + (sy - CY) * (sy - CY));
      if (disc >= 0) {
        float tt = b - sqrtf(disc);
        float n[3] = {d[0] * tt / R, d[1] * tt / R, (d[2] * tt - DIST) / R};
        p.x = (int8_t)(n[0] * 127);
        p.y = (int8_t)(n[1] * 127);
        p.z = (int8_t)(n[2] * 127);
        if (p.z > -1) p.z = -1;
      } else if (rr < discR + 6) {
        p.x = (int8_t)((sx - CX) / rr * 127);
        p.y = (int8_t)(-(sy - CY) / rr * 127);
        p.glow = (uint8_t)(255 * clamp01(1 - (rr - discR) / 6));
      }
    }
}

// the plots: NLAT x NLON cells (street = meridian j, row = latitude i, -60..+60 degrees); each cell's footprint, its
// own up / east / north, built once in the planet's frame
static const int NLAT = 14, NLON = 36;
static const float LAT0 = -60 * DEG, LAT1 = 60 * DEG, HMAX = 24;
struct Cell {
  float b[4][3];  // the foundation's corners (planet frame): -e-u, +e-u, -e+u, +e+u
  float n[3], e[3], u[3];
  float hr;       // this plot's own factor on the planned height
  bool land;
};
static Cell* plots = nullptr;
static float stars[180][3];
static bool begun = false;

static inline float latOf(int i) { return LAT0 + (i + 0.5f) * (LAT1 - LAT0) / NLAT; }
static inline float lonOf(int j) { return (j + 0.5f) * PI2 / NLON; }
static inline int groupOf(int i) {  // the band of row i: bass at the equator, the treble near the poles
  float d = fabsf(i - (NLAT - 1) * 0.5f);  // 0.5 .. 6.5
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
      float n[3] = {cosf(phi) * cosf(lam), sinf(phi), cosf(phi) * sinf(lam)};
      float e[3] = {-sinf(lam), 0, cosf(lam)};
      float u[3] = {-sinf(phi) * cosf(lam), cosf(phi), -sinf(phi) * sinf(lam)};
      memcpy(c.n, n, sizeof n);
      memcpy(c.e, e, sizeof e);
      memcpy(c.u, u, sizeof u);
      float we = 0.40f * dLon * R * cosf(phi) * (0.8f + 0.4f * rnd01(i, j));
      float wn = 0.36f * dLat * R * (0.8f + 0.4f * rnd01(j, i + 50));
      for (int k = 0; k < 4; k++) {
        float se = (k & 1) ? 1 : -1, sn = (k & 2) ? 1 : -1;
        for (int q = 0; q < 3; q++) c.b[k][q] = n[q] * (R - 0.4f) + e[q] * we * se + u[q] * wn * sn;
      }
      c.hr = 0.65f + 0.7f * rnd01(i * 7 + 3, j * 13 + 1);
      c.land = isLandDir(n[0], n[1], n[2]);
    }
}

void worldBegin() {
  if (begun) return;
  cube = (uint8_t*)big(6 * CM * CM);
  buildCube();
  buildSphere();
  buildCells();
  for (int k = 0; k < 180; k++) {
    float u = rnd01(k, 1) * 2 - 1, an = rnd01(k, 2) * PI2, rr = sqrtf(1 - u * u);
    stars[k][0] = rr * cosf(an);
    stars[k][1] = u;
    stars[k][2] = rr * sinf(an);
  }
  begun = true;
}

// ================================================================ the plan (from the score)
enum Mach : uint8_t { MA_NONE, MA_MAST, MA_PUMP, MA_TURBINE, MA_RADAR };
struct Street {
  bool known = false;     // planned (its slice of the song has been scanned)
  float h[NLAT];          // planned heights
  uint8_t mach = MA_NONE, mrow = 0;
  int beats = 0;          // beats in its slice
  float level = 0;
};
static Street street[NLON];
static const Score* sc = nullptr;
static uint32_t scGen = 0xFFFFFFFF;
static float planDur = 0, planScanned = -1;
static float* cumE = nullptr;    // the song's loudness added up, frame by frame (the camera's path)
static int cumN = 0;
static float liveH[NLAT];        // when the scan has not got there: the street being built, from the live sound
static int liveStreet = -1;
static float yawOffset = 0;
static bool haveYaw = false;
static float lastYaw = 0;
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
  for (int i = 0; i < NLAT; i++) {
    int g = groupOf(i);
    float v = 0.5f * m[g] + 0.25f * m[g > 0 ? g - 1 : g] + 0.25f * m[g < 15 ? g + 1 : g];
    float k = clamp01((v - 0.18f) / 0.55f);
    s.h[i] = HMAX * (0.10f + 0.90f * powf(k, 1.3f));
  }
  s.beats = sc->beatsUpTo(t1) - sc->beatsUpTo(t0);
  // a machine where the street has a character of its own
  float bass = (m[0] + m[1] + m[2] + m[3]) / 4, mid = (m[5] + m[6] + m[7] + m[8] + m[9]) / 5, tre = (m[11] + m[12] + m[13] + m[14] + m[15]) / 5;
  float beatRate = s.beats / fmaxf(0.5f, t1 - t0);
  s.mach = MA_NONE;
  if (rnd01(j, 777) < 0.55f && n > 0) {
    float sc4[5] = {0, beatRate * 0.22f, bass, mid * 1.05f, tre * 1.15f};
    int best = 1;
    for (int q = 2; q < 5; q++) if (sc4[q] > sc4[best]) best = q;
    // on a land plot, near the band it listens to
    int want = best == MA_PUMP ? 7 : best == MA_TURBINE ? 4 : best == MA_RADAR ? 1 : 3;
    int row = -1;
    for (int d = 0; d < NLAT && row < 0; d++)
      for (int sgn = -1; sgn <= 1 && row < 0; sgn += 2) {
        int i = want + sgn * d;
        if (rnd01(j, 31) < 0.5f) i = NLAT - 1 - i;
        if (i >= 0 && i < NLAT && plots[i * NLON + j].land) row = i;
      }
    if (row >= 0) { s.mach = (uint8_t)best; s.mrow = (uint8_t)row; }
  }
  s.known = true;
}

static void planUpdate(const WorldInfo& w) {
  if (!sc) {  // no score (yet): no plan; the street of now is built from the live sound
    if (scGen != 0xFFFFFFFEu) {
      scGen = 0xFFFFFFFEu;
      for (int j = 0; j < NLON; j++) street[j].known = false;
      planDur = songLen(w);
      cumN = 0;
      liveStreet = -1;
      haveYaw = false;
    }
    planDur = songLen(w);
    return;
  }
  bool fresh = sc->gen != scGen;
  float dur = songLen(w);
  if (fresh || fabsf(dur - planDur) > 0.5f) {  // a new song (or now its exact length): plan it all again
    scGen = sc->gen;
    planDur = dur;
    for (int j = 0; j < NLON; j++) street[j].known = false;
    planScanned = -1;
    cumN = 0;
    liveStreet = -1;
    if (fresh) haveYaw = false;
  }
  if (!cumE) cumE = (float*)big(sizeof(float) * (score::MAX_FRAMES + 1));
  if (cumE) {
    const int nf = sc->nFrames;
    if (cumN == 0) cumE[0] = 0;
    for (; cumN < nf; cumN++) cumE[cumN + 1] = cumE[cumN] + sc->frame[cumN].level / 255.0f / score::FPS;
  }
  if (sc->scanned == planScanned) return;
  planScanned = sc->scanned;
  for (int j = 0; j < NLON; j++)
    if (!street[j].known && (sc->done || sc->scanned >= (j + 1) * planDur / NLON)) planStreet(j);
}

// how loud the song is around t (smoothed over a second each side), from the score
static float energyAt(float t) {
  if (!sc || !cumE || cumN < 2) return 0.4f;
  float a = (t - 1) * score::FPS, b = (t + 1) * score::FPS;
  int ia = (int)a, ib = (int)b;
  if (ia < 0) ia = 0;
  if (ib > cumN) ib = cumN;
  if (ib <= ia) return 0.4f;
  return (cumE[ib] - cumE[ia]) * score::FPS / (ib - ia);
}
static float cumAt(float t) {
  if (!sc || !cumE || cumN < 1) return t * 0.4f;
  float f = t * score::FPS;
  if (f <= 0) return 0;
  if (f >= cumN) return cumE[cumN] + (t - (float)cumN / score::FPS) * 0.4f;
  int i = (int)f;
  return cumE[i] + (cumE[i + 1] - cumE[i]) * (f - i);
}

// ================================================================ drawing helpers
static void tri(float ax, float ay, float bx, float by, float cx, float cy, float v) {
  float area = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
  if (fabsf(area) < 0.2f) return;
  if (area < 0) { float t = bx; bx = cx; cx = t; t = by; by = cy; cy = t; }
  int x0 = (int)floorf(fminf(ax, fminf(bx, cx))), x1 = (int)ceilf(fmaxf(ax, fmaxf(bx, cx)));
  int y0 = (int)floorf(fminf(ay, fminf(by, cy))), y1 = (int)ceilf(fmaxf(ay, fmaxf(by, cy)));
  if (x0 < 0) x0 = 0;
  if (y0 < 0) y0 = 0;
  if (x1 > W - 1) x1 = W - 1;
  if (y1 > H - 1) y1 = H - 1;
  if (x0 > x1 || y0 > y1) return;
  // edge functions, stepped along each row
  const float A0 = -(by - ay), B0 = bx - ax, A1 = -(cy - by), B1 = cx - bx, A2 = -(ay - cy), B2 = ax - cx;
  const bool black = v <= 0, white = v >= 1;
  for (int y = y0; y <= y1; y++) {
    float py = y + 0.5f, pxs = x0 + 0.5f;
    float e0 = A0 * (pxs - ax) + B0 * (py - ay), e1 = A1 * (pxs - bx) + B1 * (py - by), e2 = A2 * (pxs - cx) + B2 * (py - cy);
    for (int x = x0; x <= x1; x++, e0 += A0, e1 += A1, e2 += A2) {
      if (e0 < 0 || e1 < 0 || e2 < 0) continue;
      px(x, y, black ? false : white ? true : dith(x, y, v));
    }
  }
}
static void disc(float cx, float cy, float r, float v) {
  for (int y = (int)(cy - r - 1); y <= (int)(cy + r + 1); y++)
    for (int x = (int)(cx - r - 1); x <= (int)(cx + r + 1); x++) {
      float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
      if (dx * dx + dy * dy <= r * r) dpx(x, y, v);
    }
}
static void dotted(float x0, float y0, float x1, float y1, int every, int ph = 0) {
  float dx = x1 - x0, dy = y1 - y0, len = fmaxf(fabsf(dx), fabsf(dy));
  int n = (int)len;
  for (int k = 0; k <= n; k++) {
    if ((k + ph) % every) continue;
    float a = n ? (float)k / n : 0;
    int x = (int)(x0 + dx * a), y = (int)(y0 + dy * a);
    if ((unsigned)x < (unsigned)W && (unsigned)y < (unsigned)H) px(x, y, true);
  }
}
static void xline(float x0, float y0, float x1, float y1) {  // a line that shows on light and on dark
  float dx = x1 - x0, dy = y1 - y0, len = fmaxf(fabsf(dx), fabsf(dy));
  int n = (int)len;
  int lx = -9999, ly = -9999;
  for (int k = 0; k <= n; k++) {
    float a = n ? (float)k / n : 0;
    int x = (int)(x0 + dx * a), y = (int)(y0 + dy * a);
    if (x == lx && y == ly) continue;
    lx = x;
    ly = y;
    xpx(x, y);
  }
}
static void oline(float x0, float y0, float x1, float y1) {  // white with a dark edge: shows on anything
  float dx = x1 - x0, dy = y1 - y0, len = fmaxf(fabsf(dx), fabsf(dy));
  int n = (int)len;
  for (int pass = 0; pass < 2; pass++)
    for (int k = 0; k <= n; k++) {
      float a = n ? (float)k / n : 0;
      int x = (int)(x0 + dx * a), y = (int)(y0 + dy * a);
      if (pass == 0) {
        for (int q = 0; q < 4; q++) {
          int xx = x + (q == 0) - (q == 1), yy = y + (q == 2) - (q == 3);
          if ((unsigned)xx < (unsigned)W && (unsigned)yy < (unsigned)H) px(xx, yy, false);
        }
      } else if ((unsigned)x < (unsigned)W && (unsigned)y < (unsigned)H) px(x, y, true);
    }
}
static void textC(int cx, int y, const char* s, bool lit) { textSmall(cx - (int)strlen(s) * 4, y, s, lit); }
// ================================================================ the planet
static void drawPlanet() {
  // the planet's frame from view: M's transpose
  const float* r0 = M[0];
  const float* r1 = M[1];
  const float* r2 = M[2];
  const int x0 = (int)CX - sphR, y0 = (int)CY - sphR;
  for (int yy = 0; yy < sphW; yy++) {
    int y = y0 + yy;
    if (y < 0 || y >= H) continue;
    const Px4* row = sph + yy * sphW;
    for (int xx = 0; xx < sphW; xx++) {
      const Px4& p = row[xx];
      int x = x0 + xx;
      if (p.z == 127) {
        if (p.glow) {  // the atmosphere, brighter on the sunny side
          float s = (p.x * sunV[0] + p.y * sunV[1]) / 127.0f;
          float v = p.glow / 255.0f * (0.12f + 0.5f * clamp01(s + 0.3f));
          if (v > 0.02f) px(x, y, dith(x, y, v));
        }
        continue;
      }
      float nx = p.x / 127.0f, ny = p.y / 127.0f, nz = p.z / 127.0f;
      float lit = nx * sunV[0] + ny * sunV[1] + nz * sunV[2];
      float qx = r0[0] * nx + r1[0] * ny + r2[0] * nz;  // into the planet's frame
      float qy = r0[1] * nx + r1[1] * ny + r2[1] * nz;
      float qz = r0[2] * nx + r1[2] * ny + r2[2] * nz;
      int l = cube[cubeIdx(qx, qy, qz)];
      float v;
      if (lit > 0) {
        if (l > 128) v = (l < 134 ? 0.55f : 0.24f) + 0.22f * lit;  // land (the coast lighter)
        else v = 0.03f + 0.07f * lit;                               // sea
      } else {
        v = l > 128 ? 0.03f : 0.0f;
      }
      float rim = -nz;  // a little darker at the edge
      if (rim < 0.35f) v *= 0.55f + 1.3f * rim;
      px(x, y, dith(x, y, v));
    }
  }
}

// ================================================================ buildings and machines
struct Item { float z; int16_t i, j; uint8_t kind; };  // kind 0 building, 1 blueprint, 2 machine, 3 plot
static Item items[NLAT * NLON + NLON];

static inline void cellView(const Cell& c, float h, float vb[8][3], float sp[8][2], bool& ok) {
  ok = true;
  for (int k = 0; k < 4; k++) {
    float top[3] = {c.b[k][0] + c.n[0] * h, c.b[k][1] + c.n[1] * h, c.b[k][2] + c.n[2] * h};
    viewOf(M, c.b[k], vb[k]);
    viewOf(M, top, vb[k + 4]);
    if (!proj(vb[k], sp[k][0], sp[k][1]) || !proj(vb[k + 4], sp[k + 4][0], sp[k + 4][1])) ok = false;
  }
}
static inline bool facing(const float* nPlanet, const float* atView) {
  float nv[3];
  mul(M, nPlanet, nv);
  return nv[0] * atView[0] + nv[1] * atView[1] + nv[2] * atView[2] < 0;
}

static void drawBuilding(int i, int j, float h, float liveBand, float t) {
  const Cell& c = plots[i * NLON + j];
  float vb[8][3], sp[8][2];
  bool ok;
  cellView(c, h, vb, sp, ok);
  if (!ok) return;
  float nvn[3];
  mul(M, c.n, nvn);
  const float day = nvn[0] * sunV[0] + nvn[1] * sunV[1] + nvn[2] * sunV[2];
  // walls: (bottom corner a, bottom corner b, outward normal)
  static const int WB[4][2] = {{1, 3}, {2, 0}, {3, 2}, {0, 1}};
  const float* WN[4] = {c.e, nullptr, c.u, nullptr};
  for (int f = 0; f < 4; f++) {
    float nf[3];
    if (WN[f]) memcpy(nf, WN[f], sizeof nf);
    else { const float* o = f == 1 ? c.e : c.u; nf[0] = -o[0]; nf[1] = -o[1]; nf[2] = -o[2]; }
    int a = WB[f][0], b = WB[f][1];
    float ctr[3];
    for (int q = 0; q < 3; q++) ctr[q] = (vb[a][q] + vb[b][q] + vb[a + 4][q] + vb[b + 4][q]) * 0.25f;
    if (!facing(nf, ctr)) continue;
    float nv[3];
    mul(M, nf, nv);
    float lit = nv[0] * sunV[0] + nv[1] * sunV[1] + nv[2] * sunV[2];
    float v = day > 0.04f ? (lit > 0.12f ? 0.35f + 0.45f * lit : 0.0f) : 0.0f;
    tri(sp[a][0], sp[a][1], sp[b][0], sp[b][1], sp[b + 4][0], sp[b + 4][1], v);
    tri(sp[a][0], sp[a][1], sp[b + 4][0], sp[b + 4][1], sp[a + 4][0], sp[a + 4][1], v);
    // windows: lit at night as loud as their band is now; dark on the sunny side
    int floors = (int)(h / 3.4f);
    if (floors > 6) floors = 6;
    float wpx = fabsf(sp[a][0] - sp[b][0]) + fabsf(sp[a][1] - sp[b][1]);
    int cols = wpx > 9 ? 2 : 1;
    for (int fl = 0; fl < floors; fl++)
      for (int cc = 0; cc < cols; cc++) {
        float s = cols == 1 ? 0.5f : (cc ? 0.7f : 0.3f), up = (fl + 0.55f) / (floors + 0.3f);
        float bx = sp[a][0] + (sp[b][0] - sp[a][0]) * s, by = sp[a][1] + (sp[b][1] - sp[a][1]) * s;
        float tx = sp[a + 4][0] + (sp[b + 4][0] - sp[a + 4][0]) * s, ty = sp[a + 4][1] + (sp[b + 4][1] - sp[a + 4][1]) * s;
        int x = (int)(bx + (tx - bx) * up), y = (int)(by + (ty - by) * up);
        if ((unsigned)x >= (unsigned)W || (unsigned)y >= (unsigned)H) continue;
        if (day > 0.04f) { if (lit > 0.12f) px(x, y, false); continue; }
        float r = rnd01(i * 97 + j * 13 + f * 5 + cc, fl * 31 + (int)(t * 0.25f + rnd01(i, j) * 9));
        if (r < 0.06f + 0.6f * liveBand * liveBand) px(x, y, true);
      }
  }
  // the roof
  float ctr[3];
  for (int q = 0; q < 3; q++) ctr[q] = (vb[4][q] + vb[5][q] + vb[6][q] + vb[7][q]) * 0.25f;
  if (facing(c.n, ctr)) {
    float v = day > 0.04f ? 0.7f + 0.5f * clamp01(day) : 0.0f;
    tri(sp[4][0], sp[4][1], sp[5][0], sp[5][1], sp[7][0], sp[7][1], v);
    tri(sp[4][0], sp[4][1], sp[7][0], sp[7][1], sp[6][0], sp[6][1], v);
    if (day > 0.04f) {
      line((int)sp[4][0], (int)sp[4][1], (int)sp[5][0], (int)sp[5][1], false);
      line((int)sp[5][0], (int)sp[5][1], (int)sp[7][0], (int)sp[7][1], false);
      line((int)sp[7][0], (int)sp[7][1], (int)sp[6][0], (int)sp[6][1], false);
      line((int)sp[6][0], (int)sp[6][1], (int)sp[4][0], (int)sp[4][1], false);
    }
  }
}

// a building's shadow on the ground (the sunny side), drawn before any building so it falls only on the ground
static void drawShadow(int i, int j, float h) {
  const Cell& c = plots[i * NLON + j];
  float nvn[3];
  mul(M, c.n, nvn);
  float day = nvn[0] * sunV[0] + nvn[1] * sunV[1] + nvn[2] * sunV[2];
  if (day < 0.08f) return;
  // the sun in the planet's frame (M's transpose)
  float sp[3] = {M[0][0] * sunV[0] + M[1][0] * sunV[1] + M[2][0] * sunV[2], M[0][1] * sunV[0] + M[1][1] * sunV[1] + M[2][1] * sunV[2],
                 M[0][2] * sunV[0] + M[1][2] * sunV[1] + M[2][2] * sunV[2]};
  float L = h / fmaxf(day, 0.3f);
  float base[4][2], sh[4][2];
  for (int k = 0; k < 4; k++) {
    float top[3], v[3];
    for (int q = 0; q < 3; q++) top[q] = c.b[k][q] + c.n[q] * h - sp[q] * L;
    viewOf(M, c.b[k], v);
    if (!proj(v, base[k][0], base[k][1])) return;
    viewOf(M, top, v);
    if (!proj(v, sh[k][0], sh[k][1])) return;
  }
  static const int RING[4] = {0, 1, 3, 2};
  for (int q = 0; q < 4; q++) {
    int a = RING[q], b = RING[(q + 1) % 4];
    tri(base[a][0], base[a][1], base[b][0], base[b][1], sh[b][0], sh[b][1], 0);
    tri(base[a][0], base[a][1], sh[b][0], sh[b][1], sh[a][0], sh[a][1], 0);
  }
  tri(sh[0][0], sh[0][1], sh[1][0], sh[1][1], sh[3][0], sh[3][1], 0);
  tri(sh[0][0], sh[0][1], sh[3][0], sh[3][1], sh[2][0], sh[2][1], 0);
}

static void drawBlueprint(int i, int j, float h, int ph) {
  const Cell& c = plots[i * NLON + j];
  float vb[8][3], sp[8][2];
  bool ok;
  cellView(c, h, vb, sp, ok);
  if (!ok) return;
  // the outline of what will stand here: its roof and the corner nearest the camera
  int nearK = 0;
  for (int k = 1; k < 4; k++) if (vb[k][2] < vb[nearK][2]) nearK = k;
  dotted(sp[nearK][0], sp[nearK][1], sp[nearK + 4][0], sp[nearK + 4][1], 3, ph);
  dotted(sp[4][0], sp[4][1], sp[5][0], sp[5][1], 2, ph);
  dotted(sp[5][0], sp[5][1], sp[7][0], sp[7][1], 2, ph);
  dotted(sp[7][0], sp[7][1], sp[6][0], sp[6][1], 2, ph);
  dotted(sp[6][0], sp[6][1], sp[4][0], sp[4][1], 2, ph);
}

static void drawPlot(int i, int j) {
  const Cell& c = plots[i * NLON + j];
  float ctr[3] = {(c.b[0][0] + c.b[3][0]) * 0.5f, (c.b[0][1] + c.b[3][1]) * 0.5f, (c.b[0][2] + c.b[3][2]) * 0.5f}, v[3], sx, sy;
  viewOf(M, ctr, v);
  if (proj(v, sx, sy)) xpx((int)sx, (int)sy);
}

// a machine: lines in its plot's own frame (up, east, north), moved by the live sound
static float machPh[NLON];
static const float MS = 1.5f;  // the machines are landmarks: bigger than the buildings
static void machLine(const Cell& c, const float* o, const float* a, const float* b, float g) {
  // a, b: (east, north, up) in units; g: how much it has been built
  float pa[3], pb[3], va[3], vb2[3], sa[2], sb[2];
  for (int q = 0; q < 3; q++) {
    pa[q] = o[q] + MS * (c.e[q] * a[0] + c.u[q] * a[1] + c.n[q] * a[2] * g);
    pb[q] = o[q] + MS * (c.e[q] * b[0] + c.u[q] * b[1] + c.n[q] * b[2] * g);
  }
  viewOf(M, pa, va);
  viewOf(M, pb, vb2);
  if (!proj(va, sa[0], sa[1]) || !proj(vb2, sb[0], sb[1])) return;
  oline(sa[0], sa[1], sb[0], sb[1]);
}
static bool machPoint(const Cell& c, const float* o, const float* a, float g, float& sx, float& sy) {
  float p[3], v[3];
  for (int q = 0; q < 3; q++) p[q] = o[q] + MS * (c.e[q] * a[0] + c.u[q] * a[1] + c.n[q] * a[2] * g);
  viewOf(M, p, v);
  return proj(v, sx, sy);
}
static void drawMachine(int j, float g, const AudioFrame& a, float t) {
  const Street& s = street[j];
  const Cell& c = plots[s.mrow * NLON + j];
  float o[3] = {(c.b[0][0] + c.b[3][0]) * 0.5f, (c.b[0][1] + c.b[3][1]) * 0.5f, (c.b[0][2] + c.b[3][2]) * 0.5f};
  const float ph = machPh[j];
  switch (s.mach) {
    case MA_MAST: {  // a lattice mast; its light flashes on the beats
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
      float sx, sy;
      if (g > 0.95f && machPoint(c, o, top, g, sx, sy)) {
        disc(sx, sy, a.beat > 0.35f ? 2.6f : 1.0f, 1.0f);
        if (a.beat > 0.6f) { xline(sx - 6, sy, sx + 6, sy); xline(sx, sy - 6, sx, sy + 6); }
      }
      break;
    }
    case MA_PUMP: {  // a pumpjack: its beam nods with the bass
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
    case MA_TURBINE: {  // a wind turbine: it turns with the middle of the sound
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
    case MA_RADAR: {  // a radar: the dish sweeps round with the treble
      float p0[3] = {0, 0, 0}, p1[3] = {0, 0, 5};
      machLine(c, o, p0, p1, g);
      if (g < 0.95f) break;
      float de = cosf(ph), dn = sinf(ph);           // where it looks (flat)
      float pe = -dn, pn = de;                       // across it
      const float tilt = 0.55f, rr = 3.6f;
      float fe = de * cosf(tilt), fn = dn * cosf(tilt), fu = sinf(tilt);  // facing, tilted up
      float ue = -de * sinf(tilt), un = -dn * sinf(tilt), uu = cosf(tilt);
      float prev[3];
      for (int k = 0; k <= 10; k++) {
        float be = -1.2f + 2.4f * k / 10;
        float q[3] = {rr * (cosf(be) * pe + sinf(be) * ue) - 1.2f * fe * (1 - fabsf(be) / 1.2f) * 0,
                      rr * (cosf(be) * pn + sinf(be) * un), 7 + rr * sinf(be) * uu};
        // the dish's rim, a little cupped towards where it looks
        float cup = 0.9f * (1 - cosf(be));
        q[0] += fe * cup;
        q[1] += fn * cup;
        q[2] += fu * cup;
        if (k) machLine(c, o, prev, q, 1);
        memcpy(prev, q, sizeof prev);
      }
      float ctr[3] = {0, 0, 7}, feed[3] = {fe * 3.2f, fn * 3.2f, 7 + fu * 3.2f};
      machLine(c, o, p1, ctr, 1);
      machLine(c, o, ctr, feed, 1);
      break;
    }
  }
  (void)t;
}

// ================================================================ the sky: satellites (the notes), the moon, rings
static const float LEAD = 1.5f;   // a satellite leaves the ground this long before its note
static const float STAY = 3.5f;   // and stays up this long after it
static const float FALL = 1.3f;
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
static void orbitPoint(const SatK& s, float ph, float r, float* w) {
  float x = r * cosf(ph), z = r * sinf(ph);
  float y1 = -z * sinf(s.incl), z1 = z * cosf(s.incl);
  float cn = cosf(s.node), sn = sinf(s.node);
  w[0] = x * cn - z1 * sn;
  w[1] = y1;
  w[2] = x * sn + z1 * cn;
}
// where a note's satellite is at time u: rising from the ground before the note, in orbit while it sounds and a while
// after, then falling and burning up
static bool satAt(const score::Note& n, const SatK& k, float u, float* w) {
  const float tL = n.t0 - LEAD, tEnd = n.t1 + STAY;
  if (u < tL || u > tEnd + FALL) return false;
  float r = k.r;
  if (u < n.t0) r = R + (k.r - R) * ease((u - tL) / LEAD);
  else if (u > tEnd) r = k.r - (k.r - R) * clamp01((u - tEnd) / FALL);
  orbitPoint(k, k.ph0 + k.w * (u - n.t0), r, w);
  return true;
}
static void orbitRing(const SatK& s, int dots, bool nearSide) {
  for (int k = 0; k < dots; k += 4) {
    float w[3], v[3], sx, sy;
    orbitPoint(s, k * PI2 / dots, s.r, w);
    mul(V, w, v);
    v[2] += DIST;
    if ((v[2] < DIST) != nearSide) continue;
    if (!proj(v, sx, sy) || hidden(v, sx, sy)) continue;
    px((int)sx, (int)sy, true);
  }
}
static int satCount = 0;
static const int MAXSAT = 10;
static int satList[MAXSAT];
static void pickSats(float T) {
  satCount = 0;
  if (!sc) return;
  // the notes with a satellite up now: started before T + LEAD, ended after T - STAY - FALL; the latest 16
  int hi = sc->nNotes;
  int lo = 0, hi2 = hi;
  while (lo < hi2) { int m = (lo + hi2) / 2; if (sc->note[m].t0 <= T + LEAD) lo = m + 1; else hi2 = m; }
  for (int q = lo - 1; q >= 0 && satCount < MAXSAT; q--) {
    const score::Note& n = sc->note[q];
    if (n.t0 < T - 40) break;
    if (n.t1 + STAY + FALL < T) continue;
    if (n.s < 140 || n.t1 - n.t0 < 0.14f) continue;
    satList[satCount++] = q;
  }
}
static void drawSat(int q, float T, bool nearSide, bool labels) {
  const score::Note& n = sc->note[q];
  SatK k = satOf(n);
  float w[3], v[3], sx, sy;
  // the trail: rising, the exhaust; in orbit, as long as the note (2.4 s at most)
  float len = T < n.t0 ? T - (n.t0 - LEAD) : fminf(2.4f, fminf(T, n.t1) - n.t0);
  if (len > 0.04f) {
    int steps = (int)(len / 0.04f);
    if (steps > 60) steps = 60;
    for (int s = 1; s <= steps; s++) {
      float u = T - len * s / steps;
      if (!satAt(n, k, u, w)) continue;
      mul(V, w, v);
      v[2] += DIST;
      if ((v[2] < DIST) != nearSide) continue;
      if (!proj(v, sx, sy) || hidden(v, sx, sy)) continue;
      if (T < n.t0 ? (s & 1) : (s < steps * 0.5f || !(s & 1))) px((int)sx, (int)sy, true);
    }
  }
  if (!satAt(n, k, T, w)) return;
  mul(V, w, v);
  v[2] += DIST;
  if ((v[2] < DIST) != nearSide) return;
  if (!proj(v, sx, sy) || hidden(v, sx, sy)) return;
  int x = (int)sx, y = (int)sy;
  if (T > n.t1 + STAY) { disc(sx, sy, 1.2f + 3.2f * clamp01((T - n.t1 - STAY) / FALL), 0.7f); return; }  // burning up
  if (T < n.t0) {  // a rocket on its way up
    fill(x - 1, y - 1, 2, 3, true);
    return;
  }
  bool sounding = T <= n.t1;
  fill(x - 1, y - 1, 3, 3, true);
  line(x - 6, y, x - 3, y, true);
  line(x + 3, y, x + 6, y, true);
  line(x - 6, y - 1, x - 3, y - 1, true);
  line(x + 3, y - 1, x + 6, y - 1, true);
  if (sounding) {
    px(x, y - 3, true);
    px(x, y - 4, true);
    if (labels) {
      char b[8];
      notes::name(n.k, b);
      textSmall(x + 8, y - 4, b, true);
    }
  }
}

static void drawMoon(float ang, bool nearSide) {
  float w[3] = {cosf(ang) * R * 2.15f, sinf(ang) * R * 0.40f, sinf(ang) * R * 2.15f}, v[3], sx, sy;
  mul(V, w, v);
  v[2] += DIST;
  if ((v[2] < DIST) != nearSide) return;
  if (!proj(v, sx, sy) || hidden(v, sx, sy)) return;
  float rr = 6.5f * F / v[2];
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

static void ringAt(float rad, int skip, bool nearSide) {
  for (int k = 0; k < 180; k += skip) {
    float an = k * PI2 / 180, w[3] = {cosf(an) * rad, 0, sinf(an) * rad}, v[3], sx, sy;
    mul(V, w, v);
    v[2] += DIST;
    if ((v[2] < DIST) != nearSide) continue;
    if (!proj(v, sx, sy) || hidden(v, sx, sy)) continue;
    px((int)sx, (int)sy, true);
  }
}

// the twelve notes as stars round everything: the sounding ones light, the chord drawn between them
static void drawZodiac(float yaw, bool nearSide, bool labels, const bool* on) {
  static const char* const PCN[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
  const float rr = R * 2.55f, tilt = 0.30f;
  float sx[12], sy[12], vz[12];
  bool ok[12];
  for (int p = 0; p < 12; p++) {
    float an = yaw + p * 30 * DEG, x = rr * cosf(an), z = rr * sinf(an);
    float w[3] = {x, -z * sinf(tilt) + 14, z * cosf(tilt)}, v[3];
    mul(V, w, v);
    v[2] += DIST;
    vz[p] = v[2];
    ok[p] = proj(v, sx[p], sy[p]) && !hidden(v, sx[p], sy[p]);
  }
  for (int p = 0; p < 12; p++) {
    if (!ok[p] || ((vz[p] < DIST) != nearSide)) continue;
    int x = (int)sx[p], y = (int)sy[p];
    if (on[p]) {
      disc(x + 0.5f, y + 0.5f, 3, 1.0f);
      line(x - 7, y, x + 7, y, true);
      line(x, y - 7, x, y + 7, true);
    } else {
      px(x, y, true);
    }
    if (labels && on[p]) textC(x, y + 6, PCN[p], true);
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
  const bool know = sc && scanned >= T;
  const float per = sc ? sc->period() : 0.5f;

  // ---- the camera's path: round the planet, faster when the song is loud; it rises before a loud part and drops in
  float yaw = 0.035f * T + 0.12f * cumAt(T);
  if (!haveYaw) { yawOffset = lastYaw - yaw; haveYaw = true; }
  yaw += yawOffset;
  lastYaw = yaw;
  float eNow = energyAt(T), eAhead = energyAt(T + 2.5f);
  float pitch = 0.30f + 0.06f * sinf(T * 0.09f) + 0.16f * clamp01((eAhead - eNow) / 0.25f) - 0.06f * clamp01((eNow - 0.5f) / 0.3f);
  // the planet: one turn is the whole song; the street of this moment stands 40 degrees right of the middle (seen from
  // the side as it goes up), the city built so far across the middle and to the left, the plan coming up on the right
  const float lamNow = PI2 * T / D, OFF = 40 * DEG;
  const float lamC = atan2f(-cosf(yaw), -sinf(yaw));
  setCamera(yaw, pitch, lamC - lamNow + OFF);
  int now = (int)(T / D * NLON);
  if (now >= NLON) now = NLON - 1;

  // ---- the street being built: how far, beat by beat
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
  // where the scan has not got yet: the street of now from the live sound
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
  // the machines move with the sound as it plays
  const float bass = a.bass, mid = a.mid, tre = a.treble;
  for (int j = 0; j < NLON; j++) {
    float sp = 0;
    switch (street[j].mach) {
      case MA_PUMP: sp = 0.8f + 9 * bass * bass; break;
      case MA_TURBINE: sp = 0.4f + 11 * mid; break;
      case MA_RADAR: sp = 0.3f + 6 * tre; break;
    }
    if (on) machPh[j] += sp * dt;
  }

  // ---- what stands, what is being built, what is planned
  int n = 0;
  population = 0;
  nBuild = 0;
  nMach = 0;
  const int ahead = 4;
  for (int j = 0; j < NLON; j++) {
    const Street& st = street[j];
    int rel = (j - now + NLON) % NLON;              // 0 = now, 1.. = the future, .. NLON-1 = just built
    bool past = j < now, cur = j == now, fut = j > now;
    if (fut && !st.known) continue;
    for (int i = 0; i < NLAT; i++) {
      const Cell& c = plots[i * NLON + j];
      if (!c.land) continue;
      if (st.mach && st.mrow == i) continue;
      if (!fut) {  // the city's size: everything built, seen or not
        float hb = (st.known ? st.h[i] : liveH[i]) * c.hr * (cur ? grow : 1);
        if (hb >= 0.5f) { nBuild++; population += (uint32_t)(hb * hb * 160 + 300); }
      }
      float h = (st.known ? st.h[i] : liveH[i]) * c.hr;
      uint8_t kind = 0;
      if (cur) h *= grow;
      if (fut) kind = rel <= ahead ? 1 : 3;
      if (!fut && h < 0.5f) continue;
      float ctr[3] = {c.n[0] * R, c.n[1] * R, c.n[2] * R}, v[3];
      viewOf(M, ctr, v);
      float nv[3];
      mul(M, c.n, nv);
      if (nv[0] * v[0] + nv[1] * v[1] + nv[2] * v[2] > -0.08f * v[2]) continue;  // round the back
      items[n++] = {v[2], (int16_t)i, (int16_t)j, kind};
    }
    if (st.mach && (past || cur || (fut && rel <= ahead))) {
      const Cell& c = plots[st.mrow * NLON + j];
      float ctr[3] = {c.n[0] * R, c.n[1] * R, c.n[2] * R}, v[3], nv[3];
      viewOf(M, ctr, v);
      mul(M, c.n, nv);
      if (nv[0] * v[0] + nv[1] * v[1] + nv[2] * v[2] <= -0.05f * v[2]) items[n++] = {v[2], (int16_t)st.mrow, (int16_t)j, 2};
      if (!fut) nMach++;
    }
  }
  for (int p = 1; p < n; p++)
    for (int q = p; q > 0 && items[q].z > items[q - 1].z; q--) { Item x = items[q]; items[q] = items[q - 1]; items[q - 1] = x; }

  // ---- the sky's clockwork: the moon once round in 8 beats, a ring on every beat, the notes
  float bp = sc && sc->nBeats ? sc->beatPos(T) : T / per;
  float moon = PI2 * bp / 8;
  float ringAge[4];
  int nr = 0;
  if (sc && sc->nBeats) {
    int bi = sc->beatsUpTo(T);
    for (int q = bi - 1; q >= 0 && nr < 4 && T - sc->beat[q] < 0.9f; q--) ringAge[nr++] = T - sc->beat[q];
  }
  pickSats(T);
  bool pcOn[12] = {};
  if (sc)
    for (int q = 0; q < satCount; q++) {
      const score::Note& nn = sc->note[satList[q]];
      if (nn.t0 <= T && nn.t1 >= T) pcOn[notes::pitchClass(nn.k)] = true;
    }
  const float zyaw = 0.04f * t;

  // ---- draw: far, the planet and its city, near
  clear(false);
  for (int k = 0; k < 180; k++) {
    float v[3];
    mul(V, stars[k], v);
    if (v[2] < 0.2f) continue;
    float sx = CX + v[0] / v[2] * F, sy = CY - v[1] / v[2] * F;
    if ((hash2(k, (int)(t * 3)) & 15) == 0) continue;
    int x = (int)sx, y = (int)sy;
    if ((unsigned)x < (unsigned)W && (unsigned)y < (unsigned)H) {
      px(x, y, true);
      if (k % 23 == 0 && x + 1 < W && y + 1 < H) { px(x + 1, y, true); px(x, y + 1, true); }
    }
  }
  drawZodiac(zyaw, false, w.labels, pcOn);
  for (int q = 0; q < satCount; q++) {
    const score::Note& nn = sc->note[satList[q]];
    if (nn.t0 <= T && T <= nn.t1) orbitRing(satOf(nn), 160, false);
  }
  for (int q = 0; q < satCount; q++) drawSat(satList[q], T, false, w.labels);
  drawMoon(moon, false);
  for (int q = 0; q < nr; q++) ringAt(R * (1.05f + 1.8f * ringAge[q] / 0.9f), ringAge[q] < 0.4f ? 2 : 4, false);
  drawPlanet();
  // the survey line: how far round the scan has got
  if (sc && !sc->done && scanned > T) {
    float lam = PI2 * scanned / D;
    for (int k = 0; k <= 60; k++) {
      float phi = LAT0 + (LAT1 - LAT0) * k / 60;
      float p[3] = {cosf(phi) * cosf(lam) * R, sinf(phi) * R, cosf(phi) * sinf(lam) * R}, v[3], nv[3], sx, sy;
      viewOf(M, p, v);
      float nn[3] = {p[0] / R, p[1] / R, p[2] / R};
      mul(M, nn, nv);
      if (nv[0] * v[0] + nv[1] * v[1] + nv[2] * v[2] > 0) continue;
      if (proj(v, sx, sy) && (k & 1)) xpx((int)sx, (int)sy);
    }
  }
  {  // the front: where the building is (a faint line between this moment's street and the next)
    float lam = lonOf(now) + 0.5f * PI2 / NLON;
    for (int k = 0; k <= 48; k += 2) {
      float phi = LAT0 + (LAT1 - LAT0) * k / 48;
      float p[3] = {cosf(phi) * cosf(lam) * (R + 0.5f), sinf(phi) * (R + 0.5f), cosf(phi) * sinf(lam) * (R + 0.5f)}, v[3], sx, sy, nv[3];
      float nn[3] = {cosf(phi) * cosf(lam), sinf(phi), cosf(phi) * sinf(lam)};
      viewOf(M, p, v);
      mul(M, nn, nv);
      if (nv[0] * v[0] + nv[1] * v[1] + nv[2] * v[2] > 0) continue;
      if (proj(v, sx, sy)) xpx((int)sx, (int)sy);
    }
  }
  for (int q = 0; q < n; q++) {  // the shadows first
    const Item& it = items[q];
    if (it.kind) continue;
    const Street& st = street[it.j];
    drawShadow(it.i, it.j, (st.known ? st.h[it.i] : liveH[it.i]) * plots[it.i * NLON + it.j].hr * (it.j == now ? grow : 1));
  }
  for (int q = 0; q < n; q++) {
    const Item& it = items[q];
    const Street& st = street[it.j];
    const Cell& c = plots[it.i * NLON + it.j];
    int g = groupOf(it.i);
    float live = on ? fmaxf(a.band[3 * g], a.band[3 * g + 2]) : 0;
    if (it.kind == 0) drawBuilding(it.i, it.j, (st.known ? st.h[it.i] : liveH[it.i]) * c.hr * (it.j == now ? grow : 1), live, t);
    else if (it.kind == 1) drawBlueprint(it.i, it.j, st.h[it.i] * c.hr, (int)(t * 4));
    else if (it.kind == 3) drawPlot(it.i, it.j);
    else drawMachine(it.j, it.j == now ? grow : (it.j > now ? 0.15f : 1), a, t);
  }
  for (int q = 0; q < nr; q++) ringAt(R * (1.05f + 1.8f * ringAge[q] / 0.9f), ringAge[q] < 0.4f ? 2 : 4, true);
  drawMoon(moon, true);
  for (int q = 0; q < satCount; q++) {
    const score::Note& nn = sc->note[satList[q]];
    if (nn.t0 <= T && T <= nn.t1) orbitRing(satOf(nn), 160, true);
  }
  for (int q = 0; q < satCount; q++) drawSat(satList[q], T, true, w.labels);
  drawZodiac(zyaw, true, w.labels, pcOn);

  (void)know;
}

uint32_t worldPopulation() { return population; }
int worldBuildings() { return nBuild; }
int worldSatellites() { return satCount; }
int worldMachines() { return nMach; }
