// fire_sim.h: the LED matrix's FIREPLACE (matrix3d fire.h) on the ESP32-C3 + a 16x16 WS2812B panel.
// The simulation is the matrix's own, line for line (fireStep, fireDraw, the woodpile, marshmallow, sparks),
// with the same helpers (matrix3d.ino / apps.h). Changed for the C3, which has no floating-point unit:
//  - noise2() works in fixed point (same hash, same smoothstep: the same flames), about 3x faster
//  - the heat -> brightness curve 1.1 (1 - e^-1.25T) comes from a table (heatLevel)
//  - at most 2 simulation steps per frame (fireDraw)
// cfg holds what the page sets (single core: the web handlers run in loop(), so no lock).
#pragma once
#include <Arduino.h>
#include <math.h>

#define W 16
#define H 16

struct Col { float r, g, b; };
Col outBuf[H][W];                                        // the picture, before gamma

struct FireCfg {
  uint8_t flame = 6, embers = 5, fcolor = 0, wind = 0, flicker = 5, glow = 4, fbright = 5, burn = 5;
  bool logs = true, keep = true;
  uint32_t logAdds = 0, pokes = 0, mmRev = 0;            // ADD LOG / POKE / ROAST-PULL OUT presses
  uint32_t blowUntil = 0, sleepAt = 0;                   // millis(): blown on until; goes out at (0 never)
  uint8_t blowStr = 75, sleepMin = 0;
  int8_t blowDir = 0;
};
FireCfg cfg;

// ---------- the matrix's small kit ----------
uint32_t rngState = 0x9E3779B9u;
static inline float clamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
static inline float frand() {
  rngState ^= rngState << 13; rngState ^= rngState >> 17; rngState ^= rngState << 5;
  return (rngState & 0xFFFFFF) * (1.0f / 16777215.0f);
}
static inline uint32_t hash32(uint32_t x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }
static inline Col col(float r, float g, float b) { Col c = { r, g, b }; return c; }
static inline Col cmul(Col a, float s) { return col(a.r * s, a.g * s, a.b * s); }
static inline Col cmix(Col a, Col b, float t) { return col(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t); }
static inline Col cadd(Col a, Col b) { return col(a.r + b.r, a.g + b.g, a.b + b.b); }
void setPx(int x, int y, Col c) { if (x >= 0 && x < W && y >= 0 && y < H) outBuf[y][x] = c; }
Col hsvc(float h, float s, float v) {
  h = (h - floorf(h)) * 6.f;
  int i = (int)h;
  float f = h - i, p = v * (1.f - s), q = v * (1.f - s * f), u = v * (1.f - s * (1.f - f));
  switch (i) {
    case 0: return col(v, u, p);
    case 1: return col(q, v, p);
    case 2: return col(p, v, u);
    case 3: return col(p, q, v);
    case 4: return col(u, p, v);
    default: return col(v, p, q);
  }
}
Col grad5(const float (*p)[3], float v) {
  v = clamp01(v) * 4.f;
  int i = (int)v;
  if (i > 3) i = 3;
  float f = v - i;
  return col(p[i][0] + (p[i + 1][0] - p[i][0]) * f, p[i][1] + (p[i + 1][1] - p[i][1]) * f, p[i][2] + (p[i + 1][2] - p[i][2]) * f);
}
// value noise 0..1, as the matrix's noise2() (hash32 corners, smoothstep), in 16.16 fixed point
static inline int32_t ifloor(float v) { int32_t i = (int32_t)v; return (v < (float)i) ? i - 1 : i; }
float noise2(float x, float y) {
  int32_t ix = ifloor(x), iy = ifloor(y);
  uint32_t fx = (uint32_t)((x - (float)ix) * 65535.f), fy = (uint32_t)((y - (float)iy) * 65535.f);
  // smoothstep u = f^2 (3 - 2f), 15 bits
  uint32_t ux = (uint32_t)(((uint64_t)((fx * fx) >> 16) * (196605u - 2u * fx)) >> 17);
  uint32_t uy = (uint32_t)(((uint64_t)((fy * fy) >> 16) * (196605u - 2u * fy)) >> 17);
#define HN(a, b) ((int32_t)(hash32((uint32_t)(a) * 374761393u + (uint32_t)(b) * 668265263u) & 0xFFFF))
  int32_t a = HN(ix, iy), b = HN(ix + 1, iy), c = HN(ix, iy + 1), d = HN(ix + 1, iy + 1);
#undef HN
  int32_t ab = a + (((b - a) * (int32_t)ux) >> 15), cd = c + (((d - c) * (int32_t)ux) >> 15);
  int32_t v = ab + (((cd - ab) * (int32_t)uy) >> 15);
  return v * (1.0f / 65535.f);
}
// heat (0..~1.6) -> how bright: 1.1 (1 - e^-1.25T), from a table
static float heatLut[257];
void heatLutInit() { for (int i = 0; i <= 256; i++) heatLut[i] = 1.1f * (1.f - expf(-1.25f * (i / 64.f))); }
static inline float heatLevel(float T) {
  if (T <= 0.f) return 0.f;
  float u = T * 64.f;
  if (u >= 256.f) return heatLut[256];
  int i = (int)u;
  return heatLut[i] + (heatLut[i + 1] - heatLut[i]) * (u - i);
}

