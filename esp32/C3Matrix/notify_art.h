// notify_art.h: NOTIFY MATRIX's pictures for the 16x16 LED panel. No Arduino in here, so the same code draws on a PC
// (sim/sim.cpp) to check every animation before it goes on a board.
//
// A notification becomes a strip of letters (the app, who, the message) in the 16-pixel Unifont (font.h: Latin,
// Cyrillic, a few symbols). The strip is a texture that the styles below wrap round 3D shapes; each picture pixel
// looks back along its ray into the scene (no FPU on the C3, so ~256 rays a frame, no more):
//   BLOCKS  solid letters (extruded, with lit sides) scroll past while the camera sways round them
//   DRUM    the text runs round a turning drum: flat and sharp in front, curving away at the sides
//   WAVE    the text on a waving flag, lit by its slopes, with a deep block shadow
//   TWIST   the text on a ribbon that twists as a wave runs along it
//   ZOOM    word by word: each one tumbles in from far away, lands, and flies out past you
//   FLIP    word by word: solid cards flip over like a departure board
// Before the text: the app's icon (or its first letter) spins in as a solid 3D block with a shock ring and sparks.
// Calls ring: a shaking 3D handset and the caller's name, until the phone stops ringing.
// Between notifications: a clock, the number of new ones (a 3D badge), slow stars, a fire (fire.h), or nothing.
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "font.h"

