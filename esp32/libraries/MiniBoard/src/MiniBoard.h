// The Waveshare ESP32-C6-Touch-LCD-1.47 (error.blue/mini): screen (JD9853, 172x320), touch (AXS5106L, two fingers),
// the settings both programs share, and the lines the flasher page sends over USB. Header only: include it in one .ino.
//
// Two builds of every program: without MINI_WIFI there is no WiFi code in it at all (it can only be flashed over USB);
// with -DMINI_WIFI=1 it also takes programs from error.blue/mini over WiFi (MiniWifi.h). A program that needs WiFi for
// itself says #define MINI_NET 1 before including this; then both builds can join a network.
//
// Pins: Waveshare's examples (Apache-2.0) and github.com/HermannBjorgvin/Clawdmeter's notes from the real board. The
// screen's start-up lines are Waveshare's. BOOT is GPIO 9. The touch chip wants a write WITH stop and then a read.
#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <Preferences.h>
#include <esp_mac.h>
#include "MiniCanvas.h"

#define PIN_SCK 1
#define PIN_MOSI 2
#define PIN_CS 14
#define PIN_DC 15
#define PIN_RST 22
#define PIN_BL 23
#define PIN_SDA 18
#define PIN_SCL 19
#define PIN_TRST 20
#define PIN_TINT 21
#define PIN_BOOT 9
#define PIN_SDCS 4
#define PIN_BAT 0

static MiniCanvas cv;
static uint16_t miniPal[256];
static Preferences miniPrefs;
static uint8_t miniLight = 80;       // percent
static bool miniFlip = false;        // upside down
static bool miniTouchOk = false;
static char miniId[5] = "0000";
#define RGB(r, g, b) (uint16_t)(((r) & 0xF8) << 8 | ((g) & 0xFC) << 3 | (b) >> 3)

