// MP3.EXE 2.0: 3D visualizers, each turning the sound into a 3D picture its own way, and the notes.
//  SKYLINE    frequency = left to right, loudness = how tall, time = depth: a city street is built from the spectrum
//             (live, as scaffolding at the front) and on every beat it is finished and pushed back into the city
//  SCULPTURE  frequency = the angle round an axis, loudness = the radius, time = height: a turning sculpture printed
//             layer by layer, a 3D printer's head going round the newest layer
//  PLANET     frequency = latitude (bass at the equator, treble at the poles), loudness = mountains, time = longitude:
//             the turning planet is raised by the music where it faces you, and keeps it all the way round
//  CRYSTAL    each band pushes out its own corners of a crystal (an icosphere: bass at the bottom, treble at the top),
//             live; flat-shaded faces; beats spin it
//  NOTES      the notes heard (notes.cpp) as a piano roll: the keyboard lit, each note a bar as long as it lasted,
//             the names, the chord
//  COMETS     a flight through space: every note is a comet coming past, its direction from the note (C at the top,
//             then round like a clock), its distance from the octave, its tail as long as the note was held
#include "notes.h"
#include "vhelp.h"

// ---------------------------------------------------------------- shared

static void tri(float ax, float ay, float bx, float by, float cx, float cy, float v) {
  int x0 = (int)floorf(fminf(ax, fminf(bx, cx))), x1 = (int)ceilf(fmaxf(ax, fmaxf(bx, cx)));
  int y0 = (int)floorf(fminf(ay, fminf(by, cy))), y1 = (int)ceilf(fmaxf(ay, fmaxf(by, cy)));
  if (x0 < 0) x0 = 0;
  if (y0 < 0) y0 = 0;
  if (x1 > W - 1) x1 = W - 1;
  if (y1 > H - 1) y1 = H - 1;
  float area = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
  if (fabsf(area) < 0.3f) return;
  float sg = area > 0 ? 1.0f : -1.0f;
  for (int y = y0; y <= y1; y++) {
    float py = y + 0.5f;
    for (int x = x0; x <= x1; x++) {
      float pxf = x + 0.5f;
      float w0 = ((bx - ax) * (py - ay) - (by - ay) * (pxf - ax)) * sg;
      float w1 = ((cx - bx) * (py - by) - (cy - by) * (pxf - bx)) * sg;
      float w2 = ((ax - cx) * (py - cy) - (ay - cy) * (pxf - cx)) * sg;
      if (w0 >= 0 && w1 >= 0 && w2 >= 0) dpx(x, y, v);
    }
  }
}

