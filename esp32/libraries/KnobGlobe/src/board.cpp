// board.cpp: see board.h. Set-up order and values are ELECROW's (RotaryScreen_2_1.ino, the factory firmware).
#include "board.h"
#include <Wire.h>
#include <Arduino_GFX_Library.h>
#include <PCF8574.h>
#include <esp_heap_caps.h>
#include <esp_partition.h>
#include <soc/gpio_reg.h>
#include "tex.h"

namespace board {

// P0 touch reset, P2 touch INT, P3 LCD power (low = on: a P-MOSFET), P4 LCD reset, P5 knob push
static PCF8574 pcf(0x21);
static Arduino_DataBus *bus = new Arduino_SWSPI(GFX_NOT_DEFINED /* DC: 9-bit SPI */, 16 /* CS */, 2 /* SCK */, 1 /* SDA */, GFX_NOT_DEFINED);
static Arduino_ESP32RGBPanel *rgb = new Arduino_ESP32RGBPanel(
  40 /* DE */, 7 /* VSYNC */, 15 /* HSYNC */, 41 /* PCLK */,
  46, 3, 8, 18, 17 /* R0-R4 */, 14, 13, 12, 11, 10, 9 /* G0-G5 */, 5, 45, 48, 47, 21 /* B0-B4 */,
  1, 10, 4, 20 /* hsync polarity, front porch, pulse, back porch */, 1, 10, 4, 20 /* vsync */,
  0 /* pclk active neg */, 12000000 /* pixel clock */, false /* native endian */, 0, 0, 480 * 20 /* bounce buffer */);
static Arduino_RGB_Display *gfx = new Arduino_RGB_Display(480, 480, rgb, 0, true, bus, GFX_NOT_DEFINED,
  st7701_type5_init_operations, sizeof(st7701_type5_init_operations));

static uint16_t *fb = nullptr, *backBuf = nullptr;
static bool pcfOk = false, panelOk = false, touchOk = false;
static char line[160];

uint16_t *back() { return backBuf; }
uint32_t refreshes() { return 0; }

void present() {
  // the panel reads this buffer through the CPU cache (bounce buffers), so a plain copy is enough
  memcpy(fb, backBuf, 480 * 480 * 2);
}

void present(int dx, int dy) {   // shifted by dx, dy (screen shake); the uncovered edge goes black
  if (!dx && !dy) { present(); return; }
  dx = dx < -40 ? -40 : (dx > 40 ? 40 : dx);
  dy = dy < -40 ? -40 : (dy > 40 ? 40 : dy);
  const int n = 480 - (dx < 0 ? -dx : dx);
  for (int y = 0; y < 480; y++) {
    uint16_t *row = fb + y * 480;
    const int sy = y - dy;
    if (sy < 0 || sy >= 480) { memset(row, 0, 480 * 2); continue; }
    const uint16_t *src = backBuf + sy * 480;
    if (dx >= 0) { memset(row, 0, dx * 2); memcpy(row + dx, src, n * 2); }
    else { memcpy(row, src - dx, n * 2); memset(row + n, 0, -dx * 2); }
  }
}

// ---------- touch (CST8xx at 0x15) ----------
bool touch(int &x, int &y) {
  Wire.beginTransmission(0x15);
  Wire.write(0x02);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)0x15, (uint8_t)5) != 5) return false;
  uint8_t n = Wire.read(), xh = Wire.read(), xl = Wire.read(), yh = Wire.read(), yl = Wire.read();
  if (n == 0 || n > 2) return false;
  x = ((xh & 0x0F) << 8) | xl;
  y = ((yh & 0x0F) << 8) | yl;
  return x < 480 && y < 480;
}

// ---------- knob ----------
bool knobPressed() { return pcf.digitalRead(P5, true) == LOW; }