namespace na {

constexpr int N = 16;          // the panel: N x N
constexpr float CAMD = 26.f;   // the eye, this far in front of the panel (pixels)
constexpr float VC = 9.f;      // the glyph row shown at the panel's middle (Unifont capitals: rows 4-13)

// ---------------------------------------------------------------- colours
struct Col { float r, g, b; };
static inline Col col(float r, float g, float b) { Col c; c.r = r; c.g = g; c.b = b; return c; }
static inline Col cmul(Col a, float s) { return col(a.r * s, a.g * s, a.b * s); }
static inline Col cadd(Col a, Col b) { return col(a.r + b.r, a.g + b.g, a.b + b.b); }
static inline Col cmix(Col a, Col b, float t) { return col(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t); }
static inline float clamp01(float v) { return v < 0.f ? 0.f : v > 1.f ? 1.f : v; }
static inline float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
static inline Col hexc(uint32_t h) { return col(((h >> 16) & 255) / 255.f, ((h >> 8) & 255) / 255.f, (h & 255) / 255.f); }
static Col hsv(float h, float s, float v) {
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
static float hueOf(Col c) {
  float mx = fmaxf(c.r, fmaxf(c.g, c.b)), mn = fminf(c.r, fminf(c.g, c.b)), d = mx - mn;
  if (d < 1e-4f) return 0.f;
  float h = mx == c.r ? (c.g - c.b) / d : mx == c.g ? 2.f + (c.b - c.r) / d : 4.f + (c.r - c.g) / d;
  h /= 6.f;
  return h < 0.f ? h + 1.f : h;
}
// the LED matrix's palettes (FIRE ... ICE), 5 points each
static const float PAL[7][5][3] = {
  { { 0.05f, 0, 0 }, { 0.55f, 0.02f, 0 }, { 1, 0.3f, 0 }, { 1, 0.75f, 0.1f }, { 1, 1, 0.7f } },              // FIRE
  { { 0, 0.02f, 0.1f }, { 0, 0.15f, 0.45f }, { 0, 0.55f, 0.8f }, { 0.3f, 0.9f, 1 }, { 0.9f, 1, 1 } },        // OCEAN
  { { 0.15f, 0, 0.3f }, { 0.6f, 0, 0.8f }, { 1, 0.1f, 0.6f }, { 0.2f, 0.6f, 1 }, { 0.6f, 1, 1 } },           // NEON
  { { 0, 0.06f, 0.02f }, { 0.02f, 0.3f, 0.05f }, { 0.15f, 0.6f, 0.1f }, { 0.6f, 0.85f, 0.15f }, { 1, 1, 0.5f } }, // FOREST
  { { 0.1f, 0, 0.2f }, { 0.5f, 0, 0.4f }, { 0.95f, 0.15f, 0.2f }, { 1, 0.55f, 0.1f }, { 1, 0.9f, 0.4f } },   // SUNSET
  { { 0.01f, 0.05f, 0.02f }, { 0.05f, 0.3f, 0.12f }, { 0.22f, 1, 0.48f }, { 0.5f, 1, 0.7f }, { 0.75f, 1, 0.82f } }, // DOS
  { { 0, 0, 0.05f }, { 0.1f, 0.2f, 0.5f }, { 0.4f, 0.6f, 0.95f }, { 0.75f, 0.9f, 1 }, { 1, 1, 1 } },         // ICE
};
static Col palAt(int p, float v) {
  v = clamp01(v) * 4.f;
  int i = (int)v;
  if (i > 3) i = 3;
  float f = v - i;
  const float *a = PAL[p][i], *b = PAL[p][i + 1];
  return col(a[0] + (b[0] - a[0]) * f, a[1] + (b[1] - a[1]) * f, a[2] + (b[2] - a[2]) * f);
}

static Col img[N][N];          // the picture, 0..1 linear (gamma and brightness come later)
static void clearImg() { memset(img, 0, sizeof(img)); }
static inline void addPx(int x, int y, Col c) { if (x >= 0 && y >= 0 && x < N && y < N) img[y][x] = cadd(img[y][x], c); }
static void splat(float x, float y, Col c) {     // a dot between pixels, shared out
  x -= 0.5f; y -= 0.5f;
  int ix = (int)floorf(x), iy = (int)floorf(y);
  float ax = x - ix, ay = y - iy;
  addPx(ix, iy, cmul(c, (1 - ax) * (1 - ay))); addPx(ix + 1, iy, cmul(c, ax * (1 - ay)));
  addPx(ix, iy + 1, cmul(c, (1 - ax) * ay));   addPx(ix + 1, iy + 1, cmul(c, ax * ay));
}

static uint32_t rng = 0x2545F491u;
static float frand() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (rng & 0xFFFFFF) * (1.f / 16777215.f); }
static float ease3o(float p) { p = 1.f - clamp01(p); return 1.f - p * p * p; }           // fast, then settles
static float ease3i(float p) { p = clamp01(p); return p * p * p; }
static float easeBack(float p) { p = clamp01(p) - 1.f; return 1.f + 2.7f * p * p * p + 1.7f * p * p; }   // overshoots a bit

// ---------------------------------------------------------------- settings (saved on the board, set on error.blue/c3/flash)
enum { ST_AUTO, ST_BLOCKS, ST_DRUM, ST_WAVE, ST_TWIST, ST_ZOOM, ST_FLIP, ST_N };
static const char *const STYLE_NAMES[ST_N] = { "AUTO", "BLOCKS", "DRUM", "WAVE", "TWIST", "ZOOM", "FLIP" };
enum { CM_APP, CM_RAINBOW, CM_FIRE, CM_OCEAN, CM_NEON, CM_FOREST, CM_SUNSET, CM_DOS, CM_ICE, CM_WHITE, CM_N };
static const char *const COLOR_NAMES[CM_N] = { "APP", "RAINBOW", "FIRE", "OCEAN", "NEON", "FOREST", "SUNSET", "DOS", "ICE", "WHITE" };
enum { IN_NONE, IN_ICON, IN_LETTER };
enum { IDLE_OFF, IDLE_CLOCK, IDLE_BADGE, IDLE_STARS, IDLE_FIRE };   // IDLE_FIRE: fire.h (the sketch draws it)
enum { SH_ALL, SH_WHO_TEXT, SH_WHO, SH_APP };
enum { BK_NONE, BK_STARS, BK_GLOW };

struct Cfg {
  uint8_t ver;
  uint8_t style;        // ST_*: AUTO picks one for each notification (from autoMask)
  uint8_t autoMask;     // bit s: AUTO may pick style s
  uint8_t speed;        // 1-10 how fast the text moves
  uint8_t repeats;      // 1-5 times each notification plays
  uint8_t intro;        // IN_*: before the text
  uint8_t colors;       // CM_*
  uint8_t depth;        // 0-4 how deep the letters are (pixels)
  uint8_t motion;       // 1-10 how much they turn, sway and twist
  uint8_t backdrop;     // BK_*
  uint8_t bold;         // 1: letters a pixel wider
  uint8_t glint;        // 1: a shine sweeps over the letters
  uint8_t show;         // SH_*: what of the notification
  uint16_t maxChars;    // 20-400: the message is cut there
  uint8_t idle;         // IDLE_*: between notifications (FIRE: fire.h, with its burn timer)
  uint8_t idleBright;   // 0-100 % of the brightness, between notifications
  uint8_t bright;       // 10-255 the LEDs' brightness
  uint16_t maxMa;       // 300-1500 power limit (mA at 5 V)
  uint8_t rot;          // 0-3 quarter turns (BOOT click)
  uint8_t orient;       // 0-7 how the panel is wired (bits: 1 mirrored, 2 upside down, 4 turned)
  uint8_t quiet;        // 1: quiet hours
  uint8_t quietFrom, quietTo;  // hours 0-23
  uint8_t quietBright;  // 0-100 % during quiet hours (0: notifications are not shown)
  uint16_t cats;        // bit c: show ANCS category c (0 other, 1 call, 2 missed call, 3 voicemail, 4 social, 5 calendar,
                        // 6 email, 7 news, 8 health, 9 finance, 10 location, 11 fun)
  uint8_t skipSilent;   // 1: skip the ones the phone delivers silently
  uint8_t calls;        // 1: incoming calls ring on the panel until answered or declined
  uint8_t oled;         // 1: the board's little screen on
  uint8_t oledFlip;     // 1: it upside down
  uint8_t led;          // 1: the board's blue LED blinks on a notification
  uint8_t h24;          // 1: 24-hour clock
};
#define NA_CFG_VER 1
static const Cfg CFG_DEFAULT = { NA_CFG_VER, ST_AUTO, 0x7E, 5, 1, IN_ICON, CM_APP, 2, 5, BK_STARS, 0, 1, SH_ALL, 100,
                                 IDLE_CLOCK, 25, 110, 500, 0, 1, 0, 23, 7, 15, 0x0FFF, 0, 1, 1, 0, 1, 1 };
static Cfg cfg = CFG_DEFAULT;

static float speedPx() { return 5.f + 2.6f * clampf(cfg.speed, 1, 10); }   // scrolling: 7.6 .. 31 px/s (5: 18)
static float motionF() { return clampf(cfg.motion, 1, 10) / 5.f; }        // 0.2 .. 2 (5: 1)

// ---------------------------------------------------------------- the text strip: columns of 16 pixels
// bit r of a column = glyph row r. Each column also says what it belongs to (and so its colour).
enum { SG_MARK, SG_APP, SG_WHO, SG_TEXT };
constexpr int STRIP_MAX = 2200;   // MATRIX: ~260 letters (the memory goes to WiFi and TLS)
struct Strip { uint16_t col[STRIP_MAX]; uint8_t seg[STRIP_MAX]; int n; };
struct Small { uint16_t col[40]; uint8_t seg[40]; int n; };
struct Word { int16_t s, w; };
constexpr int WORD_MAX = 120;
static Strip text;
static Small icon;
static Word words[WORD_MAX];
static int nWords = 0;

static int findGlyph(uint32_t cp) {
  int lo = 0, hi = (int)(sizeof(FONT) / sizeof(FONT[0])) - 1;
  while (lo <= hi) {
    int mid = (lo + hi) / 2;
    if (FONT[mid].cp == cp) return mid;
    if (FONT[mid].cp < cp) lo = mid + 1; else hi = mid - 1;
  }
  return -1;
}
static uint32_t utf8Next(const uint8_t *&p) {
  uint32_t cp = *p++;
  int more = 0;
  if (cp >= 0xF0) { cp &= 0x07; more = 3; }
  else if (cp >= 0xE0) { cp &= 0x0F; more = 2; }
  else if (cp >= 0xC0) { cp &= 0x1F; more = 1; }
  else if (cp >= 0x80) return 0xFFFD;
  while (more-- > 0 && (*p & 0xC0) == 0x80) cp = (cp << 6) | (*p++ & 0x3F);
  return cp;
}
// what to draw for a character: -1 a space, -2 nothing, else the glyph
static int glyphFor(uint32_t cp) {
  if (cp == ' ' || cp == '\n' || cp == '\r' || cp == '\t' || cp == 0xA0 || cp == 0x2028 || cp == 0x2029) return -1;
  if (cp == 0xFE0F || cp == 0xFE0E || cp == 0x200D || cp == 0x200B || cp == 0x200E || cp == 0x200F || cp == 0x2068 || cp == 0x2069 ||
      cp == 0x202A || cp == 0x202C || (cp >= 0x1F3FB && cp <= 0x1F3FF) || cp < 0x20) return -2;
  if (cp == 0x2018 || cp == 0x2019) cp = '\'';
  if (cp == 0x201C || cp == 0x201D || cp == 0x201E) cp = '"';
  if (cp == 0x2013 || cp == 0x2014) cp = '-';
  if (cp == 0x2764 || cp == 0x1F496 || cp == 0x1F495 || cp == 0x1F497 || cp == 0x1F49C || cp == 0x1F499 || cp == 0x1F49A ||
      cp == 0x1F9E1 || cp == 0x1F49B || cp == 0x1F90D || cp == 0x1F5A4 || cp == 0x1F970 || cp == 0x1F60D || cp == 0x1F618) cp = 0x2665;
  else if (cp == 0x2B50 || cp == 0x1F31F || cp == 0x2728) cp = 0x2605;
  else if (cp == 0x1F3B5 || cp == 0x1F3B6) cp = 0x266B;
  else if (cp == 0x2705 || cp == 0x2714) cp = 0x2713;
  else if ((cp >= 0x1F300 && cp <= 0x1FAFF) || (cp >= 0x2600 && cp <= 0x27BF)) { int g = findGlyph(cp); return g >= 0 ? g : findGlyph(0x263A); }
  int g = findGlyph(cp);
  return g >= 0 ? g : findGlyph('?');
}
template <typename S> static void putGlyph(S &s, int cap, int g, uint8_t seg) {
  const Glyph &G = FONT[g];
  for (int c = 0; c < G.w && s.n < cap - 1; c++) {
    uint16_t bits = 0, m = (uint16_t)(1u << (15 - (G.x0 + c)));
    for (int r = 0; r < 16; r++) if (G.rows[r] & m) bits |= (uint16_t)(1u << r);
    s.col[s.n] = bits; s.seg[s.n] = seg; s.n++;
  }
  if (s.n < cap) { s.col[s.n] = 0; s.seg[s.n] = seg; s.n++; }   // the gap after a letter
}
template <typename S> static void putGap(S &s, int cap, int w, uint8_t seg) {
  while (w-- > 0 && s.n < cap) { s.col[s.n] = 0; s.seg[s.n] = seg; s.n++; }
}
static bool inWord = false;
static void wordEnd() {
  if (!inWord) return;
  inWord = false;
  Word &w = words[nWords - 1];
  int e = text.n;
  while (e > w.s && text.col[e - 1] == 0) e--;   // without the gap after the last letter
  w.w = (int16_t)(e - w.s);
  if (w.w <= 0) nWords--;
}
// adds UTF-8 text; maxCp > 0 cuts it after that many characters (with "…")
static void addText(const char *s, uint8_t seg, int maxCp = 0) {
  const uint8_t *p = (const uint8_t *)s;
  int cps = 0;
  bool space = false;
  while (*p && text.n < STRIP_MAX - 24) {
    uint32_t cp = utf8Next(p);
    int g = glyphFor(cp);
    if (g == -2) continue;
    if (g == -1) { space = true; continue; }
    if (maxCp > 0 && cps >= maxCp) {
      wordEnd();
      putGap(text, STRIP_MAX, 1, seg);
      int e = findGlyph(0x2026);
      if (e >= 0) putGlyph(text, STRIP_MAX, e, seg);
      break;
    }
    if (space && text.n > 0) { wordEnd(); putGap(text, STRIP_MAX, 4, seg); }
    space = false;
    if (!inWord && nWords < WORD_MAX) { inWord = true; words[nWords].s = (int16_t)text.n; words[nWords].w = 0; nWords++; }
    putGlyph(text, STRIP_MAX, g, seg);
    cps++;
  }
  wordEnd();
}
static void addMark(uint32_t cp, uint8_t seg) {   // a separator: not a word of its own
  wordEnd();
  putGap(text, STRIP_MAX, 4, seg);
  int g = findGlyph(cp);
  if (g >= 0) putGlyph(text, STRIP_MAX, g, SG_MARK);
  putGap(text, STRIP_MAX, 3, seg);
}

// ---------------------------------------------------------------- reading the strip
struct Tex { const uint16_t *col; const uint8_t *seg; int n, lo, hi; bool bold; };
static Tex texOf(const Strip &s) { Tex t = { s.col, s.seg, s.n, 0, s.n, cfg.bold != 0 }; return t; }
static Tex texOf(const Small &s) { Tex t = { s.col, s.seg, s.n, 0, s.n, cfg.bold != 0 }; return t; }
static inline int texBit(const Tex &t, int i, int r) {
  if (i < t.lo || i >= t.hi || (unsigned)r > 15u) return 0;
  uint16_t c = t.col[i];
  if (t.bold && i > t.lo) c |= t.col[i - 1];
  return (c >> r) & 1;
}
static inline float texCov(const Tex &t, float u, float v) {   // how much of a point is letter (bilinear: soft edges)
  float fu = u - 0.5f, fv = v - 0.5f;
  int iu = (int)floorf(fu), iv = (int)floorf(fv);
  if (iu < t.lo - 1 || iu >= t.hi || iv < -1 || iv > 15) return 0.f;
  float au = fu - iu, av = fv - iv;
  int a = texBit(t, iu, iv), b = texBit(t, iu + 1, iv), c = texBit(t, iu, iv + 1), d = texBit(t, iu + 1, iv + 1);
  if (!(a | b | c | d)) return 0.f;
  float top = a + (b - a) * au, bot = c + (d - c) * au;
  return top + (bot - top) * av;
}
static inline int texSeg(const Tex &t, float u) {
  int i = (int)floorf(u);
  if (i < 0) i = 0;
  if (i >= t.n) i = t.n - 1;
  return i >= 0 ? t.seg[i] : SG_TEXT;
}

// ---------------------------------------------------------------- the look of a notification
struct Look {
  uint8_t mode;
  Col accent, accent2;   // the app's colour, and a deeper one next to it
  float t;               // time (colours that move)
  float glintX;          // the shine's place across the panel; < -50: none
};
static Look look;
static Col frontCol(int seg, float u) {
  switch (look.mode) {
    case CM_APP:
      if (seg == SG_TEXT) return cmix(col(1, 1, 1), look.accent, 0.14f);
      if (seg == SG_APP) return cmix(look.accent, col(1, 1, 1), 0.25f);
      return look.accent;
    case CM_RAINBOW: return hsv(u * 0.017f - look.t * 0.09f, seg == SG_TEXT ? 0.62f : 0.95f, 1.f);
    case CM_WHITE: return seg == SG_TEXT ? col(1, 1, 1) : col(0.8f, 0.9f, 1.f);
    default: {
      int p = look.mode - CM_FIRE;
      float w = 0.5f + 0.5f * sinf(u * 0.11f - look.t * 1.3f);
      return palAt(p, (seg == SG_TEXT ? 0.68f : 0.8f) + 0.3f * w);
    }
  }
}
static Col sideCol(int seg, float u) {
  switch (look.mode) {
    case CM_APP: return seg == SG_TEXT ? cmul(look.accent, 0.5f) : cmul(look.accent2, 0.6f);
    case CM_RAINBOW: return hsv(u * 0.017f - look.t * 0.09f + 0.12f, 1.f, 0.5f);
    case CM_WHITE: return col(0.22f, 0.28f, 0.42f);
    default: return palAt(look.mode - CM_FIRE, 0.38f);
  }
}
static Col backCol(int seg, float u) { return cmul(sideCol(seg, u), 1.2f); }

// light from the upper left, in front
constexpr float LX = -0.35f, LY = -0.55f, LZ = -0.76f;
static inline Col shine(Col f, float sx, float sy, float k) {   // the glint: a band that sweeps across
  if (look.glintX < -50.f) return f;
  float g = sx + sy * 0.6f - look.glintX;
  g = 1.f - g * g * 0.16f;
  if (g <= 0.f) return f;
  g = g * g * 0.7f * k;
  return cadd(f, col(g, g, g));
}
static inline void put(int x, int y, Col premul, float a, float alpha) {
  if (a <= 0.f) return;
  Col &d = img[y][x];
  float k = a * alpha;
  d = cadd(cmul(d, 1.f - k), cmul(premul, alpha));
}

// ---------------------------------------------------------------- 3D: a slab of letters, any way round
// object space: x along the strip (u = x + u0), y down (v = y + VC), z from the front face (0) to the back (E).
// world = M * (s * object) + t; the eye at (0, 0, -CAMD), the panel at z = 0 (1:1 there).
struct Pose { float m[9], tx, ty, tz, s; };
static Pose pose(float yaw, float pitch, float roll, float tx = 0, float ty = 0, float tz = 0, float s = 1) {
  Pose p;
  float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch), cr = cosf(roll), sr = sinf(roll);
  p.m[0] = cy * cr + sy * sp * sr;  p.m[1] = -cy * sr + sy * sp * cr; p.m[2] = sy * cp;
  p.m[3] = cp * sr;                 p.m[4] = cp * cr;                  p.m[5] = -sp;
  p.m[6] = -sy * cr + cy * sp * sr; p.m[7] = sy * sr + cy * sp * cr;  p.m[8] = cy * cp;
  p.tx = tx; p.ty = ty; p.tz = tz; p.s = s;
  return p;
}
static void slab(const Tex &T, float u0, const Pose &P, float E, float alpha = 1.f) {
  const float *m = P.m;
  float is = 1.f / P.s;
  float cx = -P.tx, cy = -P.ty, cz = -CAMD - P.tz;
  float ox = (m[0] * cx + m[3] * cy + m[6] * cz) * is;
  float oy = (m[1] * cx + m[4] * cy + m[7] * cz) * is;
  float oz = (m[2] * cx + m[5] * cy + m[8] * cz) * is;
  float dif = -(m[2] * LX + m[5] * LY + m[8] * LZ);     // the front's normal (object -z) against the light
  float lumF = clampf((0.4f + 0.6f * fmaxf(dif, 0.f)) / 0.856f, 0.3f, 1.12f);
  float lumB = clampf((0.4f + 0.6f * fmaxf(-dif, 0.f)) / 0.856f, 0.3f, 1.1f);
  float faceOn = fabsf(m[8]);                           // 1 facing us: the shine is strongest then
  for (int y = 0; y < N; y++) {
    float sy = y + 0.5f - 8.f;
    for (int x = 0; x < N; x++) {
      float sx = x + 0.5f - 8.f;
      float dx = (m[0] * sx + m[3] * sy + m[6] * CAMD) * is;
      float dy = (m[1] * sx + m[4] * sy + m[7] * CAMD) * is;
      float dz = (m[2] * sx + m[5] * sy + m[8] * CAMD) * is;
      if (dz > -1e-4f && dz < 1e-4f) continue;
      float inv = 1.f / dz, tf = -oz * inv, tb = (E - oz) * inv;
      bool front = dz > 0.f;
      float t0 = front ? tf : tb, t1 = front ? tb : tf;
      if (t1 <= 0.f) continue;
      if (t0 < 0.f) t0 = 0.f;
      float u = ox + dx * t0 + u0, v = oy + dy * t0 + VC;
      float cov = texCov(T, u, v), a = 0.f;
      Col o = col(0, 0, 0);
      if (cov > 0.004f) {
        int sg = texSeg(T, u);
        Col f = front ? shine(cmul(frontCol(sg, u), lumF), sx, sy, faceOn) : cmul(backCol(sg, u), lumB);
        o = cmul(f, cov);
        a = cov;
      }
      if (a < 0.97f && E > 0.05f) {                     // inside the slab: the letters' sides
        float dl = sqrtf(dx * dx + dy * dy + dz * dz), len = (t1 - t0) * dl;
        if (len > 24.f) len = 24.f;
        int ns = (int)(len * 1.8f) + 1;
        if (ns > 12) ns = 12;
        float st = len / dl / ns;
        for (int k = 0; k < ns; k++) {
          float tt = t0 + st * (k + 0.6f);
          float pu = ox + dx * tt + u0, pv = oy + dy * tt + VC;
          if (texBit(T, (int)floorf(pu), (int)floorf(pv))) {
            float zf = clamp01((oz + dz * tt) / E);
            if (!front) zf = 1.f - zf;
            Col sc = cmul(sideCol(texSeg(T, pu), pu), 1.f - 0.55f * zf);
            o = cadd(o, cmul(sc, 1.f - a));
            a = 1.f;
            break;
          }
        }
      }
      put(x, y, o, a, alpha);
    }
  }
}

