// C3Panel: the 16x16 WS2812B panel (DIN on GPIO3) of the ESP32-C3 OLED board, for the
// LAUNCHER and small apps. The wiring, turn, brightness and power limit are the ones MATRIX and the other C3 apps
// keep on the board ("mmatrix"), so the picture is the right way up in every app. Header only: include it once.
//
//   Panel::begin(); ... Panel::show(img, k);      img[y][x][rgb] 0..1, k = share of the saved brightness
#pragma once
#include <Arduino.h>
#include <FastLED.h>
#include <Preferences.h>
#if CONFIG_IDF_TARGET_ESP32S3
#define PANEL_DIN 35                               // the 01Space ESP32-S3-0.42OLED (see ErrorLink's CloudBoard.h)
#else
#define PANEL_DIN 3
#endif

namespace Panel {
static CRGB leds[256];
static uint16_t xy[16][16];
static uint8_t gam[256];
#if CONFIG_IDF_TARGET_ESP32S3                       // CLOUD MATRIX 3: its rows run zigzag, seen from the other side (photo, 31 Dec 2026)
#define PANEL_ZIGZAG 1                             // fixed: px() gives the same picture as on panels 1 and 2, also after wiring(0)
#define PANEL_ORIENT 0
#else
#define PANEL_ORIENT 1
#endif
static uint8_t rot = 0, orient = PANEL_ORIENT, bright = 110, oledOn = 1, oledFlip = 0, zigzag = 1;   // zigzag: every other row of LEDs runs back; 0: all rows start on the same side
static uint16_t maxMa = 500;
static uint32_t t0 = 0;

inline void map() {                                // as MATRIX's rebuildMap (C3Matrix/dev.h)
  for (int y0 = 0; y0 < 16; y0++)
    for (int x0 = 0; x0 < 16; x0++) {
      int x = x0, y = y0;
      for (uint8_t r = 0; r < (rot & 3); r++) { int t = x; x = 15 - y; y = t; }
      if (orient & 4) { int s = x; x = y; y = s; }
      if (orient & 1) x = 15 - x;
      if (orient & 2) y = 15 - y;
      if (zigzag && (y & 1)) x = 15 - x;
      xy[y0][x0] = (uint16_t)(y * 16 + x);
    }
}
inline void begin() {
  Preferences p;
  if (p.begin("campfire", true)) { orient = p.getUChar("orient", orient) & 7; p.end(); }
  if (p.begin("mmatrix", true)) {
    rot = p.getUChar("rot", rot) & 3;
    orient = p.getUChar("orient", orient) & 7;
    bright = constrain(p.getUChar("bright", bright), 10, 255);
    maxMa = constrain(p.getUShort("maxma", maxMa), 300, 1500);
    oledOn = p.getUChar("oled", oledOn);
    oledFlip = p.getUChar("oflip", oledFlip);
#ifndef PANEL_ZIGZAG
    zigzag = p.getUChar("zigzag", zigzag);
#endif
    p.end();
  }
  for (int i = 0; i < 256; i++) gam[i] = (uint8_t)(powf(i / 255.f, 2.2f) * 255.f + 0.5f);
  map();
  FastLED.addLeds<WS2812B, PANEL_DIN, GRB>(leds, 256);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, maxMa);
  FastLED.setBrightness(0);
#ifndef LINK_SIM
  FastLED.clear(true);
#endif
  t0 = millis();
}
inline void wiring(uint8_t z) {                    // kept on the board, for every app with C3Panel
#ifdef PANEL_ZIGZAG
  return;
#endif
  z = z ? 1 : 0;
  if (z == zigzag) return;
  zigzag = z; map();
  Preferences p; if (p.begin("mmatrix", false)) { p.putUChar("zigzag", z); p.end(); }
}
inline void saveBright() { Preferences p; if (p.begin("mmatrix", false)) { p.putUChar("bright", bright); p.end(); } }
inline void show(const float (*img)[16][3], float k = 1.f) {
  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 16; x++) {
      uint8_t c[3];
      for (int i = 0; i < 3; i++) { float v = img[y][x][i]; c[i] = gam[v <= 0.f ? 0 : v >= 1.f ? 255 : (int)(v * 255.f)]; }
      leds[xy[y][x]] = CRGB(c[0], c[1], c[2]);
    }
  uint32_t up = millis() - t0;                     // fades in after a start: no surge on a USB port
  float b = bright * k * (up < 600 ? up / 600.f : 1.f);
  FastLED.setBrightness((uint8_t)constrain(b, 0.f, 255.f));
#ifndef LINK_SIM                                   // (the emulator has no LEDs)
  FastLED.show();
#endif
}
}  // namespace Panel