static volatile int32_t enc;
static void IRAM_ATTR encIsr() {   // registers read directly: nothing here may live in flash
  static_assert(ENC_A >= 32 && ENC_B < 32, "pin registers below");
  int a = (REG_READ(GPIO_IN1_REG) >> (ENC_A - 32)) & 1, b = (REG_READ(GPIO_IN_REG) >> ENC_B) & 1;
  enc += (a == b) ? 1 : -1;        // ELECROW: A rising with B high = clockwise
}
int32_t knobCount() { return enc; }

// ---------- backlight ----------
static bool ledcOn = false;
void backlight(int percent) {
  percent = percent < 0 ? 0 : (percent > 100 ? 100 : percent);
  if (!ledcOn) { ledcAttach(BACKLIGHT, 5000, 8); ledcOn = true; }
  ledcWrite(BACKLIGHT, percent * 255 / 100);
}
void screenOn(int percent) {
  backlight(percent);
  pcf.digitalWrite(P3, LOW);       // LCD power on, last, like the factory firmware
}

// ---------- start-up: ELECROW's order ----------
bool begin() {
  Wire.begin(I2C_SDA, I2C_SCL);
  pcf.pinMode(P0, OUTPUT);         // touch reset
  pcf.pinMode(P2, OUTPUT);         // touch INT
  pcf.pinMode(P3, OUTPUT);         // LCD power
  pcf.pinMode(P4, OUTPUT);         // LCD reset
  pcf.pinMode(P5, INPUT_PULLUP);   // knob push
  pcfOk = pcf.begin();
  pcf.digitalWrite(P3, HIGH);
  delay(100);
  pcf.digitalWrite(P4, HIGH); delay(100); pcf.digitalWrite(P4, LOW); delay(120); pcf.digitalWrite(P4, HIGH); delay(120);
  pcf.digitalWrite(P0, HIGH); delay(100); pcf.digitalWrite(P0, LOW); delay(120); pcf.digitalWrite(P0, HIGH); delay(120);
  pcf.digitalWrite(P2, HIGH); delay(120);

  panelOk = gfx->begin();
  if (panelOk) {
    bus->beginWrite();               // MADCTL: keep the BGR bit, as ELECROW does
    bus->writeCommand(0x36);
    bus->write(0x08);
    bus->endWrite();
    gfx->fillScreen(0x0000);
    fb = gfx->getFramebuffer();
  }
  Wire.beginTransmission(0x15);
  touchOk = Wire.endTransmission() == 0;

  backBuf = (uint16_t *)heap_caps_malloc(480 * 480 * 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (backBuf) memset(backBuf, 0, 480 * 480 * 2);

  pinMode(ENC_A, INPUT);
  pinMode(ENC_B, INPUT);
  attachInterrupt(ENC_A, encIsr, CHANGE);
  snprintf(line, sizeof line, "panel %s · expander %s · touch %s · draw buffer %s",
           panelOk && fb ? "OK" : "FAILED", pcfOk ? "OK" : "NO ANSWER", touchOk ? "OK" : "NO ANSWER", backBuf ? "OK" : "NO MEMORY");
  return panelOk && fb && backBuf;
}

const char *status() { return line; }

const uint8_t *mapTextures(uint32_t &size) {
  size = 0;
  const esp_partition_t *p = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, (esp_partition_subtype_t)TEX_PART_SUBTYPE, TEX_PART_LABEL);
  if (!p) return nullptr;
  TexHeader h;
  if (esp_partition_read(p, 0, &h, sizeof h) != ESP_OK || memcmp(h.magic, TEX_MAGIC, 8) != 0 || h.total > p->size) return nullptr;
  const void *ptr = nullptr;
  esp_partition_mmap_handle_t mh;
  uint32_t len = (h.total + 0xFFFF) & ~0xFFFFu;
  if (len > p->size) len = p->size;
  if (esp_partition_mmap(p, 0, len, ESP_PARTITION_MMAP_DATA, &ptr, &mh) != ESP_OK) return nullptr;
  size = h.total;
  return (const uint8_t *)ptr;
}

}  // namespace board