// ---------------------------------------------------------------- 3D: a drum (the text runs round it)
static void drum(const Tex &T, float c, float R, float tilt, float alpha = 1.f) {
  float ct = cosf(tilt), st = sinf(tilt);
  float Z = -CAMD - R, oy = Z * st, oz = Z * ct;       // the eye, seen from the drum's middle (turned by the tilt)
  for (int y = 0; y < N; y++) {
    float sy = y + 0.5f - 8.f;
    for (int x = 0; x < N; x++) {
      float sx = x + 0.5f - 8.f;
      float dx = sx, dy = sy * ct + CAMD * st, dz = -sy * st + CAMD * ct;
      float A = dx * dx + dz * dz, B = 2.f * dz * oz, Cc = oz * oz - R * R;
      float disc = B * B - 4.f * A * Cc;
      if (disc < 0.f) continue;
      float t = (-B - sqrtf(disc)) / (2.f * A);
      float hx = dx * t, hy = oy + dy * t, hz = oz + dz * t;
      if (hy < -8.5f || hy > 8.5f) continue;           // above or below the drum
      float face = clamp01(-hz / R);                   // 1: facing us
      float th = asinf(clampf(hx / R, -1.f, 1.f));
      float u = c + th * R, v = hy + VC;
      float rim = fabsf(hy) > 7.6f ? 0.22f : 0.f;      // its top and bottom edges
      Col body = cmul(look.accent, (0.03f + rim) * face);
      float cov = texCov(T, u, v);
      Col o = body;
      if (cov > 0.004f) {
        float g = th + 0.38f;
        float spec = fmaxf(0.f, 1.f - g * g * 12.f) * 0.5f;
        Col f = cmul(frontCol(texSeg(T, u), u), 0.3f + 0.75f * sqrtf(face));
        f = cadd(f, col(spec, spec, spec));
        o = cmix(body, f, cov);
      }
      put(x, y, o, 1.f, alpha);
    }
  }
}

