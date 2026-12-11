// alarm_fx.h: ALARM MATRIX's pictures for the 16x16 panel (no Arduino: sim/sim.cpp draws them on a PC too).
// Every picture is colours 0..1 in img[][] (before gamma) and a level 0..1 for the whole panel (the sketch turns it
// into FastLED's brightness, under the power limit).
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

namespace am {

struct Col { float r, g, b; };
static inline Col col(float r, float g, float b) { Col c; c.r = r; c.g = g; c.b = b; return c; }
static inline Col cmul(Col a, float s) { return col(a.r * s, a.g * s, a.b * s); }
static inline Col cmix(Col a, Col b, float t) { return col(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t); }
static inline float clamp01(float v) { return v < 0.f ? 0.f : v > 1.f ? 1.f : v; }
static Col img[16][16];
static void fill(Col c) { for (auto &r : img) for (auto &p : r) p = c; }

// ---------------------------------------------------------------- settings (saved on the board, set on error.blue/c3/flash)
enum { LK_STEADY, LK_BREATHE, LK_FLASH, LK_SUNBURST, LK_WAVE, LK_N };
static const char *const LOOK_NAMES[LK_N] = { "STEADY", "BREATHE", "FLASH", "SUNBURST", "WAVE" };
enum { SUN_OFF, SUN_LEARNED, SUN_SET };
enum { IDLE_DARK, IDLE_CLOCK, IDLE_GLOW };
struct Cfg {
  uint8_t ver;
  // THE ALARM LIGHT
  uint8_t r, g, b;        // its colour (bright orange)
  uint8_t look;           // LK_*
  uint8_t bright;         // 10-255
  uint8_t riseSec;        // 0-60: seconds to full when the alarm goes off
  uint8_t speed;          // 1-10: BREATHE, FLASH, WAVE, SUNBURST
  uint8_t harder;         // 0 off, else minutes still ringing, then it FLASHes
  uint8_t stayMin;        // 0-60: minutes it stays lit after you stop or snooze the alarm
  uint8_t stayPct;        // 10-100 %: how bright then
  uint8_t maxMin;         // 5-120: at most this long (if the phone never says the alarm stopped)
  // WHAT WAKES IT
  uint8_t alarms;         // the Clock app's alarms (and the Sleep schedule's wake-up)
  uint8_t timers;         // the Clock app's timers
  uint8_t calls;          // calls make it flash while they ring
  // THE SUNRISE
  uint8_t sunrise;        // SUN_*: before my usual phone alarm (learned per weekday) / at set times
  uint8_t sunMin;         // 5-60 minutes it takes to rise
  uint8_t sunHold;        // 5-90 minutes it stays at full when no alarm comes
  uint8_t backup;         // 1: at that time it lights at full even without the phone's alarm
  uint8_t days;           // SET TIMES: bit d (0 Monday .. 6 Sunday) on
  uint16_t at[7];         // SET TIMES: minutes after midnight
  // THE NIGHT LIGHT
  uint8_t nr, ng, nb;     // its colour (warm)
  uint8_t nBright;        // 1-120
  uint8_t nMin;           // 0-180 minutes, then it goes off (0: stays on)
  // IN BETWEEN
  uint8_t idle;           // IDLE_*
  uint8_t idleBright;     // 1-40
  uint8_t cr, cg, cb;     // the clock's colour (dim red: easy on sleepy eyes)
  uint8_t h24;
  // PANEL AND BOARD
  uint16_t maxMa;         // 300-3000 power limit (mA at 5 V)
  uint8_t rot, orient;    // a quarter turn more per BOOT double-click; the panel's wiring (bits: 1 mirrored, 2 upside down, 4 turned)
  uint8_t oled;           // 0 off, 1 on, 2 only while the panel is lit
  uint8_t contrast;       // 1-255 the OLED's brightness
  uint8_t oledFlip;
  uint8_t led;            // the blue LED blinks while the alarm rings
};
#define AM_CFG_VER 1
static const Cfg CFG_DEFAULT = { AM_CFG_VER, 255, 106, 0, LK_STEADY, 255, 3, 5, 0, 15, 60, 30, 1, 0, 0,
                                 SUN_LEARNED, 20, 30, 0, 0x1F, { 420, 420, 420, 420, 420, 540, 540 },
                                 255, 120, 30, 30, 30, IDLE_DARK, 4, 255, 20, 0, 1, 1000, 0, 1, 1, 20, 0, 1 };
static Cfg cfg = CFG_DEFAULT;
static inline Col alarmCol() { return col(cfg.r / 255.f, cfg.g / 255.f, cfg.b / 255.f); }

// ---------------------------------------------------------------- the alarm: the whole panel in its colour
// t: seconds since it went off; ringing: the phone's alarm still rings (no: it stays lit after); returns the level
static float alarmFrame(float t, bool harder) {
  Col c = alarmCol();
  float sp = 0.35f + 0.25f * cfg.speed, lv = 1.f;
  int look = harder ? LK_FLASH : cfg.look;
  switch (look) {
    case LK_BREATHE: fill(c); lv = 0.6f + 0.4f * (0.5f + 0.5f * sinf(t * sp * 2.2f)); break;
    case LK_FLASH: fill(c); lv = fmodf(t * sp * 1.4f, 1.f) < 0.55f ? 1.f : 0.06f; break;
    case LK_SUNBURST: {                                   // bright in the middle, rays turning round it
      Col w = cmix(c, col(1, 0.95f, 0.8f), 0.55f);
      for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++) {
          float dx = x - 7.5f, dy = y - 7.5f, d = sqrtf(dx * dx + dy * dy) / 10.6f, a = atan2f(dy, dx);
          float ray = 0.5f + 0.5f * sinf(a * 6.f + t * sp * 1.3f);
          img[y][x] = cmul(cmix(w, c, clamp01(d * 1.3f)), clamp01(1.f - d * 0.45f + 0.18f * ray));
        }
      break;
    }
    case LK_WAVE:                                        // bright bands rolling up
      for (int y = 0; y < 16; y++) {
        float k = 0.62f + 0.38f * sinf(y * 0.55f + t * sp * 3.f);
        for (int x = 0; x < 16; x++) img[y][x] = cmul(c, k);
      }
      break;
    default: fill(c);
  }
  float rise = cfg.riseSec ? clamp01(t / cfg.riseSec) : 1.f;
  return lv * (0.05f + 0.95f * rise * rise);
}