static void lineDot(int x0, int y0, int x1, int y1, int step, bool lit) {
  int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy, n = 0;
  for (int guard = 0; guard < 2000; guard++) {
    if (n++ % step == 0) px(x0, y0, lit);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

static void stars(int seed, int yMax, float t) {
  for (int i = 0; i < 90; i++) {
    int x = hash2(i, seed) % W, y = hash2(seed, i * 7 + 3) % (yMax > 0 ? yMax : 1);
    bool tw = (hash2(i, (int)(t * 2)) & 15) != 0;
    if (tw) px(x, y, true);
  }
}

// the song, the time and the battery along the top (light on the dark sky)
static void topText(const Song& s, const Clock& c, bool lit) {
  char ti[100], ar[80], b[48], e[16], d[16];
  ascii(s.title[0] ? s.title : s.card, ti, sizeof ti);
  ascii(s.artist, ar, sizeof ar);
  cut(ti, 30);
  cut(ar, 30);
  textSmall(6, 5, ti, lit);
  textSmall(6, 16, ar, lit);
  timeStr(e, sizeof e, s.elapsed);
  timeStr(d, sizeof d, s.duration);
  snprintf(b, sizeof b, s.paused ? "PAUSED" : "%s/%s", e, d);
  textR(W - 6, 16, b, lit);
  if (c.valid) { snprintf(b, sizeof b, "%02d:%02d", c.hour, c.min); textR(W - 52, 5, b, lit); }
  battery::drawRight(W - 6, 3, px, lit, 1);
}

// ================================================================ SKYLINE

namespace sky {
constexpr int NCOL = 16, NROW = 9;
constexpr float F = 250, CAMY = 150, HOR = 52, ZN = 161, DEPTH = 46, COLW = 16, BW = 11, BD = 28, HMAX = 112;
static float h[NROW][NCOL];
static uint32_t id[NROW];
static int n = 0;
static float scaf[NCOL], pk[NCOL], slide = 0, since = 0, age0 = 9, camX = 0;
static uint32_t lastBeats = 0, nextId = 1;
static inline float X(float x, float z) { return 200 + F * (x - camX) / z; }
static inline float Y(float y, float z) { return HOR + F * (CAMY - y) / z; }
}  // namespace sky

static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }

static void skyBox(float x0, float x1, float z0, float z1, float yb, float yt, float fog, uint32_t seed, bool windows, float t) {
  using namespace sky;
  const float front = lerpf(0.20f, 0.34f, fog), side = lerpf(0.06f, 0.30f, fog), top = lerpf(0.68f, 0.42f, fog);
  // the roof
  float yB = Y(yt, z1), yF = Y(yt, z0);
  for (int y = (int)ceilf(yB); y <= (int)floorf(yF); y++) {
    if (y < 0 || y >= H) continue;
    float q = yF > yB ? (y - yB) / (yF - yB) : 1;
    int xl = (int)ceilf(lerpf(X(x0, z1), X(x0, z0), q)), xr = (int)floorf(lerpf(X(x1, z1), X(x1, z0), q));
    for (int x = xl < 0 ? 0 : xl; x <= xr && x < W; x++) dpx(x, y, top);
  }
  // the side we can see (towards the middle)
  if (x1 < camX || x0 > camX) {
    float xe = x1 < camX ? x1 : x0;
    float xa = X(xe, z0), xs = X(xe, z1);
    int lo = (int)ceilf(fminf(xa, xs)), hi = (int)floorf(fmaxf(xa, xs));
    for (int x = lo < 0 ? 0 : lo; x <= hi && x < W; x++) {
      float q = fabsf(xs - xa) > 0.01f ? (x - xa) / (xs - xa) : 0;
      int yt0 = (int)ceilf(lerpf(Y(yt, z0), Y(yt, z1), q)), yb0 = (int)floorf(lerpf(Y(yb, z0), Y(yb, z1), q));
      for (int y = yt0 < 0 ? 0 : yt0; y <= yb0 && y < H; y++) dpx(x, y, side);
    }
  }
  // the front, with windows
  int fx0 = (int)ceilf(X(x0, z0)), fx1 = (int)floorf(X(x1, z0)), fy0 = (int)ceilf(Y(yt, z0)), fy1 = (int)floorf(Y(yb, z0));
  for (int y = fy0 < 0 ? 0 : fy0; y <= fy1 && y < H; y++)
    for (int x = fx0 < 0 ? 0 : fx0; x <= fx1 && x < W; x++) dpx(x, y, front);
  line(fx0, fy0, fx1, fy0, true);
  if (windows) {
    const float ppu = F / z0;
    if (6 * ppu >= 3.2f) {
      int floorN = 0;
      for (float wy = yb + 3; wy + 2.6f < yt; wy += 6, floorN++)
        for (int w = 0; w < 3; w++) {
          uint32_t hh = hash2((int)seed, floorN * 7 + w);
          bool lit = (hh % 100) < 46 || ((hh >> 8) % 100 < 6 && fmodf(t * 0.13f + (hh % 17), 2.0f) < 1.0f);
          if (!lit) continue;
          float wx = x0 + 1.4f + w * 3.3f;
          int ax = (int)lroundf(X(wx, z0)), bx = (int)lroundf(X(wx + 1.8f, z0));
          int ay = (int)lroundf(Y(wy + 2.6f, z0)), by = (int)lroundf(Y(wy, z0));
          fill(ax, ay, bx - ax > 0 ? bx - ax : 1, by - ay > 0 ? by - ay : 1, true);
        }
    }
  }
}

static void scaffold(float x0, float x1, float z0, float z1, float hgt) {  // dotted, so the city shows through
  using namespace sky;
  if (hgt < 2) return;
  auto L = [&](float ax, float ay, float az, float bx, float by, float bz, int step) {
    lineDot((int)X(ax, az), (int)Y(ay, az), (int)X(bx, bz), (int)Y(by, bz), step, true);
  };
  L(x0, 0, z0, x0, hgt, z0, 2);
  L(x1, 0, z0, x1, hgt, z0, 2);
  L(x0, hgt, z0, x1, hgt, z0, 1);
  L(x0, hgt, z1, x1, hgt, z1, 2);
  L(x0, hgt, z0, x0, hgt, z1, 2);
  L(x1, hgt, z0, x1, hgt, z1, 2);
  for (float y = 12; y < hgt; y += 12) L(x0, y, z0, x1, y, z0, 3);  // the scaffold's levels
  L(x0, 0, z0, x1, hgt, z0, 4);                                       // one brace
}

static void viewSkyline(const Song& s, const Clock& c, const AudioFrame& a, float t, float dt) {
  using namespace sky;
  const bool on = running(s) && a.live;
  camX = 22 * sinf(t * 0.13f);
  // the live row (scaffolding) follows the spectrum; its loudest moment is what gets built
  for (int col = 0; col < NCOL; col++) {
    float v = on ? fmaxf(a.band[3 * col], fmaxf(a.band[3 * col + 1], a.band[3 * col + 2])) : 0;
    float target = 4 + HMAX * powf(v, 1.9f);
    scaf[col] += (target - scaf[col]) * fminf(1.0f, dt * 10);
    if (scaf[col] > pk[col]) pk[col] = scaf[col];
  }
  since += dt;
  age0 += dt;
  bool beat = a.beats != lastBeats;
  lastBeats = a.beats;
  if (on && ((beat && since > 0.32f) || since > 1.4f)) {  // build it: the street goes into the city
    for (int r = NROW - 1; r > 0; r--) { memcpy(h[r], h[r - 1], sizeof h[0]); id[r] = id[r - 1]; }
    memcpy(h[0], pk, sizeof pk);
    id[0] = nextId++;
    if (n < NROW) n++;
    for (int col = 0; col < NCOL; col++) pk[col] = scaf[col];
    slide = -1;
    since = 0;
    age0 = 0;
  }
  slide += (0 - slide) * fminf(1.0f, dt * 7);
  // the night: stars, the moon, the glow over the city, the streets
  clear(false);
  stars(11, 120, t);
  disc(338.5f, 44.5f, 11, 0.95f);
  disc(343.5f, 41.5f, 10, 0.0f);
  for (int y = 92; y < 122; y++)
    for (int x = 0; x < W; x++) dpx(x, y, (y - 92) / 30.0f * 0.3f);
  const float zFar = ZN + DEPTH * (NROW + 1);
  for (int col = 0; col <= NCOL; col++) {
    float x = -128 + col * COLW - (COLW - BW) / 2;
    lineDot((int)X(x, ZN - 30), (int)Y(0, ZN - 30), (int)X(x, zFar), (int)Y(0, zFar), 3, true);
  }
  for (int r = 0; r <= n; r++) {
    float z = ZN + DEPTH * (r + 1 + slide) - 9;
    if (z < ZN - 20) continue;
    lineDot((int)X(-132, z), (int)Y(0, z), (int)X(132, z), (int)Y(0, z), 4, true);
  }
  // back to front; in a row the outer buildings first (the inner ones cover their sides)
  int order[NCOL];
  for (int i = 0; i < NCOL; i++) order[i] = i;
  for (int i = 1; i < NCOL; i++)
    for (int j = i; j > 0; j--) {
      float dj = fabsf(-128 + (order[j] + 0.5f) * COLW - camX), dk = fabsf(-128 + (order[j - 1] + 0.5f) * COLW - camX);
      if (dj > dk) { int q = order[j]; order[j] = order[j - 1]; order[j - 1] = q; } else break;
    }
  for (int r = n - 1; r >= 0; r--) {
    const float z0 = ZN + DEPTH * (r + 1 + slide), z1 = z0 + BD;
    const float fog = clamp01((z0 - ZN) / (DEPTH * NROW));
    const float rise = r == 0 ? clamp01(age0 / 0.35f) : 1.0f;
    float tallest = 0;
    int tCol = -1;
    for (int col = 0; col < NCOL; col++) if (h[r][col] > tallest) { tallest = h[r][col]; tCol = col; }
    for (int oi = 0; oi < NCOL; oi++) {
      const int col = order[oi];
      float hg = h[r][col] * (1 - (1 - rise) * (1 - rise));
      if (hg < 3) continue;
      const float xc = -128 + (col + 0.5f) * COLW, x0 = xc - BW / 2, x1 = xc + BW / 2;
      const uint32_t seed = hash2((int)id[r], col);
      if (hg > 70 && seed % 3 == 0) {  // a setback tower
        skyBox(x0, x1, z0, z1, 0, hg * 0.7f, fog, seed, true, t);
        skyBox(x0 + 2.5f, x1 - 2.5f, z0 + 5, z1 - 5, hg * 0.7f, hg, fog, seed + 1, true, t);
      } else {
        skyBox(x0, x1, z0, z1, 0, hg, fog, seed, true, t);
        if (seed % 5 == 1 && hg > 20 && hg < 65) skyBox(xc - 1.6f, xc + 1.6f, z0 + 9, z0 + 13, hg, hg + 5, fog, 0, false, t);
      }
      if (col == tCol && hg > 85) {  // the tallest in the street: an aerial with a light
        float zc = z0 + BD / 2;
        int ax = (int)X(xc, zc), ay = (int)Y(hg, zc), ty = (int)Y(hg + 16, zc);
        line(ax, ay, ax, ty, true);
        if (fmodf(t + (seed % 7) * 0.13f, 1.2f) < 0.6f) disc(ax + 0.5f, ty + 0.5f, 1.8f, 1.0f);
      }
    }
  }
  // the street being built: scaffolding
  if (on || s.paused)
    for (int oi = 0; oi < NCOL; oi++) {
      const int col = order[oi];
      const float xc = -128 + (col + 0.5f) * COLW;
      scaffold(xc - BW / 2, xc + BW / 2, ZN, ZN + BD, scaf[col]);
    }
  topText(s, c, true);
}

// ================================================================ SCULPTURE

namespace scu {
constexpr int NR = 30, NA = 48;
constexpr float R0 = 22, RK = 70, DY = 6.2f, F = 440, D = 430, PITCH = 0.42f, CX = 200, CY = 160;
static float r[NR][NA];
static int n = 0;
static float acc = 0, yaw = 0, spin = 0.5f;
static uint32_t layers = 0, lastBeats = 0;
}  // namespace scu

static void scuProj(float x, float y, float z, float& sx, float& sy, float& dz) {
  using namespace scu;
  float cy = cosf(yaw), sy0 = sinf(yaw), cp = cosf(PITCH), sp = sinf(PITCH);
  float xr = x * cy - z * sy0, zr = x * sy0 + z * cy;
  float yr = y * cp - zr * sp, zz = y * sp + zr * cp;
  float s = F / (D + zz);
  sx = CX + xr * s;
  sy = CY - yr * s;
  dz = zz;
}

static void viewSculpture(const Song& s, const Clock& c, const AudioFrame& a, float t, float dt) {
  using namespace scu;
  const bool on = running(s) && a.live;
  if (a.beats != lastBeats) { lastBeats = a.beats; if (on) spin += 0.9f; }
  spin += (0.45f - spin) * fminf(1.0f, dt * 1.5f);
  yaw += spin * dt;
  if (on) {  // a new layer six times a second
    acc += dt * 6;
    while (acc >= 1) {
      acc -= 1;
      for (int j = NR - 1; j > 0; j--) memcpy(r[j], r[j - 1], sizeof r[0]);
      float raw[NA];
      for (int i = 0; i < NA; i++) {
        int m = i < NA / 2 ? i : NA - 1 - i;  // the same on both sides
        float v = fmaxf(a.band[2 * m], a.band[2 * m + 1]);
        raw[i] = R0 + RK * powf(v, 1.15f);
      }
      for (int i = 0; i < NA; i++) r[0][i] = 0.25f * raw[(i + NA - 1) % NA] + 0.5f * raw[i] + 0.25f * raw[(i + 1) % NA];
      if (n < NR) n++;
      layers++;
    }
  }
  clear(false);
  stars(23, H, t);
  // the build plate
  const float plateY = -(NR / 2.0f) * DY - 4;
  {
    float pts[64][2];
    for (int i = 0; i < 64; i++) {
      float an = i * 6.2832f / 64, dz;
      scuProj(cosf(an) * 112, plateY, sinf(an) * 112, pts[i][0], pts[i][1], dz);
    }
    float cxp, cyp, dz;
    scuProj(0, plateY, 0, cxp, cyp, dz);
    for (int i = 0; i < 64; i++) tri(cxp, cyp, pts[i][0], pts[i][1], pts[(i + 1) % 64][0], pts[(i + 1) % 64][1], 0.22f);
    for (int i = 0; i < 64; i++) line((int)pts[i][0], (int)pts[i][1], (int)pts[(i + 1) % 64][0], (int)pts[(i + 1) % 64][1], true);
  }
  // the layers: the front of each ring solid, the back dotted; ribs every 4th point
  static float (*P)[NA][3] = nullptr;  // the projected rings (PSRAM)
  if (!P) P = (float(*)[NA][3])bigAlloc(sizeof(float) * NR * NA * 3);
  if (!P) return;
  for (int j = 0; j < n; j++) {  // printed up from the plate; once full, the sculpture sinks as layers come
    float y = plateY + 4 + (n < NR ? (n - 1 - j) : (NR - 1 - j - acc)) * DY;
    for (int i = 0; i < NA; i++) {
      float an = i * 6.2832f / NA;
      scuProj(cosf(an) * r[j][i], y, sinf(an) * r[j][i], P[j][i][0], P[j][i][1], P[j][i][2]);
    }
  }
  for (int j = n - 1; j >= 0; j--)
    for (int i = 0; i < NA; i++) {
      const float* p = P[j][i];
      const float* q = P[j][(i + 1) % NA];
      bool front = p[2] < 0 && q[2] < 0;
      if (front) {
        line((int)p[0], (int)p[1], (int)q[0], (int)q[1], true);
        if (j == 0) line((int)p[0], (int)p[1] - 1, (int)q[0], (int)q[1] - 1, true);
      } else lineDot((int)p[0], (int)p[1], (int)q[0], (int)q[1], 3, true);
      if ((i & 3) == 0 && j + 1 < n) {
        const float* u = P[j + 1][i];
        if (p[2] < 0 && u[2] < 0) line((int)p[0], (int)p[1], (int)u[0], (int)u[1], true);
        else if (((j + i) & 1) == 0) lineDot((int)p[0], (int)p[1], (int)u[0], (int)u[1], 4, true);
      }
    }
  // the printer: a gantry, the head going round the newest layer
  if (n > 0) {
    float an = t * 3.4f;
    int i0 = (int)(fmodf(an, 6.2832f) / 6.2832f * NA) % NA;
    float rr = r[0][i0], hx, hy, dz;
    scuProj(cosf(an) * rr, plateY + 4 + (n < NR ? n - 1 : NR - 1 - acc) * DY, sinf(an) * rr, hx, hy, dz);
    int gx = (int)hx, gy = (int)hy - 26;
    line(0, 34, W - 1, 34, true);
    line(0, 36, W - 1, 36, true);
    line(gx, 36, gx, gy, true);
    fill(gx - 8, gy, 16, 9, true);
    tri(gx - 4, gy + 9, gx + 4, gy + 9, gx, gy + 15, 1.0f);
    lineDot(gx, gy + 15, (int)hx, (int)hy, 2, true);
    if (on) disc(hx + 0.5f, hy + 0.5f, 2.2f, 1.0f);
  }
  topText(s, c, true);
  char b[32];
  snprintf(b, sizeof b, "LAYER %u", (unsigned)layers);
  textSmall(6, H - 12, b, true);
}

// ================================================================ PLANET

namespace pla {
constexpr int NLAT = 24, NLON = 72;
constexpr float R = 92, CX = 200, CY = 162, TILT = 0.38f;
static uint8_t e[NLAT][NLON];
static float yaw = 0, ringA = 0;
static int lastJ = -1;
}  // namespace pla

static void viewPlanet(const Song& s, const Clock& c, const AudioFrame& a, float t, float dt) {
  using namespace pla;
  const bool on = running(s) && a.live;
  if (on) yaw += 0.5f * dt;
  ringA += (0.15f + 0.25f * a.treble) * dt;
  // where the planet faces us: raise it there with the spectrum (all the meridians passed since the last frame)
  float lf = atan2f(-cosf(yaw), -sinf(yaw));
  if (lf < 0) lf += 6.2832f;
  int jf = (int)(lf / 6.2832f * NLON) % NLON;
  if (lastJ < 0) lastJ = jf;
  int guard = 0;
  while (lastJ != jf && guard++ < NLON) {
    lastJ = (lastJ + NLON - 1) % NLON;
    for (int i = 0; i < NLAT; i++) {
      float d = fabsf(i - 11.5f);
      int b = (int)((d - 0.5f) / 11.0f * 47);
      e[i][lastJ] = on ? (uint8_t)(255 * powf(a.band[b], 1.3f)) : 0;
    }
  }
  clear(false);
  stars(37, H, t);
  const float cY = cosf(yaw), sY = sinf(yaw), cT = cosf(TILT), sT = sinf(TILT);
  const float LX = -0.55f, LY = 0.45f, LZ = -0.70f;
  // the ring of dust: the part behind the planet first
  const int NP = 150;
  float ringR = 1 + 0.05f * a.bass;
  auto ringPt = [&](int k, float& sx, float& sy, float& z) {
    float rr = (128 + (hash2(k, 5) % 48)) * ringR, an = ringA * (1.4f - rr / 300) + k * 0.0419f * 1.3f;
    float x = rr * cosf(an), zz = rr * sinf(an), y = ((int)(hash2(k, 9) % 7) - 3) * 0.6f;
    float y2 = y * cT - zz * sT * 0.55f, z2 = y * sT + zz * cT;
    sx = CX + x;
    sy = CY - y2;
    z = z2;
  };
  for (int k = 0; k < NP; k++) {
    float sx, sy, z;
    ringPt(k, sx, sy, z);
    if (z > 0 && !((sx - CX) * (sx - CX) + (sy - CY) * (sy - CY) < (R + 2) * (R + 2))) px((int)sx, (int)sy, true);
  }
  // the planet: dark, then its grid of points (the night side sparse), mountains where the music raised it
  disc(CX + 0.5f, CY + 0.5f, R + 2, 0.0f);
  for (int i = 0; i < NLAT; i++) {
    float phi = (i + 0.5f) / NLAT * 3.1416f - 1.5708f, cp = cosf(phi), sp = sinf(phi);
    for (int j = 0; j < NLON; j++) {
      float lam = j * 6.2832f / NLON;
      float x = cp * cosf(lam), y = sp, z = cp * sinf(lam);
      float x1 = x * cY - z * sY, z1 = x * sY + z * cY;
      float y2 = y * cT - z1 * sT, z2 = y * sT + z1 * cT;
      if (z2 > 0.05f) continue;
      float lit = x1 * LX + y2 * LY + z2 * LZ;
      float el = e[i][j] / 255.0f;
      int bx = (int)lroundf(CX + R * x1), by = (int)lroundf(CY - R * y2);
      if (el > 0.12f) {
        float rr = R * (1 + 0.3f * el);
        int tx = (int)lroundf(CX + rr * x1), ty = (int)lroundf(CY - rr * y2);
        if (lit > 0 || ((i + j) & 1)) line(bx, by, tx, ty, true);
        fill(tx, ty, 2, 2, true);
      } else if (lit > 0.15f) {
        px(bx, by, true);
        if (lit > 0.6f) px(bx + 1, by, true);
      } else if ((i + j) % 3 == 0) px(bx, by, true);
    }
  }
  ringLine(CX + 0.5f, CY + 0.5f, R, true);
  for (int y = (int)(CY - R - 6); y <= (int)(CY + R + 6); y++)  // a thin atmosphere
    for (int x = (int)(CX - R - 6); x <= (int)(CX + R + 6); x++) {
      float d = sqrtf((x - CX) * (x - CX) + (y - CY) * (y - CY));
      if (d > R + 1 && d < R + 6) dpx(x, y, 0.32f * (1 - (d - R - 1) / 5));
    }
  // the ring in front
  for (int k = 0; k < NP; k++) {
    float sx, sy, z;
    ringPt(k, sx, sy, z);
    if (z <= 0) {
      px((int)sx, (int)sy, true);
      if (a.treble > 0.5f && (k & 3) == 0) px((int)sx + 1, (int)sy, true);
    }
  }
  topText(s, c, true);
}

// ================================================================ CRYSTAL

namespace cry {
constexpr int NV = 42, NF = 80;
static float vx[NV][3];
static uint8_t fc[NF][3];
static uint8_t band[NV];
static float lv[NV];
static bool built = false;
static float yaw = 0, spin = 0.5f, kick = 0;
static uint32_t lastBeats = 0;
struct Spark { float x, y, life; };
static Spark sp[16];
}  // namespace cry

static void cryBuild() {
  using namespace cry;
  const float p = 1.618034f;
  float base[12][3] = {{-1, p, 0}, {1, p, 0}, {-1, -p, 0}, {1, -p, 0}, {0, -1, p}, {0, 1, p},
                       {0, -1, -p}, {0, 1, -p}, {p, 0, -1}, {p, 0, 1}, {-p, 0, -1}, {-p, 0, 1}};
  static const uint8_t F20[20][3] = {{0, 11, 5}, {0, 5, 1}, {0, 1, 7}, {0, 7, 10}, {0, 10, 11}, {1, 5, 9}, {5, 11, 4},
                                     {11, 10, 2}, {10, 7, 6}, {7, 1, 8}, {3, 9, 4}, {3, 4, 2}, {3, 2, 6}, {3, 6, 8},
                                     {3, 8, 9}, {4, 9, 5}, {2, 4, 11}, {6, 2, 10}, {8, 6, 7}, {9, 8, 1}};
  int nv = 0;
  for (int i = 0; i < 12; i++) {
    float l = sqrtf(base[i][0] * base[i][0] + base[i][1] * base[i][1] + base[i][2] * base[i][2]);
    for (int k = 0; k < 3; k++) vx[nv][k] = base[i][k] / l;
    nv++;
  }
  int mids[12][12];
  memset(mids, -1, sizeof mids);
  auto mid = [&](int a, int b) {
    int lo = a < b ? a : b, hi = a < b ? b : a;
    if (mids[lo][hi] >= 0) return mids[lo][hi];
    float m[3], l = 0;
    for (int k = 0; k < 3; k++) { m[k] = vx[a][k] + vx[b][k]; l += m[k] * m[k]; }
    l = sqrtf(l);
    for (int k = 0; k < 3; k++) vx[nv][k] = m[k] / l;
    return mids[lo][hi] = nv++;
  };
  int nf = 0;
  for (int f = 0; f < 20; f++) {
    int a = F20[f][0], b = F20[f][1], c = F20[f][2];
    int ab = mid(a, b), bc = mid(b, c), ca = mid(c, a);
    const int T[4][3] = {{a, ab, ca}, {b, bc, ab}, {c, ca, bc}, {ab, bc, ca}};
    for (auto& tt : T) { fc[nf][0] = tt[0]; fc[nf][1] = tt[1]; fc[nf][2] = tt[2]; nf++; }
  }
  for (int f = 0; f < NF; f++) {  // every face wound outwards
    float* A = vx[fc[f][0]];
    float* B = vx[fc[f][1]];
    float* C = vx[fc[f][2]];
    float u[3] = {B[0] - A[0], B[1] - A[1], B[2] - A[2]}, w[3] = {C[0] - A[0], C[1] - A[1], C[2] - A[2]};
    float nrm[3] = {u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]};
    if (nrm[0] * (A[0] + B[0] + C[0]) + nrm[1] * (A[1] + B[1] + C[1]) + nrm[2] * (A[2] + B[2] + C[2]) < 0) {
      uint8_t q = fc[f][1]; fc[f][1] = fc[f][2]; fc[f][2] = q;
    }
  }
  for (int i = 0; i < NV; i++) {  // its band: height (bass at the bottom) and the side
    int yb = (int)((vx[i][1] + 1) * 0.5f * 11.99f);
    int lb = (int)((atan2f(vx[i][2], vx[i][0]) + 3.1416f) / 6.2832f * 3.99f);
    band[i] = (uint8_t)(yb * 4 + lb);
  }
  built = true;
}