// ---------------------------------------------------------------- 3D: a waving flag
static void wave(const Tex &T, float c, float amp, float t, float E, float alpha = 1.f) {
  float bob = amp * 0.22f * sinf(1.1f * t);
  for (int x = 0; x < N; x++) {
    float sx = x + 0.5f - 8.f;
    float p1 = 0.42f * (x + 0.5f) - 2.5f * t, p2 = 0.95f * (x + 0.5f) - 1.4f * t + 1.f;
    float z = amp * (sinf(p1) + 0.3f * sinf(p2));
    float slope = amp * (0.42f * cosf(p1) + 0.285f * cosf(p2));   // dz/dx
    float s = CAMD / (CAMD + z);
    float u = sx / s + c;
    float lum = clampf(0.88f - slope * 0.5f, 0.3f, 1.15f);
    float ex = 0.5f + 0.32f * slope, ey = 0.42f;                     // which way the block's body shows
    for (int y = 0; y < N; y++) {
      float sy = y + 0.5f - 8.f - bob;
      float v = sy / s + VC;
      float cov = texCov(T, u, v), a = 0.f;
      Col o = col(0, 0, 0);
      if (cov > 0.004f) { o = cmul(shine(cmul(frontCol(texSeg(T, u), u), lum), sx, sy, 1.f), cov); a = cov; }
      if (a < 0.97f && E > 0) {
        for (int k = 1; k <= E * 2; k++) {
          float pu = u - ex * k * 0.5f, pv = v - ey * k * 0.5f;
          if (texBit(T, (int)floorf(pu), (int)floorf(pv))) {
            Col sc = cmul(sideCol(texSeg(T, pu), pu), (1.f - 0.5f * k / (E * 2.f)) * clampf(0.75f + 0.3f * slope, 0.4f, 1.f));
            o = cadd(o, cmul(sc, 1.f - a));
            a = 1.f;
            break;
          }
        }
      }
      put(x, y, o, a, alpha);
    }
  }
}

