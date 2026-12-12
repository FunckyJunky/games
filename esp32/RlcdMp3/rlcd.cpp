#include "rlcd.h"
#include <Arduino.h>
#include <SPI.h>
#include "gfx.h"

namespace rlcd {

static SPIClass spi(HSPI);
static uint8_t* out = nullptr;

static void cmd(uint8_t c) {
  digitalWrite(PIN_DC, LOW);
  digitalWrite(PIN_CS, LOW);
  spi.transfer(c);
  digitalWrite(PIN_CS, HIGH);
}

static void cmdData(uint8_t c, const uint8_t* d, size_t n) {
  digitalWrite(PIN_DC, LOW);
  digitalWrite(PIN_CS, LOW);
  spi.transfer(c);
  if (n) {
    digitalWrite(PIN_DC, HIGH);
    spi.writeBytes(d, n);
  }
  digitalWrite(PIN_CS, HIGH);
}

template <size_t N>
static void cd(uint8_t c, const uint8_t (&d)[N]) { cmdData(c, d, N); }

void begin(uint32_t spiHz) {
  pinMode(PIN_DC, OUTPUT);
  pinMode(PIN_CS, OUTPUT);
  pinMode(PIN_RST, OUTPUT);
  digitalWrite(PIN_CS, HIGH);
  digitalWrite(PIN_DC, HIGH);
  if (!out) out = (uint8_t*)malloc(gfx::PACKED);

  spi.begin(PIN_SCK, -1, PIN_MOSI, -1);
  spi.beginTransaction(SPISettings(spiHz, MSBFIRST, SPI_MODE0));

  digitalWrite(PIN_RST, HIGH); delay(50);
  digitalWrite(PIN_RST, LOW);  delay(20);
  digitalWrite(PIN_RST, HIGH); delay(50);

  // Waveshare's ST7305 start-up sequence
  cd(0xD6, {0x17, 0x02});                // NVM load control
  cd(0xD1, {0x01});                      // booster on
  cd(0xC0, {0x11, 0x04});                // gate voltage
  cd(0xC1, {0x69, 0x69, 0x69, 0x69});    // VSHP
  cd(0xC2, {0x19, 0x19, 0x19, 0x19});    // VSLP
  cd(0xC4, {0x4B, 0x4B, 0x4B, 0x4B});    // VSHN
  cd(0xC5, {0x19, 0x19, 0x19, 0x19});    // VSLN
  cd(0xD8, {0x80, 0xE9});                // OSC
  cd(0xB2, {0x02});                      // frame rate
  cd(0xB3, {0xE5, 0xF6, 0x05, 0x46, 0x77, 0x77, 0x77, 0x77, 0x76, 0x45});  // high-power gate EQ
  cd(0xB4, {0x05, 0x46, 0x77, 0x77, 0x77, 0x77, 0x76, 0x45});              // low-power gate EQ
  cd(0x62, {0x32, 0x03, 0x1F});          // gate timing
  cd(0xB7, {0x13});                      // source EQ
  cd(0xB0, {0x64});                      // gate line setting
  cmd(0x11);                             // sleep out
  delay(200);
  cd(0xC9, {0x00});                      // source voltage select
  cd(0x36, {0x48});                      // memory access
  cd(0x3A, {0x11});                      // data format
  cd(0xB9, {0x20});                      // gamma mode: mono
  cd(0xB8, {0x29});                      // panel setting
  cmd(0x21);                             // inversion on
  cd(0x2A, {0x12, 0x2A});                // columns
  cd(0x2B, {0x00, 0xC7});                // rows
  cd(0x35, {0x00});                      // tearing effect line on
  cd(0xD0, {0xFF});                      // auto power down off
  cmd(0x38);                             // high-power mode
  cmd(0x29);                             // display on
}

void show(bool paper, bool rot180) {
  if (!out) return;
  gfx::pack(out, paper, rot180);
  cd(0x2A, {0x12, 0x2A});
  cd(0x2B, {0x00, 0xC7});
  cmdData(0x2C, out, gfx::PACKED);
}

}  // namespace rlcd