static void viewCrystal(const Song& s, const Clock& c, const AudioFrame& a, float t, float dt) {
  using namespace cry;
  if (!built) cryBuild();
  const bool on = running(s) && a.live;
  bool beat = a.beats != lastBeats;
  lastBeats = a.beats;
  if (beat && on) {
    spin = fminf(spin + 1.5f, 4.0f);
    kick = 1;
    for (auto& q : sp) if (q.life <= 0) { q.x = 120 + hash2((int)(t * 100), 3) % 160; q.y = 50 + hash2((int)(t * 100), 7) % 160; q.life = 0.6f; break; }
  }
  spin += (0.5f - spin) * fminf(1.0f, dt * 1.2f);
  kick *= expf(-dt * 6);
  yaw += spin * dt;
  const float pitch = 0.32f + 0.22f * sinf(t * 0.3f);
  for (int i = 0; i < NV; i++) {
    float v = on ? a.band[band[i]] : 0;
    lv[i] = v > lv[i] ? lv[i] + (v - lv[i]) * 0.6f : lv[i] + (v - lv[i]) * fminf(1.0f, dt * 2.5f);
  }
  clear(false);
  stars(51, 150, t);
  // the floor: lines running to the horizon, the crystal's shadow
  const float hy = 196;
  for (int k = -10; k <= 10; k++) lineDot(200 + k * 6, (int)hy, 200 + k * 60, H, 3, true);
  for (int k = 0; k < 7; k++) {
    float z = powf(1.55f, (float)k);
    int y = (int)(hy + 104 * (1 - 1 / z));
    lineDot(0, y, W - 1, y, 3, true);
  }
  for (int y = (int)hy; y < H; y++)
    for (int x = 110; x < 290; x++) {
      float dx = (x - 200) / 80.0f, dy = (y - 232) / 16.0f;
      if (dx * dx + dy * dy < 1) px(x, y, false);
    }
  // the crystal: its corners pushed out by their bands, rotated, in perspective
  const float cyw = cosf(yaw), syw = sinf(yaw), cp = cosf(pitch), spn = sinf(pitch), Fc = 380, Dc = 430, CXc = 200, CYc = 122;
  float V[NV][3], S[NV][2];
  for (int i = 0; i < NV; i++) {
    float rad = 62 * (0.6f + 0.6f * lv[i]) + 8 * kick;
    float x = vx[i][0] * rad, y = vx[i][1] * rad, z = vx[i][2] * rad;
    float x1 = x * cyw - z * syw, z1 = x * syw + z * cyw;
    float y2 = y * cp - z1 * spn, z2 = y * spn + z1 * cp;
    V[i][0] = x1; V[i][1] = y2; V[i][2] = z2;
    float sc = Fc / (Dc + z2);
    S[i][0] = CXc + x1 * sc;
    S[i][1] = CYc - y2 * sc;
  }
  int vis[NF], nvis = 0;
  float depth[NF], shade[NF];
  const float L[3] = {-0.48f, 0.62f, -0.62f};
  for (int f = 0; f < NF; f++) {
    float* A = V[fc[f][0]];
    float* B = V[fc[f][1]];
    float* C = V[fc[f][2]];
    float u[3] = {B[0] - A[0], B[1] - A[1], B[2] - A[2]}, w[3] = {C[0] - A[0], C[1] - A[1], C[2] - A[2]};
    float nrm[3] = {u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]};
    float l = sqrtf(nrm[0] * nrm[0] + nrm[1] * nrm[1] + nrm[2] * nrm[2]) + 1e-6f;
    for (float& q : nrm) q /= l;
    float cx = (A[0] + B[0] + C[0]) / 3, cy = (A[1] + B[1] + C[1]) / 3, cz = (A[2] + B[2] + C[2]) / 3;
    if (nrm[0] * cx + nrm[1] * cy + nrm[2] * (cz + Dc) >= 0) continue;  // facing away
    float lam = nrm[0] * L[0] + nrm[1] * L[1] + nrm[2] * L[2];
    shade[f] = 0.08f + 0.86f * clamp01(lam) + (lam > 0.93f ? 0.2f : 0);
    depth[f] = cz;
    vis[nvis++] = f;
  }
  for (int i = 1; i < nvis; i++)  // far first
    for (int j = i; j > 0 && depth[vis[j]] > depth[vis[j - 1]]; j--) { int q = vis[j]; vis[j] = vis[j - 1]; vis[j - 1] = q; }
  for (int q = 0; q < nvis; q++) {
    int f = vis[q];
    const float *A = S[fc[f][0]], *B = S[fc[f][1]], *C = S[fc[f][2]];
    tri(A[0], A[1], B[0], B[1], C[0], C[1], shade[f]);
  }
  for (int q = 0; q < nvis; q++) {  // the facets' edges, dark
    int f = vis[q];
    for (int k = 0; k < 3; k++) {
      const float *A = S[fc[f][k]], *B = S[fc[f][(k + 1) % 3]];
      line((int)A[0], (int)A[1], (int)B[0], (int)B[1], false);
    }
  }
  for (auto& q : sp) {  // sparkles on the beat
    if (q.life <= 0) continue;
    q.life -= dt;
    int r = (int)(q.life * 12);
    line((int)q.x - r, (int)q.y, (int)q.x + r, (int)q.y, true);
    line((int)q.x, (int)q.y - r, (int)q.x, (int)q.y + r, true);
  }
  topText(s, c, true);
}

