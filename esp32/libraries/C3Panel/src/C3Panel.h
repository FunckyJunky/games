// C3Panel: the 16x16 WS2812B panel (DIN on GPIO3) and the IR receiver (GPIO4) of the ESP32-C3 OLED board, for the
// LAUNCHER and small apps. The wiring, turn, brightness and power limit are the ones MATRIX and the other C3 apps
// keep on the board ("mmatrix"), so the picture is the right way up in every app. Header only: include it once.
//
//   Panel::begin(); ... Panel::show(img, k);      img[y][x][rgb] 0..1, k = share of the saved brightness
//   IrRemote::begin(); int b = IrRemote::poll();  a button of the ELEGOO kit remote (its NEC command), -1 none
#pragma once
#include <Arduino.h>
#include <FastLED.h>
#include <Preferences.h>

namespace Panel {
static CRGB leds[256];
static uint16_t xy[16][16];
static uint8_t gam[256];
static uint8_t rot = 0, orient = 1, bright = 110, oledOn = 1, oledFlip = 0;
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
      if (y & 1) x = 15 - x;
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
    p.end();
  }
  for (int i = 0; i < 256; i++) gam[i] = (uint8_t)(powf(i / 255.f, 2.2f) * 255.f + 0.5f);
  map();
  FastLED.addLeds<WS2812B, 3, GRB>(leds, 256);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, maxMa);
  FastLED.setBrightness(0);
#ifndef LINK_SIM
  FastLED.clear(true);
#endif
  t0 = millis();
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

namespace IrRemote {
// the ELEGOO 21-key remote (NEC, address 0): its commands
enum { POWER = 0x45, VOLUP = 0x46, FUNC = 0x47, PREV = 0x44, PLAY = 0x40, NEXT = 0x43, DOWN = 0x07, VOLDN = 0x15, UP = 0x09,
       K0 = 0x16, EQ = 0x19, REPT = 0x0D, K1 = 0x0C, K2 = 0x18, K3 = 0x5E, K4 = 0x08, K5 = 0x1C, K6 = 0x5A, K7 = 0x42,
       K8 = 0x52, K9 = 0x4A };
static volatile uint32_t last = 0, bits = 0, got = 0;
static volatile uint8_t n = 0, have = 0;
static int lastCmd = -1;
static uint32_t lastAt = 0;
// on every falling edge (a mark begins): the time since the one before is the whole mark + space
static void IRAM_ATTR isr() {
  uint32_t t = micros(), d = t - last;
  last = t;
  if (d > 12000 && d < 15000) { n = 0; bits = 0; have |= 2; return; }         // 9 + 4.5 ms: a frame starts
  if (d > 10500 && d <= 12000) { have |= 4; return; }                          // 9 + 2.25 ms: still held
  if (!(have & 2)) return;
  if (d > 800 && d < 1500) bits = bits >> 1;                                   // 1.125 ms: 0
  else if (d >= 1500 && d < 2900) bits = (bits >> 1) | 0x80000000u;            // 2.25 ms: 1
  else { have &= ~2; return; }
  if (++n == 32) { got = bits; have = (have & ~2) | 1; }
}
inline void begin(int pin = 4) {
  pinMode(pin, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(pin), isr, FALLING);
}
// a press: its command. held: the same button again while it is held (volume and brightness want those)
inline int poll(bool* held = nullptr) {
  noInterrupts();
  uint8_t h = have;
  uint32_t v = got;
  have &= ~5;
  interrupts();
  uint32_t now = millis();
  if (held) *held = false;
  if (h & 1) {
    uint8_t a = v, na = v >> 8, c = v >> 16, nc = v >> 24;
    if ((uint8_t)(c ^ nc) != 0xFF || a != 0 || na != 0xFF) return -1;
    lastCmd = c; lastAt = now;
    return c;
  }
  if ((h & 4) && lastCmd >= 0 && now - lastAt < 250) { lastAt = now; if (held) { *held = true; return lastCmd; } }
  return -1;
}
}  // namespace IrRemote
