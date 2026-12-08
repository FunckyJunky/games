// RLCD board: the Waveshare ESP32-S3-RLCD-4.2's 4.2" reflective LCD (ST7305, 400x300, black and white, no backlight).
// Home Front draws in colour as on every board; here each pixel's brightness becomes black or white with ordered
// (Bayer 8x8) dithering: the DOS colours' bright text comes out solid, dim parts as a fine pattern, photos and
// video as a dithered picture. Pins and start-up commands from Waveshare's examples (github.com/waveshareteam/ESP32-S3-RLCD-4.2).
#include "config.h"
#if HF_RLCD
#include <Arduino.h>
#include <SPI.h>
#include "lcd.h"
#include "rlcd_mono.h"

static const int PIN_SCK = 11, PIN_MOSI = 12, PIN_DC = 5, PIN_CS = 40, PIN_RST = 41;
static SPIClass spi(HSPI);
static uint8_t* packed = nullptr;    // the screen's own layout, 15000 bytes
static bool flipped = false, blank = false;

static void cmd(uint8_t c) {
  digitalWrite(PIN_DC, LOW); digitalWrite(PIN_CS, LOW);
  spi.transfer(c);
  digitalWrite(PIN_CS, HIGH);
}
static void cmdData(uint8_t c, const uint8_t* d, size_t n) {
  digitalWrite(PIN_DC, LOW); digitalWrite(PIN_CS, LOW);
  spi.transfer(c);
  if (n) { digitalWrite(PIN_DC, HIGH); spi.writeBytes(d, n); }
  digitalWrite(PIN_CS, HIGH);
}
template <size_t N> static void cd(uint8_t c, const uint8_t (&d)[N]) { cmdData(c, d, N); }

uint16_t lcdColor(int r, int g, int b) { return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)); }
int lcdBacklightPin() { return -1; }                 // (also tells motion.cpp: no QMI8658 here)
void lcdBacklight(int percent) { blank = percent <= 0; }   // no backlight: SCREEN OFF = a black screen
void lcdFlip(bool flip) { flipped = flip; }

void lcdBegin(bool flip) {
  flipped = flip;
  pinMode(PIN_DC, OUTPUT); pinMode(PIN_CS, OUTPUT); pinMode(PIN_RST, OUTPUT);
  digitalWrite(PIN_CS, HIGH); digitalWrite(PIN_DC, HIGH);
  if (!packed) packed = (uint8_t*)heap_caps_malloc(MONO_BYTES, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  spi.begin(PIN_SCK, -1, PIN_MOSI, -1);
  spi.beginTransaction(SPISettings(20000000, MSBFIRST, SPI_MODE0));
  digitalWrite(PIN_RST, HIGH); delay(50);
  digitalWrite(PIN_RST, LOW);  delay(20);
  digitalWrite(PIN_RST, HIGH); delay(50);
  cd(0xD6, {0x17, 0x02});                // NVM load control
  cd(0xD1, {0x01});                      // booster on
  cd(0xC0, {0x11, 0x04});                // gate voltage
  cd(0xC1, {0x69, 0x69, 0x69, 0x69});
  cd(0xC2, {0x19, 0x19, 0x19, 0x19});
  cd(0xC4, {0x4B, 0x4B, 0x4B, 0x4B});
  cd(0xC5, {0x19, 0x19, 0x19, 0x19});
  cd(0xD8, {0x80, 0xE9});
  cd(0xB2, {0x02});
  cd(0xB3, {0xE5, 0xF6, 0x05, 0x46, 0x77, 0x77, 0x77, 0x77, 0x76, 0x45});
  cd(0xB4, {0x05, 0x46, 0x77, 0x77, 0x77, 0x77, 0x76, 0x45});
  cd(0x62, {0x32, 0x03, 0x1F});
  cd(0xB7, {0x13});
  cd(0xB0, {0x64});
  cmd(0x11);                             // sleep out
  delay(200);
  cd(0xC9, {0x00});
  cd(0x36, {0x48});
  cd(0x3A, {0x11});
  cd(0xB9, {0x20});
  cd(0xB8, {0x29});
  cmd(0x21);
  cd(0x2A, {0x12, 0x2A});
  cd(0x2B, {0x00, 0xC7});
  cd(0x35, {0x00});
  cd(0xD0, {0xFF});
  cmd(0x38);
  cmd(0x29);                             // display on
}

void lcdPush(const uint8_t* fb, const uint16_t* lut, const uint16_t* lutDim, const uint16_t* plane) {
  (void)lutDim;                          // no scanlines on a black-and-white screen
  if (!packed) return;
  if (blank) memset(packed, 0, MONO_BYTES);
  else monoPack(fb, lut, plane, flipped, packed);
  cd(0x2A, {0x12, 0x2A});
  cd(0x2B, {0x00, 0xC7});
  cmdData(0x2C, packed, MONO_BYTES);
}
#endif