// ================================================================ NOTES (piano roll)

static const int KX = 44, RX0 = 48, RX1 = W - 2, RY1 = H - 2, ROW = 4;  // the keyboard, the roll, a semitone 4 px
static const float ROLL_PX = 50;                                         // px a second
static int keyY(int k) { return RY1 - (k + 1) * ROW; }
static bool isBlack(int k) { int p = notes::pitchClass(k); return p == 1 || p == 3 || p == 6 || p == 8 || p == 10; }

static void viewNotes(const Song& s, const Clock& c, const AudioFrame& a, float t, float dt) {
  notes::update(a, t);
  clear(false);
  const int top = keyY(notes::N - 1);
  // the roll: black-key rows a little darker, a line at every C, beat lines from the tempo
  for (int k = 0; k < notes::N; k++) {
    int y = keyY(k);
    if (isBlack(k)) for (int yy = y; yy < y + ROW; yy++) for (int x = RX0; x <= RX1; x += 4) px(x + (yy & 1) * 2, yy, true);
    if (notes::pitchClass(k) == 0) {
      lineDot(RX0, y + ROW - 1, RX1, y + ROW - 1, 2, true);
      char b[8];
      notes::name(k, b);
      textSmall(RX0 + 2, y - 5, b, true);
    }
  }
  if (a.bpm > 40) {
    float beatPx = 60.0f / a.bpm * ROLL_PX;
    float ph = fmodf(t, 60.0f / a.bpm) * ROLL_PX;
    for (float x = RX1 - ph; x >= RX0; x -= beatPx) lineDot((int)x, top, (int)x, RY1, 5, true);
  }
  // the notes: bars as long as they lasted, the newest at the right edge
  static notes::Event ev[96];
  int n = notes::recent(ev, 96, t, (RX1 - RX0) / ROLL_PX + 1);
  for (int i = 0; i < n; i++) {
    const notes::Event& e = ev[i];
    float t1 = e.t1 < 0 ? t : e.t1;
    int x0 = (int)(RX1 - (t - e.t0) * ROLL_PX), x1 = (int)(RX1 - (t - t1) * ROLL_PX);
    if (x1 < RX0) continue;
    if (x0 < RX0) x0 = RX0;
    int y = keyY(e.k);
    fill(x0, y, x1 - x0 + 1, ROW - 1, true);
    px(x0, y, false);
    px(x0, y + ROW - 2, false);
    if (e.t1 < 0) fill(x1 - 1, y - 1, 3, ROW + 1, true);  // still sounding: brighter tip
    if (x1 - x0 > 26) {  // long enough: its name
      char b[8];
      notes::name(e.k, b);
      fill(x0 + 2, y - 9, (int)strlen(b) * 8 + 2, 9, false);
      textSmall(x0 + 3, y - 9, b, true);
    }
  }
  // the keyboard: pressed keys lit, how much each note stands out as a short bar by its key
  for (int k = 0; k < notes::N; k++) {
    int y = keyY(k);
    bool down = false;
    int ks[6];
    int ns = notes::sounding(ks, 6);
    for (int q = 0; q < ns; q++) down |= ks[q] == k;
    if (isBlack(k)) {
      fill(0, y, 28, ROW, down);
      rect(0, y, 28, ROW, true);
    } else {
      fill(0, y, KX, ROW, !down);
      if (down) rect(0, y, KX, ROW, true);
      if (notes::pitchClass(k) == 4 || notes::pitchClass(k) == 11) line(0, y, KX - 1, y, false);  // E-F, B-C
    }
    int bar = (int)(notes::stand(k) * 10);
    if (bar > 0) line(KX + 1, y + 1, KX + bar / 3, y + 1, true);
  }
  line(KX, top, KX, RY1, true);
  // the header: the notes now, the chord, the tempo
  int ks[6];
  int ns = notes::sounding(ks, 6);
  char line1[64] = "";
  for (int q = 0; q < ns && q < 4; q++) {
    char b[8];
    notes::name(ks[q], b);
    if (q) strcat(line1, " ");
    strcat(line1, b);
  }
  fill(0, 0, W, top - 1, false);
  if (ns) ftDrawFit(FONT_SMALL, 6, 0, 196, line1, true);
  else textSmall(8, 12, running(s) ? "LISTENING..." : (s.paused ? "PAUSED" : "NO MUSIC"), true);
  const char* ch = notes::chord();
  if (ch[0]) ftDrawFit(FONT_SMALL, W - 6, 0, 190, ch, true, 1);
  char b[48];
  if (a.bpm > 40) { snprintf(b, sizeof b, "%d BPM", (int)(a.bpm + 0.5f)); textR(W - 6, top - 12, b, true); }
  char ti[60];
  ascii(s.title[0] ? s.title : s.card, ti, sizeof ti);
  cut(ti, 24);
  textSmall(6, top - 12, ti, true);
  battery::drawRight(W / 2 + 22, top - 13, px, true, 1);
  (void)c;
  (void)dt;
}

