// epd.cpp: see epd.h.
// Pins (CrowPanel ESP32 2.13" E-Paper HMI, DIE01021S): power 7, BUSY 9, RST 10, MOSI 11, SCK 12, DC 13, CS 14.
// The landscape drawing maps onto the panel's own 122 x 250 memory the way Elecrow's demo does it
// (USE_HORIZONTIAL 2): panel x = drawing y, panel row = 249 - drawing x. 16 bytes per row (122 + 6 hidden bits).
// SSD1680 init and update commands follow Elecrow's demo and the SSD1680 datasheet; the JD79661 sequence and its
// waveform tables follow the House Cat firmware for this board (MIT), which got them from Elecrow's JD79661 code.
#include "epd.h"
#include <Arduino.h>
#include <SPI.h>
#include <driver/gpio.h>
#include <esp_sleep.h>
#include <string.h>

namespace epd {

static const int PIN_PWR = 7, PIN_BUSY = 9, PIN_RST = 10, PIN_MOSI = 11, PIN_SCK = 12, PIN_DC = 13, PIN_CS = 14;
static const int PW = 122, PH = 250, PSTRIDE = 16, PBYTES = PSTRIDE * PH;  // 4000
static const int LW = 250, LH = 122, LSTRIDE = 32;                           // the drawing (gfx.h)

// kept in the RTC memory through deep sleep: which chip, and what the screen shows now
static const uint32_t MAGIC = 0xE1C0C10C;
RTC_DATA_ATTR static uint32_t rtcMagic = 0;
RTC_DATA_ATTR static Chip cur = SSD1680;
RTC_DATA_ATTR static bool guessed = true, primed = false;
RTC_DATA_ATTR static uint8_t prev[PBYTES];  // what the screen shows now (SSD1680 quick updates need it)
static uint8_t frame[PBYTES];               // the panel's layout, bit 1 = black
static uint32_t tookMs = 0, napMs = 0;
static bool napOk = false;
static const SPISettings SPI_SET(4000000, MSBFIRST, SPI_MODE0);

// ---------------------------------------------------------------- bus

static void cmd(uint8_t c) {
  digitalWrite(PIN_DC, LOW);
  digitalWrite(PIN_CS, LOW);
  SPI.beginTransaction(SPI_SET);
  SPI.transfer(c);
  SPI.endTransaction();
  digitalWrite(PIN_CS, HIGH);
  digitalWrite(PIN_DC, HIGH);
}

static void data(uint8_t d) {
  digitalWrite(PIN_DC, HIGH);
  digitalWrite(PIN_CS, LOW);
  SPI.beginTransaction(SPI_SET);
  SPI.transfer(d);
  SPI.endTransaction();
  digitalWrite(PIN_CS, HIGH);
}

static void dataN(const uint8_t* d, int n) {
  digitalWrite(PIN_DC, HIGH);
  digitalWrite(PIN_CS, LOW);
  SPI.beginTransaction(SPI_SET);
  for (int i = 0; i < n; i++) SPI.transfer(d[i]);
  SPI.endTransaction();
  digitalWrite(PIN_CS, HIGH);
}

static void dataFill(uint8_t v, int n) {
  digitalWrite(PIN_DC, HIGH);
  digitalWrite(PIN_CS, LOW);
  SPI.beginTransaction(SPI_SET);
  for (int i = 0; i < n; i++) SPI.transfer(v);
  SPI.endTransaction();
  digitalWrite(PIN_CS, HIGH);
}

static void reset(int lowMs) {
  digitalWrite(PIN_RST, HIGH);
  delay(10);
  digitalWrite(PIN_RST, LOW);
  delay(lowMs);
  digitalWrite(PIN_RST, HIGH);
  delay(lowMs);
}

// wait ms: in light sleep when allowed (the screen's power, RST and CS held where they are), else an ordinary delay
static void nap(uint32_t ms) {
  if (!napOk || ms < 5) { delay(ms); return; }
  for (int p : {PIN_PWR, PIN_RST, PIN_CS}) gpio_hold_en((gpio_num_t)p);
  esp_sleep_enable_timer_wakeup((uint64_t)ms * 1000);
  esp_light_sleep_start();
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_TIMER);
  for (int p : {PIN_PWR, PIN_RST, PIN_CS}) gpio_hold_dis((gpio_num_t)p);
  napMs += ms;
}

// SSD1680: BUSY high = busy
static bool waitSsd(uint32_t ms) {
  const uint32_t t0 = millis();
  while (digitalRead(PIN_BUSY) == HIGH) {
    if (millis() - t0 > ms) return false;
    nap(15);
  }
  return true;
}