// ---------------------------------------------------------------- 3D: a twisting ribbon
static void twist(const Tex &T, float c, float amp, float t, float alpha = 1.f) {
  for (int x = 0; x < N; x++) {
    float sx = x + 0.5f - 8.f;
    float a = amp * sinf(0.24f * (x + 0.5f) - 1.7f * t);
    float ca = cosf(a), sa = sinf(a);
    float lum = 0.25f + 0.75f * fabsf(ca);
    float g = a + 0.42f, spec = fmaxf(0.f, 1.f - g * g * 9.f) * 0.45f;
    for (int y = 0; y < N; y++) {
      float sy = y + 0.5f - 8.f;
      float den = CAMD * ca - sy * sa;
      if (den > -0.6f && den < 0.6f) continue;
      float r = sy * CAMD / den;                       // where on the ribbon (across it) this pixel looks
      if (r < -8.5f || r > 8.5f) continue;
      float Zr = r * sa, u = sx * (CAMD + Zr) / CAMD + c, v = r + VC;
      float rim = fabsf(r) > 7.7f ? 0.25f : 0.f;
      Col o = cmul(ca >= 0 ? look.accent : look.accent2, (0.035f + rim) * fabsf(ca));
      float cov = texCov(T, u, v);
      if (cov > 0.004f) {
        Col f = ca >= 0 ? cmul(frontCol(texSeg(T, u), u), lum) : cmul(backCol(texSeg(T, u), u), lum);
        o = cmix(o, cadd(f, col(spec, spec, spec)), cov);
      }
      put(x, y, o, 1.f, alpha);
    }
  }
}

// ---------------------------------------------------------------- sparks, rings, stars
struct Spark { float x, y, vx, vy, life, max; Col c; };
constexpr int SPARKS = 48;
static Spark sparks[SPARKS];
static void spark(float x, float y, float vx, float vy, float life, Col c) {
  for (int i = 0; i < SPARKS; i++)
    if (sparks[i].life <= 0.f) { sparks[i] = { x, y, vx, vy, life, life, c }; return; }
}
static void burst(float x, float y, int n, float v0, Col c) {
  for (int i = 0; i < n; i++) {
    float a = frand() * 6.2831853f, v = v0 * (0.4f + 0.8f * frand());
    spark(x, y, cosf(a) * v, sinf(a) * v, 0.4f + 0.6f * frand(), cmix(c, col(1, 1, 1), frand() * 0.6f));
  }
}
static void sparksDraw(float dt) {
  for (int i = 0; i < SPARKS; i++) {
    Spark &s = sparks[i];
    if (s.life <= 0.f) continue;
    s.life -= dt;
    s.x += s.vx * dt; s.y += s.vy * dt;
    s.vx *= 1.f - 1.8f * dt; s.vy = s.vy * (1.f - 1.8f * dt) + 9.f * dt;
    splat(s.x, s.y, cmul(s.c, clamp01(s.life / s.max) * 0.9f));
  }
}
static void ringDraw(float r, Col c) {          // a shock ring round the middle
  if (r <= 0.f) return;
  for (int y = 0; y < N; y++)
    for (int x = 0; x < N; x++) {
      float dx = x + 0.5f - 8.f, dy = y + 0.5f - 8.f, d = sqrtf(dx * dx + dy * dy) - r;
      if (d > -1.2f && d < 1.2f) addPx(x, y, cmul(c, 1.f - fabsf(d) / 1.2f));
    }
}
struct Star { float x, y, z; };
static Star stars[20];
static bool starsInit = false;
static void starsDraw(float dt, float speed, float bright, Col tint) {
  if (!starsInit) { for (auto &s : stars) { s.x = frand() * 2 - 1; s.y = frand() * 2 - 1; s.z = 0.1f + frand(); } starsInit = true; }
  for (auto &s : stars) {
    s.z -= dt * speed;
    if (s.z < 0.06f) { s.x = frand() * 2 - 1; s.y = frand() * 2 - 1; s.z = 1.f; }
    float px = 8.f + s.x / s.z * 3.2f, py = 8.f + s.y / s.z * 3.2f;
    if (px < 0 || py < 0 || px >= N || py >= N) { s.z = 0.f; continue; }
    float b = bright * clamp01(1.2f - s.z);
    splat(px, py, cmul(cmix(col(1, 1, 1), tint, 0.5f), b));
  }
}

// ---------------------------------------------------------------- icons (16 rows; '#' lit), drawn as solid blocks
enum { IC_BELL, IC_PHONE, IC_BUBBLE, IC_MAIL, IC_CAL, IC_HEART, IC_STAR, IC_PIN, IC_COIN, IC_NEWS, IC_N };
static const char *const ICONS[IC_N][16] = {
  { "", "", "      #", "    #####", "   #######", "  #########", "  #########", "  #########", "  #########", " ###########",
    "#############", "#############", "", "     ###", "      #", "" },                                                   // BELL
  { "", " ###", "#####", "#####", "#####", " ####", " ####", "  ####", "   ####", "    ####    ##", "     #########",
    "      ########", "        ######", "          ###", "", "" },                                                    // PHONE
  { "", "  #########", " ###########", "#############", "#############", "##..##..##..#", "##..##..##..#", "#############",
    "#############", " ###########", "  #########", "  ###", "  ##", "  #", "", "" },                                     // BUBBLE
  { "", "", "", "##############", "###........###", "#.##......##.#", "#..##....##..#", "#...######...#", "#............#",
    "#............#", "#............#", "##############", "", "", "", "" },                                            // MAIL
  { "", "  #     #", "#############", "#############", "#...........#", "#.##.##.##..#", "#.##.##.##..#", "#...........#",
    "#.##.##.##..#", "#.##.##.##..#", "#...........#", "#############", "", "", "", "" },                              // CALENDAR
  { "", "", " ###   ###", "##### #####", "###########", "###########", "###########", " #########", "  #######",
    "   #####", "    ###", "     #", "", "", "", "" },                                                                // HEART
  { "", "      #", "      #", "     ###", "     ###", "#############", " ###########", "  #########", "   #######",
    "  #########", "  ####.####", " ###     ###", " #         #", "", "", "" },                                      // STAR
  { "", "   #####", "  #######", " ####.####", " ###...###", " ####.####", "  #######", "  #######", "   #####",
    "   #####", "    ###", "    ###", "     #", "", "", "" },                                                         // PIN
  { "", "   #####", "  #######", " ##.....##", "##..###..##", "##.##....##", "##..##...##", "##.##....##", "##..###..##",
    " ##.....##", "  #######", "   #####", "", "", "", "" },                                                         // COIN (€)
  { "", "", "#############", "#...........#", "#.#####.###.#", "#.#####.....#", "#.#####.###.#", "#...........#",
    "#.#########.#", "#...........#", "#.#########.#", "#############", "", "", "", "" },                            // NEWS
};
static void iconBuild(int ic) {
  icon.n = 0;
  int w = 0;
  for (int r = 0; r < 16; r++) { int l = (int)strlen(ICONS[ic][r]); if (l > w) w = l; }
  for (int c = 0; c < w && icon.n < 40; c++) {
    uint16_t bits = 0;
    for (int r = 0; r < 16; r++) {
      int rr = r + 1;                               // the icons sit a row lower (glyph rows 1-15 -> panel 0-14)
      if ((int)strlen(ICONS[ic][r]) > c && ICONS[ic][r][c] == '#' && rr < 16) bits |= (uint16_t)(1u << rr);
    }
    icon.col[icon.n] = bits; icon.seg[icon.n] = SG_WHO; icon.n++;
  }
}
static void letterBuild(const char *s) {        // a word's first letter as the intro (IN_LETTER), or digits (the badge)
  icon.n = 0;
  const uint8_t *p = (const uint8_t *)s;
  while (*p) {
    int g = glyphFor(utf8Next(p));
    if (g >= 0) { putGlyph(icon, 40, g, SG_WHO); break; }
  }
  if (icon.n > 1) icon.n--;                      // without the gap after it
}