// ================================================================ COMETS

namespace com {
constexpr int NS = 140, NC = 28;
constexpr float F = 210, CX = 200, CY = 156, ZFAR = 1100;
struct Star { float x, y, z; };
struct Comet { uint32_t id; int k; float x, y, z, tailZ, strength; bool alive; };
static Star st[NS];
static Comet cm[NC];
static bool init = false;
static uint32_t seen = 0;
static float speed = 160;
}  // namespace com

static void viewComets(const Song& s, const Clock& c, const AudioFrame& a, float t, float dt) {
  using namespace com;
  notes::update(a, t);
  const bool on = running(s) && a.live;
  if (!init) {
    for (int i = 0; i < NS; i++) {
      st[i].x = (float)((int)(hash2(i, 1) % 900) - 450);
      st[i].y = (float)((int)(hash2(i, 2) % 700) - 350);
      st[i].z = 10 + hash2(i, 3) % 1000;
    }
    seen = notes::lastId();
    init = true;
  }
  float target = on ? 140 + 260 * a.level + (a.bpm > 40 ? a.bpm : 0) : 25;
  speed += (target - speed) * fminf(1.0f, dt * 1.5f);
  // new notes: new comets, far ahead, where their note points (C up, then round like a clock; the octave = how far out)
  for (uint32_t id = seen + 1; id <= notes::lastId(); id++) {
    notes::Event e;
    if (!notes::byId(id, e)) continue;
    for (auto& q : cm)
      if (!q.alive) {
        float an = notes::pitchClass(e.k) / 12.0f * 6.2832f, rr = 70 + (notes::octave(e.k) - 2) * 48.0f;
        q = {id, e.k, sinf(an) * rr, -cosf(an) * rr, ZFAR, ZFAR, e.strength, true};
        break;
      }
  }
  seen = notes::lastId();
  clear(false);
  // stars streaming past
  for (auto& p : st) {
    float z0 = p.z;
    p.z -= speed * dt;
    if (p.z < 8) { p.z += 1000; z0 = p.z; }
    int x1 = (int)(CX + F * p.x / p.z), y1 = (int)(CY + F * p.y / p.z);
    int x0 = (int)(CX + F * p.x / z0), y0 = (int)(CY + F * p.y / z0);
    if (p.z < 300 && (abs(x1 - x0) + abs(y1 - y0)) > 1) line(x0, y0, x1, y1, true);
    else px(x1, y1, true);
  }
  // the comets: the head comes at us faster than the stars; while its note sounds the tail stays where it began,
  // so the tail is as long as the note; then the tail follows
  const float cs = speed + 220;
  struct Draw { int i; float z; };
  Draw order[NC];
  int nd = 0;
  for (int i = 0; i < NC; i++) {
    Comet& q = cm[i];
    if (!q.alive) continue;
    notes::Event e;
    bool sounding = notes::byId(q.id, e) && e.t1 < 0;
    q.z -= cs * dt;
    if (!sounding) q.tailZ -= cs * dt;
    if (q.tailZ < 12) { q.alive = false; continue; }
    order[nd++] = {i, q.tailZ};
  }
  for (int i = 1; i < nd; i++) for (int j = i; j > 0 && order[j].z > order[j - 1].z; j--) { Draw d = order[j]; order[j] = order[j - 1]; order[j - 1] = d; }
  for (int o = 0; o < nd; o++) {
    Comet& q = cm[order[o].i];
    float zh = q.z < 12 ? 12 : q.z;
    const int SEG = 22;
    for (int k = SEG; k >= 0; k--) {  // the tail: from its end (thin, faint) to the head
      float f = (float)k / SEG, z = zh + (q.tailZ - zh) * f;
      if (z < 12) continue;
      float sx = CX + F * q.x / z, sy = CY + F * q.y / z;
      float size = (2.5f + 4.5f * q.strength) * F / z * (1 - 0.8f * f);
      disc(sx, sy, fmaxf(0.6f, size), (1 - f) * 0.85f + 0.1f);
    }
    if (q.z >= 12) {
      float sx = CX + F * q.x / q.z, sy = CY + F * q.y / q.z, size = (3 + 5 * q.strength) * F / q.z;
      disc(sx, sy, size * 2.2f, 0.25f);  // glow
      disc(sx, sy, fmaxf(1.2f, size), 1.0f);
      if (q.z < 520) {
        char b[8];
        notes::name(q.k, b);
        textSmall((int)(sx + size + 4), (int)(sy - 4), b, true);
      }
    }
  }
  // the ship's sight: the twelve notes round the rim, a cross in the middle, the notes and the chord below
  static const char* const PCN[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
  for (int p = 0; p < 12; p++) {
    float an = p / 12.0f * 6.2832f;
    int x = (int)(CX + sinf(an) * 132), y = (int)(CY - cosf(an) * 118);
    textC(x, y - 4, PCN[p], true);
  }
  line(CX - 10, CY, CX - 4, CY, true);
  line(CX + 4, CY, CX + 10, CY, true);
  line(CX, CY - 10, CX, CY - 4, true);
  line(CX, CY + 4, CX, CY + 10, true);
  int ks[4];
  int ns = notes::sounding(ks, 4);
  char b[64] = "";
  for (int q = 0; q < ns; q++) { char nb[8]; notes::name(ks[q], nb); if (q) strcat(b, " "); strcat(b, nb); }
  fill(0, H - 14, W, 14, false);
  line(0, H - 15, W - 1, H - 15, true);
  textSmall(6, H - 11, b[0] ? b : (on ? "LISTENING" : "DRIFTING"), true);
  if (notes::chord()[0]) textC(W / 2, H - 11, notes::chord(), true);
  snprintf(b, sizeof b, "SPEED %d", (int)speed);
  textR(W - 6, H - 11, b, true);
  topText(s, c, true);
}

// ================================================================

void views3Draw(int v, const Song& s, const Clock& c, const AudioFrame& a, float t, float dt) {
  switch (v) {
    case V_SKYLINE: viewSkyline(s, c, a, t, dt); break;
    case V_SCULPTURE: viewSculpture(s, c, a, t, dt); break;
    case V_PLANET: viewPlanet(s, c, a, t, dt); break;
    case V_CRYSTAL: viewCrystal(s, c, a, t, dt); break;
    case V_NOTES: viewNotes(s, c, a, t, dt); break;
    default: viewComets(s, c, a, t, dt); break;
  }
}