// ---------- screen ----------
static void lcdCmd(uint8_t c, const uint8_t* d = nullptr, int n = 0) {
  digitalWrite(PIN_DC, LOW); digitalWrite(PIN_CS, LOW); SPI.transfer(c); digitalWrite(PIN_DC, HIGH);
  for (int i = 0; i < n; i++) SPI.transfer(d[i]);
  digitalWrite(PIN_CS, HIGH);
}
static void lcdBegin() {
  static const uint8_t init[] = {   // command, how many, bytes
    0xDF,2,0x98,0x53, 0xB2,1,0x23, 0xB7,4,0x00,0x47,0x00,0x6F, 0xBB,6,0x1C,0x1A,0x55,0x73,0x63,0xF0, 0xC0,2,0x44,0xA4, 0xC1,1,0x16,
    0xC3,8,0x7D,0x07,0x14,0x06,0xCF,0x71,0x72,0x77, 0xC4,12,0x00,0x00,0xA0,0x79,0x0B,0x0A,0x16,0x79,0x0B,0x0A,0x16,0x82,
    0xC8,32,0x3F,0x32,0x29,0x29,0x27,0x2B,0x27,0x28,0x28,0x26,0x25,0x17,0x12,0x0D,0x04,0x00,0x3F,0x32,0x29,0x29,0x27,0x2B,0x27,0x28,0x28,0x26,0x25,0x17,0x12,0x0D,0x04,0x00,
    0xD0,5,0x04,0x06,0x6B,0x0F,0x00, 0xD7,2,0x00,0x30, 0xE6,1,0x14, 0xDE,1,0x01, 0xB7,5,0x03,0x13,0xEF,0x35,0x35, 0xC1,3,0x14,0x15,0xC0,
    0xC2,2,0x06,0x3A, 0xC4,2,0x72,0x12, 0xBE,1,0x00, 0xDE,1,0x02, 0xE5,3,0x00,0x02,0x00, 0xE5,3,0x01,0x02,0x00, 0xDE,1,0x00,
    0x35,1,0x00, 0x3A,1,0x05, 0x2A,4,0x00,0x22,0x00,0xCD, 0x2B,4,0x00,0x00,0x01,0x3F, 0xDE,1,0x02, 0xE5,3,0x00,0x02,0x00, 0xDE,1,0x00,
    0x36,1,0x00, 0x21,0 };
  pinMode(PIN_SDCS, OUTPUT); digitalWrite(PIN_SDCS, HIGH);      // the card slot shares the screen's wires: keep it quiet
  pinMode(PIN_CS, OUTPUT); digitalWrite(PIN_CS, HIGH); pinMode(PIN_DC, OUTPUT); pinMode(PIN_RST, OUTPUT);
  digitalWrite(PIN_RST, HIGH); delay(10); digitalWrite(PIN_RST, LOW); delay(20); digitalWrite(PIN_RST, HIGH); delay(120);
  SPI.begin(PIN_SCK, -1, PIN_MOSI, -1);
  SPI.beginTransaction(SPISettings(40000000, MSBFIRST, SPI_MODE0));
  lcdCmd(0x11); delay(120);
  for (size_t i = 0; i < sizeof init; i += 2 + init[i + 1]) lcdCmd(init[i], init + i + 2, init[i + 1]);
  delay(10); lcdCmd(0x29);
}
static void lcdTurn() { uint8_t m = miniFlip ? 0xC0 : 0x00; lcdCmd(0x36, &m, 1); }
static uint32_t tileSum[8 * 20];
static bool pushAll = true;
// only the tiles (rows of 16 lines, 8 across) that changed go to the screen
static void lcdPush() {
  static uint16_t line[MW * 16];
  const int TW = 22;
  for (int ty = 0; ty < 20; ty++) {
    int a = -1, b = -1;
    for (int tx = 0; tx < 8; tx++) {
      int x0 = tx * TW, x1 = min(MW, x0 + TW);
      uint32_t h = 2166136261u;
      for (int y = ty * 16; y < ty * 16 + 16; y++) for (int x = x0; x < x1; x++) h = (h ^ cv.px[y * MW + x]) * 16777619u;
      if (pushAll || h != tileSum[ty * 8 + tx]) { tileSum[ty * 8 + tx] = h; if (a < 0) a = x0; b = x1; }
    }
    if (a < 0) continue;
    int y0 = ty * 16, w = b - a, n = 0;
    for (int y = y0; y < y0 + 16; y++) for (int x = a; x < b; x++) line[n++] = miniPal[cv.px[y * MW + x]];
    uint8_t c[4] = {0, (uint8_t)(a + 34), 0, (uint8_t)(b - 1 + 34)}, r[4] = {(uint8_t)(y0 >> 8), (uint8_t)y0, (uint8_t)((y0 + 15) >> 8), (uint8_t)(y0 + 15)};
    lcdCmd(0x2A, c, 4); lcdCmd(0x2B, r, 4);
    digitalWrite(PIN_DC, LOW); digitalWrite(PIN_CS, LOW); SPI.transfer(0x2C); digitalWrite(PIN_DC, HIGH);
    SPI.writePixels(line, w * 16 * 2);
    digitalWrite(PIN_CS, HIGH);
  }
  pushAll = false;
}
static void lcdLight(int pct) { static int was = -1; if (pct == was) return; was = pct; ledcWrite(PIN_BL, pct <= 0 ? 0 : max(3, 255 * pct * pct / 10000)); }

// ---------- touch ----------
static volatile bool tInt = false;
static void IRAM_ATTR tIsr() { tInt = true; }
static bool tRead(uint8_t reg, uint8_t* d, int n) {
  Wire.beginTransmission(0x63); Wire.write(reg);
  if (Wire.endTransmission(true) != 0) return false;
  if (Wire.requestFrom(0x63, n) != n) return false;
  for (int i = 0; i < n; i++) d[i] = Wire.read();
  return true;
}
static void touchBegin() {
  Wire.begin(PIN_SDA, PIN_SCL, 400000); Wire.setTimeOut(20);
  pinMode(PIN_TRST, OUTPUT); digitalWrite(PIN_TRST, LOW); delay(200); digitalWrite(PIN_TRST, HIGH); delay(300);
  uint8_t id[3] = {0}; miniTouchOk = tRead(0x08, id, 3) && id[0];
  Serial.printf("TOUCH %s %02X%02X%02X\n", miniTouchOk ? "OK" : "NOT FOUND", id[0], id[1], id[2]);
  pinMode(PIN_TINT, INPUT_PULLUP); attachInterrupt(PIN_TINT, tIsr, FALLING);
}
// the fingers on the screen now (0..2), as the picture is held; miniFresh = the chip was just asked (every 10 ms)
static bool miniFresh = false;
static int touchRead(int* xs, int* ys) {
  static int n = 0, x[2], y[2]; static uint32_t next = 0; static uint8_t bad = 0;
  miniFresh = false;
  if (tInt || (n && (int32_t)(millis() - next) >= 0)) {
    tInt = false; miniFresh = true; next = millis() + 10;
    uint8_t d[14];
    if (tRead(0x01, d, 14)) {
      bad = 0; n = d[1] > 5 ? 0 : min<int>(d[1], 2);
      for (int i = 0; i < n; i++) {
        const uint8_t* p = d + 2 + i * 6;
        int a = min((p[0] & 15) << 8 | p[1], MW - 1), b = min((p[2] & 15) << 8 | p[3], MH - 1);
        x[i] = miniFlip ? a : MW - 1 - a; y[i] = miniFlip ? MH - 1 - b : b;
      }
    } else if (++bad > 5) n = 0;
  }
  for (int i = 0; i < n; i++) { xs[i] = x[i]; ys[i] = y[i]; }
  return n;
}