// ---------------------------------------------------------------- apps: colours and icons
struct AppLook { const char *id; uint32_t rgb; uint8_t icon; };
static const AppLook APP_LOOKS[] = {
  { "net.whatsapp.WhatsApp", 0x25D366, IC_BUBBLE }, { "net.whatsapp.WhatsAppSMB", 0x25D366, IC_BUBBLE },
  { "com.apple.MobileSMS", 0x34C759, IC_BUBBLE }, { "com.apple.mobilephone", 0x30D158, IC_PHONE },
  { "com.apple.facetime", 0x30D158, IC_PHONE }, { "com.apple.mobilemail", 0x0A84FF, IC_MAIL },
  { "com.apple.mobilecal", 0xFF3B30, IC_CAL }, { "com.apple.reminders", 0xFF9F0A, IC_BELL },
  { "com.apple.mobiletimer", 0xFF9F0A, IC_BELL }, { "com.apple.Health", 0xFF2D55, IC_HEART },
  { "com.apple.news", 0xFF375F, IC_NEWS }, { "com.apple.Passbook", 0xFFD60A, IC_COIN },
  { "com.apple.findmy", 0x30D158, IC_PIN }, { "com.apple.Maps", 0x30B0C7, IC_PIN },
  { "ph.telegra.Telegraph", 0x2AABEE, IC_BUBBLE }, { "org.whispersystems.signal", 0x3A76F0, IC_BUBBLE },
  { "com.facebook.Messenger", 0x0084FF, IC_BUBBLE }, { "com.burbn.instagram", 0xE1306C, IC_HEART },
  { "com.facebook.Facebook", 0x1877F2, IC_BELL }, { "com.google.Gmail", 0xEA4335, IC_MAIL },
  { "com.microsoft.Office.Outlook", 0x0078D4, IC_MAIL }, { "com.microsoft.skype.teams", 0x6264A7, IC_BUBBLE },
  { "com.tinyspeck.chatlyio", 0xE01E5A, IC_BUBBLE }, { "com.hammerandchisel.discord", 0x5865F2, IC_BUBBLE },
  { "com.atebits.Tweetie2", 0xE7E9EA, IC_BELL }, { "com.zhiliaoapp.musically", 0x25F4EE, IC_STAR },
  { "com.toyopagroup.picaboo", 0xFFFC00, IC_BUBBLE }, { "com.google.ios.youtube", 0xFF0000, IC_STAR },
  { "com.spotify.client", 0x1DB954, IC_STAR }, { "com.reddit.Reddit", 0xFF4500, IC_NEWS },
  { "com.linkedin.LinkedIn", 0x0A66C2, IC_BELL }, { "com.netflix.Netflix", 0xE50914, IC_STAR },
  { "com.ubercab.UberClient", 0xE7E9EA, IC_PIN }, { "com.amazon.Amazon", 0xFF9900, IC_BELL },
  { "com.google.Maps", 0x34A853, IC_PIN }, { "com.vinted.vinted", 0x09B1BA, IC_BELL },
};
static const uint32_t CAT_RGB[12] = { 0xB8C8FF, 0x30D158, 0xFF453A, 0xFF9F0A, 0x40C8E0, 0xFF3B30, 0x0A84FF, 0xFF9500,
                                      0xFF2D55, 0xFFD60A, 0x30B0C7, 0xBF5AF2 };
static const uint8_t CAT_ICON[12] = { IC_BELL, IC_PHONE, IC_PHONE, IC_PHONE, IC_BUBBLE, IC_CAL, IC_MAIL, IC_NEWS, IC_HEART,
                                      IC_COIN, IC_PIN, IC_STAR };
static void appLook(const char *bundle, uint8_t cat, Col &accent, int &ic) {
  if (cat > 11) cat = 0;
  accent = hexc(CAT_RGB[cat]);
  ic = CAT_ICON[cat];
  for (const AppLook &a : APP_LOOKS)
    if (bundle && !strcmp(bundle, a.id)) {
      accent = hexc(a.rgb);
      if (cat != 1 && cat != 2 && cat != 3) ic = a.icon;   // calls keep the phone
      return;
    }
  if (bundle && bundle[0] && cat == 0) {         // an app we don't know: its own colour, from its name
    uint32_t h = 2166136261u;
    for (const char *p = bundle; *p; p++) h = (h ^ (uint8_t)*p) * 16777619u;
    accent = hsv((h & 1023) / 1024.f, 0.75f, 1.f);
  }
}

// ---------------------------------------------------------------- a notification, from start to end
struct NoteIn {
  uint32_t uid;
  uint8_t cat;
  char app[32], bundle[64], title[104], msg[404];
};
enum { PH_OFF, PH_INTRO, PH_BODY, PH_GAP, PH_OUT, PH_CALL };
struct Play {
  uint8_t phase, style, pass, iconKind;
  float pt;                   // time in this phase
  float reach, bodyLen;       // scrolling: how far either side of the middle shows; the body's length (s)
  float wordT[WORD_MAX + 1];  // word styles: when each word starts
  int wordFirst, wordLast;    // the words shown
  float callT;                // a call: time ringing
  int callStage;
  bool callEnded;
  NoteIn note;
};
static Play play;
static float wordIn() { return play.style == ST_ZOOM ? 0.55f : 0.42f; }
static float wordOut() { return play.style == ST_ZOOM ? 0.38f : 0.3f; }
static float wordHold(int w) {
  float sp = speedPx(), base = 0.25f + 2.6f / (1.f + cfg.speed * 0.55f);
  return w > 14 ? base * 0.6f + 0.6f + (w - 14) / sp : base;
}
static bool wordStyle(int s) { return s == ST_ZOOM || s == ST_FLIP; }
static void bodyPlan() {
  float sp = speedPx();
  if (wordStyle(play.style)) {
    float t = 0.f;
    for (int i = play.wordFirst; i < play.wordLast; i++) { play.wordT[i - play.wordFirst] = t; t += wordIn() + wordHold(words[i].w) + wordOut(); }
    play.wordT[play.wordLast - play.wordFirst] = t;
    play.bodyLen = t;
  } else {
    play.reach = play.style == ST_DRUM ? 11.f * 1.5708f + 1.f : 10.f;
    play.bodyLen = (text.n + 2.f * play.reach) / sp;
  }
}
static int pickStyle() {
  if (cfg.style > ST_AUTO && cfg.style < ST_N) return cfg.style;
  int opts[ST_N], n = 0;
  for (int s = ST_BLOCKS; s < ST_N; s++) if (cfg.autoMask & (1 << s)) opts[n++] = s;
  if (!n) return ST_BLOCKS;
  static int last = -1;
  int k = (int)(frand() * n) % n;
  if (n > 1 && opts[k] == last) k = (k + 1 + (int)(frand() * (n - 1)) % (n - 1)) % n;   // not the same one twice
  last = opts[k];
  return last;
}
static void textBuild(const NoteIn &nt, bool forCall) {
  text.n = 0; nWords = 0; inWord = false;
  const char *who = nt.title[0] ? nt.title : nt.app;
  int sh = forCall ? SH_WHO : cfg.show;
  if (sh == SH_APP) { addText(nt.app, SG_WHO); return; }
  if (sh == SH_ALL && nt.app[0] && strcmp(nt.app, who)) { addText(nt.app, SG_APP); addMark(0x2022, SG_APP); }
  addText(who, SG_WHO);
  if (sh == SH_WHO || !nt.msg[0]) return;
  addMark(0x2022, SG_WHO);
  addText(nt.msg, SG_TEXT, cfg.maxChars);
}
static void lookSet(const NoteIn &nt) {
  int ic;
  appLook(nt.bundle, nt.cat, look.accent, ic);
  play.iconKind = (uint8_t)ic;
  float h = hueOf(look.accent);
  float mx = fmaxf(look.accent.r, fmaxf(look.accent.g, look.accent.b));
  look.accent2 = mx > 0.f && (look.accent.r + look.accent.g + look.accent.b) / 3.f > 0.85f * mx ? col(0.3f, 0.36f, 0.55f) : hsv(h + 0.07f, 1.f, 0.85f);
  look.mode = cfg.colors < CM_N ? cfg.colors : CM_APP;
  look.glintX = -99.f;
}
// starts a notification (or a call: rings until callEnd())
static void start(const NoteIn &nt, bool call = false) {
  play.note = nt;
  lookSet(nt);
  textBuild(nt, call);
  play.style = (uint8_t)pickStyle();
  if (call) play.style = ST_BLOCKS;
  play.wordFirst = 0; play.wordLast = nWords;
  if (cfg.intro == IN_LETTER) letterBuild(nt.app[0] ? nt.app : nt.title);
  else iconBuild(play.iconKind);
  bodyPlan();
  play.pass = 0;
  play.pt = 0.f;
  play.callT = 0.f; play.callStage = 0; play.callEnded = false;
  play.phase = call ? PH_CALL : cfg.intro != IN_NONE ? PH_INTRO : PH_BODY;
}
static void callEnd() { if (play.phase == PH_CALL) play.callEnded = true; }
static bool active() { return play.phase != PH_OFF; }
static void stop() { play.phase = PH_OFF; }