// ============================================================================
//  From matrix3d fire.h
// ============================================================================
#define FIRE_COLS 6
const char *const FIRE_COL_NAMES[FIRE_COLS] = { "CLASSIC", "BLUE GAS", "GREEN", "MAGIC", "CRIMSON", "COPPER" };
// the woodpile
enum { WOOD_KINDLING, WOOD_LOG, WOOD_BIG, WOOD_CONE, WOOD_BIRCH, WOOD_DRIFT, WOOD_PAPER, WOOD_XMAS, WOOD_N };
struct WoodKind {
  float fuel, flare, catchS, sparks, fxS;               // fuel it gives; flare when it lands; seconds to catch; sparks; its effect lasts
  uint8_t len, thick;                                   // on the LEDs
  float r, g, b;                                        // its bark
};
const WoodKind WOOD[WOOD_N] = {
  { 0.15f, 0.55f, 1.f, 10.f, 0.f, 8, 1, 0.55f, 0.35f, 0.15f },     // KINDLING: catches at once, flares up, gone soon
  { 0.45f, 0.30f, 4.f, 5.f, 0.f, 10, 2, 0.45f, 0.22f, 0.08f },     // LOG
  { 0.80f, 0.12f, 20.f, 3.f, 0.f, 13, 2, 0.36f, 0.17f, 0.06f },    // BIG LOG: slow to catch, lasts long
  { 0.10f, 0.20f, 2.f, 6.f, 30.f, 3, 2, 0.45f, 0.25f, 0.1f },      // PINE CONE: pops and sparks for half a minute
  { 0.40f, 0.35f, 3.f, 5.f, 45.f, 10, 2, 0.85f, 0.85f, 0.8f },     // BIRCH: bright, lively flames
  { 0.30f, 0.25f, 4.f, 4.f, 60.f, 9, 2, 0.55f, 0.55f, 0.52f },     // DRIFTWOOD: the sea salt colours the flames
  { 0.05f, 1.00f, 0.3f, 12.f, 6.f, 6, 1, 0.85f, 0.85f, 0.8f },     // PAPER: one big whoosh
  { 0.20f, 0.45f, 1.5f, 14.f, 40.f, 8, 2, 0.1f, 0.45f, 0.15f },    // CHRISTMAS TREE: crackles, sparks in every colour
};
const uint8_t BURN_MIN[10] = { 8, 12, 16, 20, 25, 35, 45, 60, 90, 120 };   // BURN TIME 1-10: minutes a full load lasts

#define FH (H + 4)                                       // the flames' grid: the picture + 4 rows of burning bed under it
struct FireState {
  float heat[FH][W], heat2[FH][W];                       // how hot the gas is (0..~1.3): it rises, swirls and cools
  float bed[W], bedV[W], tongue[W];                      // how hard each part of the fire burns (it wanders); flames licking up
  float clock, light;                                    // the simulation's time; how much light the flames give now
  uint8_t settled;                                       // the logs settled at these fuel levels (bits): sparks fly
  int scroll;
  float acc, fuel, flare, pend, pendRate;               // pend: fuel of the wood that is still catching
  float ex[24], ey[24], evx[24], evy[24], elife[24], emax[24];
  uint8_t ehue[24];                                      // 0: the fire's colour, else a rainbow colour
  uint32_t logsSeen, pokesSeen, mmSeen;
  bool falling;                                          // a piece of wood falling in
  int8_t fk, topK;                                       // its kind; the kind on top of the fire (-1 none)
  float fy, fvy, topT, topMax;                           // where it falls; how long the one on top still burns
  float fxT[WOOD_N];                                     // the effects still going (seconds)
  uint8_t queue[8], qHead, qCount;                       // thrown on, waiting to fall in
  float lean, gust;                                      // wind
  float blow, blowDir, glowUp;                           // blowing on it now (0-1, smoothed); from where (-1..1); the embers' glow
  uint8_t mm;                                            // the marshmallow: 0 none, 1 roasting, 2 on fire
  float toast;
  bool dying, gone;                                      // the sleep timer ran out; it went out
  float outT;
  uint16_t woodTotal;
  uint8_t mmLast;
  uint16_t mmCount, mmPerfect;
  uint32_t litAt;
};
FireState fire;