// JD79661: BUSY low = busy. It takes a moment to go low after a command; then wait for it to come back high.
static bool waitJd(uint32_t ms) {
  uint32_t t0 = millis();
  while (digitalRead(PIN_BUSY) == HIGH) {
    if (millis() - t0 > 300) return false;  // never got busy: not this chip (or nothing happened)
    delay(1);
  }
  t0 = millis();
  while (digitalRead(PIN_BUSY) == LOW) {
    if (millis() - t0 > ms) return false;
    nap(15);
  }
  return true;
}

// ---------------------------------------------------------------- drawing -> panel layout

static void pack(const uint8_t* fb, bool flip, bool dark) {
  memset(frame, 0, sizeof frame);
  for (int ly = 0; ly < LH; ly++) {
    const uint8_t* row = fb + ly * LSTRIDE;
    for (int lx = 0; lx < LW; lx++) {
      bool black = (row[lx >> 3] >> (7 - (lx & 7))) & 1;
      if (dark) black = !black;
      if (!black) continue;
      int px = ly, py = PH - 1 - lx;
      if (flip) { px = PW - 1 - px; py = PH - 1 - py; }
      frame[py * PSTRIDE + (px >> 3)] |= 0x80 >> (px & 7);
    }
  }
}

// ---------------------------------------------------------------- SSD1680

static bool ssdInit() {
  reset(10);
  if (!waitSsd(200)) return false;
  cmd(0x12);  // software reset
  if (!waitSsd(300)) return false;
  cmd(0x01); data(0xF9); data(0x00); data(0x00);  // 250 gate lines
  cmd(0x11); data(0x03);                          // x and y count up
  cmd(0x44); data(0x00); data(0x0F);              // x: bytes 0-15
  cmd(0x45); data(0x00); data(0x00); data(0xF9); data(0x00);  // y: 0-249
  cmd(0x18); data(0x80);                          // the built-in temperature sensor
  return waitSsd(200);
}

static void ssdRam(uint8_t which, const uint8_t* src) {
  cmd(0x4E); data(0x00);
  cmd(0x4F); data(0x00); data(0x00);
  cmd(which);
  digitalWrite(PIN_DC, HIGH);
  digitalWrite(PIN_CS, LOW);
  SPI.beginTransaction(SPI_SET);
  for (int i = 0; i < PBYTES; i++) SPI.transfer((uint8_t)~src[i]);  // the chip wants 1 = white
  SPI.endTransaction();
  digitalWrite(PIN_CS, HIGH);
}

static bool ssdShow(bool full) {
  if (!ssdInit()) return false;
  if (full) {
    cmd(0x3C); data(0x05);  // border: white
    ssdRam(0x24, frame);
    ssdRam(0x26, frame);
    cmd(0x22); data(0xF7);  // clock + analog on, temperature, full waveform, display, everything off again
    cmd(0x20);
    if (!waitSsd(6000)) return false;
  } else {
    cmd(0x3C); data(0x80);  // border: leave it alone
    ssdRam(0x26, prev);     // what's on the screen now
    ssdRam(0x24, frame);    // what it should become
    cmd(0x22); data(0xFC);  // clock + analog on, temperature, partial waveform (mode 2), display
    cmd(0x20);
    if (!waitSsd(3000)) return false;
    cmd(0x22); data(0x83);  // analog + clock off
    cmd(0x20);
    waitSsd(500);
  }
  cmd(0x10); data(0x01);  // deep sleep (keeps the picture; the next update starts with a reset)
  return true;
}

// ---------------------------------------------------------------- JD79661

static const uint8_t LUT20[8] = {0x01, 0x00, 0x14, 0x14, 0x01, 0x00, 0x00, 0x01};
static const uint8_t LUT21[8] = {0x01, 0x60, 0x14, 0x14, 0x01, 0x00, 0x00, 0x01};
static const uint8_t LUT22[8] = {0x01, 0x20, 0x14, 0x14, 0x01, 0x00, 0x00, 0x01};
static const uint8_t LUT23[8] = {0x01, 0x10, 0x14, 0x14, 0x01, 0x00, 0x00, 0x01};
static const uint8_t LUT24[8] = {0x01, 0x90, 0x14, 0x14, 0x01, 0x00, 0x00, 0x01};

static void jdLut(uint8_t reg, const uint8_t* l) {
  cmd(reg);
  dataN(l, 8);
  dataFill(0x00, 56 - 8);  // each waveform register takes 56 bytes
}