// ---------------------------------------------------------------- the sunrise: deep red at the bottom, up to the alarm's colour
// p: 0..1 of the way (1 = the alarm time); returns the level
static float sunriseFrame(float p, float t) {
  p = clamp01(p);
  Col deep = col(0.55f, 0.02f, 0.f), mid = col(1.f, 0.25f, 0.f), full = alarmCol(), sun = cmix(full, col(1.f, 0.85f, 0.45f), 0.5f);
  for (int y = 0; y < 16; y++) {
    float h = (15 - y) / 15.f;                            // 0 at the bottom row, 1 at the top
    float lit = clamp01((p * 1.6f - h * 0.95f) * 2.2f);   // the light climbs up the panel
    float k = p < 0.5f ? p * 2.f : 1.f;
    Col base = p < 0.5f ? cmix(deep, mid, k) : cmix(mid, full, (p - 0.5f) * 2.f);
    for (int x = 0; x < 16; x++) {
      float dx = (x - 7.5f) / 7.5f, glow = clamp01(1.f - (dx * dx * 0.8f + h * h * 1.4f)) * clamp01(p * 2.f - 0.3f);
      Col c = cmix(base, sun, glow * 0.6f);
      float shimmer = 1.f + 0.04f * sinf(t * 1.3f + x * 0.9f + y * 0.7f);
      img[y][x] = cmul(c, lit * shimmer * (p > 0.95f ? 1.f : 0.85f + 0.15f * p));
    }
  }
  return 0.04f + 0.96f * p * p;                           // slow at first: the eye notices the first light most
}

// ---------------------------------------------------------------- the night light and the clock
static void nightFrame() { fill(col(cfg.nr / 255.f, cfg.ng / 255.f, cfg.nb / 255.f)); }
static const uint8_t DIG5x7[10][7] = {
  { 0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E }, { 0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E }, { 0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F },
  { 0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E }, { 0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02 }, { 0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E },
  { 0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E }, { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 }, { 0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E },
  { 0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C } };
static void digit(int d, int x0, int y0, Col c) {
  for (int r = 0; r < 7; r++)
    for (int k = 0; k < 5; k++)
      if (DIG5x7[d][r] & (0x10 >> k)) img[y0 + r][x0 + k] = c;
}
// hh < 0: the time is not known (a dot breathes instead)
static void clockFrame(int hh, int mm, float t) {
  fill(col(0, 0, 0));
  Col c = col(cfg.cr / 255.f, cfg.cg / 255.f, cfg.cb / 255.f);
  if (hh < 0) { float b = 0.4f + 0.3f * sinf(t * 2.f); img[8][8] = cmul(c, b); return; }
  int h = cfg.h24 ? hh : (hh % 12 == 0 ? 12 : hh % 12);
  if (cfg.h24 || h >= 10) digit(h / 10, 2, 0, c);
  digit(h % 10, 9, 0, c);
  digit(mm / 10, 2, 9, c); digit(mm % 10, 9, 9, c);
}
static void glowFrame(float t) {                         // a faint warm glow along the bottom
  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 16; x++) {
      float k = clamp01((y - 9) / 6.f) * (0.8f + 0.2f * sinf(t * 0.6f + x * 0.4f));
      img[y][x] = col(cfg.nr / 255.f * k, cfg.ng / 255.f * k, cfg.nb / 255.f * k);
    }
}
// the corner test (wiring): red top left, green top right, blue bottom left, white bottom right, an arrow up
static void cornersFrame() {
  fill(col(0, 0, 0));
  for (int d = 0; d < 4; d++) {
    int dx = d & 1, dy = d >> 1;
    img[dy][dx] = col(1, 0, 0); img[dy][15 - dx] = col(0, 1, 0); img[15 - dy][dx] = col(0, 0, 1); img[15 - dy][15 - dx] = col(1, 1, 1);
  }
  for (int y = 4; y <= 12; y++) img[y][7] = img[y][8] = col(1, 0.75f, 0);
  for (int r = 0; r < 4; r++) for (int x = 7 - r; x <= 8 + r; x++) img[3 + r][x] = col(1, 0.75f, 0);
}

// ---------------------------------------------------------------- dates (the phone gives the date; the board counts on)
static int32_t daysFromCivil(int y, int m, int d) {      // days since 1970-01-01
  y -= m <= 2;
  int32_t era = (y >= 0 ? y : y - 399) / 400;
  int32_t yoe = y - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}
static int weekdayOf(int32_t days) { return (int)(((days % 7) + 7 + 3) % 7); }   // 0 Monday .. 6 Sunday
static const char *const DAY_NAMES[7] = { "MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN" };

}  // namespace am