const char *const LOGS[4] = {                            // rows 12-15: L log, b bark end, e glowing crack
  "................",
  "....bLLeLLLb....",
  ".bLLLeLLLLLeLLb.",
  ".bLeLLLLLLeLLLb.",
};
const float FIRE_PTS[FIRE_COLS][5][3] = {
  { { 0.45f, 0.02f, 0 }, { 0.95f, 0.22f, 0 }, { 1, 0.55f, 0.04f }, { 1, 0.85f, 0.3f }, { 1, 1, 0.75f } },      // classic
  { { 0, 0.02f, 0.3f }, { 0.05f, 0.2f, 0.9f }, { 0.2f, 0.6f, 1 }, { 0.7f, 0.9f, 1 }, { 1, 1, 1 } },            // blue gas
  { { 0, 0.25f, 0.02f }, { 0.1f, 0.7f, 0.05f }, { 0.5f, 1, 0.2f }, { 0.85f, 1, 0.6f }, { 1, 1, 1 } },          // green
  { { 0.25f, 0, 0.35f }, { 0.6f, 0.05f, 0.8f }, { 0.95f, 0.3f, 0.9f }, { 1, 0.7f, 1 }, { 1, 1, 1 } },          // magic
  { { 0.35f, 0, 0.05f }, { 0.85f, 0.02f, 0.12f }, { 1, 0.15f, 0.25f }, { 1, 0.55f, 0.55f }, { 1, 0.9f, 0.85f } }, // crimson
  { { 0, 0.2f, 0.18f }, { 0.02f, 0.6f, 0.5f }, { 0.15f, 0.9f, 0.75f }, { 0.6f, 1, 0.9f }, { 1, 1, 1 } },       // copper
};
Col fireCol(int c, float v) {
  c = (c < 0 || c >= FIRE_COLS) ? 0 : c;
  if (v <= 0.2f) return cmul(col(FIRE_PTS[c][0][0], FIRE_PTS[c][0][1], FIRE_PTS[c][0][2]), clamp01(v / 0.2f) * clamp01(v / 0.2f));
  return grad5(FIRE_PTS[c], (v - 0.2f) / 0.85f);
}
void fireStart() {
  memset(&fire, 0, sizeof(fire));                        // the memory was ART's or MUSIC's
  for (int x = 0; x < W; x++) fire.bed[x] = 0.7f + 0.4f * frand();
  fire.fuel = 1.f;
  fire.topK = -1;
  fire.litAt = millis();
  fire.logsSeen = cfg.logAdds;
  fire.pokesSeen = cfg.pokes;
  fire.mmSeen = cfg.mmRev;
}
void fireSpark(float x, float boost, uint8_t hue = 0) {
  for (int i = 0; i < 24; i++)
    if (fire.elife[i] <= 0.f) {
      fire.ex[i] = x;
      fire.ey[i] = 12.f + frand();
      fire.evx[i] = (frand() - 0.5f) * 2.f;
      fire.evy[i] = -(3.f + frand() * 4.f) * boost;
      fire.emax[i] = fire.elife[i] = 0.8f + frand() * 1.8f;
      fire.ehue[i] = hue;
      return;
    }
}
void fireQueue(uint8_t k) {
  if (k >= WOOD_N || fire.qCount >= 8) return;
  fire.queue[(fire.qHead + fire.qCount) & 7] = k;
  fire.qCount++;
}
// a piece of wood lands on the fire
void fireLand(uint8_t k) {
  const WoodKind &w = WOOD[k];
  fire.falling = false;
  fire.pend += w.fuel;
  fire.pendRate = fire.pend / w.catchS;
  fire.flare += w.flare;
  for (int i = 0; i < (int)w.sparks; i++) fireSpark(8.f + (frand() - 0.5f) * w.len, 1.f + w.flare, k == WOOD_XMAS ? (uint8_t)(1 + frand() * 254.f) : 0);
  if (w.fxS > fire.fxT[k]) fire.fxT[k] = w.fxS;
  fire.topK = (int8_t)k;
  fire.topMax = fire.topT = k == WOOD_PAPER ? 5.f : w.fuel * 60.f * BURN_MIN[(cfg.burn < 1 ? 5 : cfg.burn) - 1] * 0.5f;
  fire.woodTotal++;
}
// where the piece on top lies: its left end, length (it burns shorter), top row
void topSpan(int &x0, int &len, int &y) {
  uint8_t k = (uint8_t)fire.topK;
  float burnt = 1.f - clamp01(fire.topT / fire.topMax);
  len = (int)lroundf(WOOD[k].len * (1.f - 0.5f * burnt));
  if (len < 2) len = 2;
  x0 = 8 - len / 2;
  y = (cfg.logs ? 11 : 13) - (k == WOOD_BIG ? 1 : 0);
}
// how hard it's blown on now: 0 (a soft breath: only the embers glow up) .. 1 (as hard as it gets)
static inline float fireHard() { return fire.blow > 0.3f ? fminf(1.f, (fire.blow - 0.3f) / 0.5f) : 0.f; }
void fireStep(bool blowing) {
  float f1 = fminf(fire.fuel, 1.f);
  // BLOWING (the LOG-CUBE's microphones, or HOLD TO BLOW): a soft breath and the embers glow up; more, and the flames
  // flare up, rise taller, brighten, throw sparks and bend with it. Weak breaths count too (the curve lifts them).
  float want = blowing ? powf(cfg.blowStr / 100.f, 0.6f) : 0.f;
  static bool blew = false;
  if (blowing && !blew) {                                // a breath starts: whoosh
    fire.flare = fminf(1.f, fire.flare + 0.15f + 0.3f * want);
    for (int k = 0; k < 3 + (int)(6.f * want); k++) fireSpark(3.f + frand() * 10.f, 1.2f + want);
  }
  blew = blowing;
  fire.blow += (want - fire.blow) * (want > fire.blow ? 0.3f : 0.08f);
  if (blowing) fire.blowDir += (cfg.blowDir / 100.f - fire.blowDir) * 0.25f;
  fire.glowUp += (fminf(1.f, fire.blow * 2.5f) - fire.glowUp) * (fire.blow > fire.glowUp ? 0.25f : 0.03f);
  float hard = fireHard();
  float src = 0.3f + 0.8f * f1 + fire.flare + (fire.fuel > 1.f ? 0.2f * (fire.fuel - 1.f) : 0.f);
  src += 0.3f * fire.glowUp + 0.6f * hard;
  if (fire.fxT[WOOD_BIRCH] > 0.f) src += 0.15f;
  if (fire.dying) src *= fminf(1.f, 0.05f + fire.fuel * 3.f);
  src *= 1.f + (frand() - 0.5f) * (0.06f * cfg.flicker + 0.5f * hard);   // FLICKER: it dances (more in the draught)
  const float dt = 1.f / 30.f;
  fire.clock += dt;
  // the burning bed: every part of it wanders (a spot blazes up, another dies down), flames lick up now and then
  int a = cfg.logs ? 2 : 1, b = cfg.logs ? 13 : 14;
  for (int x = 0; x < W; x++) {
    fire.bedV[x] += ((frand() - 0.5f) * 9.f - fire.bedV[x] * 1.8f) * dt;
    fire.bed[x] += fire.bedV[x] * dt;
    if (fire.bed[x] < 0.2f) { fire.bed[x] = 0.2f; fire.bedV[x] = fabsf(fire.bedV[x]); }
    if (fire.bed[x] > 1.35f) { fire.bed[x] = 1.35f; fire.bedV[x] = -fabsf(fire.bedV[x]); }
    fire.tongue[x] *= 0.82f;
  }
  for (int n = 0; n < 2; n++)                            // a tongue of flame licks up from a spot
    if (frand() < (2.5f + 0.5f * cfg.flicker + 6.f * hard) * dt * (0.4f + 0.6f * f1)) {
      int c = a + 1 + (int)(frand() * (b - a - 1));
      float k = 0.5f + 0.5f * frand();
      fire.tongue[c] = fmaxf(fire.tongue[c], k);
      fire.tongue[c - 1] = fmaxf(fire.tongue[c - 1], k * 0.35f);
      fire.tongue[c + 1] = fmaxf(fire.tongue[c + 1], k * 0.35f);
    }
  float cap = 1.3f + 0.15f * hard, srcC = cap * tanhf(src / cap);   // more wood: a bigger fire, but not a white wall
  // WIND: the flames lean, in gusts
  float wind = cfg.wind / 10.f;
  fire.gust += (frand() < 0.01f * wind ? 1.f : 0.f) - fire.gust * 0.02f;
  fire.lean = wind * (0.45f * sinf(fire.scroll * 0.013f) + 0.35f * sinf(fire.scroll * 0.051f + 1.f)) + fire.gust * wind * 0.5f;
  fire.lean -= fire.blowDir * (0.2f * fire.glowUp + 0.8f * hard);   // blown at from the left (-): they bend to the right
  if (fire.lean > 0.95f) fire.lean = 0.95f;
  if (fire.lean < -0.95f) fire.lean = -0.95f;
  // the hot gas rises (hotter = faster) and swirls; sampled from where it came from (semi-Lagrangian)
  float rise = (0.8f + 0.06f * cfg.flame) * (1.f + 0.8f * hard), swirl = 1.6f + 0.28f * cfg.flicker + 5.f * hard, t = fire.clock;
  for (int y = 0; y < FH; y++)
    for (int x = 0; x < W; x++) {
      float T = fire.heat[y][x];
      float vy = (5.2f + 10.4f * T) * rise;              // rows a second, upwards
      float ux = ((noise2(x * 0.28f + 11.f, y * 0.33f - t * 1.9f) - 0.5f) * 2.f + (noise2(x * 0.8f + 3.f, y * 0.9f - t * 6.f) - 0.5f) * 1.4f) * swirl
                 + fire.lean * 6.f;
      float sx = x - ux * dt, sy = y + vy * dt;
      if (sx < 0.f) sx = 0.f;
      if (sx > W - 1.001f) sx = W - 1.001f;
      if (sy > FH - 1.001f) sy = FH - 1.001f;
      int ix = (int)sx, iy = (int)sy;
      float fx = sx - ix, fy = sy - iy;
      float v = (fire.heat[iy][ix] * (1 - fx) + fire.heat[iy][ix + 1] * fx) * (1 - fy) +
                (fire.heat[iy + 1][ix] * (1 - fx) + fire.heat[iy + 1][ix + 1] * fx) * fy;
      // it cools as it rises, in blobs that travel with it: that is what tears the flames into tongues
      float cn = noise2(x * 0.62f + 7.f, (y + t * 10.f) * 0.5f), cn2 = noise2(x * 1.3f + 1.f, (y + t * 13.f) * 1.1f);
      float tear = cn * cn * cn * (3.f + 0.3f * cfg.flicker) + cn2 * cn2 * 1.4f;
      float cool = (0.85f + 0.055f * (6 - cfg.flame)) * (1.15f - 0.15f * f1) * (1.f - 0.35f * hard) + tear * (1.f + 0.7f * hard);   // blown: taller, more torn
      v -= cool * dt;
      fire.heat2[y][x] = v > 0.f ? v : 0.f;
    }
  for (int y = 0; y < FH; y++)                           // a little sideways spread
    for (int x = 0; x < W; x++)
      fire.heat[y][x] = fire.heat2[y][x] * 0.94f + (fire.heat2[y][x > 0 ? x - 1 : x] + fire.heat2[y][x < W - 1 ? x + 1 : x]) * 0.03f;
  // fuel burning in the bed (and between the logs: rows 12-15 are behind them)
  for (int x = 0; x < W; x++) {
    float w = 1.f - fabsf(x - 7.5f) / 9.f;
    bool on = x >= a && x <= b;
    float bd = fire.bed[x] > 0.3f ? (fire.bed[x] - 0.3f) / 1.05f : 0.f;   // some spots blaze, some only glow
    float v = on ? srcC * 1.45f * bd * (0.5f + 0.5f * w) + fire.tongue[x] * srcC * 1.2f : srcC * 0.06f * frand();
    for (int y = cfg.logs ? 12 : 14; y < FH; y++) {
      float k = y >= 15 ? 1.f : y == 14 ? 0.9f : y == 13 ? 0.75f : 0.5f;
      float want = v * k * (0.8f + 0.4f * frand());
      if (want > fire.heat[y][x]) fire.heat[y][x] = want;
    }
  }
  if (fire.topK >= 0 && !fire.dying) {                   // the piece on top burns: flames rise from it
    int x0, len, y;
    topSpan(x0, len, y);
    float burnt = 1.f - clamp01(fire.topT / fire.topMax), hs = src * (0.4f + 0.45f * (1.f - burnt));
    for (int x = x0; x < x0 + len && x < W; x++)
      if (x >= 0 && y > 0) fire.heat[y - 1][x] = fmaxf(fire.heat[y - 1][x], hs * fire.bed[x] * (0.6f + 0.5f * frand()));
  }
  float lsum = 0;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) lsum += fire.heat[y][x];
  fire.light += (lsum / 60.f - fire.light) * 0.3f;       // how much the flames light up the room
  fire.scroll++;
  fire.flare *= 0.97f;
  float tr = fminf(fire.pend, fire.pendRate / 30.f);    // the new wood catches
  fire.fuel += tr;
  fire.pend -= tr;
  float burnMin = BURN_MIN[(cfg.burn < 1 ? 5 : cfg.burn > 10 ? 10 : cfg.burn) - 1];
  if (fire.dying) fire.fuel -= 1.f / (30.f * 120.f);    // the sleep timer: it goes out in a couple of minutes
  else if (cfg.keep) fire.fuel += (1.f - fire.fuel) * 0.002f;
  else fire.fuel -= 1.f / (30.f * 60.f * burnMin);
  if (fire.fuel > 1.6f) fire.fuel = 1.6f;
  float lo = fire.dying ? 0.f : 0.12f;
  if (fire.fuel < lo) fire.fuel = lo;
  static const float SETTLE[3] = { 0.9f, 0.6f, 0.35f };  // burning down, the logs settle: a shower of sparks
  for (int i = 0; i < 3; i++) {
    if (fire.fuel > SETTLE[i] + 0.1f) fire.settled &= (uint8_t)~(1 << i);
    else if (fire.fuel < SETTLE[i] && !(fire.settled & (1 << i))) {
      fire.settled |= (uint8_t)(1 << i);
      fire.flare += 0.25f;
      for (int k = 0; k < 10; k++) fireSpark(4.f + frand() * 8.f, 1.4f);
    }
  }
  float rate = (cfg.embers * 0.6f * (0.3f + fire.fuel) / 30.f * (1.f + 8.f * hard) + 0.25f * fire.glowUp) * (fire.dying ? fire.fuel : 1.f);
  if (frand() < rate) fireSpark(3.f + frand() * 10.f, 1.f + 1.2f * hard);
  if (fire.fxT[WOOD_CONE] > 0.f && frand() < 0.12f) fireSpark(6.f + frand() * 4.f, 1.5f);                  // pop!
  if (fire.fxT[WOOD_XMAS] > 0.f && frand() < 0.15f) fireSpark(4.f + frand() * 8.f, 1.3f, (uint8_t)(1 + frand() * 254.f));
}
// a piece of wood, x0 its left end
void woodDraw(uint8_t k, int x0, int y, float burnt, float glow, float t, int fc, int len = 0, int thick = 0) {
  WoodKind w = WOOD[k];
  if (len) w.len = (uint8_t)len;
  if (thick) w.thick = (uint8_t)thick;
  Col bark = col(w.r, w.g, w.b), coal = col(0.12f, 0.05f, 0.02f);
  bark = cmix(bark, coal, burnt * 0.8f);
  for (int r = 0; r < w.thick; r++)
    for (int i = 0; i < w.len; i++) {
      int x = x0 + i + (k == WOOD_KINDLING && r == 0 ? 1 : 0);
      Col c = bark;
      if (k == WOOD_BIRCH && (i * 7 + r * 3) % 5 == 0) c = cmix(col(0.08f, 0.08f, 0.08f), coal, burnt);   // black marks
      if (k == WOOD_CONE && ((i + r) & 1)) c = cmul(bark, 0.55f);                                        // scales
      if (k == WOOD_XMAS && (i * 5 + r * 3) % 7 == 0) c = (i & 1) ? col(0.8f, 0.05f, 0.05f) : col(0.9f, 0.7f, 0.1f);   // baubles
      if ((i == 0 || i == w.len - 1) && k != WOOD_CONE && k != WOOD_PAPER && k != WOOD_XMAS) c = cmix(c, col(0.6f, 0.4f, 0.2f), 0.4f);
      float g = glow * (0.5f + 0.5f * sinf(t * 3.f + x * 1.9f + r * 2.3f));            // it glows where it burns
      if (((i * 3 + r) % 4 == 1) || burnt > 0.6f) c = cmix(c, fireCol(fc, 0.75f), g * fmaxf(0.3f, burnt));
      setPx(x, y + r, c);
    }
}
// the end of a marshmallow: 0 RAW 1 WARM 2 GOLDEN 3 TOASTY 4 DARK 5 BURNT
uint8_t mmResult() {
  if (fire.mm == 2) return 5;
  return fire.toast < 0.2f ? 0 : fire.toast < 0.4f ? 1 : fire.toast < 0.65f ? 2 : fire.toast < 0.9f ? 3 : 4;
}
void fireDraw(float t, float dt, uint32_t now) {
  if (cfg.logAdds != fire.logsSeen) { fire.logsSeen = cfg.logAdds; fireQueue(WOOD_LOG); }   // ADD A LOG (apps page)
  if (cfg.pokes != fire.pokesSeen) {                     // POKE: a burst of sparks
    fire.pokesSeen = cfg.pokes;
    fire.flare += 0.25f;
    for (int i = 0; i < 12; i++) fireSpark(4.f + frand() * 8.f, 1.6f);
  }
  if (cfg.mmRev != fire.mmSeen) {                        // ROAST A MARSHMALLOW / PULL IT OUT
    fire.mmSeen = cfg.mmRev;
    if (fire.mm) {
      fire.mmLast = mmResult();
      fire.mmCount++;
      if (fire.mmLast == 2) fire.mmPerfect++;
      fire.mm = 0;
    } else { fire.mm = 1; fire.toast = 0.f; }
  }
  bool blowing = (int32_t)(cfg.blowUntil - now) > 0;
  fire.dying = cfg.sleepAt && (int32_t)(now - cfg.sleepAt) >= 0;
  if (!fire.falling && fire.qCount) {                    // the next piece falls in
    fire.fk = (int8_t)fire.queue[fire.qHead];
    fire.qHead = (fire.qHead + 1) & 7;
    fire.qCount--;
    fire.falling = true;
    fire.fy = -2.f;
    fire.fvy = 0.f;
  }
  if (fire.falling) {
    fire.fvy += 40.f * dt;
    fire.fy += fire.fvy * dt;
    if (fire.fy >= (cfg.logs ? 11.f : 13.f)) fireLand((uint8_t)fire.fk);
  }
  for (int k = 0; k < WOOD_N; k++) if (fire.fxT[k] > 0.f) fire.fxT[k] -= dt;
  if (fire.topK >= 0 && (fire.topT -= dt) <= 0.f) fire.topK = -1;
  fire.acc += dt;
  if (fire.acc > 0.3f) fire.acc = 0.3f;
  // the C3 has no FPU: at most 2 steps a frame, so a slow frame never snowballs (it runs a little slower instead)
  for (int n = 0; n < 2 && fire.acc >= 1.f / 30.f; n++) { fire.acc -= 1.f / 30.f; fireStep(blowing); }
  if (fire.acc >= 1.f / 30.f) fire.acc = 0.f;
  int fc = cfg.fcolor;
  float drift = fire.fxT[WOOD_DRIFT] > 0.f ? fminf(1.f, fire.fxT[WOOD_DRIFT] / 10.f) : 0.f;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      float v = heatLevel(fire.heat[y][x]);              // 1.1 (1 - e^-1.25T): hotter and hotter towards white, never a white wall
      Col c = fireCol(fc, fire.fxT[WOOD_BIRCH] > 0.f ? v * 1.12f : v);
      if (fc == 0 && y >= 10 && y <= 13 && v > 0.55f)    // the flames' blue roots, right at the wood
        c = cmix(c, col(0.25f, 0.4f, 1.f), clamp01((v - 0.55f) * 0.6f) * (y >= 12 ? 0.5f : 0.25f));
      if (drift > 0.f && v > 0.25f) {                    // DRIFTWOOD: blue, green and purple tongues
        int alt = ((int)(t * 0.7f + x * 0.15f) % 3 == 0) ? 1 : ((int)(t * 0.7f + x * 0.15f) % 3 == 1) ? 5 : 3;
        c = cmix(c, fireCol(alt, v), drift * 0.55f * clamp01((0.9f - v) * 2.f));
      }
      outBuf[y][x] = c;
    }
  float f1 = fminf(fire.fuel, 1.f);
  if (cfg.glow) {                                        // GLOW: the hearth lit by the flames (it flickers with them)
    float g = cfg.glow / 10.f * (0.1f + 0.9f * fminf(1.3f, fire.light));
    for (int y = 0; y < H; y++) {
      float k = (y / 15.f) * (y / 15.f) * g * 0.16f;
      Col c = fireCol(fc, 0.45f);
      for (int x = 0; x < W; x++) outBuf[y][x] = cadd(outBuf[y][x], cmul(c, k * (1.f - fabsf(x - 7.5f) / 12.f)));
    }
  }
  for (int i = 0; i < 24; i++) {                         // embers
    if (fire.elife[i] <= 0.f) continue;
    fire.elife[i] -= dt;
    // a spark rides the hot air up (more where it's hot), swirls with it, and cools from white-yellow to red
    int hx = (int)fire.ex[i], hy = (int)fire.ey[i];
    float up = (hx >= 0 && hx < W && hy >= 0 && hy < FH) ? fire.heat[hy][hx] : 0.f;
    fire.evy[i] -= (1.2f + 6.f * up) * dt;
    fire.evy[i] *= 1.f - 0.6f * dt;
    fire.evx[i] += ((noise2(fire.ex[i] * 0.4f + 5.f, fire.ey[i] * 0.4f - fire.clock * 2.f) - 0.5f) * 14.f + fire.lean * 5.f) * dt;
    fire.evx[i] *= 1.f - 1.2f * dt;
    fire.ex[i] += fire.evx[i] * dt;
    fire.ey[i] += fire.evy[i] * dt;
    int ix = (int)lroundf(fire.ex[i]), iy = (int)lroundf(fire.ey[i]);
    if (iy < 0) { fire.elife[i] = 0.f; continue; }
    float k = clamp01(fire.elife[i] / fire.emax[i]);
    k *= 0.75f + 0.25f * sinf(fire.clock * 23.f + i * 2.7f);   // they twinkle
    Col c = fire.ehue[i] ? hsvc(fire.ehue[i] / 255.f, 0.9f, 1.f) : fireCol(fc, 0.45f + 0.6f * k);
    if (ix >= 0 && ix < W && iy < H) outBuf[iy][ix] = cadd(outBuf[iy][ix], cmul(c, k));
  }
  float glow = clamp01(f1 * 0.8f + fire.flare + 1.2f * fire.glowUp);   // blown on: the embers glow up
  if (cfg.logs) {
    float charred = clamp01(1.f - fire.fuel * 2.5f);     // burnt down: the logs go dark and glow
    for (int r = 0; r < 4; r++)
      for (int x = 0; x < W; x++) {
        char ch = LOGS[r][x];
        if (ch == '.') continue;
        Col c = ch == 'b' ? col(0.55f, 0.3f, 0.12f) : col(0.33f, 0.14f, 0.05f);
        c = cmix(c, col(0.1f, 0.04f, 0.02f), charred * 0.7f);
        if (ch == 'e' || (charred > 0.5f && ((x + r) % 3 == 0)) || (fire.glowUp > 0.3f && ((x * 7 + r * 3) % 5 == 0)))
          c = cmix(c, fireCol(fc, 0.75f + 0.25f * fire.glowUp), fmaxf(glow, charred * 0.6f) * (0.55f + 0.45f * sinf(t * 3.f + x * 1.7f + r)));
        outBuf[12 + r][x] = c;
      }
  } else if (cfg.glow || fire.glowUp > 0.05f)            // no logs: a bed of coals
    for (int x = 1; x < W - 1; x++)
      outBuf[15][x] = cadd(outBuf[15][x], cmul(fireCol(fc, 0.6f + 0.3f * fire.glowUp), (0.25f + 0.2f * sinf(t * 2.f + x * 2.1f)) * (cfg.glow / 10.f + fire.glowUp)));
  if (fire.topK >= 0) {                                  // the last piece, burning on top: it chars and gets shorter
    uint8_t k = (uint8_t)fire.topK;
    float burnt = 1.f - clamp01(fire.topT / fire.topMax);
    int x0, len, y;
    topSpan(x0, len, y);
    woodDraw(k, x0, y, burnt, fmaxf(glow, 0.5f), t, fc, len, k == WOOD_BIG ? 2 : 1);
  }
  if (fire.falling) {
    uint8_t k = (uint8_t)fire.fk;
    woodDraw(k, 8 - WOOD[k].len / 2, (int)floorf(fire.fy), 0.f, 0.f, t, fc);
  }
  if (fire.mm) {                                         // the marshmallow on its stick
    float h = 0;                                         // the heat it gets: the flames round it and the glow from below
    for (int y = 5; y <= 10; y++) for (int x = 6; x <= 9; x++) h += fire.heat[y][x];
    h /= 24.f;
    fire.toast += dt * (0.004f + h * 0.11f);
    if (fire.mm == 1 && fire.toast > 1.f) { fire.mm = 2; for (int i = 0; i < 6; i++) fireSpark(7.5f, 0.6f); }
    if (fire.mm == 2) fire.toast += dt * 0.05f;
    for (int x = 9; x < W; x++) setPx(x, 6 - (x > 12), col(0.35f, 0.2f, 0.08f));
    static const float MMC[5][3] = { { 0.95f, 0.95f, 0.85f }, { 1.f, 0.85f, 0.5f }, { 1.f, 0.6f, 0.2f }, { 0.5f, 0.24f, 0.07f }, { 0.07f, 0.035f, 0.02f } };
    float u = fminf(fire.toast, 1.2f) / 1.2f * 4.f;
    int i0 = (int)u;
    if (i0 > 3) i0 = 3;
    Col m = cmix(col(MMC[i0][0], MMC[i0][1], MMC[i0][2]), col(MMC[i0 + 1][0], MMC[i0 + 1][1], MMC[i0 + 1][2]), u - i0);
    setPx(7, 5, m); setPx(8, 5, m); setPx(7, 6, m); setPx(8, 6, m);
    if (fire.mm == 2) {                                  // it's on fire!
      float fl = 0.6f + 0.4f * sinf(t * 17.f);
      setPx(7, 4, fireCol(fc, fl)); setPx(8, 4, fireCol(fc, 0.5f + 0.5f * sinf(t * 13.f + 1.f)));
      setPx(7 + ((int)(t * 9.f) & 1), 3, fireCol(fc, 0.45f));
    }
  }
  if (fire.dying && fire.fuel <= 0.02f) fire.outT += dt; else fire.outT = 0.f;
  if (fire.outT > 45.f) fire.gone = true;                // out: back to Home Front (appsUpdate)
  float br = (0.2f + 0.16f * (cfg.fbright < 1 ? 5 : cfg.fbright)) * (1.f + 0.15f * fire.glowUp + 0.2f * fireHard());   // blown on: brighter
  if (br != 1.f)
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) outBuf[y][x] = cmul(outBuf[y][x], br);
}