// ---- the pieces
static float glintAt(float t) {                  // a sweep every 2.6 s, from left to right
  if (!cfg.glint) return -99.f;
  float p = fmodf(t, 2.6f) / 2.6f;
  return -16.f + 40.f * p;
}
static void drawIntro(float pt, float dt) {      // 1.6 s: the icon spins in as a solid block, a ring, sparks, away
  float mf = motionF();
  Tex T = texOf(icon);
  float u0 = icon.n * 0.5f;
  Pose P;
  float alpha = 1.f;
  if (pt < 0.85f) {
    float e = ease3o(pt / 0.85f);
    P = pose((1.f - e) * 6.2831853f * (0.9f + 0.4f * mf), (1.f - e) * 0.5f, 0.f, 0, 0, 60.f * (1.f - e));
  } else if (pt < 1.3f) {
    float p = (pt - 0.85f) / 0.45f, k = sinf(p * 3.1415927f);
    P = pose(0.35f * mf * sinf(p * 6.2831853f) * (1.f - p), -0.15f * k, 0.f, 0, 0, -3.f * k);
  } else {
    float p = clamp01((pt - 1.3f) / 0.3f);
    P = pose(0.6f * p, 0.f, 0.f, 0, 0, -18.f * ease3i(p));
    alpha = 1.f - p * p;
  }
  look.glintX = pt > 0.85f && pt < 1.3f ? glintAt((pt - 0.85f) * 2.6f / 0.45f) : -99.f;
  slab(T, u0, P, 3.f, alpha);
  static bool boomed = false;
  if (pt < 0.85f) boomed = false;
  if (pt >= 0.85f && !boomed) { boomed = true; burst(8.f, 8.f, 14, 13.f, look.accent); }
  if (pt > 0.85f && pt < 1.6f) { float p = (pt - 0.85f) / 0.75f; ringDraw(1.5f + 13.f * p, cmul(look.accent, 0.8f * (1.f - p))); }
}
// a scrolling style: c = the strip column at the panel's middle
static void drawScroll(int style, float c, float t, float alpha) {
  Tex T = texOf(text);
  float mf = motionF(), E = (float)cfg.depth;
  look.glintX = glintAt(t);
  switch (style) {
    case ST_DRUM: drum(T, c, 11.f, 0.2f * mf * sinf(0.55f * t), alpha); break;
    case ST_WAVE: wave(T, c, 2.6f * mf, t, E, alpha); break;
    case ST_TWIST: twist(T, c, (0.36f + 0.3f * sinf(0.45f * t)) * mf, t, alpha); break;
    default: {
      Pose P = pose(0.42f * mf * sinf(0.8f * t), 0.22f * mf * sinf(0.6f * t + 1.3f), 0.04f * mf * sinf(0.5f * t), 0, 0, 0);
      slab(T, c, P, E, alpha);
    }
  }
}
// a word style: word i at time wt within it
static void drawWord(int i, float wt, float tAll) {
  const Word &w = words[i];
  Tex T = texOf(text);
  T.lo = w.s; T.hi = w.s + w.w;
  float mf = motionF(), E = (float)cfg.depth + 0.5f, din = wordIn(), hold = wordHold(w.w), dout = wordOut();
  float cmid = floorf(w.s + w.w * 0.5f + 0.5f), c = cmid;
  if (w.w > 14) {                                   // wider than the panel: it slides along while it's held
    float a = w.s + 7.f, b = w.s + w.w - 7.f, sp = speedPx(), ht = wt - din - 0.3f;
    c = ht <= 0.f ? a : fminf(b, a + ht * sp);
  }
  int dir = (i & 1) ? -1 : 1;
  Pose P;
  float alpha = 1.f;
  look.glintX = -99.f;
  if (play.style == ST_ZOOM) {
    if (wt < din) {
      float e = ease3o(wt / din);
      P = pose(dir * (1.f - e) * 3.1415927f * (0.6f + 0.5f * mf), (1.f - e) * 0.35f * dir, (1.f - e) * 0.5f * dir, 0, 0, 70.f * (1.f - e));
    } else if (wt < din + hold) {
      float h = wt - din;
      P = pose(0.12f * mf * sinf(h * 2.2f) * dir, 0.06f * mf * sinf(h * 1.7f), 0.f);
      if (h < 0.18f) { P.tz = 1.5f * sinf(h / 0.18f * 3.1415927f); }   // lands with a little bump
      look.glintX = glintAt(h + 0.4f);
    } else {
      float p = clamp01((wt - din - hold) / dout), e = ease3i(p);
      P = pose(-dir * e * 0.9f, 0.f, 0.f, 0, 0, -17.f * e);
      alpha = 1.f - p * p;
    }
  } else {                                          // FLIP: about the horizontal axis (every third word: the upright one)
    bool upright = (i % 3) == 2;
    float ang;
    if (wt < din) ang = -1.5707963f * (1.f - easeBack(wt / din));
    else if (wt < din + hold) ang = 0.f;
    else ang = 1.5707963f * ease3i((wt - din - hold) / dout);
    if (wt >= din && wt < din + hold) look.glintX = glintAt(wt - din + 0.3f);
    P = upright ? pose(ang * dir, 0.08f * mf, 0.f) : pose(0.1f * mf * sinf(tAll * 0.9f), ang, 0.f);
  }
  slab(T, c, P, E, alpha);
  static int landed = -1;                            // dust when a word lands
  if (play.style == ST_ZOOM && wt >= din && landed != i) { landed = i; burst(8.f, 12.f, 6, 7.f, cmul(look.accent, 0.7f)); }
}
static void drawBackdrop(float t, float dt, float boost) {
  if (cfg.backdrop == BK_STARS) starsDraw(dt, 0.25f + 1.8f * boost, 0.16f + 0.2f * boost, look.accent);
  else if (cfg.backdrop == BK_GLOW) {
    float b = 0.05f + 0.03f * sinf(t * 1.3f) + 0.08f * boost;
    for (int y = 0; y < N; y++)
      for (int x = 0; x < N; x++) {
        float dx = (x + 0.5f - 8.f) / 8.f, dy = (y + 0.5f - 8.f) / 8.f, d = dx * dx + dy * dy;
        addPx(x, y, cmul(look.accent, b * clamp01(1.3f - d) * clamp01(1.3f - d)));
      }
  }
}
static void drawCall(float t, float dt) {        // the handset shakes in bursts with rings; then the caller's name
  Tex T = texOf(icon);
  if (play.callStage == 0) {
    float cyc = fmodf(play.pt, 2.2f);
    float shake = cyc < 1.1f ? sinf(cyc * 38.f) * 0.32f * (1.f - cyc / 1.1f * 0.3f) : 0.f;
    float bump = cyc < 1.1f ? 1.f + 0.06f * fabsf(sinf(cyc * 19.f)) : 1.f;
    Pose P = pose(0.25f * sinf(t * 1.3f), 0.15f * sinf(t), shake, 0, 0, -2.f * (bump - 1.f) * 10.f);
    look.glintX = glintAt(t);
    slab(T, icon.n * 0.5f, P, 3.f);
    for (int k = 0; k < 2; k++) {
      float p = fmodf(cyc + k * 0.55f, 1.1f) / 1.1f;
      if (cyc < 1.4f) ringDraw(3.f + 9.f * p, cmul(look.accent, 0.55f * (1.f - p)));
    }
    if (play.pt > 4.4f) { play.callStage = 1; play.pt = 0.f; }
  } else {
    float c = -10.f + speedPx() * play.pt;
    drawScroll(ST_BLOCKS, c, t, 1.f);
    if (c > text.n + 10.f) { play.callStage = 0; play.pt = 0.f; }
  }
}