// ---------- power: a dimmer screen when nobody touches it, then dark. A touch in the dark only wakes it ----------
static uint32_t miniLast = 0;
static bool miniDark = false, miniEat = false;
static uint32_t miniDarkAfter = 180000; static int miniIdlePct = 33;     // a program may keep the screen on
static bool miniAwake(int fingers) {   // true = the program may have this touch
  uint32_t t = millis();
  if (fingers) { if (miniDark) miniEat = true; miniLast = t; }
  else miniEat = false;
  uint32_t idle = t - miniLast;
  miniDark = idle > miniDarkAfter;
  lcdLight(miniDark ? 0 : idle > 30000 ? max(4, miniLight * miniIdlePct / 100) : miniLight);
  return !miniEat;
}
static void miniWake() { miniLast = millis(); }

static void miniSave() { miniPrefs.putUChar("light", miniLight); miniPrefs.putBool("flip", miniFlip); }
static void miniTurn() { miniFlip = !miniFlip; miniSave(); lcdTurn(); pushAll = true; }
static void miniNextLight() { miniLight = miniLight >= 100 ? 25 : miniLight >= 80 ? 100 : miniLight >= 50 ? 80 : 50; miniSave(); }

#if defined(MINI_WIFI) || defined(MINI_NET)
#define MINI_RADIO 1
#include "MiniWifi.h"
#endif

static const char *miniApp = "", *miniVer = "";
#ifdef MINI_RADIO
static const char* miniApp_() { return miniApp; }
static const char* miniVer_() { return miniVer; }
#endif
static void miniBegin(const char* app, const char* ver) {   // app: its id in public/mini/programs.json
  miniApp = app; miniVer = ver;
  Serial.setRxBufferSize(1024); Serial.begin(115200); Serial.setTxTimeoutMs(5);
  uint8_t m[8] = {0}; esp_efuse_mac_get_default(m); snprintf(miniId, sizeof miniId, "%02X%02X", m[4], m[5]);
  miniPrefs.begin("mini", false);
  miniLight = miniPrefs.getUChar("light", 80); miniFlip = miniPrefs.getBool("flip", false);
  ledcAttach(PIN_BL, 5000, 8); lcdLight(0);
  lcdBegin(); lcdTurn(); cv.clear(0); pushAll = true; lcdPush();
  touchBegin(); miniWake();
#ifdef MINI_RADIO
  wifiBegin();
#endif
}
// Lines from the flasher page. `mine` gets what isn't for the board itself and gives back true when it knew it.
static void miniSerial(bool (*mine)(const char*)) {
  static char b[200]; static int n = 0;
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n') { if (c != '\r' && n < (int)sizeof b - 1) b[n++] = c; continue; }
    b[n] = 0; n = 0;
    if (!b[0]) continue;
    if (!strcmp(b, "HELLO")) Serial.printf("MINI %s|%s|%s|%d\n", miniApp, miniVer, miniId,
#ifdef MINI_WIFI
      1
#else
      0
#endif
    );
    else if (!strncmp(b, "LIGHT ", 6)) { miniLight = constrain(atoi(b + 6), 5, 100); miniSave(); miniWake(); Serial.printf("OK LIGHT %d\n", miniLight); }
    else if (!strcmp(b, "TURN")) { miniTurn(); miniWake(); Serial.println("OK TURN"); }
    else if (!strcmp(b, "INFO")) Serial.printf("INFO: %s %s, touch %s, %u KB free, up %lu s\n", miniApp, miniVer, miniTouchOk ? "ok" : "NOT FOUND", (unsigned)(ESP.getFreeHeap() / 1024), millis() / 1000);
#ifdef MINI_RADIO
    else if (wifiLine(b)) {}
#endif
    else if (!mine(b)) Serial.println("ERR what?");
  }
}
