// fire.h: NOTIFY MATRIX's FIRE (between notifications, or on its own), with a BURN TIMER.
// The simulation is the campfire's (esp32/C3Fire/fire_sim.h, itself the LED matrix's FIREPLACE): hot gas that rises,
// swirls and cools in torn tongues over a wandering bed of embers, sparks riding the hot air, the woodpile, the types.
// Added here: the burn timer drives it (lighting up, full flames, burning down as the time runs out, the last flames
// dying, only glowing coals, the coals fading, then all black), a candle that burns down (and smokes when it goes out),
// three candles, smoke, crackle, and settings that the board saves (FireSet). No Arduino in here (sim/sim.cpp draws it).
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

namespace fs {

constexpr int W = 16, H = 16;
constexpr int FH = H + 4;                                // the flames' grid: the picture + 4 rows of burning bed under it

struct Col { float r, g, b; };
Col outBuf[H][W];                                        // the picture, before gamma

struct FireCfg {
  uint8_t flame = 6, embers = 5, fcolor = 0, wind = 0, flicker = 5, glow = 4, fbright = 5, burn = 5;
  bool logs = true, keep = true;
  uint32_t logAdds = 0, pokes = 0, mmRev = 0;            // ADD LOG / POKE / ROAST-PULL OUT presses
  uint32_t blowUntil = 0, sleepAt = 0;                   // millis(): blown on until; goes out at (0 never)
  uint8_t blowStr = 75, sleepMin = 0;
  int8_t blowDir = 0;
  uint8_t scene = 0;                                     // CAMPFIRE TYPE (SC_...)
  uint32_t puffs = 0;                                    // a new breath started (the phone's microphone): a whoosh each
  uint8_t blowHiss = 50;                                 // the breath's pitch 0-100: rumbly (taller flames) .. hissy (dancing, sparks)
  bool sigOn = false;                                    // board 2 is there (C3Sig): the fire burns with its signal
  float sig = 1.f;                                       // that signal, 0 (far: embers) .. 1 (close: roaring)
};
FireCfg cfg;

// what the board saves ("fire") and the page sets; copied into cfg each frame (applySet)
struct FireSet {
  uint8_t ver;
  uint8_t scene;        // SC_*: the fire type
  uint8_t fcolor;       // FIRE_COL_NAMES
  uint8_t flame;        // 1-10 flame height
  uint8_t embers;       // 0-10 sparks
  uint8_t flicker;      // 1-10 how much it dances
  uint8_t wind;         // 0-10 draught: the flames lean in gusts
  uint8_t glow;         // 0-10 the firelight on the hearth
  uint8_t fbright;      // 1-10 the fire's brightness
  uint8_t logs;         // 1: the logs / the scene's wood
  uint16_t burnMin;     // 0 endless, else minutes the fire burns (the burn timer)
  uint8_t curve;        // how it burns down: 0 STEADY (full until near the end), 1 EVEN, 2 LIKE A REAL FIRE
  uint8_t coalPct;      // 5-50: the last part of the time, only coals
  uint8_t autoLight;    // 1: lights itself when the board starts
  uint8_t notes;        // 1: notifications show over the fire (0: only on the OLED)
  uint8_t crackle;      // 0-10 pops and spark bursts
  uint8_t smoke;        // 0-10 smoke when the flames are low and when it goes out
  // FED BY NOTIFICATIONS (added in 1.2: an older saved block is shorter, these keep their defaults)
  uint8_t feed;         // 1: a notification lights the fire, or throws wood on and adds time
  uint8_t feedFirst;    // 1-240 minutes the first one lights it for
  uint8_t feedAdd;      // 1-120 minutes each further one adds
  uint16_t feedMax;     // 5-720 minutes left at most (more notifications only throw wood on)
  uint8_t feedWood;     // what each throws on: 0 by its kind, 1-8 one kind of wood (WOOD_ + 1), 9 nothing
  uint8_t remain;       // the time is up but new notifications still wait on the phone: 0 black, 1 glowing embers, 2 a small fire
  uint8_t smallSize;    // 1-10 that small fire
  uint8_t grow;         // 1: it grows a little with each waiting notification
  // THE iPHONE (added in 1.3)
  uint8_t btLight;      // 1: it lights when the iPhone connects over Bluetooth
  uint8_t btOut;        // 1: it goes out when the connection breaks
  uint16_t btOutSec;    // 5-600: in that many seconds (the flames die, the coals fade to black)
  // WEAK START (added in 1.4): lit from cold by the first notification, it struggles before it takes hold
  uint8_t weakStart;    // 1: smoulders, smokes, small flames that nearly die and come back, then it grows
  uint8_t weakSec;      // 10-180 seconds until it burns at full
};
#define FS_VER 1
const FireSet FS_DEFAULT = { FS_VER, 0, 0, 6, 5, 5, 2, 4, 6, 1, 30, 2, 15, 1, 1, 4, 3, 0, 10, 5, 120, 0, 1, 4, 1, 0, 0, 20, 1, 40 };
FireSet set = FS_DEFAULT;
void applySet() {
  cfg.scene = set.scene < 11 ? set.scene : 0; cfg.fcolor = set.fcolor < 14 ? set.fcolor : 0;
  cfg.flame = set.flame; cfg.embers = set.embers; cfg.flicker = set.flicker; cfg.wind = set.wind;
  cfg.glow = set.glow; cfg.fbright = set.fbright; cfg.logs = set.logs != 0;
  cfg.keep = true; cfg.burn = 5; cfg.sleepAt = 0;
}
static inline void splatF(float x, float y, Col c);

// ---------- the matrix's small kit ----------
uint32_t rngState = 0x9E3779B9u;
static inline float clamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
static inline float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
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
#define FIRE_COLS 14
const char *const FIRE_COL_NAMES[FIRE_COLS] = { "CLASSIC", "BLUE GAS", "GREEN", "MAGIC", "CRIMSON", "COPPER",
  "GOLD", "WHITE HOT", "LAVA", "ICE", "TOXIC", "PLASMA", "SPIRIT", "RAINBOW" };
#define FC_RAINBOW 13
float rbHue = 0.f;                                       // RAINBOW: where the colours are now (moves with time)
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

// CAMPFIRE TYPES: what burns, and how the fire sits on it (drawn in drawScene)
enum { SC_CAMP, SC_TEEPEE, SC_CABIN, SC_STONES, SC_BOWL, SC_HEARTH, SC_BONFIRE, SC_CANDLE, SC_CANDLES, SC_TORCH, SC_GAS, SC_N };
const char *const SCENE_NAMES[SC_N] = { "CAMPFIRE", "TEEPEE", "LOG CABIN", "STONE RING", "FIRE BOWL", "FIREPLACE", "BONFIRE",
  "CANDLE", "3 CANDLES", "TORCH", "GAS STOVE" };
struct SceneDef {
  int8_t a, b, bedTop, mask, landY;   // the bed: columns a..b, fed from row bedTop down; rows from mask on are behind the scene (-1 none); wood lands on
  float cx, width, power, rise, calm, sparks;   // centre; how fast the bed fades to the sides; strength; height; 1 = as wild as the matrix; sparks
  bool wood;                          // pieces of wood fall onto it (else wood only feeds the flame)
};
const SceneDef SCENES[SC_N] = {
  //  a   b  bed mask land    cx  width  power  rise   calm  sparks wood
  {  2, 13, 12, -1, 11, 7.5f,  9.f, 1.0f,  1.0f,  1.0f,  1.0f, true },    // CAMPFIRE: the matrix's (LOGS off: 1..14 from row 14)
  {  4, 11, 11, -1, 10, 7.5f,  5.f, 1.05f, 1.12f, 1.0f,  1.0f, true },    // TEEPEE: sticks leaning together, a tall flame in the middle
  {  4, 11, 10, -1,  8, 7.5f,  7.f, 1.1f,  1.05f, 1.0f,  1.0f, true },    // LOG CABIN: a square crib of logs, fire inside and above
  {  3, 12, 13, -1, 12, 7.5f,  7.f, 0.95f, 0.95f, 1.0f,  0.9f, true },    // STONE RING: a pit of stones, low and wide
  {  3, 12, 10, 11,  9, 7.5f,  8.f, 1.0f,  1.0f,  0.9f,  1.0f, true },    // FIRE BOWL: an iron brazier on legs
  {  3, 12, 12, -1, 11, 7.5f,  8.f, 1.0f,  1.0f,  0.9f,  0.8f, true },    // HEARTH: logs in a brick fireplace
  {  0, 15, 11, -1, 10, 7.5f, 13.f, 1.12f, 1.2f,  1.1f,  2.2f, true },    // BONFIRE: a big pile, tall flames, showers of sparks
  {  7,  8,  9, 10,  9, 7.5f,  1.f, 1.0f,  1.3f,  0.3f,  0.f,  false },   // CANDLE: one calm flame on a wick
  {  3, 12,  9, 10,  9, 7.5f, 20.f, 0.95f, 1.2f,  0.3f,  0.f,  false },   // 3 CANDLES: thin ones, each its own height
  {  6,  9,  8,  9,  8, 7.5f,  2.5f,1.25f, 1.3f,  0.8f,  0.6f, false },   // TORCH: a burning head on a stick
  {  2, 13, 12, 13, 12, 7.5f, 20.f, 1.0f,  0.85f, 0.3f,  0.f,  false },   // GAS STOVE: a row of steady jets (blue)
};
SceneDef SC = SCENES[0];                                 // this frame's (sceneNow)
float waxGone = 0.f;                                     // a candle burning down: 0 new .. 1 burnt down (the burn timer)
// 3 CANDLES: the wicks (columns), the tops of the new candles (rows)
const int8_t CDL_X[3] = { 3, 7, 11 }, CDL_TOP[3] = { 9, 7, 10 };
static inline int candleOf(int x) { for (int k = 0; k < 3; k++) if (x == CDL_X[k] || x == CDL_X[k] + 1) return k; return -1; }
static inline int candleTop(int k) { return CDL_TOP[k] + (int)lroundf(waxGone * (13 - CDL_TOP[k] - 1)); }
// the bed's top row in column x (where the flame starts), and the row from which the scene hides the flames
static inline int bedTopAt(int x) {
  if (cfg.scene == SC_CANDLES) { int k = candleOf(x); return k >= 0 ? candleTop(k) : FH; }
  return SC.bedTop;
}
static inline int maskAt(int x) {
  if (cfg.scene == SC_CANDLES) {
    int k = candleOf(x);
    if (k >= 0) return candleTop(k) + 1;
    int lo = 15;
    for (int j = 0; j < 3; j++) if (abs(x - CDL_X[j]) <= 2 && candleTop(j) + 1 < lo) lo = candleTop(j) + 1;
    return lo;
  }
  return SC.mask;
}
void sceneNow() {
  SC = SCENES[cfg.scene < SC_N ? cfg.scene : 0];
  if (cfg.scene == SC_CAMP && !cfg.logs) { SC.a = 1; SC.b = 14; SC.bedTop = 14; SC.landY = 13; }
  if (cfg.scene == SC_CANDLE) { int s = (int)lroundf(waxGone * 4.f); SC.bedTop += s; SC.mask += s; SC.landY += s; }
}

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
  float hiss;                                            // the breath's pitch now (0 rumbly .. 1 hissy, smoothed)
  float sigK;                                            // the signal's hold on the fire now (1 = none, smoothed)
  uint32_t puffsSeen;
  uint8_t mm;                                            // the marshmallow: 0 none, 1 roasting, 2 on fire
  float toast;
  bool dying, gone;                                      // the sleep timer ran out; it went out
  float outT;
  uint16_t woodTotal;
  uint8_t mmLast;
  uint16_t mmCount, mmPerfect;
  uint32_t litAt;
  // the burn timer's hold on it (burnUpdate): the fuel it wants, how much flame, the coals' glow, all fading out
  bool timed;
  float fuelWant, flameK, coalGlow, dim;
  float sx[10], sy[10], svx[10], slife[10];             // smoke puffs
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
  { { 0.4f, 0.15f, 0 }, { 0.9f, 0.5f, 0.02f }, { 1, 0.8f, 0.15f }, { 1, 0.95f, 0.5f }, { 1, 1, 0.85f } },     // gold
  { { 0.35f, 0.05f, 0 }, { 0.9f, 0.4f, 0.1f }, { 1, 0.8f, 0.55f }, { 1, 0.95f, 0.85f }, { 1, 1, 1 } },        // white hot
  { { 0.3f, 0, 0 }, { 0.75f, 0.05f, 0 }, { 1, 0.25f, 0 }, { 1, 0.5f, 0.05f }, { 1, 0.75f, 0.3f } },            // lava
  { { 0, 0.05f, 0.15f }, { 0.3f, 0.5f, 0.9f }, { 0.6f, 0.85f, 1 }, { 0.85f, 0.95f, 1 }, { 1, 1, 1 } },         // ice
  { { 0.1f, 0.2f, 0 }, { 0.45f, 0.75f, 0 }, { 0.75f, 1, 0.05f }, { 0.9f, 1, 0.5f }, { 1, 1, 0.9f } },          // toxic
  { { 0.15f, 0, 0.35f }, { 0.55f, 0.1f, 1 }, { 0.85f, 0.3f, 1 }, { 1, 0.6f, 1 }, { 1, 0.95f, 1 } },            // plasma
  { { 0, 0.05f, 0.08f }, { 0.05f, 0.35f, 0.45f }, { 0.3f, 0.8f, 0.9f }, { 0.7f, 1, 1 }, { 1, 1, 1 } },         // spirit
  { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } },                                       // rainbow (fireCol)
};
Col fireCol(int c, float v) {
  c = (c < 0 || c >= FIRE_COLS) ? 0 : c;
  if (c == FC_RAINBOW) {                                 // the colours run through the flames (hotter = further along), white at the tips
    Col k = hsvc(rbHue + (1.f - clamp01(v)) * 0.5f, 1.f - 0.7f * clamp01((v - 0.7f) / 0.4f), 1.f);
    return cmul(k, v <= 0.2f ? 0.45f * (v / 0.2f) * (v / 0.2f) : 0.45f + 0.55f * clamp01((v - 0.2f) / 0.7f));
  }
  if (v <= 0.2f) return cmul(col(FIRE_PTS[c][0][0], FIRE_PTS[c][0][1], FIRE_PTS[c][0][2]), clamp01(v / 0.2f) * clamp01(v / 0.2f));
  return grad5(FIRE_PTS[c], (v - 0.2f) / 0.85f);
}
void fireStart() {
  memset(&fire, 0, sizeof(fire));                        // the memory was ART's or MUSIC's
  for (int x = 0; x < W; x++) fire.bed[x] = 0.7f + 0.4f * frand();
  fire.fuel = 1.f;
  fire.topK = -1;
  fire.logsSeen = cfg.logAdds;
  fire.pokesSeen = cfg.pokes;
  fire.mmSeen = cfg.mmRev;
  fire.puffsSeen = cfg.puffs;
  fire.hiss = 0.5f;
  fire.sigK = 1.f;
  fire.flameK = 1.f;
  fire.dim = 1.f;
  fire.fuelWant = 1.f;
}
void fireSpark(float x, float boost, uint8_t hue = 0) {
  if (SC.sparks <= 0.f) return;                          // a candle, a gas flame: no sparks
  if (cfg.scene != SC_CAMP) x = SC.cx + (x - 7.5f) * ((SC.b - SC.a + 1) / 12.f);   // the matrix's spots, on this bed
  for (int i = 0; i < 24; i++)
    if (fire.elife[i] <= 0.f) {
      fire.ex[i] = x;
      fire.ey[i] = (cfg.scene == SC_CAMP ? 12.f : SC.bedTop - 0.5f) + frand();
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
  float weakK = fminf(1.f, fire.flameK * 1.5f + 0.15f);   // on a weak fire (just lit): fewer sparks, a smaller flare
  fire.flare += w.flare * weakK;
  for (int i = 0; i < (int)(w.sparks * weakK); i++) fireSpark(8.f + (frand() - 0.5f) * w.len, 1.f + w.flare, k == WOOD_XMAS ? (uint8_t)(1 + frand() * 254.f) : 0);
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
  if (len > SC.b - SC.a + 3) len = SC.b - SC.a + 3;
  x0 = (int)(SC.cx + 0.5f) - len / 2;
  y = SC.landY - (k == WOOD_BIG ? 1 : 0);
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
  fire.hiss += (cfg.blowHiss / 100.f - fire.hiss) * 0.2f;
  float hiss = fire.hiss;
  float src = 0.3f + 0.8f * f1 + fire.flare + (fire.fuel > 1.f ? 0.2f * (fire.fuel - 1.f) : 0.f);
  src += 0.3f * fire.glowUp + 0.6f * hard;
  if (fire.fxT[WOOD_BIRCH] > 0.f) src += 0.15f;
  if (fire.dying) src *= fminf(1.f, 0.05f + fire.fuel * 3.f);
  src *= fire.flameK;                                    // the burn timer: lighting up, the last flames dying
  src *= 1.f + (frand() - 0.5f) * (0.06f * cfg.flicker * SC.calm + 0.5f * hard);   // FLICKER: it dances (more in the draught)
  // BOARD 2's SIGNAL: far away only embers glow, close by it roars (it eases in and out: no jumps)
  fire.sigK += ((cfg.sigOn ? 0.12f + 1.55f * cfg.sig : 1.f) - fire.sigK) * 0.06f;
  src *= fire.sigK;
  const float dt = 1.f / 30.f;
  fire.clock += dt;
  // the burning bed: every part of it wanders (a spot blazes up, another dies down), flames lick up now and then
  int a = SC.a, b = SC.b;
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
  // a rumbly breath (low pitch) lifts the flames, a hissy one (high pitch) makes them dance
  float rise = (0.8f + 0.06f * cfg.flame) * (1.f + 0.8f * hard) * SC.rise * (1.f + 0.35f * (1.f - hiss) * hard) * (0.7f + 0.3f * fminf(fire.sigK, 1.4f));
  float swirl = (1.6f + 0.28f * cfg.flicker) * SC.calm + 5.f * hard * (0.5f + 0.5f * SC.calm) * (0.6f + 0.8f * hiss), t = fire.clock;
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
      float tear = (cn * cn * cn * (3.f + 0.3f * cfg.flicker) + cn2 * cn2 * 1.4f) * (0.4f + 0.6f * SC.calm);
      float cool = (0.85f + 0.055f * (6 - cfg.flame)) * (1.15f - 0.15f * f1) * (1.f - 0.35f * hard) + tear * (1.f + 0.7f * hard);   // blown: taller, more torn
      v -= cool * dt;
      fire.heat2[y][x] = v > 0.f ? v : 0.f;
    }
  for (int y = 0; y < FH; y++)                           // a little sideways spread
    for (int x = 0; x < W; x++)
      fire.heat[y][x] = fire.heat2[y][x] * 0.94f + (fire.heat2[y][x > 0 ? x - 1 : x] + fire.heat2[y][x < W - 1 ? x + 1 : x]) * 0.03f;
  // fuel burning in the bed (and between the logs: rows 12-15 are behind them)
  for (int x = 0; x < W; x++) {
    float w = fmaxf(0.f, 1.f - fabsf(x - SC.cx) / SC.width);
    bool on = x >= a && x <= b;
    if (cfg.scene == SC_GAS && ((x - a) & 1)) on = false;   // GAS STOVE: jets with gaps between them
    float bd = fire.bed[x] > 0.3f ? (fire.bed[x] - 0.3f) / 1.05f : 0.f;   // some spots blaze, some only glow
    if (cfg.scene == SC_CANDLES) on = candleOf(x) >= 0;
    if (cfg.scene == SC_CANDLE || cfg.scene == SC_CANDLES || cfg.scene == SC_GAS) bd = 0.75f + 0.1f * bd;   // steady
    float v = on ? (srcC * 1.45f * bd * (0.5f + 0.5f * w) + fire.tongue[x] * srcC * 1.2f * SC.calm) * SC.power
                 : (SC.wood ? srcC * 0.06f * frand() : 0.f);
    int top = bedTopAt(x);
    for (int y = top; y < FH; y++) {
      int d = y - top;
      float k = cfg.scene == SC_CAMP ? (y >= 15 ? 1.f : y == 14 ? 0.9f : y == 13 ? 0.75f : 0.5f)
                                     : (d >= 3 ? 1.f : d == 2 ? 0.9f : d == 1 ? 0.75f : 0.5f);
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
  fire.pend -= tr;
  if (fire.timed) {                                      // the burn timer sets the fuel (thrown-on wood: it flares up)
    fire.flare += tr * 0.6f;
    fire.fuel += (fire.fuelWant - fire.fuel) * 0.04f;
    if (fire.fuel < 0.f) fire.fuel = 0.f;
  } else {
  fire.fuel += tr;
  float burnMin = BURN_MIN[(cfg.burn < 1 ? 5 : cfg.burn > 10 ? 10 : cfg.burn) - 1];
  if (fire.dying) fire.fuel -= 1.f / (30.f * 120.f);    // the sleep timer: it goes out in a couple of minutes
  else if (cfg.keep) fire.fuel += (1.f - fire.fuel) * 0.002f;
  else fire.fuel -= 1.f / (30.f * 60.f * burnMin);
  if (fire.fuel > 1.6f) fire.fuel = 1.6f;
  float lo = fire.dying ? 0.f : 0.12f;
  if (fire.fuel < lo) fire.fuel = lo;
  }
  static const float SETTLE[3] = { 0.9f, 0.6f, 0.35f };  // burning down, the logs settle: a shower of sparks
  for (int i = 0; i < 3; i++) {
    if (fire.fuel > SETTLE[i] + 0.1f) fire.settled &= (uint8_t)~(1 << i);
    else if (fire.fuel < SETTLE[i] && !(fire.settled & (1 << i))) {
      fire.settled |= (uint8_t)(1 << i);
      fire.flare += 0.25f;
      for (int k = 0; k < (int)(10.f * SC.sparks); k++) fireSpark(4.f + frand() * 8.f, 1.4f);
    }
  }
  float rate = (cfg.embers * 0.6f * (0.3f + fire.fuel) / 30.f * (1.f + 8.f * hard) + 0.25f * fire.glowUp) * (fire.dying ? fire.fuel : 1.f);
  rate *= SC.sparks * (1.f + 2.f * hiss * hard) * fminf(fire.sigK, 1.4f);   // a hissy breath throws more sparks
  rate *= fminf(1.f, 0.05f + fire.flameK * 1.2f);       // the last flames: hardly a spark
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
// ============================================================================
//  CAMPFIRE TYPES: what the fire burns on (drawn over the flames, like the matrix's logs)
// ============================================================================
// lit by the fire: a warm tint, more the brighter the flames and the closer to them (k 0..1)
Col firelit(Col base, int fc, float k) { return cadd(base, cmul(fireCol(fc, 0.55f), k * clamp01(fire.light * 0.8f) * 0.35f)); }
// a stick from (x0,y0) to (x1,y1): bark, burning where it is low in the fire
void stick(int x0, int y0, int x1, int y1, int fc, float t, float glow, float charred) {
  int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy, i = 0;
  for (;;) {
    Col c = cmix(col(0.42f, 0.22f, 0.08f), col(0.1f, 0.04f, 0.02f), charred * 0.7f);
    if ((i % 3 == 1) || y0 >= 13) c = cmix(c, fireCol(fc, 0.75f), fmaxf(glow, charred * 0.6f) * (0.35f + 0.35f * sinf(t * 3.f + x0 * 1.7f + y0)));
    setPx(x0, y0, firelit(c, fc, 0.6f));
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * e;
    if (e2 >= dy) { e += dy; x0 += sx; }
    if (e2 <= dx) { e += dx; y0 += sy; }
    i++;
  }
}
// a row of logs from a template: L log, b bark end, e glowing crack, o a log's round end, . nothing
void logRow(const char *row, int y, int fc, float t, float glow, float charred) {
  for (int x = 0; x < W && row[x]; x++) {
    char ch = row[x];
    if (ch == '.') continue;
    Col c = ch == 'b' ? col(0.55f, 0.3f, 0.12f) : ch == 'o' ? col(0.62f, 0.42f, 0.2f) : col(0.33f, 0.14f, 0.05f);
    c = cmix(c, col(0.1f, 0.04f, 0.02f), charred * 0.7f);
    if (ch == 'o' && ((x + y) & 1)) c = cmul(c, 0.7f);  // the rings of a cut end
    if (ch == 'e' || (charred > 0.5f && ((x + y) % 3 == 0)) || (fire.glowUp > 0.3f && ((x * 7 + y * 3) % 5 == 0)))
      c = cmix(c, fireCol(fc, 0.75f + 0.25f * fire.glowUp), fmaxf(glow, charred * 0.6f) * (0.55f + 0.45f * sinf(t * 3.f + x * 1.7f + y)));
    setPx(x, y, firelit(c, fc, 0.5f));
  }
}
// a wick: in the flame while it burns; a red ember that dies away once it is out
Col wickCol(int fc, float t) {
  if (fire.flameK > 0.2f) return cmix(col(0.1f, 0.06f, 0.04f), fireCol(fc, 0.7f), 0.5f + 0.3f * sinf(t * 5.f));
  return cmix(col(0.06f, 0.04f, 0.03f), col(1.f, 0.22f, 0.03f), fire.coalGlow * (0.65f + 0.35f * sinf(t * 2.3f)));
}
void drawScene(int fc, float t, float glow) {
  float charred = clamp01(1.f - fire.fuel * 2.5f);
  float lit = clamp01(fire.light * 0.8f);
  switch (cfg.scene) {
    case SC_TEEPEE: {                                    // sticks leaning together; embers glowing at their feet
      for (int x = 3; x <= 12; x++) setPx(x, 15, cadd(outBuf[15][x], cmul(fireCol(fc, 0.6f), 0.35f + 0.25f * sinf(t * 2.f + x * 2.1f))));
      if (!cfg.logs) break;
      stick(1, 15, 7, 6, fc, t, glow, charred);
      stick(14, 15, 8, 6, fc, t, glow, charred);
      stick(4, 15, 7, 7, fc, t, glow, charred);
      stick(11, 15, 8, 7, fc, t, glow, charred);
      setPx(6, 5, firelit(col(0.42f, 0.22f, 0.08f), fc, 0.5f));
      setPx(9, 5, firelit(col(0.42f, 0.22f, 0.08f), fc, 0.5f));
      break;
    }
    case SC_CABIN: {                                     // a square crib: logs across, the cross logs end-on between them
      if (!cfg.logs) break;
      static const char *const CAB[7] = {
        "...bLLeLLLLLb...",                              // row 9
        "...oo......oo...",
        "...bLLLLeLLLb...",
        "...oo......oo...",
        "...bLeLLLLeLb...",
        "...oo......oo...",
        "..bLLLeLLLLeLb..",                              // row 15
      };
      for (int r = 0; r < 7; r++) logRow(CAB[r], 9 + r, fc, t, glow, charred);
      break;
    }
    case SC_STONES: {                                    // a ring of stones; small logs inside
      if (cfg.logs) logRow("....bLLeLLeLb...", 13, fc, t, glow, charred);
      static const char *const ST[4] = {                 // rows 12-15: s stone, d its dark side, . nothing
        ".ss..........ss.",
        "sdds........sdds",
        ".ssdsdssdssdsdd.",
        "sddsddsddsddsdds",
      };
      for (int r = 0; r < 4; r++)
        for (int x = 0; x < W; x++) {
          char ch = ST[r][x];
          if (ch == '.') continue;
          float g = ch == 's' ? 0.32f + 0.05f * ((x * 7 + r * 3) % 3) : 0.16f;
          Col c = col(g, g * 0.95f, g * 0.9f);
          setPx(x, 12 + r, firelit(c, fc, r < 2 ? 1.f : 0.7f));   // their tops catch the firelight
        }
      break;
    }
    case SC_BOWL: {                                      // an iron brazier on three legs, coals glowing in it
      static const char *const BW[5] = {                 // rows 11-15: r rim, i iron, l leg, . nothing
        ".rrrrrrrrrrrrrr.",
        "..iiiiiiiiiiii..",
        "....iiiiiiii....",
        "....l......l....",
        "...l...ll...l...",
      };
      for (int r = 0; r < 5; r++)
        for (int x = 0; x < W; x++) {
          char ch = BW[r][x];
          if (ch == '.') continue;
          Col c = ch == 'r' ? col(0.3f, 0.28f, 0.26f) : ch == 'i' ? col(0.16f, 0.15f, 0.14f) : col(0.12f, 0.11f, 0.1f);
          if (ch == 'i' && ((x + r) % 4 == 0)) c = col(0.25f, 0.23f, 0.21f);   // rivets
          setPx(x, 11 + r, firelit(c, fc, ch == 'r' ? 1.f : 0.4f));
        }
      for (int x = 2; x <= 13; x++)                      // the coals on top
        outBuf[10][x] = cadd(outBuf[10][x], cmul(fireCol(fc, 0.6f + 0.3f * fire.glowUp), (0.3f + 0.25f * sinf(t * 2.3f + x * 1.9f)) * (0.5f + glow)));
      break;
    }
    case SC_HEARTH: {                                    // a brick fireplace with logs in it
      if (cfg.logs)
        for (int r = 0; r < 4; r++) {
          char row[17];
          memcpy(row, LOGS[r], 17);
          row[0] = row[1] = row[14] = row[15] = '.';
          logRow(row, 12 + r, fc, t, glow, charred);
        }
      for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
          bool wall = x < 2 || x > 13 || y < 2 || (y == 2 && (x == 2 || x == 13));
          if (!wall) continue;
          bool mortar = (y % 2 == 1) || (((x + (y / 2 % 2) * 2) % 4) == 0);
          Col c = mortar ? col(0.09f, 0.07f, 0.06f) : col(0.36f, 0.12f, 0.06f) ;
          float near = (x == 1 || x == 14 || y == 1 || y == 2) ? 1.f : 0.45f;   // the inner edge is lit most
          setPx(x, y, firelit(c, fc, near));
        }
      for (int x = 2; x <= 13; x++) if (!cfg.logs) outBuf[15][x] = firelit(col(0.08f, 0.07f, 0.06f), fc, 0.6f);   // the hearth stone
      break;
    }
    case SC_BONFIRE: {                                   // a big pile of logs, sticks poking out
      if (!cfg.logs) break;
      static const char *const BF[4] = {
        "....bLeLLeLb....",                              // row 12
        "..bLLeLLLeLLLb..",
        ".bLeLLLbLLLeLLb.",
        "bLLLeLLLLeLLLeLb",                              // row 15
      };
      for (int r = 0; r < 4; r++) logRow(BF[r], 12 + r, fc, t, glow, charred);
      stick(2, 13, 4, 10, fc, t, glow, charred);
      stick(13, 13, 11, 10, fc, t, glow, charred);
      break;
    }
    case SC_CANDLE: {                                    // wax on a brass dish, the wick, the flame does the rest
      int top = 10 + (int)lroundf(waxGone * 4.f);        // it burns down (the burn timer)
      for (int y = top; y <= 14; y++)
        for (int x = 6; x <= 9; x++) {
          float k = (x == 6 || x == 9) ? 0.7f : 1.f;
          Col c = col(0.85f * k, 0.8f * k, 0.68f * k);
          if (y == top) c = col(0.95f, 0.9f, 0.75f);     // the melted pool at the top
          float near = clamp01(1.f - (y - top) * 0.18f);
          setPx(x, y, cadd(cmul(c, 0.55f + 0.35f * near * (0.6f + 0.4f * lit)), cmul(fireCol(fc, 0.6f), 0.18f * near * lit)));
        }
      if (top <= 11) { setPx(9, top + 1, col(0.8f, 0.75f, 0.62f)); setPx(10, top + 2, col(0.7f, 0.65f, 0.55f)); }   // a drip
      for (int x = 4; x <= 11; x++) setPx(x, 15, firelit(col(0.55f, 0.4f, 0.12f), fc, 0.5f));   // the dish
      setPx(7, top, wickCol(fc, t));                       // the wick (a red ember once the flame is out)
      break;
    }
    case SC_CANDLES: {                                   // three thin candles of their own heights on a brass tray
      static const float WAX[3][3] = { { 0.85f, 0.8f, 0.68f }, { 0.7f, 0.07f, 0.06f }, { 0.78f, 0.8f, 0.86f } };
      for (int k = 0; k < 3; k++) {
        int x0 = CDL_X[k], top = candleTop(k) + 1;
        for (int y = top; y <= 14; y++)
          for (int x = x0; x <= x0 + 1; x++) {
            float sh = x == x0 ? 0.75f : 1.f, near = clamp01(1.f - (y - top) * 0.2f);
            Col c = col(WAX[k][0] * sh, WAX[k][1] * sh, WAX[k][2] * sh);
            if (y == top) c = cmix(c, col(1, 1, 1), 0.2f);
            setPx(x, y, cadd(cmul(c, 0.5f + 0.4f * near * (0.6f + 0.4f * lit)), cmul(fireCol(fc, 0.6f), 0.15f * near * lit)));
          }
        setPx(x0, top, wickCol(fc, t + k));
      }
      for (int x = 1; x <= 14; x++) setPx(x, 15, firelit(col(0.5f, 0.36f, 0.1f), fc, 0.5f));   // the tray
      break;
    }
    case SC_TORCH: {                                     // a wrapped head on a wooden handle
      for (int x = 6; x <= 9; x++) {
        setPx(x, 9, cmix(col(0.12f, 0.08f, 0.05f), fireCol(fc, 0.75f), (0.5f + 0.4f * sinf(t * 4.f + x * 2.f)) * (0.4f + glow * 0.6f)));
        setPx(x, 10, cmix(col(0.15f, 0.1f, 0.06f), fireCol(fc, 0.65f), (0.25f + 0.2f * sinf(t * 3.f + x)) * (0.3f + glow * 0.5f)));
      }
      for (int x = 6; x <= 9; x++) setPx(x, 11, firelit(col(0.3f, 0.28f, 0.25f), fc, 0.8f));   // the iron band
      for (int y = 12; y <= 15; y++) { setPx(7, y, firelit(col(0.4f, 0.22f, 0.09f), fc, 0.4f)); setPx(8, y, firelit(col(0.32f, 0.17f, 0.07f), fc, 0.3f)); }
      break;
    }
    case SC_GAS: {                                       // a burner ring with jets, pan supports, the stove top
      for (int x = 2; x <= 13; x++) setPx(x, 13, ((x - 2) & 1) ? col(0.2f, 0.2f, 0.22f) : col(0.06f, 0.06f, 0.07f));
      for (int x = 1; x <= 14; x++) setPx(x, 14, col(0.12f, 0.12f, 0.13f));
      for (int x = 0; x < W; x++) setPx(x, 15, col(0.22f, 0.22f, 0.24f));
      setPx(1, 12, col(0.1f, 0.1f, 0.11f)); setPx(14, 12, col(0.1f, 0.1f, 0.11f));   // pan supports
      setPx(1, 11, col(0.1f, 0.1f, 0.11f)); setPx(14, 11, col(0.1f, 0.1f, 0.11f));
      break;
    }
  }
}
// the end of a marshmallow: 0 RAW 1 WARM 2 GOLDEN 3 TOASTY 4 DARK 5 BURNT
uint8_t mmResult() {
  if (fire.mm == 2) return 5;
  return fire.toast < 0.2f ? 0 : fire.toast < 0.4f ? 1 : fire.toast < 0.65f ? 2 : fire.toast < 0.9f ? 3 : 4;
}
void fireDraw(float t, float dt, uint32_t now) {
  sceneNow();
  rbHue = t * 0.08f;
  if (cfg.puffs != fire.puffsSeen) {                     // a new breath into the phone's microphone: a whoosh, every time
    fire.puffsSeen = cfg.puffs;
    float k = cfg.blowStr / 100.f;
    fire.flare = fminf(1.2f, fire.flare + 0.1f + 0.25f * k);
    fire.glowUp = fminf(1.f, fire.glowUp + 0.2f + 0.3f * k);
    for (int i = 0; i < 2 + (int)(5.f * k * (0.5f + fire.hiss)); i++) fireSpark(3.f + frand() * 10.f, 1.1f + k);
  }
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
  if (set.crackle && fire.flameK > 0.3f && SC.sparks > 0.f && frand() < set.crackle * 0.0016f) {   // CRACKLE: a pop
    fire.flare += 0.05f + 0.06f * frand();
    for (int i = 0, n = 2 + (int)(frand() * 4.f); i < n; i++) fireSpark(4.f + frand() * 8.f, 1.4f + frand() * 0.5f);
  }
  bool blowing = (int32_t)(cfg.blowUntil - now) > 0;
  fire.dying = cfg.sleepAt && (int32_t)(now - cfg.sleepAt) >= 0;
  if (!fire.falling && fire.qCount) {                    // the next piece falls in
    fire.fk = (int8_t)fire.queue[fire.qHead];
    fire.qHead = (fire.qHead + 1) & 7;
    fire.qCount--;
    if (SC.wood) { fire.falling = true; fire.fy = -2.f; fire.fvy = 0.f; }
    else { fireLand((uint8_t)fire.fk); fire.topK = -1; }   // a candle, a torch, the gas: it only feeds the flame
  }
  if (fire.falling) {
    fire.fvy += 40.f * dt;
    fire.fy += fire.fvy * dt;
    if (fire.fy >= SC.landY) fireLand((uint8_t)fire.fk);
  }
  for (int k = 0; k < WOOD_N; k++) if (fire.fxT[k] > 0.f) fire.fxT[k] -= dt;
  if (fire.topK >= 0 && (fire.topT -= dt) <= 0.f) fire.topK = -1;
  fire.acc += dt;
  if (fire.acc > 0.3f) fire.acc = 0.3f;
  // the C3 has no FPU: at most 2 steps a frame, so a slow frame never snowballs (it runs a little slower instead)
  for (int n = 0; n < 2 && fire.acc >= 1.f / 30.f; n++) { fire.acc -= 1.f / 30.f; fireStep(blowing); }
  if (fire.acc >= 1.f / 30.f) fire.acc = 0.f;
  int fc = cfg.fcolor;
  if (cfg.scene == SC_GAS && fc == 0) fc = 1;            // a gas flame burns blue (unless another colour is picked)
  int r0 = cfg.scene == SC_CAMP ? 10 : SC.bedTop - 2;    // where the flames' blue roots are
  float drift = fire.fxT[WOOD_DRIFT] > 0.f ? fminf(1.f, fire.fxT[WOOD_DRIFT] / 10.f) : 0.f;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      float v = heatLevel(fire.heat[y][x]);              // 1.1 (1 - e^-1.25T): hotter and hotter towards white, never a white wall
      Col c = fireCol(fc, fire.fxT[WOOD_BIRCH] > 0.f ? v * 1.12f : v);
      if (fc == 0 && y >= r0 && y <= r0 + 3 && v > 0.55f)   // the flames' blue roots, right at the wood
        c = cmix(c, col(0.25f, 0.4f, 1.f), clamp01((v - 0.55f) * 0.6f) * (y >= r0 + 2 ? 0.5f : 0.25f));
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
  for (int x = 0; x < W; x++) {                          // below the bowl's rim, the wick, the torch's head, the burner: nothing
    int m = maskAt(x);
    if (m >= 0) for (int y = m; y < H; y++) outBuf[y][x] = col(0, 0, 0);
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
  glow = fmaxf(glow, fire.coalGlow);                     // the burn timer's coals: they glow on after the flames
  if (cfg.scene != SC_CAMP) drawScene(fc, t, glow);      // the other campfire types
  else if (cfg.logs) {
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
  // SMOKE: thin grey wisps when the flames are low, the coals, a candle just blown out
  if (set.smoke) {
    float want = set.smoke * 0.02f * (fire.timed ? clamp01(1.1f - fire.flameK) * fire.dim : 0.12f) * (0.3f + 0.7f * fire.coalGlow + 0.3f * (fire.flameK < 0.2f));
    if (frand() < want)
      for (int i = 0; i < 10; i++)
        if (fire.slife[i] <= 0.f) {
          float x, y;
          if (cfg.scene == SC_CANDLE) { x = 7.5f; y = 9.f + lroundf(waxGone * 4.f); }
          else if (cfg.scene == SC_CANDLES) { int k = (int)(frand() * 3.f) % 3; x = CDL_X[k] + 0.5f; y = (float)candleTop(k); }
          else { x = SC.cx + (frand() - 0.5f) * (SC.b - SC.a) * 0.5f; y = (float)SC.bedTop - 1.f; }
          fire.sx[i] = x; fire.sy[i] = y; fire.svx[i] = (frand() - 0.5f) * 0.6f; fire.slife[i] = 2.5f + frand() * 2.f;
          break;
        }
  }
  for (int i = 0; i < 10; i++) {
    if (fire.slife[i] <= 0.f) continue;
    fire.slife[i] -= dt;
    fire.sy[i] -= (1.6f + 0.6f * sinf(i * 1.7f)) * dt;
    fire.sx[i] += (fire.svx[i] + (noise2(fire.sx[i] * 0.5f + i, fire.sy[i] * 0.4f + fire.clock * 0.7f) - 0.5f) * 2.4f + fire.lean * 2.f) * dt;
    float k = clamp01(fire.slife[i] / 1.2f) * clamp01((4.5f - fire.slife[i]) * 2.f) * (0.05f + 0.012f * set.smoke);
    splatF(fire.sx[i], fire.sy[i], col(k, k * 0.98f, k * 0.95f));
  }
  if (fire.dying && fire.fuel <= 0.02f) fire.outT += dt; else fire.outT = 0.f;
  if (fire.outT > 45.f) fire.gone = true;                // out: back to Home Front (appsUpdate)
  float br = (0.2f + 0.16f * (cfg.fbright < 1 ? 5 : cfg.fbright)) * (1.f + 0.15f * fire.glowUp + 0.2f * fireHard());   // blown on: brighter
  br *= fire.dim;                                        // the burn timer's end: everything fades to black
  if (br != 1.f)
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) outBuf[y][x] = cmul(outBuf[y][x], br);
}
static inline void splatF(float x, float y, Col c) {    // a dot between pixels, shared out (added)
  x -= 0.5f; y -= 0.5f;
  int ix = (int)floorf(x), iy = (int)floorf(y);
  float ax = x - ix, ay = y - iy;
  const int X[4] = { ix, ix + 1, ix, ix + 1 }, Y[4] = { iy, iy, iy + 1, iy + 1 };
  const float K[4] = { (1 - ax) * (1 - ay), ax * (1 - ay), (1 - ax) * ay, ax * ay };
  for (int i = 0; i < 4; i++) if (X[i] >= 0 && X[i] < W && Y[i] >= 0 && Y[i] < H) outBuf[Y[i]][X[i]] = cadd(outBuf[Y[i]][X[i]], cmul(c, K[i]));
}

// ============================================================================
//  THE BURN TIMER: lighting up, full flames, burning down as the time runs out, the last flames dying,
//  only glowing coals (the last coalPct % of the time), the coals fading, then all black
// ============================================================================
enum { BURN_OFF, BURN_ENDLESS, BURN_LIGHTING, BURN_FLAMES, BURN_COALS, BURN_OUT };
// WAITING: the time is up, but new notifications wait on the phone (REMAINS): embers or a small fire until they are read
// GOING OUT: they were read: it fades out (20 s)
enum { BURN_WAITING = 6, BURN_GOING };
const char *const BURN_NAMES[8] = { "OFF", "ENDLESS", "LIGHTING", "FLAMES", "COALS", "OUT", "WAITING", "GOING OUT" };
struct Burn { uint8_t state; uint32_t startMs, lenMs, fadeMs, fadeLen, weakMs; uint16_t fed; bool killed, embers; };
Burn burn = { BURN_OFF, 0, 0, 0, 20000, 0, 0, false, false };   // weakMs: a weak start that long (0: it catches in 10 s)   // GOING OUT: over fadeLen; embers: the flames die at once
int waitingNotes = 0;                                    // the sketch sets it: new notifications still on the phone
bool burning() { return burn.state != BURN_OFF && burn.state != BURN_OUT; }
static inline bool holding() { return set.remain && waitingNotes > 0; }
// what is left while notifications wait: glowing embers (kindling), or a small fire that grows a little with each one
void holdLevels(float &flame, float &glow, float &fuel) {
  float g = set.grow ? fminf(0.3f, 0.05f * (waitingNotes - 1)) : 0.f;
  if (set.remain == 1) { flame = 0.f; glow = 0.7f + 0.6f * g; fuel = 0.1f; }
  else { flame = 0.12f + 0.045f * set.smallSize + g; glow = 0.45f; fuel = 0.18f + 0.03f * set.smallSize + 0.5f * g; }
}
// lights it: lenMs 0 = it burns until told otherwise; weakMs: a weak start (it struggles that long before it is full)
void light(uint32_t now, uint32_t lenMs, uint32_t weakMs = 0) {
  applySet();
  waxGone = 0.f;
  sceneNow();
  fireStart();
  burn.state = lenMs ? BURN_LIGHTING : BURN_ENDLESS;
  burn.startMs = now;
  burn.lenMs = lenMs;
  burn.fed = 0;
  burn.killed = false;
  burn.embers = false;
  burn.weakMs = lenMs ? weakMs : 0;
  if (burn.weakMs) {                                     // a weak start: a match, a puff of smoke, the kindling smoulders
    fire.flameK = 0.f;
    fire.fuel = 0.3f;
    fire.flare = 0.f;
    fire.settled = 7;                                    // (little fuel: not "the logs settle", no shower of sparks)
    for (int i = 0; i < 2; i++) fireSpark(7.f + frand() * 2.f, 0.8f);
    for (int i = 0; i < 3; i++) { fire.sx[i] = SC.cx + (frand() - 0.5f) * 2.f; fire.sy[i] = SC.bedTop - 1.f; fire.svx[i] = 0.f; fire.slife[i] = 2.f + i; }
    return;
  }
  fire.flameK = lenMs ? 0.25f : 1.f;
  fire.flare = 0.5f;                                     // the match: a whoosh and sparks
  for (int i = 0; i < 8; i++) fireSpark(4.f + frand() * 8.f, 1.3f);
}
// the weak start's flame (0..1) at e seconds, w of the way through: it smoulders (a glow, smoke, a flicker now and then),
// small flames struggle (they nearly go out and come back), then it takes hold and grows
float weakFlame(float e, float w) {
  float n = noise2(e * 0.8f, 7.3f), n2 = noise2(e * 2.6f, 1.1f), base;
  if (w < 0.15f) base = 0.02f + 0.1f * (w / 0.15f) * (n2 > 0.62f ? 1.f : 0.25f);   // smouldering: flickers come and go
  else if (w < 0.7f) base = 0.12f + 0.33f * (w - 0.15f) / 0.55f;
  else { float g = (w - 0.7f) / 0.3f; base = 0.45f + 0.55f * g * g * (3.f - 2.f * g); }
  if (w >= 0.15f && w < 0.75f) {
    base *= 0.8f + 0.5f * (n - 0.5f) + 0.25f * (n2 - 0.5f);   // it wavers
    if (n < 0.3f) base *= 0.3f + n * 2.3f;                     // and nearly dies now and then
  }
  return clampf(base, 0.01f, 1.f);
}
uint32_t leftMs(uint32_t now) {
  if (burn.state < BURN_LIGHTING || burn.state == BURN_OUT) return 0;
  uint32_t e = now - burn.startMs;
  return e >= burn.lenMs ? 0 : burn.lenMs - e;
}
// more (or less) time for a timed fire; at least 30 s stay
void addTime(uint32_t now, int32_t ms) {
  if (burn.state < BURN_LIGHTING || burn.state == BURN_OUT) return;
  if (burn.state == BURN_WAITING || burn.state == BURN_GOING) {   // the time was up: it starts again from now
    if (ms <= 0) return;
    burn.startMs = now; burn.lenMs = (uint32_t)ms; burn.state = BURN_LIGHTING;
    return;
  }
  int64_t len = (int64_t)burn.lenMs + ms, e = (int64_t)(uint32_t)(now - burn.startMs);
  if (len < e + 30000) len = e + 30000;
  burn.lenMs = (uint32_t)len;
}
// put it out: the flames die now, the coals glow on and fade (their own part of the time, at least a minute)
void putOut(uint32_t now) {
  if (!burning() || burn.state == BURN_COALS) return;
  if (burn.state == BURN_WAITING) { burn.state = BURN_GOING; burn.fadeMs = now; burn.fadeLen = 20000; burn.killed = true; return; }
  if (burn.state == BURN_GOING) return;
  float c = clampf(set.coalPct / 100.f, 0.05f, 0.6f);
  uint32_t coalMs = burn.state == BURN_ENDLESS ? 150000u : (uint32_t)(burn.lenMs * c);
  if (coalMs < 60000u) coalMs = 60000u;
  burn.lenMs = (uint32_t)(coalMs / c);
  burn.startMs = now - (burn.lenMs - coalMs);
  burn.state = BURN_COALS;
}
void stopNow() { burn.state = BURN_OUT; burn.killed = true; }   // black, and it stays so (no embers) until lit again
// goes out over ms: the flames die, the coals fade to black (the iPhone left); it stays out until lit again
void goOut(uint32_t now, uint32_t ms) {
  if (!burning() || burn.state == BURN_GOING) return;
  burn.state = BURN_GOING; burn.fadeMs = now; burn.fadeLen = ms < 1000 ? 1000 : ms; burn.killed = true; burn.embers = true;
}
// lit again while it is going out or only glowing (the iPhone came back): it catches from what is left, no fresh start
void rekindle(uint32_t now, uint32_t lenMs) {
  if (burn.state != BURN_GOING && burn.state != BURN_WAITING) return;
  burn.startMs = now; burn.lenMs = lenMs; burn.state = lenMs ? BURN_LIGHTING : BURN_ENDLESS;
  burn.killed = false; burn.embers = false;
  fire.flare += 0.4f; fire.dim = fmaxf(fire.dim, 0.3f);
}
// a notification feeds the fire (FED BY NOTIFICATIONS): out, it lights it for feedFirst minutes; burning, it adds
// feedAdd minutes (at most feedMax left); wood of its kind (or the one picked) falls in. cat: its ANCS category.
static const uint8_t CAT_WOOD[12] = { WOOD_KINDLING, WOOD_BIG, WOOD_LOG, WOOD_LOG, WOOD_KINDLING, WOOD_BIRCH, WOOD_LOG,
                                      WOOD_PAPER, WOOD_BIRCH, WOOD_DRIFT, WOOD_CONE, WOOD_XMAS };
void feed(uint32_t now, uint8_t cat) {
  if (!set.feed) return;
  uint32_t first = (uint32_t)set.feedFirst * 60000u, add = (uint32_t)set.feedAdd * 60000u, mx = (uint32_t)set.feedMax * 60000u;
  if (burn.state == BURN_OFF || burn.state == BURN_OUT) light(now, first, set.weakStart ? set.weakSec * 1000u : 0);   // a new fire
  else if (burn.state == BURN_WAITING || burn.state == BURN_GOING) {                // the embers catch again
    burn.startMs = now; burn.lenMs = first; burn.state = BURN_LIGHTING; burn.killed = false;
    fire.flare += 0.4f;
  } else if (burn.state != BURN_ENDLESS) {
    uint32_t left = leftMs(now), extra = left + add > mx ? (mx > left ? mx - left : 0) : add;
    if (extra) addTime(now, (int32_t)extra);
  }
  burn.fed++;
  int w = set.feedWood == 0 ? CAT_WOOD[cat < 12 ? cat : 0] : set.feedWood - 1;
  if (w >= 0 && w < WOOD_N) fireQueue((uint8_t)w);
}
// sets the fire's fuel, flames, coals and fade from the time; call before fireDraw
void burnUpdate(uint32_t now) {
  applySet();
  if (burn.state == BURN_OUT && burn.lenMs && !burn.killed && holding()) {   // out, then notifications came: embers glow up
    burn.state = BURN_WAITING; fire.dim = 0.f;
  }
  if (burn.state == BURN_OFF || burn.state == BURN_OUT) { fire.timed = false; fire.dim = 0.f; return; }
  if (burn.state == BURN_ENDLESS) {
    fire.timed = false; fire.flameK += (1.f - fire.flameK) * 0.05f; fire.coalGlow = 0.f; fire.dim = 1.f; waxGone = 0.f;
    return;
  }
  fire.timed = true;
  float e = (float)(uint32_t)(now - burn.startMs), L = (float)burn.lenMs;
  float p = e / L, c = clampf(set.coalPct / 100.f, 0.05f, 0.6f), be = 1.f - c;
  float ign = fminf(10000.f, 0.08f * L), ip = e / ign;
  if (p >= 1.f || burn.state == BURN_WAITING || burn.state == BURN_GOING) {   // the time is up
    float hf, hg, hu;
    holdLevels(hf, hg, hu);
    float dimT = 1.f;
    if (holding() && !burn.killed) burn.state = BURN_WAITING;               // notifications wait: embers / a small fire
    else if (burn.state == BURN_WAITING) { burn.state = BURN_GOING; burn.fadeMs = now; burn.fadeLen = 20000; burn.embers = false; }
    if (burn.embers) { hf = 0.f; hg = 0.7f; hu = 0.1f; }   // going out (the iPhone left): the flames die, the coals fade
    if (burn.state == BURN_GOING) {
      float f = (now - burn.fadeMs) / (float)(burn.fadeLen ? burn.fadeLen : 20000u);
      if (f >= 1.f) { burn.state = BURN_OUT; fire.dim = 0.f; return; }
      dimT = 1.f - f;
    } else if (burn.state != BURN_WAITING) { burn.state = BURN_OUT; fire.dim = 0.f; return; }
    fire.fuelWant = hu; fire.flameK += (hf - fire.flameK) * 0.05f; fire.coalGlow += (hg - fire.coalGlow) * 0.05f;
    fire.dim += (dimT - fire.dim) * 0.06f;
    return;
  }
  if (p < be) {
    float q = p / be, f;
    switch (set.curve) {
      case 0: f = 1.05f - 0.9f * q * q * q * q; break;                                  // STEADY: full until near the end
      case 1: f = 1.05f - 0.9f * q; break;                                              // EVEN
      default: f = q < 0.18f ? 0.9f + 0.35f * q / 0.18f : 1.25f - 1.1f * powf((q - 0.18f) / 0.82f, 1.25f);   // REAL: grows, peaks, dies down
    }
    float k = ip < 1.f ? 0.25f + 0.75f * (1.f - (1.f - ip) * (1.f - ip) * (1.f - ip)) : 1.f, glow = 0.f;
    float w = burn.weakMs ? e / (float)burn.weakMs : 1.f;
    if (w < 1.f) {                                       // the weak start: from kindling to a fire
      k = weakFlame(e / 1000.f, w);
      f = 0.3f + (f - 0.3f) * w;
      glow = 0.35f * (1.f - w);                          // the kindling glows at the bottom (a candle's wick)
      ip = w;
    }
    fire.fuelWant = f;
    if (q > 0.9f) k *= 1.f - 0.45f * clamp01((q - 0.9f) / 0.1f);
    fire.flameK = k; fire.coalGlow = glow; fire.dim = 1.f;
    waxGone = fmaxf(waxGone, 0.85f * q);
    burn.state = ip < 1.f ? BURN_LIGHTING : BURN_FLAMES;
  } else {
    float r = (p - be) / c, d = 1.f - clamp01(r / 0.35f);
    fire.fuelWant = 0.12f * (1.f - r);
    fire.flameK = 0.55f * d * d;                         // the last flames die in the first third
    fire.coalGlow = r < 0.7f ? 0.95f - 0.35f * r / 0.7f : 0.6f * (1.f - (r - 0.7f) / 0.3f);
    float dimT = r < 0.75f ? 1.f : 1.f - powf((r - 0.75f) / 0.25f, 1.5f);
    if (holding() && !burn.killed) {                     // notifications wait: the coals don't fade, the remains glow on
      float hf, hg, hu;
      holdLevels(hf, hg, hu);
      fire.flameK = fmaxf(fire.flameK, hf * clamp01(r * 3.f)); fire.coalGlow = fmaxf(fire.coalGlow, hg); fire.fuelWant = fmaxf(fire.fuelWant, hu);
      dimT = 1.f;
    }
    fire.dim += (dimT - fire.dim) * 0.06f;
    burn.state = BURN_COALS;
  }
}

}  // namespace fs
