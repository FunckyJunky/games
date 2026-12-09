// game.cpp: DOOMSDAY.EXE. See game.h.
//
// The world is a 512 x 256 map laid over the globe (globe::FX_W x FX_H): every texel knows its region and how many
// people live there (from the NASA city lights). Disasters scorch, heat and ash those texels; the renderer draws that
// on the Earth, and a region's population is what's left unburned times what quakes, flares and ash took.
// Humanity answers with shields (they shoot meteors down) and races to finish the ARK.
#pragma GCC optimize("O2")
#include "game.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "tex.h"

namespace game {

using globe::FX_H;
using globe::FX_W;
static constexpr float PI = 3.14159265f, DEG = PI / 180;
static constexpr float ARK_TIME = 200;      // seconds to finish the ARK if nobody stops them
static constexpr float WIN_LEFT = 0.01f;    // the world is over below this share of the people
static constexpr float FALLEN = 0.03f;      // a region has fallen below this share of its people

// ---------- small maths ----------
struct V3 { float x, y, z; };
static inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static inline V3 operator*(V3 a, float k) { return {a.x * k, a.y * k, a.z * k}; }
static inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
static inline float len(V3 a) { return sqrtf(dot(a, a)); }
static inline V3 norm(V3 a) { float l = len(a); return l > 1e-9f ? a * (1 / l) : V3{0, 1, 0}; }
static inline V3 fromLL(float lat, float lon) { float c = cosf(lat); return {c * sinf(lon), sinf(lat), c * cosf(lon)}; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline void toLL(V3 p, float &lat, float &lon) { p = norm(p); lat = asinf(clampf(p.y, -1, 1)); lon = atan2f(p.x, p.z); }
static inline float wrapPi(float a) { while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI; return a; }

static uint32_t rs = 0x9E3779B9;
static inline uint32_t rnd() { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
static inline float frand() { return (rnd() >> 8) * (1.0f / 16777216); }
static inline float frand2() { return frand() * 2 - 1; }
static inline uint32_t hash(uint32_t x) { x ^= x >> 16; x *= 0x7feb352d; x ^= x >> 15; x *= 0x846ca68b; x ^= x >> 16; return x; }

// smooth 3D value noise, 0..1 (natural ragged edges for scorch marks)
static float vnoise(V3 p) {
  const float fx0 = floorf(p.x), fy0 = floorf(p.y), fz0 = floorf(p.z);
  const int ix = (int)fx0, iy = (int)fy0, iz = (int)fz0;
  float tx = p.x - fx0, ty = p.y - fy0, tz = p.z - fz0;
  tx = tx * tx * (3 - 2 * tx); ty = ty * ty * (3 - 2 * ty); tz = tz * tz * (3 - 2 * tz);
  auto h = [](int x, int y, int z) { return (hash((uint32_t)x * 73856093u ^ (uint32_t)y * 19349663u ^ (uint32_t)z * 83492791u) & 1023) * (1.0f / 1023); };
  const float a = h(ix, iy, iz) + (h(ix + 1, iy, iz) - h(ix, iy, iz)) * tx;
  const float b = h(ix, iy + 1, iz) + (h(ix + 1, iy + 1, iz) - h(ix, iy + 1, iz)) * tx;
  const float c = h(ix, iy, iz + 1) + (h(ix + 1, iy, iz + 1) - h(ix, iy, iz + 1)) * tx;
  const float d = h(ix, iy + 1, iz + 1) + (h(ix + 1, iy + 1, iz + 1) - h(ix, iy + 1, iz + 1)) * tx;
  const float e = a + (b - a) * ty, f = c + (d - c) * ty;
  return e + (f - e) * tz;
}
static inline float fbm(V3 p) { return vnoise(p * 9) * 0.6f + vnoise(p * 23) * 0.3f + vnoise(p * 61) * 0.1f; }

// ---------- the map ----------
static uint32_t *fx;        // burn | heat << 8 | ash << 16 | region << 24
static uint8_t *wgt;        // people per texel, relative
static float sLat[FX_H], cLat[FX_H], sLon[FX_W], cLon[FX_W];
static inline V3 texV(int u, int v) { return {cLat[v] * sLon[u], sLat[v], cLat[v] * cLon[u]}; }
static inline int texU(float lon) { return ((int)((lon + PI) * (FX_W / (2 * PI))) % FX_W + FX_W) % FX_W; }
static inline int texRow(float lat) { int v = (int)((PI / 2 - lat) * (FX_H / PI)); return v < 0 ? 0 : (v >= FX_H ? FX_H - 1 : v); }
static inline int texAt(V3 p) { float la, lo; toLL(p, la, lo); return texRow(la) * FX_W + texU(lo); }

// ---------- regions ----------
struct Region {
  const char *name;
  float lat, lon, pop0;     // seed (degrees), people (millions)
  float m;                  // share left after region-wide blows
  int64_t W, S;             // people weight: at the start, and unburned now
  float shield, shieldTo;   // 0..100
  V3 c;                     // centre of its people
  V3 site;                  // where it would build the ARK: its busiest place near that centre
  bool fallen;
};
static Region RG[] = {
  {"OCEAN", 0, 0, 0},
  {"N.AMERICA", 45, -100, 600},  {"S.AMERICA", -15, -60, 440}, {"EUROPE", 50, 15, 740},
  {"AFRICA", 5, 20, 1500},       {"N.ASIA", 62, 100, 150},     {"E.ASIA", 35, 112, 1650},
  {"S.ASIA", 22, 78, 2050},      {"SE.ASIA", 2, 112, 700},     {"OCEANIA", -25, 135, 45},
  {"ANTARCTICA", -80, 0, 0},
};
static constexpr int NR = sizeof RG / sizeof RG[0];
static uint8_t lifeLut[16], shieldLut[16];
static float pop0Total;

static inline float regionPop(int r) {
  const Region &g = RG[r];
  return g.W > 0 ? g.pop0 * g.m * (float)((double)g.S / (double)g.W) : 0;
}

// ---------- disasters ----------
enum { METEOR, QUAKE, VOLCANO, TSUNAMI, FLARE, CRACKER, CHARGE, NW };
struct Weapon { const char *name; int cost, unlock; float cool; uint32_t col; };
static const Weapon WP[NW] = {
  {"METEOR", 10, 0, 0.45f, 0xFFB060},
  {"QUAKE", 22, 0, 2.0f, 0xE89048},
  {"VOLCANO", 30, 25, 3.0f, 0xFF5A24},
  {"TSUNAMI", 28, 40, 3.0f, 0x64D2FF},
  {"SOLAR FLARE", 55, 80, 6.0f, 0xFFE070},
  {"CRACKER", 95, 160, 8.0f, 0xFF3C6E},
  {"CHARGE+", 0, 0, 0.3f, 0x96FF8C},
};
static const int CHARGE_COST[4] = {20, 30, 45, 65};

// ---------- things moving about ----------
struct Meteor { V3 a, b; float t, dur, icpt; bool alive, launched; };
struct Blast { V3 c; float age, life, ring, size; uint32_t col; bool alive, space; };
struct Part { V3 p, v; float age, life; uint32_t col; uint8_t kind, size; };
struct Volc { V3 c; float age, life, tick, lava; bool alive; };
struct Wave { V3 c; float age, life, maxA, lastA; bool alive; };
struct Beam { V3 c; float age, dur, lastR; bool alive; };
struct Frag { float x, y, vx, vy, life; uint16_t col; };
static constexpr int NM = 12, NB = 16, NP = 420, NV = 4, NWV = 3, NF = 460;
static Meteor met[NM];
static Blast bl[NB];
static Part pt[NP];
static Volc vo[NV];
static Wave wv[NWV];
static Beam beam;
static Frag fr[NF];
static int nPart;

// ---------- state ----------
enum State { TITLE, PLAY, PAUSE, WON, LOST };
static int state = TITLE;
static globe::View V;
static float T;                        // seconds since start
static float energy, regen, doomF, ark, elapsed, winter, popNow, popPrev, flareT = 9, fireKick, lowFlash;
static int doomSpent, arkStage, sel, chargeLv;
static float selF, cool[NW];
static bool unlocked[NW];
static float shakeT, shakeAmp, vLon, vTilt, aimLon, aimTilt, kickT;
static bool aiming, globeOn = true;
static float endT, tickAcc, ashSum;
static int lastRegion;
static float arkWarn;
static uint32_t bestS;
static bool bestNew;
static Stats st;
struct Toast { char t[40]; uint32_t col; float age; };
static Toast toasts[4];
static int nToast;
static int arkRegion;

static void toast(uint32_t col, const char *fmt, ...) {
  if (nToast == 4) { memmove(toasts, toasts + 1, sizeof(Toast) * 3); nToast = 3; }
  va_list ap; va_start(ap, fmt);
  vsnprintf(toasts[nToast].t, sizeof toasts[0].t, fmt, ap);
  va_end(ap);
  toasts[nToast].col = col; toasts[nToast].age = 0;
  nToast++;
}

static int doom() { return (int)doomF - doomSpent; }
static void shake(float t, float amp) { if (amp >= shakeAmp * (shakeT > 0)) { shakeAmp = amp; } shakeT = t > shakeT ? t : shakeT; }

// ---------- damage on the map ----------
struct Rect { int u0, u1, v0, v1; };
static Rect act[24];
static int nAct;
static void addRect(int u0, int u1, int v0, int v1) {
  if (u1 - u0 >= FX_W - 1) { u0 = 0; u1 = FX_W - 1; }
  else { int s = ((u0 % FX_W) + FX_W) % FX_W - u0; u0 += s; u1 += s; }
  v0 = v0 < 0 ? 0 : v0; v1 = v1 >= FX_H ? FX_H - 1 : v1;
  for (int i = 0; i < nAct; i++) {
    Rect &r = act[i];
    if (v1 < r.v0 - 1 || v0 > r.v1 + 1) continue;
    for (int k = -1; k <= 1; k++) {
      int a0 = u0 + k * FX_W, a1 = u1 + k * FX_W;
      if (a1 < r.u0 - 1 || a0 > r.u1 + 1) continue;
      r.u0 = a0 < r.u0 ? a0 : r.u0; r.u1 = a1 > r.u1 ? a1 : r.u1;
      r.v0 = v0 < r.v0 ? v0 : r.v0; r.v1 = v1 > r.v1 ? v1 : r.v1;
      if (r.u1 - r.u0 >= FX_W - 1) { r.u0 = 0; r.u1 = FX_W - 1; }
      return;
    }
  }
  if (nAct == 24) { act[0] = {0, FX_W - 1, 0, FX_H - 1}; nAct = 1; return; }
  act[nAct++] = {u0, u1, v0, v1};
}
static inline void addBurn(int i, int amt) {
  const uint32_t f = fx[i];
  if (amt <= 0 || !(f >> 24)) return;   // land only
  const int b = f & 255;
  int nb = b + amt; nb = nb > 255 ? 255 : nb;
  if (nb == b) return;
  fx[i] = (f & ~255u) | nb;
  const int r = f >> 24;
  if (r) RG[r].S -= (int64_t)wgt[i] * (nb - b);
}
static inline void setHeat(int i, int h) {
  h = h > 255 ? 255 : h;
  if (((fx[i] >> 8) & 255) < (uint32_t)h) fx[i] = (fx[i] & ~0xFF00u) | (h << 8);
}
static inline void addAsh(int i, int a) {
  int x = ((fx[i] >> 16) & 255) + a; x = x > 255 ? 255 : x;
  fx[i] = (fx[i] & ~0xFF0000u) | (x << 16);
}

// every texel within `rad` of c: fn(index, f, u, v), f = 1 in the middle .. 0 at the edge
template <class Fn>
static void forDisc(V3 c, float rad, Fn fn) {
  float lat, lon;
  toLL(c, lat, lon);
  c = norm(c);
  const float cosR = cosf(rad), k = 1.0f / (1.0f - cosR + 1e-9f);
  const int v0 = texRow(lat + rad), v1 = texRow(lat - rad);
  const int uc = texU(lon);
  int umin = 1 << 20, umax = -(1 << 20);
  for (int v = v0; v <= v1; v++) {
    int du;
    if (cLat[v] < 0.02f || rad / cLat[v] >= PI) du = FX_W / 2;
    else du = (int)(rad / cLat[v] * (FX_W / (2 * PI))) + 2;
    if (du > FX_W / 2) du = FX_W / 2;
    for (int uu = uc - du; uu <= uc + du; uu++) {
      const int u = (uu + FX_W) % FX_W;
      const V3 p = texV(u, v);
      const float d = dot(p, c);
      if (d < cosR) continue;
      fn(v * FX_W + u, (d - cosR) * k, u, v);
    }
    umin = uc - du < umin ? uc - du : umin; umax = uc + du > umax ? uc + du : umax;
  }
  addRect(umin, umax, v0, v1);
}

// a glowing crack wandering over the surface
static void crack(V3 p, V3 h, int steps, float step, int heat, int burn, int depth) {
  p = norm(p);
  for (int s = 0; s < steps; s++) {
    h = norm(h - p * dot(h, p));
    const float th = frand2() * 0.55f;
    h = norm(h * cosf(th) + cross(p, h) * sinf(th));
    p = norm(p + h * step);
    const int i = texAt(p);
    setHeat(i, heat - (heat / 3) * s / (steps + 1));
    if (fx[i] >> 24) addBurn(i, burn);
    const int u = i % FX_W, v = i / FX_W;
    addRect(u - 1, u + 1, v - 1, v + 1);
    if (depth > 0 && frand() < 0.06f) crack(p, cross(p, h) * (frand() < 0.5f ? 1 : -1), steps / 3, step, heat * 4 / 5, burn / 2, depth - 1);
  }
}

static int regionAt(V3 p) { return fx[texAt(p)] >> 24; }

// ---------- particles (globe frame, radius 1 = the surface) ----------
static void spawn(V3 p, V3 v, float life, uint32_t col, int kind, int size) {
  if (nPart >= NP) return;
  pt[nPart++] = {p, v, 0, life, col, (uint8_t)kind, (uint8_t)size};
}
static V3 tangent(V3 n) {
  V3 a = fabsf(n.y) < 0.95f ? cross(n, V3{0, 1, 0}) : cross(n, V3{1, 0, 0});
  return norm(a);
}
static void burst(V3 n, int count, float up, float side, float life, uint32_t c1, uint32_t c2, int kind) {
  const V3 t1 = tangent(n), t2 = cross(n, t1);
  for (int i = 0; i < count; i++) {
    const float a = frand() * 2 * PI, s = side * (0.3f + frand());
    const V3 v = n * (up * (0.4f + frand())) + t1 * (cosf(a) * s) + t2 * (sinf(a) * s);
    spawn(n * 1.005f, v, life * (0.6f + 0.6f * frand()), frand() < 0.5f ? c1 : c2, kind, kind == 1 ? 3 : (frand() < 0.3f ? 2 : 1));
  }
}
static Blast *blast(V3 c, float life, float ring, float size, uint32_t col, bool space) {
  for (auto &b : bl)
    if (!b.alive) { b = {c, 0, life, ring, size, col, true, space}; return &b; }
  return nullptr;
}

// ---------- humanity ----------
static void alarm(int r, float add) {
  if (r <= 0 || RG[r].fallen || RG[r].pop0 <= 0) return;
  const float cap = 50 + 15 * arkStage;
  float to = (RG[r].shieldTo > RG[r].shield ? RG[r].shieldTo : RG[r].shield) + add;
  RG[r].shieldTo = to > cap ? cap : to;
}

// the ARK is built where the most people are; hitting the site sets it back, losing the region moves it
static V3 arkSite() { return RG[arkRegion].site; }
static void hitArk(V3 n, float radDeg, float amount) {
  if (state != PLAY || dot(norm(n), arkSite()) < cosf(radDeg * DEG)) return;
  const float was = ark;
  ark = ark > amount ? ark - amount : 0;
  if (was - ark >= 0.5f) toast(0x80E8FF, "ARK HIT  -%d%%", (int)(was - ark + 0.5f));
  blast(arkSite(), 1.2f, 4 * DEG, 0, 0x80E8FF, false);
}
static void pickArkRegion() {
  float bp = -1;
  int best = arkRegion;
  for (int r = 1; r < NR - 1; r++) { const float p = RG[r].fallen ? -1 : regionPop(r); if (p > bp) { bp = p; best = r; } }
  arkRegion = best;
}

// ---------- start / reset ----------
static void reset() {
  for (int i = 0; i < FX_W * FX_H; i++) fx[i] &= 0xFF000000u;
  for (int r = 0; r < NR; r++) { RG[r].S = RG[r].W; RG[r].m = 1; RG[r].shield = RG[r].shieldTo = 0; RG[r].fallen = false; }
  energy = 40; regen = 5; doomF = 0; doomSpent = 0; ark = 0; elapsed = 0; winter = 0; arkStage = 0; chargeLv = 0;
  for (int w = 0; w < NW; w++) { unlocked[w] = WP[w].unlock == 0; cool[w] = 0; }
  sel = 0; selF = 0;
  for (auto &m : met) m.alive = false;
  for (auto &b : bl) b.alive = false;
  for (auto &v : vo) v.alive = false;
  for (auto &w : wv) w.alive = false;
  beam.alive = false; nPart = 0; nAct = 0; nToast = 0; flareT = 9; shakeT = 0; globeOn = true; endT = 0;
  popNow = popPrev = pop0Total; arkWarn = 0; lastRegion = -1;
  arkRegion = 1;
  pickArkRegion();
  V.lon = -20 * DEG; V.tilt = 18 * DEG; V.body = globe::EARTH; V.morph = 1;
  vLon = vTilt = 0; aiming = false;
}

bool begin(const uint8_t *tex, void *(*alloc)(size_t)) {
  const TexHeader *h = (const TexHeader *)tex;
  const uint16_t *ecol = (const uint16_t *)(tex + h->ecolOff);
  const uint32_t *eaux = (const uint32_t *)(tex + h->eauxOff);
  fx = (uint32_t *)alloc(FX_W * FX_H * 4);
  wgt = (uint8_t *)alloc(FX_W * FX_H);
  if (!fx || !wgt) return false;
  for (int v = 0; v < FX_H; v++) { float la = PI / 2 - (v + 0.5f) * PI / FX_H; sLat[v] = sinf(la); cLat[v] = cosf(la); }
  for (int u = 0; u < FX_W; u++) { float lo = (u + 0.5f) * 2 * PI / FX_W - PI; sLon[u] = sinf(lo); cLon[u] = cosf(lo); }
  V3 seed[NR];
  for (int r = 1; r < NR; r++) { seed[r] = fromLL(RG[r].lat * DEG, RG[r].lon * DEG); RG[r].W = 0; RG[r].c = {0, 0, 0}; }
  for (int v = 0; v < FX_H; v++)
    for (int u = 0; u < FX_W; u++) {
      int wet = 0, lights = 0;   // eaux: 2 x 2 texels per map texel; lights byte, bit 0 = water
      for (int k = 0; k < 4; k++) {
        const uint32_t a = eaux[(v * 2 + (k >> 1)) * 1024 + u * 2 + (k & 1)];
        wet += (a >> 8) & 1;
        lights += (a >> 8) & 0xFE;
      }
      (void)ecol;
      const int i = v * FX_W + u;
      if (wet >= 3) { fx[i] = 0; wgt[i] = 0; continue; }
      const V3 p = texV(u, v);
      int best = 1;
      if (sLat[v] < -0.866f) best = NR - 1;   // south of 60 S
      else {
        float bd = -2;
        for (int r = 1; r < NR - 1; r++) { float d = dot(p, seed[r]); if (d > bd) { bd = d; best = r; } }
      }
      float w = (lights / 4 + 10) * cLat[v];
      if (best == NR - 1) w = 0;
      wgt[i] = (uint8_t)(w > 255 ? 255 : w);
      fx[i] = (uint32_t)best << 24;
      RG[best].W += (int64_t)wgt[i] * 255;
      RG[best].c = RG[best].c + p * (float)(wgt[i] + 1);
    }
  pop0Total = 0;
  float bestW[NR];
  for (int r = 1; r < NR; r++) { RG[r].c = norm(RG[r].c); RG[r].site = RG[r].c; bestW[r] = -1; }
  for (int i = 0; i < FX_W * FX_H; i++) {
    const int r = fx[i] >> 24;
    if (!r) continue;
    const float d = dot(texV(i % FX_W, i / FX_W), RG[r].c);
    if (d < 0.97f) continue;   // within ~14 degrees
    const float w = wgt[i] * (d - 0.9f);
    if (w > bestW[r]) { bestW[r] = w; RG[r].site = texV(i % FX_W, i / FX_W); }
  }
  for (int r = 1; r < NR; r++) {
    if (RG[r].W == 0) RG[r].pop0 = 0;
    pop0Total += RG[r].pop0;
  }
  lifeLut[0] = 255;
  globe::setEffects(fx, lifeLut, shieldLut);
  reset();
  state = TITLE;
  return true;
}

// ---------- firing ----------
static V3 crosshair() { return fromLL(V.tilt, V.lon); }

static void launchMeteor(V3 n) {
  for (auto &m : met) {
    if (m.alive) continue;
    const V3 t1 = tangent(n), t2 = cross(n, t1);
    const float a = frand() * 2 * PI;
    m.a = n * 3.3f + t1 * (cosf(a) * 1.5f) + t2 * (sinf(a) * 1.5f);
    m.b = n; m.t = 0; m.dur = 1.25f + 0.25f * frand(); m.alive = true; m.launched = false;
    const int r = regionAt(n);
    m.icpt = (r && RG[r].shield > 1 && frand() < RG[r].shield / 140.0f) ? 0.55f + 0.2f * frand() : 2;
    alarm(r, 12);
    return;
  }
}

static void meteorHit(V3 n) {
  forDisc(n, 6.5f * DEG, [](int i, float f, int u, int v) {   // a ragged crater and a scorched ring
    const float nz = fbm(texV(u, v));
    const float g = f * 1.55f + (nz - 0.5f) * 0.9f;   // > 1 in the crater, ragged towards the edge
    if (g <= 0) return;
    addBurn(i, (int)(255 * (g > 1 ? 1 : g * g) * (0.75f + 0.25f * nz)));
    if (g > 0.55f) setHeat(i, (int)(120 + 135 * (g > 1 ? 1 : g) * nz * 1.3f));
  });
  blast(n, 1.5f, 9 * DEG, 46, 0xFFC890, false);
  burst(n, 34, 0.55f, 0.35f, 1.5f, 0xFFB050, 0xFFE8B0, 0);
  burst(n, 10, 0.12f, 0.10f, 2.2f, 0x6A5A50, 0x80706A, 1);
  shake(0.25f, 3);
  alarm(regionAt(n), 25);
  hitArk(n, 4.5f, 1.5f);
}

static void quake(V3 n, int r) {
  for (int k = 0; k < 6; k++) crack(n, tangent(n) * cosf(k * 1.05f) + cross(n, tangent(n)) * sinf(k * 1.05f), 10 + (int)(frand() * 16), 0.6f * DEG, 235, 70, 1);
  forDisc(n, 1.6f * DEG, [](int i, float f, int, int) { addBurn(i, (int)(160 * f)); setHeat(i, (int)(220 * f)); });
  RG[r].m *= 0.90f;
  RG[r].shield = RG[r].shield > 50 ? RG[r].shield - 50 : 0;
  RG[r].shieldTo = RG[r].shieldTo > 20 ? RG[r].shieldTo - 20 : 0;
  blast(n, 1.2f, 6 * DEG, 30, 0xE09050, false);
  blast(n, 1.8f, 12 * DEG, 0, 0xB07040, false);
  burst(n, 50, 0.12f, 0.18f, 2.0f, 0x8A7058, 0xA08468, 1);
  shake(1.1f, 7);
  alarm(r, 35);
}

static void flare() {
  // the sun, in the globe's frame (it circles the screen; the globe turns under it)
  const float tau = 0.35f, Lx = sinf(V.sun), Ly = cosf(V.sun) * sinf(tau), Lz = cosf(V.sun) * cosf(tau);
  const float cT = cosf(V.tilt), sT = sinf(V.tilt), cl = cosf(V.lon), sl = sinf(V.lon);
  const float qx = Lx, qy = Ly * cT + Lz * sT, qz = Lz * cT - Ly * sT;
  const V3 L = {qx * cl + qz * sl, qy, -qx * sl + qz * cl};
  for (int i = 0; i < FX_W * FX_H; i++) {
    if (!(fx[i] >> 24)) continue;
    const float d = dot(texV(i % FX_W, i / FX_W), L);
    if (d < 0.2f) continue;
    if ((hash(i * 40503u + (uint32_t)(T * 10)) & 1023) < (uint32_t)(140 * d)) { addBurn(i, (int)(150 * d)); setHeat(i, (int)(200 * d)); }
    else addBurn(i, (int)(26 * d));
  }
  addRect(0, FX_W - 1, 0, FX_H - 1);
  int hit = 0;
  for (int r = 1; r < NR - 1; r++)
    if (dot(RG[r].c, L) > 0.1f && !RG[r].fallen) { RG[r].shield = 0; RG[r].shieldTo *= 0.5f; RG[r].m *= 0.94f; hit++; }
  flareT = 0;
  shake(0.6f, 4);
  toast(0xFFE070, "%d REGIONS SCORCHED", hit);
  if (dot(arkSite(), L) > 0.2f) hitArk(arkSite(), 90, 2);
}

static void fire() {
  const int w = sel;
  if (w == CHARGE) {
    if (chargeLv >= 4) { toast(0x96FF8C, "ENERGY IS MAXED"); return; }
    if (doom() < CHARGE_COST[chargeLv]) { toast(0xFF8070, "NEEDS %d DOOM", CHARGE_COST[chargeLv]); lowFlash = 1; return; }
    doomSpent += CHARGE_COST[chargeLv++];
    regen += 1.5f;
    fireKick = 1;
    toast(0x96FF8C, "ENERGY +1.5/S  (%.1f/S)", regen);
    return;
  }
  if (!unlocked[w]) {
    if (doom() < WP[w].unlock) { toast(0xFF8070, "UNLOCK: %d DOOM", WP[w].unlock); lowFlash = 1; return; }
    doomSpent += WP[w].unlock;
    unlocked[w] = true;
    fireKick = 1;
    toast(WP[w].col, "%s UNLOCKED", WP[w].name);
    return;
  }
  if (cool[w] > 0) return;
  if (energy < WP[w].cost) { toast(0xFF8070, "NOT ENOUGH ENERGY"); lowFlash = 1; return; }
  const V3 n = crosshair();
  const int r = regionAt(n);
  switch (w) {
    case METEOR: launchMeteor(n); break;
    case QUAKE:
      if (!r) { toast(0xFF8070, "AIM AT LAND"); return; }
      quake(n, r);
      break;
    case VOLCANO: {
      if (!r) { toast(0xFF8070, "AIM AT LAND"); return; }
      Volc *slot = nullptr;
      for (auto &v : vo) if (!v.alive) { slot = &v; break; }
      if (!slot) { toast(0xFF8070, "4 VOLCANOES ALREADY"); return; }
      *slot = {n, 0, 26, 0, 0, true};
      blast(n, 1.4f, 5 * DEG, 34, 0xFF7030, false);
      shake(0.6f, 4);
      alarm(r, 20);
      break;
    }
    case TSUNAMI: {
      if (r) { toast(0xFF8070, "AIM AT THE SEA"); return; }
      Wave *slot = nullptr;
      for (auto &x : wv) if (!x.alive) { slot = &x; break; }
      if (!slot) return;
      *slot = {n, 0, 5.5f, 24 * DEG, 0, true};
      blast(n, 1.0f, 3 * DEG, 26, 0x9CE6FF, false);
      break;
    }
    case FLARE: flare(); break;
    case CRACKER:
      if (beam.alive) return;
      beam = {n, 0, 3.2f, 0, true};
      if (r) RG[r].m *= 0.85f;
      alarm(r, 40);
      break;
  }
  energy -= WP[w].cost;
  cool[w] = WP[w].cool;
  fireKick = 1;
}

// ---------- the world goes on ----------
static void tickMap() {   // 10 times a second: heat fades and keeps burning, ash settles
  float ash = 0;
  for (int k = 0; k < nAct; k++) {
    Rect &rc = act[k];
    bool any = false;
    for (int v = rc.v0; v <= rc.v1; v++)
      for (int uu = rc.u0; uu <= rc.u1; uu++) {
        const int i = v * FX_W + ((uu % FX_W) + FX_W) % FX_W;
        const uint32_t f = fx[i];
        int heat = (f >> 8) & 255, as = (f >> 16) & 255;
        if (!heat && !as) continue;
        any = true;
        if (heat) {
          if ((f >> 24) && heat > 70) addBurn(i, (heat - 60) >> 5);
          if (heat > 120 && (f >> 24)) {   // wildfire: creeps on to a neighbour that still has something to burn
            const uint32_t hh = hash(i * 31u + (uint32_t)(T * 10) * 104729u);
            if ((hh & 3) == 0) {
              const int u = i % FX_W, du = (int)((hh >> 2) % 3) - 1, dv = (int)((hh >> 4) % 3) - 1;
              const int vv = v + dv;
              if (vv >= 0 && vv < FX_H) {
                const int j = vv * FX_W + ((u + du) & (FX_W - 1));
                if ((fx[j] >> 24) && (fx[j] & 255) < 200) {
                  setHeat(j, heat - 40);
                  if (du + u < rc.u0 || du + u > rc.u1 || vv < rc.v0 || vv > rc.v1) addRect(u + du, u + du, vv, vv);
                }
              }
            }
          }
          heat -= 1 + (heat >> 4);
          heat = heat < 0 ? 0 : heat;
        }
        if (as) { if ((hash(i + (uint32_t)(T * 10) * 7919u) & 3) == 0) as--; ash += as * cLat[v]; }
        fx[i] = (fx[i] & 0xFF0000FFu) | (heat << 8) | (as << 16);
      }
    if (!any) { act[k] = act[--nAct]; k--; }
  }
  ashSum = ash;
}

static void updateVolcanoes(float dt) {
  for (auto &v : vo) {
    if (!v.alive) continue;
    v.age += dt;
    if (v.age > v.life) { v.alive = false; continue; }
    v.tick += dt; v.lava += dt;
    const float erupt = v.age < 2 ? v.age / 2 : 1;
    while (v.tick >= 0.1f) {
      v.tick -= 0.1f;
      forDisc(v.c, 1.3f * DEG, [](int i, float f, int, int) { setHeat(i, (int)(255 * f)); addBurn(i, (int)(30 * f)); });
      float lat, lon;
      toLL(v.c, lat, lon);
      const V3 plume = fromLL(lat + 1.5f * DEG * sinf(v.age * 0.4f), lon + v.age * 0.7f * DEG);
      const float rad = (2 + 12 * (v.age / 14 < 1 ? v.age / 14 : 1)) * DEG;
      forDisc(plume, rad, [&](int i, float f, int, int) { addAsh(i, (int)((16 * f + 3) * erupt)); });
      const int r = regionAt(v.c);
      if (r) RG[r].m *= 0.9988f;
    }
    if (v.lava > 1.1f) { v.lava = 0; crack(v.c, tangent(v.c) * frand2() + cross(v.c, tangent(v.c)) * frand2(), 6, 0.5f * DEG, 240, 40, 0); }
    // lava fountain and smoke
    if (frand() < erupt) burst(v.c, 2, 0.45f, 0.10f, 1.3f, 0xFF6A20, 0xFFC040, 0);
    if (frand() < 0.5f * erupt) {
      const V3 t1 = tangent(v.c);
      spawn(v.c * 1.01f, v.c * (0.06f + 0.03f * frand()) + t1 * (0.03f * frand2()), 2.6f, 0x5A5450, 1, 3);
    }
  }
}

static void updateWaves(float dt) {
  for (auto &w : wv) {
    if (!w.alive) continue;
    w.age += dt;
    if (w.age > w.life) { w.alive = false; continue; }
    const float a = w.maxA * powf(w.age / w.life, 0.75f);
    const float cA = cosf(a), cL = cosf(w.lastA);
    const int amp = (int)(200 * (1 - a / w.maxA) + 40);
    int hit[NR] = {0};
    forDisc(w.c, a, [&](int i, float, int u, int v) {
      const float d = dot(texV(u, v), norm(w.c));
      if (d > cL || !(fx[i] >> 24)) return;                    // only the band the wave just crossed, only land
      bool coast = false;
      for (int dv = -3; dv <= 3 && !coast; dv++)
        for (int du = -3; du <= 3; du++) {
          const int vv = v + dv;
          if (vv < 0 || vv >= FX_H) continue;
          if (!(fx[vv * FX_W + ((u + du) & (FX_W - 1))] >> 24)) { coast = true; break; }
        }
      if (!coast) return;
      addBurn(i, amp + (int)(hash(i) & 63));
      hit[fx[i] >> 24]++;
    });
    (void)cA;
    for (int r = 1; r < NR; r++) if (hit[r] > 4) alarm(r, 2);
    w.lastA = a;
  }
}

static void updateBeam(float dt) {
  if (!beam.alive) return;
  beam.age += dt;
  const float k = beam.age / beam.dur;
  const float rad = (2 + 11 * (k < 1 ? k : 1)) * DEG;
  forDisc(beam.c, rad, [](int i, float f, int u, int v) {
    const float nz = fbm(texV(u, v) * 0.7f), g = f * 1.4f + (nz - 0.5f) * 1.1f;
    if (g <= 0) return;
    addBurn(i, (int)(80 * (g > 1 ? 1 : g)));
    if (g > 0.3f) setHeat(i, (int)(255 * (0.35f + 0.65f * (g > 1 ? 1 : g))));
  });
  if (frand() < 0.8f) burst(beam.c, 3, 0.7f, 0.5f, 1.0f, 0xFF80B0, 0xFFFFFF, 0);
  shake(0.15f, 4);
  if (beam.age >= beam.dur) {
    beam.alive = false;
    for (int k2 = 0; k2 < 10; k2++) {
      const float a = k2 * 0.628f + frand2() * 0.2f;
      crack(beam.c, tangent(beam.c) * cosf(a) + cross(beam.c, tangent(beam.c)) * sinf(a), 35 + (int)(frand() * 30), 0.62f * DEG, 255, 120, 1);
    }
    blast(beam.c, 2.2f, 30 * DEG, 90, 0xFFD0E0, false);
    burst(beam.c, 60, 0.8f, 0.6f, 2.0f, 0xFF6090, 0xFFE0A0, 0);
    shake(1.4f, 11);
    toast(0xFF3C6E, "THE CRUST IS BROKEN");
    hitArk(beam.c, 12, 5);
  }
}

static void updateMeteors(float dt) {
  for (auto &m : met) {
    if (!m.alive) continue;
    m.t += dt / m.dur;
    if (m.t >= m.icpt) {
      const float e = powf(m.icpt, 1.7f);
      const V3 p = m.a + (m.b - m.a) * e;
      blast(p, 0.8f, 0, 34, 0x80E8FF, true);
      for (int i = 0; i < 22; i++) spawn(p, V3{frand2(), frand2(), frand2()} * 0.35f, 0.9f, frand() < 0.5f ? 0x80E8FF : 0xFFB060, 2, 1);
      toast(0x80E8FF, "INTERCEPTED");
      m.alive = false;
      continue;
    }
    if (m.t >= 1) { m.alive = false; meteorHit(m.b); continue; }
    const V3 h = m.a + (m.b - m.a) * powf(m.t, 1.7f);   // a smoke trail and a few sparks behind it
    spawn(h, V3{frand2(), frand2(), frand2()} * 0.01f, 0.9f, 0x5A5048, 1, 2);
    if (frand() < 0.5f) spawn(h, V3{frand2(), frand2(), frand2()} * 0.08f, 0.4f, 0xFFA040, 2, 1);
  }
}

static void updateParticles(float dt) {
  for (int i = 0; i < nPart; i++) {
    Part &p = pt[i];
    p.age += dt;
    const float r2 = dot(p.p, p.p);
    if (p.kind == 0) p.v = p.v - p.p * (0.9f * dt / (r2 * sqrtf(r2)));   // falls back
    else if (p.kind == 1) p.v = p.v * (1 - 0.6f * dt);                    // smoke: drifts, slows
    else p.v = p.v * (1 - 1.5f * dt);
    p.p = p.p + p.v * dt;
    if (p.age > p.life || (p.kind == 0 && r2 < 0.995f)) pt[i--] = pt[--nPart];
  }
}

static void humanity(float dt) {
  float total = 0;
  for (int r = 1; r < NR; r++) {
    Region &g = RG[r];
    const float p = regionPop(r);
    total += p;
    const float frac = g.pop0 > 0 ? p / g.pop0 : 0;
    if (!g.fallen && g.pop0 > 0 && frac < FALLEN) {
      g.fallen = true; g.shield = g.shieldTo = 0;
      if (state == PLAY) toast(0xFF5040, "%s HAS FALLEN", g.name);
      if (r == arkRegion && state == PLAY) {
        pickArkRegion();
        ark = ark > 5 ? ark - 5 : 0;
        toast(0x80E8FF, "ARK MOVES TO %s  -5%%", RG[arkRegion].name);
      }
    }
    if (g.fallen) g.m *= expf(-dt / 10);   // what's left of a fallen region dies out
    else {
      const float base = 12.0f * arkStage + (r == arkRegion ? 30 : 0);
      if (g.shieldTo > base) g.shieldTo -= 0.6f * dt;   // the alarm wears off slowly
      else g.shieldTo += (base - g.shieldTo) * clampf(dt * 0.3f, 0, 1);
      g.m *= 1 - winter * 0.005f * dt;                   // ash winter: the harvests fail
      const float d = g.shieldTo - g.shield;
      g.shield += clampf(d, -20 * dt, 7 * dt);
    }
    lifeLut[r] = (uint8_t)clampf(frac * 1.25f * 255, 0, 255);
    const float pulse = 0.75f + 0.25f * sinf(T * 2.6f + r);
    shieldLut[r] = (uint8_t)clampf(g.shield * 1.8f * pulse, 0, 255);
  }
  popNow = total;
  if (popPrev > popNow) doomF += (popPrev - popNow) / 8.0f;   // a DOOM point per 8 million
  popPrev = popNow;
  winter = clampf(ashSum / 900000.0f, 0, 0.8f);
  if (state != PLAY) return;
  const float alive = pop0Total > 0 ? popNow / pop0Total : 0;
  ark += dt * (100 / ARK_TIME) * (0.5f + 0.5f * sqrtf(alive)) * (1 - 0.5f * winter) * (1 + 0.15f * arkStage);
  if (ark >= 25 * (arkStage + 1) && arkStage < 3) {
    arkStage++;
    for (int r = 1; r < NR - 1; r++) if (!RG[r].fallen) RG[r].shieldTo = clampf(RG[r].shieldTo + 20, 0, 50 + 15 * arkStage);
    toast(0x80E8FF, "ARK %d%%  SHIELD GRID UP", arkStage * 25);
  }
}

// ---------- update ----------
static void endWin();
static void endLose();

void update(float dt, const Input &in) {
  T += dt;
  V.sun += dt * 2 * PI / 55;            // a day every 55 s: the night side sweeps round
  for (int i = 0; i < nToast; i++) toasts[i].age += dt;
  while (nToast && toasts[0].age > 2.6f) { memmove(toasts, toasts + 1, sizeof(Toast) * 3); nToast--; }
  if (shakeT > 0) shakeT -= dt;
  fireKick = fireKick > 0 ? fireKick - dt * 3 : 0;
  lowFlash = lowFlash > 0 ? lowFlash - dt * 2.5f : 0;
  flareT += dt;

  if (state == TITLE) {
    V.lon -= dt * 0.12f;
    V.tilt += (18 * DEG - V.tilt) * dt;
    if (in.press) { reset(); state = PLAY; toast(0xFFB060, "END THEM BEFORE THE ARK"); }
  } else if (state == PAUSE) {
    if (in.press || in.hold) state = PLAY;
  } else if (state == PLAY || state == WON || state == LOST) {
    const bool play = state == PLAY;
    if (play) {
      elapsed += dt;
      if (in.turn) { sel = ((sel + in.turn) % NW + NW) % NW; kickT = 1; }
      if (in.hold) { state = PAUSE; return; }
    }
    // aim: drag, flick, or tap to turn the spot under the crosshair
    const float R = V.radius;
    if (play && in.touching) {   // (a finger resting still also stops the spin)
      aiming = false;
      const float wl = -in.dx / R, wt = in.dy / R;
      V.lon += wl; V.tilt += wt;
      if (dt > 0) { vLon += (wl / dt - vLon) * 0.5f; vTilt += (wt / dt - vTilt) * 0.5f; }
    } else if (!in.touching) {
      V.lon += vLon * dt; V.tilt += vTilt * dt;
      vLon *= expf(-2.4f * dt); vTilt *= expf(-4.0f * dt);
    }
    if (play && in.tap) {
      const float tx = in.tapX + 0.5f - 240, ty = in.tapY + 0.5f - 240;
      if (tx * tx + ty * ty > (R + 6) * (R + 6)) {   // on the rim: a tap on the dial picks that disaster
        const float ta = atan2f(tx, -ty) / DEG;
        for (int i = 0; i < NW; i++) {
          float d = i - selF;
          while (d > NW / 2.0f) d -= NW;
          while (d < -NW / 2.0f) d += NW;
          if (fabsf(d * 27) <= 75 && fabsf(ta - d * 27) < 13) { sel = i; kickT = 1; break; }
        }
      }
      const float vx = (in.tapX + 0.5f - 240) / R, vy = (240 - in.tapY - 0.5f) / R, r2 = vx * vx + vy * vy;
      if (r2 < 1) {
        const float vz = sqrtf(1 - r2), cT = cosf(V.tilt), sT = sinf(V.tilt);
        const float qy = vy * cT + vz * sT, qz = vz * cT - vy * sT;
        aimTilt = asinf(clampf(qy, -1, 1)); aimLon = V.lon + atan2f(vx, qz);
        aiming = true; vLon = vTilt = 0;
      }
    }
    if (aiming) {
      const float dl = wrapPi(aimLon - V.lon), dtl = aimTilt - V.tilt, k = clampf(dt * 7, 0, 1);
      V.lon += dl * k; V.tilt += dtl * k;
      if (fabsf(dl) < 0.002f && fabsf(dtl) < 0.002f) aiming = false;
    }
    V.tilt = clampf(V.tilt, -80 * DEG, 80 * DEG);
    V.lon = wrapPi(V.lon);
    if (play && in.press) fire();

    if (play) {
      energy = clampf(energy + regen * dt, 0, 100);
      for (int w = 0; w < NW; w++) cool[w] = cool[w] > 0 ? cool[w] - dt : 0;
    }
    updateMeteors(dt);
    updateVolcanoes(dt);
    updateWaves(dt);
    updateBeam(dt);
    updateParticles(dt);
    for (auto &b : bl) if (b.alive && (b.age += dt) > b.life) b.alive = false;
    tickAcc += dt;
    while (tickAcc >= 0.1f) { tickAcc -= 0.1f; tickMap(); }
    humanity(dt);
    if (play && popNow < pop0Total * WIN_LEFT) endWin();
    else if (play && ark >= 100) endLose();
    if (state == WON || state == LOST) {
      endT += dt;
      if (state == WON) {
        if (endT < 2.4f) {   // the crust gives way everywhere (in daylight, so it can be seen)
          V.sun += wrapPi(-0.5f - V.sun) * clampf(dt * 3, 0, 1);
          for (int k = 0; k < 3; k++) { const V3 p = norm(V3{frand2(), frand2(), frand2()}); crack(p, tangent(p), 20, 0.7f * DEG, 255, 60, 0); }
          shake(0.1f, 2 + endT * 5);
        } else if (globeOn) {
          globeOn = false;   // (overlay() takes the pieces from the last frame)
        }
        for (int i = 0; i < NF; i++) {
          Frag &f = fr[i];
          if (f.life <= 0) continue;
          f.x += f.vx * dt; f.y += f.vy * dt;
          f.vx *= 1 - 0.35f * dt; f.vy *= 1 - 0.35f * dt;
          f.life -= dt * 0.18f;
        }
      } else if (endT < 1.2f) {   // turn to the ARK
        const V3 c = arkSite();
        float la, lo; toLL(c, la, lo);
        V.lon += wrapPi(lo - V.lon) * clampf(dt * 4, 0, 1);
        V.tilt += (clampf(la, -60 * DEG, 60 * DEG) - V.tilt) * clampf(dt * 4, 0, 1);
      } else if (endT < 3.5f) {  // lift-off: a cloud of smoke at the pad
        const V3 c = arkSite();
        for (int k = 0; k < 2; k++) spawn(c * 1.01f, (tangent(c) * frand2() + cross(c, tangent(c)) * frand2()) * 0.07f + c * 0.02f, 3, 0x9A9AA0, 1, 3);
        if (endT < 1.5f) shake(0.3f, 3);
      }
      if (endT > 5 && in.press) {
        state = TITLE; reset();
      }
    }
  }
  // the look of a dying world
  const float dead = pop0Total > 0 ? 1 - popNow / pop0Total : 0;
  float fr2 = flareT < 2.2f ? 1 - flareT / 2.2f : 0;
  float rr = 55 + 200 * dead, gg = 115 - 50 * dead, bb = 255 - 200 * dead;
  if (state == WON) { const float k = clampf(endT / 2.4f, 0, 1); rr += (255 - rr) * k; gg += (40 - gg) * k; bb += (30 - bb) * k; }
  rr += (255 - rr) * fr2; gg += (190 - gg) * fr2; bb += (90 - bb) * fr2;
  V.atmos = ((uint32_t)clampf(rr, 0, 255) << 16) | ((uint32_t)clampf(gg, 0, 255) << 8) | (uint32_t)clampf(bb, 0, 255);
  V.ruin = 0.8f * powf(clampf(dead, 0, 1), 1.4f);
  V.heatFlicker = 0.82f + 0.12f * sinf(T * 17) + 0.06f * frand();
  {   // the dial turns smoothly to the selection, the short way round
    float d = sel - selF;
    while (d > NW / 2.0f) d -= NW;
    while (d < -NW / 2.0f) d += NW;
    selF += d * clampf(dt * 14, 0, 1);
    if (selF < 0) selF += NW;
    if (selF >= NW) selF -= NW;
  }
  kickT = kickT > 0 ? kickT - dt * 4 : 0;
  // the globe shrinks a little while playing: the dial and the gauges live around it
  const float wantR = state == TITLE ? 233 : 198;
  V.radius += (wantR - V.radius) * clampf(dt * 5, 0, 1);
  st.state = state; st.pop = popNow; st.pop0 = pop0Total; st.ark = ark; st.energy = energy; st.elapsed = elapsed;
  st.doom = doom(); st.selected = sel;
}

static void endWin() {
  state = WON; endT = 0; globeOn = true;
  for (auto &f : fr) f.life = 0;
  const uint32_t s = (uint32_t)elapsed;
  if (!bestS || s < bestS) { bestS = s; bestNew = true; }
  toast(0xFF4030, "THE LAST CITIES GO DARK");
}
static void endLose() {
  state = LOST; endT = 0;
  toast(0x80E8FF, "THE ARK IS READY");
}

const globe::View &view() { return V; }
bool drawGlobe() { return globeOn; }
void shake(int &dx, int &dy) {
  if (shakeT <= 0) { dx = dy = 0; return; }
  const float a = shakeAmp * (shakeT < 0.3f ? shakeT / 0.3f : 1);
  dx = (int)(frand2() * a); dy = (int)(frand2() * a);
}
uint32_t best() { return bestS; }
void setBest(uint32_t s) { bestS = s; }
bool bestChanged() { bool b = bestNew; bestNew = false; return b; }
const Stats &stats() { return st; }

// =====================================================================================================================
// drawing
// =====================================================================================================================
static uint16_t *FB;
static float cT_, sT_, cL_, sL_, R_;
struct P2 { float x, y, z; bool vis; };
static inline P2 project(V3 g) {
  const float qx = g.x * cL_ - g.z * sL_, qz = g.x * sL_ + g.z * cL_, qy = g.y;
  const float vy = qy * cT_ - qz * sT_, vz = qy * sT_ + qz * cT_;
  P2 p{240 + qx * R_, 240 - vy * R_, vz, vz > 0 || qx * qx + vy * vy > 1.0f};
  return p;
}
static inline int cl8(int x) { return x < 0 ? 0 : (x > 255 ? 255 : x); }
static inline void addPx(int x, int y, int r, int g, int b) {
  if ((unsigned)x >= 480 || (unsigned)y >= 480) return;
  uint16_t &p = FB[y * 480 + x];
  p = globe::pack(cl8(((p & 31) << 3) + r), cl8((((p >> 5) & 63) << 2) + g), cl8(((p >> 11) << 3) + b));
}
static inline void setPx(int x, int y, uint32_t col, float a) {
  if ((unsigned)x >= 480 || (unsigned)y >= 480) return;
  uint16_t &p = FB[y * 480 + x];
  const int pr = (p & 31) << 3, pg = ((p >> 5) & 63) << 2, pb = (p >> 11) << 3;
  p = globe::pack(cl8(pr + (int)((((col >> 16) & 255) - pr) * a)), cl8(pg + (int)((((col >> 8) & 255) - pg) * a)), cl8(pb + (int)(((col & 255) - pb) * a)));
}
static void glow(float cx, float cy, float rad, uint32_t col, float k) {
  if (k <= 0.01f || rad < 0.5f) return;
  const int x0 = (int)(cx - rad), x1 = (int)(cx + rad) + 1, y0 = (int)(cy - rad), y1 = (int)(cy + rad) + 1;
  const float inv = 1 / (rad * rad);
  const int R = (col >> 16) & 255, G = (col >> 8) & 255, B = col & 255;
  for (int y = y0 < 0 ? 0 : y0; y <= y1 && y < 480; y++)
    for (int x = x0 < 0 ? 0 : x0; x <= x1 && x < 480; x++) {
      const float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
      float f = 1 - (dx * dx + dy * dy) * inv;
      if (f <= 0) continue;
      f = f * f * k;
      addPx(x, y, (int)(R * f), (int)(G * f), (int)(B * f));
    }
}
static void line(float x0, float y0, float x1, float y1, uint32_t col, float k0, float k1, int width = 1) {
  const float dx = x1 - x0, dy = y1 - y0, L = sqrtf(dx * dx + dy * dy);
  const int n = (int)L + 1;
  const int R = (col >> 16) & 255, G = (col >> 8) & 255, B = col & 255;
  for (int i = 0; i <= n; i++) {
    const float t = (float)i / n, k = (k0 + (k1 - k0) * t) * 0.6f;
    const int x = (int)(x0 + dx * t), y = (int)(y0 + dy * t);
    addPx(x, y, (int)(R * k), (int)(G * k), (int)(B * k));
    if (width > 1) {
      const float h = k * 0.45f;
      addPx(x + 1, y, (int)(R * h), (int)(G * h), (int)(B * h)); addPx(x - 1, y, (int)(R * h), (int)(G * h), (int)(B * h));
      addPx(x, y + 1, (int)(R * h), (int)(G * h), (int)(B * h)); addPx(x, y - 1, (int)(R * h), (int)(G * h), (int)(B * h));
    }
  }
}
// a circle on the sphere around c, angular radius a
static void sphereRing(V3 c, float a, uint32_t col, float k, int width) {
  c = norm(c);
  const V3 t1 = tangent(c), t2 = cross(c, t1);
  const float ca = cosf(a), sa = sinf(a);
  const int N = 56;
  P2 prev{};
  for (int i = 0; i <= N; i++) {
    const float th = i * 2 * PI / N;
    const V3 p = c * ca + (t1 * cosf(th) + t2 * sinf(th)) * sa;
    const P2 q = project(p);
    if (i && q.z > 0 && prev.z > 0) line(prev.x, prev.y, q.x, q.y, col, k, k, width);
    prev = q;
  }
}
static void darkenAll(int times) {
  for (int i = 0; i < 480 * 480; i++) { uint16_t p = FB[i]; for (int t = 0; t < times; t++) p = (p >> 1) & 0x7BEF; FB[i] = p; }
}
static void darkenRing(int r0, int r1) {
  for (int y = 0; y < 480; y++) {
    const float dy = y + 0.5f - 240;
    if (fabsf(dy) >= r1) continue;
    const int wo = (int)sqrtf(r1 * r1 - dy * dy), wi = fabsf(dy) < r0 ? (int)sqrtf(r0 * r0 - dy * dy) : 0;
    for (int x = 240 - wo; x < 240 - wi; x++) if (x >= 0) { uint16_t &p = FB[y * 480 + x]; p = (((p >> 1) & 0x7BEF) >> 1) & 0x7BEF; p += ((p >> 1) & 0x7BEF); }
    for (int x = 240 + wi; x < 240 + wo; x++) if (x < 480) { uint16_t &p = FB[y * 480 + x]; p = (((p >> 1) & 0x7BEF) >> 1) & 0x7BEF; p += ((p >> 1) & 0x7BEF); }
  }
}
// an arc band, degrees clockwise from 12 o'clock
static void arc(float a0, float a1, float r0, float r1, uint32_t col, float alpha) {
  if (a1 <= a0) return;
  const float step = 0.55f / r1;
  for (float a = a0 * DEG; a <= a1 * DEG; a += step) {
    const float s = sinf(a), c = cosf(a);
    for (float r = r0; r <= r1; r += 0.8f) setPx((int)(240 + s * r), (int)(240 - c * r), col, alpha);
  }
}
static inline void polar(float aDeg, float r, float &x, float &y) { x = 240 + sinf(aDeg * DEG) * r; y = 240 - cosf(aDeg * DEG) * r; }
static void text(const char *s, int cx, int y, int sc, uint32_t col, float a = 1) {
  const int o = sc > 2 ? 2 : 1;   // a soft shadow keeps it readable over the globe
  globe::text(FB, s, cx + o, y + o, sc, 0x000000, 0.7f * a);
  globe::text(FB, s, cx, y, sc, col, a);
}
static void textL(const char *s, int x, int y, int sc, uint32_t col, float a = 1) { text(s, x + globe::textWidth(s, sc) / 2, y, sc, col, a); }
static void textR(const char *s, int x, int y, int sc, uint32_t col, float a = 1) { text(s, x - globe::textWidth(s, sc) / 2, y, sc, col, a); }
static uint32_t scaleCol(uint32_t c, float k) {
  return ((uint32_t)cl8((int)(((c >> 16) & 255) * k)) << 16) | ((uint32_t)cl8((int)(((c >> 8) & 255) * k)) << 8) | (uint32_t)cl8((int)((c & 255) * k));
}
static void popText(float p, char *out, size_t n) {
  if (p >= 1000) snprintf(out, n, "%.2fB", p / 1000);
  else if (p >= 1) snprintf(out, n, "%dM", (int)p);
  else snprintf(out, n, "%dK", (int)(p * 1000));
}

// the disasters' little pictures, about 2s x 2s pixels
static void icon(int w, float x, float y, float s, uint32_t col, float k) {
  switch (w) {
    case METEOR:
      glow(x + s * 0.35f, y + s * 0.35f, s * 0.55f, col, k * 1.2f);
      for (int i = -1; i <= 1; i++) line(x + s * 0.3f + i * 3, y + s * 0.3f - i * 3, x - s * 0.8f + i * 3, y - s * 0.8f - i * 3, col, k, 0.1f);
      break;
    case QUAKE: {
      const float px[6] = {-1, -0.5f, -0.15f, 0.25f, 0.55f, 1}, py[6] = {-0.2f, 0.35f, -0.45f, 0.4f, -0.3f, 0.2f};
      for (int i = 0; i < 5; i++) line(x + px[i] * s, y + py[i] * s, x + px[i + 1] * s, y + py[i + 1] * s, col, k * 1.4f, k * 1.4f, 2);
      break;
    }
    case VOLCANO:
      line(x - s, y + s * 0.7f, x - s * 0.25f, y - s * 0.4f, col, k * 1.2f, k * 1.2f, 2);
      line(x + s, y + s * 0.7f, x + s * 0.25f, y - s * 0.4f, col, k * 1.2f, k * 1.2f, 2);
      line(x - s, y + s * 0.7f, x + s, y + s * 0.7f, col, k, k);
      glow(x, y - s * 0.6f, s * 0.6f, 0xFFB040, k * 1.4f);
      break;
    case TSUNAMI:
      for (int j = 0; j < 2; j++)
        for (int i = 0; i < 16; i++) {
          const float a0 = i / 16.0f, a1 = (i + 1) / 16.0f;
          line(x + (a0 * 2 - 1) * s, y + j * s * 0.6f - s * 0.25f + sinf(a0 * 2 * PI) * s * 0.3f,
               x + (a1 * 2 - 1) * s, y + j * s * 0.6f - s * 0.25f + sinf(a1 * 2 * PI) * s * 0.3f, col, k * 1.4f, k * 1.4f, 2);
        }
      break;
    case FLARE:
      glow(x, y, s * 0.75f, col, k * 1.6f);
      for (int i = 0; i < 8; i++) { const float a = i * PI / 4; line(x + cosf(a) * s * 0.55f, y + sinf(a) * s * 0.55f, x + cosf(a) * s * 1.05f, y + sinf(a) * s * 1.05f, col, k * 1.2f, k * 0.2f); }
      break;
    case CRACKER:
      line(x, y - s * 1.1f, x, y + s * 0.2f, col, k * 0.3f, k * 1.6f, 2);
      glow(x, y + s * 0.4f, s * 0.7f, col, k * 1.3f);
      line(x - s * 0.8f, y + s * 0.9f, x + s * 0.8f, y + s * 0.9f, col, k, k);
      break;
    case CHARGE: {
      const float px[4] = {0.3f, -0.35f, 0.35f, -0.3f}, py[4] = {-1, 0.05f, -0.05f, 1};
      for (int i = 0; i < 3; i++) line(x + px[i] * s, y + py[i] * s, x + px[i + 1] * s, y + py[i + 1] * s, col, k * 1.5f, k * 1.5f, 2);
      break;
    }
  }
}

static void drawArk() {
  const V3 c = arkSite();
  const P2 p = project(c);
  const float pulse = 0.5f + 0.5f * sinf(T * 5);
  if (p.z > 0.05f) {
    sphereRing(c, (2.2f + 0.8f * pulse) * DEG, 0x5ADCFF, 0.6f + 0.6f * pulse, 1);
    const float h = 0.03f + 0.012f * ark / 100;
    const P2 q = project(c * (1 + h));
    line(p.x, p.y, q.x, q.y, 0xD8F8FF, 1.6f, 1.6f, 2);
    glow(q.x, q.y, 6 + 3 * pulse, 0x80E8FF, 1.2f);
  } else if (state == PLAY) {   // round the back: an arrow on the edge shows the way
    float dx = p.x - 240, dy = p.y - 240;
    const float l = sqrtf(dx * dx + dy * dy);
    if (l < 1) { dx = 0; dy = -1; } else { dx /= l; dy /= l; }
    const float r = R_ - 16, x = 240 + dx * r, y = 240 + dy * r, k = 0.8f + 0.6f * pulse;
    const float tx = -dy, ty = dx;
    line(x + dx * 7, y + dy * 7, x - dx * 3 + tx * 7, y - dy * 3 + ty * 7, 0x80E8FF, k, k, 2);
    line(x + dx * 7, y + dy * 7, x - dx * 3 - tx * 7, y - dy * 3 - ty * 7, 0x80E8FF, k, k, 2);
    glow(x, y, 8, 0x80E8FF, 0.4f * k);
  }
}

static void drawWorldEffects() {
  if (state == PLAY || state == PAUSE || (state == LOST && endT < 1.2f)) drawArk();
  // volcano glow
  for (auto &v : vo) if (v.alive) { const P2 p = project(v.c); if (p.z > 0) glow(p.x, p.y, 14 + 4 * sinf(T * 9), 0xFF5020, 0.7f * p.z); }
  // particles
  for (int i = 0; i < nPart; i++) {
    const Part &q = pt[i];
    const P2 p = project(q.p);
    if (!p.vis) continue;
    const float fade = 1 - q.age / q.life;
    if (q.kind == 1) {                // smoke: soft and dark (drawn as a dim blend)
      const int s = q.size + (int)(q.age * 3);
      for (int dy = -s; dy <= s; dy++)
        for (int dx = -s; dx <= s; dx++) if (dx * dx + dy * dy <= s * s) setPx((int)p.x + dx, (int)p.y + dy, q.col, 0.22f * fade);
    } else {
      const int R = (q.col >> 16) & 255, G = (q.col >> 8) & 255, B = q.col & 255;
      const float k = fade;
      addPx((int)p.x, (int)p.y, (int)(R * k), (int)(G * k), (int)(B * k));
      if (q.size > 1) { const float h = k * 0.5f; addPx((int)p.x + 1, (int)p.y, (int)(R * h), (int)(G * h), (int)(B * h)); addPx((int)p.x, (int)p.y + 1, (int)(R * h), (int)(G * h), (int)(B * h)); addPx((int)p.x - 1, (int)p.y, (int)(R * h), (int)(G * h), (int)(B * h)); addPx((int)p.x, (int)p.y - 1, (int)(R * h), (int)(G * h), (int)(B * h)); }
    }
  }
  // tsunami rings
  for (auto &w : wv) {
    if (!w.alive) continue;
    const float a = w.maxA * powf(w.age / w.life, 0.75f), k = 1 - w.age / w.life;
    for (int j = 0; j < 3; j++) if (a - j * 1.2f * DEG > 0) sphereRing(w.c, a - j * 1.2f * DEG, 0xB4F0FF, k * (1 - j * 0.3f), j == 0 ? 2 : 1);
  }
  // blasts: a flash and a shockwave
  for (auto &b : bl) {
    if (!b.alive) continue;
    const float k = b.age / b.life;
    const P2 p = project(b.space ? b.c : norm(b.c));
    if (b.size > 0 && p.vis && (b.space || p.z > 0)) glow(p.x, p.y, b.size * (0.4f + k), b.col, (1 - k) * (1 - k) * 2.2f);
    if (b.ring > 0) sphereRing(b.c, b.ring * sqrtf(k), b.col, (1 - k) * 1.4f, 2);
  }
  // meteors: a hot head and a fading trail
  for (auto &m : met) {
    if (!m.alive) continue;
    const float e = powf(m.t, 1.7f);
    const V3 h = m.a + (m.b - m.a) * e;
    const P2 ph = project(h);
    if (!ph.vis) continue;
    P2 prev = ph;
    for (int i = 1; i <= 8; i++) {
      const float t2 = m.t - i * 0.03f;
      if (t2 < 0) break;
      const P2 q = project(m.a + (m.b - m.a) * powf(t2, 1.7f));
      line(prev.x, prev.y, q.x, q.y, i < 3 ? 0xFFD080 : 0xFF7028, 1.8f * (1 - i / 9.0f), 1.8f * (1 - (i + 1) / 9.0f), 2);
      prev = q;
    }
    glow(ph.x, ph.y, 26, 0xFF7020, 0.7f);
    glow(ph.x, ph.y, 11, 0xFFF0C0, 2.0f);
    // the interceptor climbing to meet it
    if (m.icpt < 1 && m.t > m.icpt - 0.3f) {
      const float k = (m.t - (m.icpt - 0.3f)) / 0.3f;
      const V3 meet = m.a + (m.b - m.a) * powf(m.icpt, 1.7f);
      const V3 me = m.b * 1.01f + (meet - m.b * 1.01f) * k;
      const P2 a = project(m.b * 1.01f), b = project(me);
      if (b.vis) { line(a.x, a.y, b.x, b.y, 0x80E8FF, 0.3f, 1.2f); glow(b.x, b.y, 5, 0xB0F4FF, 1.4f); }
    }
  }
  // the cracker's beam from space
  if (beam.alive) {
    const P2 p = project(beam.c);
    if (p.z > 0) {
      const float w = 3 + 2 * sinf(T * 40);
      for (int j = -2; j <= 2; j++) line(p.x + j * w * 0.5f, -10, p.x + j * w * 0.3f, p.y, 0xFF5090, 0.5f, 1.3f - fabsf(j) * 0.3f, 2);
      glow(p.x, p.y, 30 + 10 * sinf(T * 30), 0xFFB0D0, 1.5f);
    }
  }
  // solar flare: the sun bursts from its side of the screen
  if (flareT < 2.2f) {
    const float k = 1 - flareT / 2.2f;
    const float Lx = sinf(V.sun), Ly = cosf(V.sun) * sinf(0.35f);
    const float l = sqrtf(Lx * Lx + Ly * Ly) + 1e-6f;
    const float sx = 240 + Lx / l * 250, sy = 240 - Ly / l * 250;
    glow(sx, sy, 330 * (0.5f + 0.5f * (1 - k)), 0xFFC860, k * k * 2.4f);
    for (int i = 0; i < 10; i++) { const float a = i * 0.628f + T; line(sx, sy, sx + cosf(a) * 400 * (1 - k * 0.5f), sy + sinf(a) * 400 * (1 - k * 0.5f), 0xFFE0A0, k, 0); }
  }
}

// the HUD around the rim: the disaster dial at the top, energy and ARK arcs below, people at the bottom
static void drawHud() {
  darkenRing(208, 241);
  // energy (lower left) and ARK (lower right) arcs
  arc(204, 252, 219, 231, 0x2A1A10, 0.9f);
  arc(204, 204 + 48 * energy / 100, 219, 231, energy >= WP[sel].cost || sel == CHARGE ? 0xFF9030 : 0xB05020, 0.95f);
  arc(108, 156, 219, 231, 0x10222A, 0.9f);
  const float a1 = 156 - 48 * clampf(ark, 0, 100) / 100;
  const uint32_t ac = ark > 75 ? ((int)(T * 4) & 1 ? 0xFFFFFF : 0xFF5050) : 0x5ADCFF;
  arc(a1, 156, 219, 231, ac, 0.95f);
  char s[48];
  snprintf(s, sizeof s, "%d", (int)energy);
  textL("ENERGY", 64, 300, 2, 0xFF9030); textL(s, 64, 320, 3, 0xFFD0A0);
  snprintf(s, sizeof s, "%d%%", (int)ark);
  textR("ARK", 416, 300, 2, 0x5ADCFF); textR(s, 416, 320, 3, ark > 75 ? 0xFF8080 : 0xD0F4FF);

  // people left, and DOOM
  popText(popNow, s, sizeof s);
  text(s, 240, 360, 4, 0xFFFFFF);
  text("ALIVE", 240, 394, 2, 0x9AA4B4);
  snprintf(s, sizeof s, "DOOM %d", doom());
  text(s, 240, 420, 2, 0xFF6040);

  // the dial
  for (int i = 0; i < NW; i++) {
    float d = i - selF;
    while (d > NW / 2.0f) d -= NW;
    while (d < -NW / 2.0f) d += NW;
    const float a = d * 27;
    if (fabsf(a) > 75) continue;
    float x, y;
    polar(a, 224, x, y);
    const bool on = i == sel;
    const bool can = i == CHARGE ? (chargeLv < 4 && doom() >= CHARGE_COST[chargeLv]) : unlocked[i] && energy >= WP[i].cost && cool[i] <= 0;
    float k = on ? 1.2f : 0.55f;
    if (!unlocked[i] && i != CHARGE) k *= 0.45f;
    else if (!can) k *= 0.6f;
    k *= 1 - fabsf(a) / 110;
    const float sc = on ? 9 + 2 * fireKick : 6.5f;
    const float br = on ? 16 + 2 * fireKick : 12;   // a dark badge, ringed in the disaster's colour
    for (int yy = (int)(y - br); yy <= (int)(y + br); yy++)
      for (int xx = (int)(x - br); xx <= (int)(x + br); xx++) {
        const float ex = xx + 0.5f - x, ey = yy + 0.5f - y, e2 = ex * ex + ey * ey;
        if (e2 <= br * br) setPx(xx, yy, 0x080406, 0.8f);
      }
    for (int j = 0; j < 40; j++) {
      const float a0 = j * PI / 20, a1 = (j + 1) * PI / 20;
      line(x + cosf(a0) * br, y + sinf(a0) * br, x + cosf(a1) * br, y + sinf(a1) * br, WP[i].col, k * (on ? 1.3f : 0.7f), k * (on ? 1.3f : 0.7f));
    }
    if (on) glow(x, y, 30, WP[i].col, 0.3f + 0.3f * fireKick);
    icon(i, x, y, sc, WP[i].col, k);
    if (!unlocked[i] && i != CHARGE) { glow(x, y + 6, 4, 0xFFFFFF, 0.5f); line(x - 4, y + 3, x + 4, y + 3, 0xC0C0C0, 0.8f, 0.8f); }
  }
  // the selected one, by name
  const Weapon &w = WP[sel];
  text(w.name, 240, 44, 3, w.col);
  if (sel == CHARGE) {
    if (chargeLv >= 4) snprintf(s, sizeof s, "MAXED  %.1f/S", regen);
    else snprintf(s, sizeof s, "+1.5/S FOR %d DOOM", CHARGE_COST[chargeLv]);
  } else if (!unlocked[sel]) snprintf(s, sizeof s, "UNLOCK: %d DOOM", w.unlock);
  else if (cool[sel] > 0) snprintf(s, sizeof s, "RELOADING");
  else snprintf(s, sizeof s, "%d ENERGY", w.cost);
  text(s, 240, 72, 2, lowFlash > 0 ? 0xFF4030 : 0xC8C0B0);

  // crosshair, and what's under it
  const bool ready = sel == CHARGE || (unlocked[sel] && energy >= w.cost && cool[sel] <= 0);
  const uint32_t cc = ready ? 0xFF4A3A : 0x8A8A8A;
  const float rr = 13 + 4 * fireKick, rot = T * 0.8f;
  for (int i = 0; i < 4; i++) {
    const float a = rot + i * PI / 2;
    line(240 + cosf(a) * (rr + 2), 240 + sinf(a) * (rr + 2), 240 + cosf(a) * (rr + 10), 240 + sinf(a) * (rr + 10), cc, 1.4f, 1.4f, 2);
  }
  for (int i = 0; i < 24; i++) {
    const float a0 = i * PI / 12, a1 = (i + 1) * PI / 12;
    if (i % 3 == 2) continue;
    line(240 + cosf(a0) * rr, 240 + sinf(a0) * rr, 240 + cosf(a1) * rr, 240 + sinf(a1) * rr, cc, 1.1f, 1.1f);
  }
  glow(240, 240, 3, cc, 1.5f);
  const int r = regionAt(crosshair());
  if (r) {
    const Region &g = RG[r];
    text(g.name, 240, 266, 2, 0xFFFFFF);
    if (g.pop0 > 0) {
      popText(regionPop(r), s, sizeof s);
      if (g.fallen) snprintf(s, sizeof s, "FALLEN");
      char t[24] = "";
      if (g.shield > 1 && !g.fallen) snprintf(t, sizeof t, "  SHIELD %d", (int)g.shield);
      const int w1 = globe::textWidth(s, 2), w2 = globe::textWidth(t, 2), x0 = 240 - (w1 + w2) / 2;
      textL(s, x0, 286, 2, g.fallen ? 0xFF5040 : 0xFFB060);
      if (t[0]) textL(t, x0 + w1, 286, 2, 0x70E0FF);
    }
  } else text("OCEAN", 240, 266, 2, 0x70A8D0);
  if (dot(crosshair(), arkSite()) > cosf(6 * DEG)) text((int)(T * 3) & 1 ? "ARK SITE" : "", 240, 306, 2, 0x80E8FF);
  // messages
  if (nToast) {
    const Toast &t = toasts[nToast - 1];
    const float a = t.age < 0.15f ? t.age / 0.15f : (t.age > 2.1f ? (2.6f - t.age) / 0.5f : 1);
    text(t.t, 240, 104, 2, t.col, a);
  }
}

static void timeText(float sec, char *out, size_t n) { snprintf(out, n, "%d:%02d", (int)sec / 60, (int)sec % 60); }

static void drawTitle() {
  darkenAll(1);
  const bool glitch = (hash((uint32_t)(T * 12)) & 15) == 0;
  const int gx = glitch ? (int)(hash((uint32_t)(T * 50)) % 9) - 4 : 0;
  text("DOOMSDAY", 240 + 3 + gx, 150, 6, 0xFF2020, 0.7f);
  text("DOOMSDAY", 240 - 3 - gx, 150, 6, 0x20E0FF, 0.35f);
  text("DOOMSDAY", 240, 150, 6, 0xFFF0E0);
  text(".EXE", 240, 200, 3, 0xFF6040);
  text("YOU ARE THE END OF THE WORLD.", 240, 244, 2, 0xC8C0B0);
  text("STOP THEIR ARK.", 240, 266, 2, 0xC8C0B0);
  if ((int)(T * 2) & 1) text("PRESS THE KNOB", 240, 312, 3, 0xFFB060);
  text("DRAG: AIM   TURN: PICK", 240, 360, 2, 0x8A96A8);
  text("PRESS: FIRE   HOLD: REPORT", 240, 382, 2, 0x8A96A8);
  if (bestS) { char s[32], t[16]; timeText(bestS, t, sizeof t); snprintf(s, sizeof s, "FASTEST END %s", t); text(s, 240, 414, 2, 0xFF6040); }
}

static void drawPause() {
  darkenAll(2);
  text("WORLD REPORT", 240, 58, 3, 0xFFB060);
  int y = 100;
  for (int r = 1; r < NR - 1; r++) {
    const Region &g = RG[r];
    const float p = regionPop(r), f = g.pop0 > 0 ? p / g.pop0 : 0;
    textL(g.name, 72, y, 2, g.fallen ? 0xFF5040 : 0xE0E0E0);
    for (int x = 0; x < 110; x++) for (int yy = 2; yy < 12; yy++) setPx(196 + x, y + yy, x < f * 110 ? (g.fallen ? 0x802020 : 0xFF8030) : 0x302820, 0.9f);
    char s[16];
    if (g.fallen) snprintf(s, sizeof s, "GONE");
    else popText(p, s, sizeof s);
    textL(s, 314, y, 2, 0xFFD0A0);
    if (g.shield > 1 && !g.fallen) { snprintf(s, sizeof s, "%d", (int)g.shield); textL(s, 386, y, 2, 0x70E0FF); }
    y += 24;
  }
  char s[64], t[16];
  timeText(elapsed, t, sizeof t);
  snprintf(s, sizeof s, "ARK %d%%   ASH WINTER %d%%", (int)ark, (int)(winter * 100));
  text(s, 240, 322, 2, 0x5ADCFF);
  snprintf(s, sizeof s, "TIME %s   DOOM %d", t, doom());
  text(s, 240, 346, 2, 0xFF8060);
  text("SHIELDS SHOOT METEORS DOWN", 240, 374, 2, 0x8A96A8);
  if ((int)(T * 2) & 1) text("PRESS TO GO ON", 240, 408, 2, 0xFFB060);
}

static void drawWon() {
  if (!globeOn) {
    if (fr[0].life <= 0 && endT < 2.6f) {      // first frame without the globe: the planet becomes pieces
      // (the pieces get their colours from the last frame with the globe, still in FB)
      for (int i = 0; i < NF; i++) {
        const float a = frand() * 2 * PI, rr = sqrtf(frand()) * 228;
        const float x = 240 + cosf(a) * rr, y = 240 + sinf(a) * rr;
        const float sp = 25 + 190 * frand() * (0.3f + rr / 228);
        fr[i] = {x, y, cosf(a) * sp + frand2() * 30, sinf(a) * sp + frand2() * 30, 1.0f + 0.4f * frand(), FB[(int)y * 480 + (int)x]};
      }
    }
    memset(FB, 0, 480 * 480 * 2);
    for (int i = 0; i < 90; i++) {   // stars where the planet was
      const uint32_t h = hash(i * 977u);
      const int x = h % 480, y = (h >> 9) % 480, b = 60 + (h >> 20) % 120;
      addPx(x, y, b, b, b);
    }
    const float t = endT - 2.4f;
    if (t < 0.7f) glow(240, 240, 260 * (0.4f + t), 0xFFF0E0, (0.7f - t) * 3.5f);
    const float rr = 40 + t * 150;
    for (int i = 0; i < 90; i++) {   // shockwave
      const float a0 = i * 2 * PI / 90, a1 = (i + 1) * 2 * PI / 90;
      line(240 + cosf(a0) * rr, 240 + sinf(a0) * rr, 240 + cosf(a1) * rr, 240 + sinf(a1) * rr, 0xFF8040, clampf(1.5f - t * 0.6f, 0, 1.5f), clampf(1.5f - t * 0.6f, 0, 1.5f), 2);
    }
    for (int i = 0; i < NF; i++) {
      const Frag &f = fr[i];
      if (f.life <= 0) continue;
      const int r = (f.col & 31) << 3, g = ((f.col >> 5) & 63) << 2, b = (f.col >> 11) << 3;
      const float k = clampf(f.life, 0, 1) * 1.3f, hot = clampf(1 - t * 0.35f, 0, 1);
      const int R = cl8((int)((r + 200 * hot) * k)), G = cl8((int)((g + 80 * hot) * k)), B = cl8((int)((b + 10 * hot) * k));
      const int s = 1 + (i % 3 == 0) + (i % 7 == 0);
      for (int dy = 0; dy <= s; dy++) for (int dx = 0; dx <= s; dx++) addPx((int)f.x + dx, (int)f.y + dy, R, G, B);
    }
  }
  if (endT > 3.6f) {
    char s[32], t[16];
    timeText(elapsed, t, sizeof t);
    text("EXTINCTION", 240, 160, 5, 0xFF3020, clampf((endT - 3.6f) * 2, 0, 1));
    text("THE WORLD ENDED IN", 240, 216, 2, 0xC8C0B0, clampf((endT - 4.0f) * 2, 0, 1));
    text(t, 240, 240, 4, 0xFFFFFF, clampf((endT - 4.0f) * 2, 0, 1));
    if (bestS == (uint32_t)elapsed) text("FASTEST YET", 240, 284, 2, 0xFFB060, clampf((endT - 4.4f) * 2, 0, 1));
    snprintf(s, sizeof s, "DISASTERS UNLOCKED %d", (int)(unlocked[VOLCANO] + unlocked[TSUNAMI] + unlocked[FLARE] + unlocked[CRACKER]));
    text(s, 240, 310, 2, 0x8A96A8, clampf((endT - 4.6f) * 2, 0, 1));
    if (endT > 5 && ((int)(T * 2) & 1)) text("PRESS TO PLAY AGAIN", 240, 360, 2, 0xFFB060);
  }
}

static void drawLost() {
  if (endT > 1.2f && endT < 4.5f) {   // the ARK climbs away on its flame
    const P2 p0 = project(arkSite());
    const float tt = endT - 1.2f;
    auto at = [&](float t, float &x, float &y) { t = t < 0 ? 0 : t; x = p0.x + 30 * t * t; y = p0.y - 25 * t - 90 * t * t; };
    float hx, hy, px, py;
    at(tt, hx, hy);
    if (tt < 0.4f) glow(p0.x, p0.y, 40, 0xFFE8C0, (0.4f - tt) * 5);   // ignition
    px = hx; py = hy;
    for (int k = 1; k <= 16; k++) {
      float x, y;
      at(tt - k * 0.045f, x, y);
      const float f = 1 - k / 17.0f;
      const float w = 3.5f * f;   // a thick, fading exhaust
      for (int o = -1; o <= 1; o++) line(px + o * w * 0.5f, py, x + o * w * 0.5f, y, k < 4 ? 0xFFFFFF : 0xFFA040, 2.2f * f, 2.2f * (f - 0.06f), 2);
      if (k % 3 == 0) glow(x, y, 4 + k * 1.2f, 0xFF9040, 0.5f * f);
      px = x; py = y;
    }
    float vx, vy;
    at(tt + 0.03f, vx, vy);
    vx -= hx; vy -= hy;
    const float vl = sqrtf(vx * vx + vy * vy) + 1e-6f;
    line(hx, hy, hx + vx / vl * 9, hy + vy / vl * 9, 0xFFFFFF, 2.5f, 2.5f, 2);   // the ship
    glow(hx, hy, 14, 0xFFE0A0, 2.4f);
    glow(hx, hy, 40, 0x80E8FF, 0.8f);
  }
  if (endT > 3.8f) {
    char s[40], p[16];
    popText(popNow, p, sizeof p);
    darkenRing(0, 200);
    text("THE ARK ESCAPED", 240, 170, 3, 0x80E8FF, clampf((endT - 3.8f) * 2, 0, 1));
    snprintf(s, sizeof s, "%s SURVIVED", p);
    text(s, 240, 210, 2, 0xFFFFFF, clampf((endT - 4.2f) * 2, 0, 1));
    text("HUMANITY LIVES ON", 240, 236, 2, 0xC8C0B0, clampf((endT - 4.4f) * 2, 0, 1));
    if (endT > 5 && ((int)(T * 2) & 1)) text("PRESS TO TRY AGAIN", 240, 300, 2, 0xFFB060);
  }
}

void overlay(uint16_t *fb) {
  FB = fb;
  cT_ = cosf(V.tilt); sT_ = sinf(V.tilt); cL_ = cosf(V.lon); sL_ = sinf(V.lon); R_ = V.radius;
  if (globeOn) drawWorldEffects();
  switch (state) {
    case TITLE: drawTitle(); break;
    case PLAY: drawHud(); break;
    case PAUSE: drawPause(); break;
    case WON: drawWon(); break;
    case LOST: drawLost(); break;
  }
}

void debugView(float lat, float lon, float sun) { V.tilt = lat * DEG; V.lon = lon * DEG; V.sun = sun * DEG; aiming = false; vLon = vTilt = 0; }
void debugAim(float lat, float lon) { aimTilt = lat * DEG; aimLon = lon * DEG; aiming = true; vLon = vTilt = 0; }
void debugFire(int weapon, float lat, float lon) {
  V.tilt = lat * DEG; V.lon = lon * DEG; aiming = false; vLon = vTilt = 0;
  for (int w = 0; w < NW; w++) { unlocked[w] = true; cool[w] = 0; }
  sel = weapon; selF = weapon; energy = 100;
  fire();
}
void debugState(int s2, float a, float e, int d) { if (s2 == PLAY && state == TITLE) reset(); state = s2; ark = a; energy = e; doomF = d + doomSpent; }

// ---------- a simple robot player, for the simulator ----------
float botSlow = 1;
void robot(Input &in, float dt) {
  static float wait = 0, aimT = 0;
  static int want = -1;
  static V3 goal;
  in = Input();
  if (state == TITLE || ((state == WON || state == LOST) && endT > 6)) { in.press = true; want = -1; return; }
  if (state != PLAY) return;
  wait -= dt;
  if (wait > 0) return;
  if (want < 0) {
    // spend DOOM first
    const int order[] = {VOLCANO, CHARGE, TSUNAMI, CHARGE, FLARE, CRACKER, CHARGE, CHARGE};
    for (int w : order) {
      if (w == CHARGE) { if (chargeLv < 4 && doom() >= CHARGE_COST[chargeLv]) { want = CHARGE; break; } }
      else if (!unlocked[w]) { if (doom() >= WP[w].unlock) want = w; break; }
    }
    if (want < 0) {
      bool volc = false;
      for (auto &v : vo) volc |= v.alive;
      if (unlocked[CRACKER] && energy >= 95) want = CRACKER;
      else if (unlocked[FLARE] && energy >= 55 && frand() < 0.5f) want = FLARE;
      else if (unlocked[VOLCANO] && energy >= 30 && !volc) want = VOLCANO;
      else if (unlocked[TSUNAMI] && energy >= 28 && frand() < 0.4f) want = TSUNAMI;
      else if (energy >= 22 && frand() < 0.25f) want = QUAKE;
      else if (energy >= 10) want = METEOR;
      else return;
    }
    // where: the most people left (unshielded), sampled
    float bestv = -1;
    int bi = 0;
    for (int k = 0; k < 900; k++) {
      const int i = hash(rnd()) % (FX_W * FX_H);
      const int r = fx[i] >> 24;
      if (!r || RG[r].pop0 <= 0) continue;
      const float v = wgt[i] * (255 - (fx[i] & 255)) * (1 - RG[r].shield / 140) * RG[r].m;
      if (v > bestv) { bestv = v; bi = i; }
    }
    goal = texV(bi % FX_W, bi / FX_W);
    if (want == CRACKER || (want == QUAKE && frand() < 0.3f) || (want == METEOR && RG[arkRegion].shield < 25 && frand() < 0.5f)) goal = arkSite();
    if (want == TSUNAMI) {   // the nearest sea
      bool found = false;
      for (int rad = 2; rad < 30 && !found; rad += 2)
        for (int k = 0; k < 16 && !found; k++) {
          const int u = (bi % FX_W + (int)(cosf(k * 0.39f) * rad) + FX_W) % FX_W, v = bi / FX_W + (int)(sinf(k * 0.39f) * rad);
          if (v < 0 || v >= FX_H) continue;
          if (!(fx[v * FX_W + u] >> 24)) { goal = texV(u, v); found = true; }
        }
      if (!found) want = METEOR;
    }
    float la, lo;
    toLL(goal, la, lo);
    aimLon = lo; aimTilt = clampf(la, -80 * DEG, 80 * DEG); aiming = true;
    aimT = 0;
  }
  aimT += dt;
  // turn the knob to it
  int d = ((want - sel) % NW + NW) % NW;
  if (d > NW / 2) d -= NW;
  if (d) { in.turn = d > 0 ? 1 : -1; return; }
  if (aiming && aimT < 1.5f) return;
  in.press = true;
  want = -1;
  wait = (0.35f + 0.3f * frand()) * botSlow;
}

}  // namespace game