// one frame of the notification (t: seconds, any start; dt: since the last frame). False when it has finished.
static bool frame(float t, float dt) {
  look.t = t;
  clearImg();
  if (play.phase == PH_OFF) return false;
  play.pt += dt;
  float boost = play.phase == PH_INTRO ? clamp01(1.f - play.pt / 1.4f) : 0.f;
  drawBackdrop(t, dt, boost);
  switch (play.phase) {
    case PH_INTRO:
      drawIntro(play.pt, dt);
      if (play.pt >= 1.55f) { play.phase = PH_BODY; play.pt = 0.f; }
      break;
    case PH_BODY: {
      if (wordStyle(play.style)) {
        int n = play.wordLast - play.wordFirst, k = 0;
        while (k < n - 1 && play.pt >= play.wordT[k + 1]) k++;
        if (n > 0) drawWord(play.wordFirst + k, play.pt - play.wordT[k], t);
      } else {
        drawScroll(play.style, -play.reach + speedPx() * play.pt, t, 1.f);
      }
      if (play.pt >= play.bodyLen) {
        play.pass++;
        play.pt = 0.f;
        play.phase = play.pass < cfg.repeats ? PH_GAP : PH_OUT;
      }
      break;
    }
    case PH_GAP:
      if (play.pt >= 0.6f) { play.phase = PH_BODY; play.pt = 0.f; }
      break;
    case PH_OUT:
      if (play.pt >= 0.5f) { play.phase = PH_OFF; }
      break;
    case PH_CALL:
      drawCall(t, dt);
      play.callT += dt;
      if (play.callEnded || play.callT > 60.f) { play.phase = PH_OUT; play.pt = 0.f; }
      break;
  }
  sparksDraw(dt);
  return play.phase != PH_OFF;
}

// ---------------------------------------------------------------- between notifications
static const uint8_t DIG5x7[10][7] = {
  { 0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E }, { 0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E }, { 0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F },
  { 0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E }, { 0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02 }, { 0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E },
  { 0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E }, { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 }, { 0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E },
  { 0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C } };
static void digit(int d, int x0, int y0, Col c, Col sh) {
  for (int r = 0; r < 7; r++)
    for (int k = 0; k < 5; k++)
      if (DIG5x7[d][r] & (0x10 >> k)) { addPx(x0 + k + 1, y0 + r + 1, sh); }
  for (int r = 0; r < 7; r++)
    for (int k = 0; k < 5; k++)
      if (DIG5x7[d][r] & (0x10 >> k)) { img[y0 + r][x0 + k] = c; }
}
// hh, mm: the time (hh < 0: not known yet). fresh: new notifications. Returns false if it drew nothing.
static bool idleFrame(float t, float dt, int hh, int mm, int ss, int fresh, Col latest) {
  clearImg();
  look.t = t;
  switch (cfg.idle) {
    case IDLE_CLOCK: {
      if (hh < 0) { starsDraw(dt, 0.2f, 0.18f, col(0.4f, 0.6f, 1.f)); return true; }
      int h = cfg.h24 ? hh : (hh % 12 == 0 ? 12 : hh % 12);
      Col a = hsv(0.55f + 0.04f * sinf(t * 0.3f), 0.55f, 1.f), b = hsv(0.6f + 0.04f * sinf(t * 0.3f + 1.f), 0.35f, 0.85f);
      Col sh = col(0.02f, 0.05f, 0.14f);
      digit(h / 10, 2, 0, a, sh); digit(h % 10, 9, 0, a, sh);
      digit(mm / 10, 2, 8, b, sh); digit(mm % 10, 9, 8, b, sh);
      if (!cfg.h24 && h < 10) for (int r = 0; r < 7; r++) for (int k = 0; k < 6; k++) img[r][2 + k] = col(0, 0, 0);
      float sx = 1.f + (ss / 59.f) * 14.f;                  // the seconds: a dot sliding along the bottom
      splat(sx + 0.5f, 15.5f, col(0.25f, 0.5f, 0.9f));
      if (fresh > 0) { addPx(15, 0, cmul(latest, 0.6f + 0.4f * sinf(t * 4.f))); }
      return true;
    }
    case IDLE_BADGE: {
      if (fresh <= 0) { float b = 0.08f + 0.06f * sinf(t * 1.5f); splat(8.f, 8.f, col(b, b * 1.4f, b * 2.f)); return true; }
      char s[8];
      int n = fresh > 99 ? 99 : fresh;
      s[0] = 0;
      if (n >= 10) { s[0] = (char)('0' + n / 10); s[1] = (char)('0' + n % 10); s[2] = 0; } else { s[0] = (char)('0' + n); s[1] = 0; }
      icon.n = 0;
      for (const char *p = s; *p; p++) { int g = findGlyph((uint32_t)*p); if (g >= 0) putGlyph(icon, 40, g, SG_WHO); }
      if (icon.n > 1) icon.n--;
      look.accent = latest; look.accent2 = cmul(latest, 0.6f); look.mode = CM_APP; look.glintX = glintAt(t);
      Pose P = pose(0.55f * sinf(t * 0.9f), 0.2f * sinf(t * 0.7f), 0.f);
      slab(texOf(icon), icon.n * 0.5f, P, 2.5f);
      for (int k = 0; k < (fresh > 12 ? 12 : fresh); k++) {   // a dot for each, going round
        float a = t * 0.8f + k * 6.2831853f / (fresh > 12 ? 12 : fresh);
        splat(8.f + cosf(a) * 7.f, 8.f + sinf(a) * 7.f, cmul(latest, 0.5f));
      }
      return true;
    }
    case IDLE_STARS: starsDraw(dt, 0.18f, 0.22f, col(0.5f, 0.6f, 1.f)); return true;
    default: return false;
  }
}

}  // namespace na