static bool jdInit() {
  reset(100);
  cmd(0x00); data(0xF7); data(0x8A);                                    // panel setting
  cmd(0x01); data(0x03); data(0x00); data(0x3F); data(0x3F); data(0x03);  // power
  cmd(0x03); data(0x00);
  cmd(0x06); data(0x27); data(0x27); data(0x2F);                       // booster
  cmd(0x30); data(0x0D);
  cmd(0x60); data(0x22);
  cmd(0x82); data(0x07);
  cmd(0xE3); data(0x88);
  cmd(0x41); data(0x00);
  cmd(0x61); data(0x80); data(0x00); data(0xFA);                       // 128 x 250
  cmd(0x65); data(0x00); data(0x00); data(0x00);
  cmd(0x50); data(0xB7);
  cmd(0x10); dataFill(0xFF, PBYTES);                                   // the "old" picture: white
  return true;
}

static bool jdShow() {
  jdInit();
  cmd(0x50); data(0xD7);
  cmd(0x13);  // the new picture: rows the other way round, 1 = white, the 6 hidden bits white
  digitalWrite(PIN_DC, HIGH);
  digitalWrite(PIN_CS, LOW);
  SPI.beginTransaction(SPI_SET);
  for (int r = 0; r < PH; r++) {
    const uint8_t* src = frame + (PH - 1 - r) * PSTRIDE;
    for (int b = 0; b < PSTRIDE; b++) {
      uint8_t v = (uint8_t)~src[b];
      if (b == PSTRIDE - 1) v |= 0x3F;
      SPI.transfer(v);
    }
  }
  SPI.endTransaction();
  digitalWrite(PIN_CS, HIGH);
  jdLut(0x20, LUT20);
  jdLut(0x21, LUT21);
  jdLut(0x24, LUT24);
  jdLut(0x22, LUT22);
  jdLut(0x23, LUT23);
  // an idle JD79661 holds BUSY high. Still low after a while: this is not one (an SSD1680 sits low when idle)
  const uint32_t t0 = millis();
  while (digitalRead(PIN_BUSY) == LOW) {
    if (millis() - t0 > 300) return false;
    delay(2);
  }
  cmd(0x17); data(0xA5);  // power on, refresh, power off
  if (!waitJd(15000)) return false;
  cmd(0x07); data(0xA5);  // deep sleep
  return true;
}

// ---------------------------------------------------------------- public

static Chip detect() {
  // after a reset an idle SSD1680 holds BUSY low, an idle JD79661 holds it high
  reset(20);
  delay(200);
  int high = 0;
  for (int i = 0; i < 10; i++) {
    if (digitalRead(PIN_BUSY) == HIGH) high++;
    delay(5);
  }
  return high >= 7 ? JD79661 : SSD1680;
}

void begin(Chip forced, bool fromSleep) {
  // set the levels first, then let go of the deep-sleep hold, so power, RST and CS never glitch low
  for (int p : {PIN_PWR, PIN_RST, PIN_CS}) {
    pinMode(p, OUTPUT);
    digitalWrite(p, HIGH);  // power: the screen's power switch on
    gpio_hold_dis((gpio_num_t)p);
  }
  pinMode(PIN_BUSY, INPUT);
  pinMode(PIN_DC, OUTPUT);
  digitalWrite(PIN_DC, HIGH);
  SPI.begin(PIN_SCK, -1, PIN_MOSI, -1);  // no MISO: the S3's default MISO pin (13) is this board's DC
  const bool same = forced == AUTO ? guessed : (!guessed && cur == forced);
  if (fromSleep && rtcMagic == MAGIC && same) return;  // the chip and the picture are known
  delay(50);
  guessed = forced == AUTO;
  cur = guessed ? detect() : forced;
  primed = false;
  rtcMagic = MAGIC;
}

void holdForSleep() {
  // keep the screen powered and its RST and CS high while the ESP32 sleeps (the panel itself is in deep sleep)
  for (int p : {PIN_PWR, PIN_RST, PIN_CS}) {
    digitalWrite(p, HIGH);
    gpio_hold_en((gpio_num_t)p);
  }
  gpio_deep_sleep_hold_en();
}

Chip chip() { return cur; }
bool autoDetected() { return guessed; }
const char* chipName() { return cur == JD79661 ? "JD79661" : "SSD1680"; }
uint32_t lastMs() { return tookMs; }
uint32_t nappedMs() { return napMs; }
void allowNap(bool on) { napOk = on; }

bool show(const uint8_t* fb, bool full, bool flip, bool dark) {
  const uint32_t t0 = millis();
  napMs = 0;
  pack(fb, flip, dark);
  if (!primed) full = true;  // the first picture after start-up is always a clean one
  bool ok = cur == JD79661 ? jdShow() : ssdShow(full);
  if (!ok && guessed) {      // timed out: probably the other chip
    cur = cur == JD79661 ? SSD1680 : JD79661;
    ok = cur == JD79661 ? jdShow() : ssdShow(true);
  }
  if (ok) {
    memcpy(prev, frame, sizeof prev);
    primed = true;
  }
  tookMs = millis() - t0;
  return ok;
}

}  // namespace epd
