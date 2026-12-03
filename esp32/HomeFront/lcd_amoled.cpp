// The C6 board's 1.8" AMOLED: 368x448, a CO5300 chip (an SH8601 on the board's first version) over QSPI with DMA
// (ESP-IDF esp_lcd). It shows the LCD_W x LCD_H picture (224x184: the panel's 448x368 halved) made as big as it fits
// (nearest pixel: 2x sideways, the whole panel; 1.64x upright, 368x302) and turned any of 4 ways. Only the picture's
// rectangle is sent each frame; the rest of the panel stays black (on an AMOLED that is off). Every 3 minutes the
// picture moves a few pixels into the free space (or, filling the panel, slides inside it), so a clock left on for days
// doesn't burn into the panel.
#include "config.h"
#if HF_C6
#include <Arduino.h>
#include <Wire.h>
#include "esp_lcd_panel_io.h"
#include "driver/spi_master.h"
#include "freertos/semphr.h"
#include "lcd.h"

#define BAND 8                                   // panel lines per DMA piece
static esp_lcd_panel_io_handle_t io = nullptr;
static uint16_t* bufs[2];
static SemaphoreHandle_t freeBufs;
static bool sh = false;                          // SH8601 (first board version) instead of CO5300
static bool dispOn = true, needClear = true;
static int turnNow = 1, nudge = 0, nudgeStep = 0;
static uint32_t nudgeAt = 0;
// where the picture sits on the panel (upright panel coordinates), and which picture pixel each panel pixel shows:
// index into the picture = A[u] + B[v] (u across the rectangle, v down it); dA / dB: an odd picture line
static int cx = 0, cy = 0, cw = 0, ch = 0;
static uint16_t A[AMOLED_W], B[AMOLED_H];
static uint8_t dA[AMOLED_W], dB[AMOLED_H];
static const uint16_t* planePal = nullptr;       // the 8-bit picture's colours
void lcdPlanePal(const uint16_t* pal) { planePal = pal; }

static bool IRAM_ATTR doneCb(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t*, void*) {
  BaseType_t woke = pdFALSE;
  xSemaphoreGiveFromISR(freeBufs, &woke);
  return woke == pdTRUE;
}

// QSPI: a command is 0x02, then 0x00 <cmd> 0x00, its parameters on one line; pixels are 0x32 00 2C/3C 00, then 4 lines
static void cmd(uint8_t c, const uint8_t* d = nullptr, int n = 0) { esp_lcd_panel_io_tx_param(io, (0x02u << 24) | ((uint32_t)c << 8), d, n); }
static void cmd1(uint8_t c, uint8_t a) { cmd(c, &a, 1); }

uint16_t lcdColor(int r, int g, int b) {
  r = constrain(r, 0, 255); g = constrain(g, 0, 255); b = constrain(b, 0, 255);
  uint16_t v = (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
  return (uint16_t)((v >> 8) | (v << 8));       // the panel takes the high byte first, memory has the low byte first
}
static inline uint16_t dimPx(uint16_t p) {      // half as bright (scanlines), in the panel's byte order
  uint16_t q = __builtin_bswap16(p);
  return __builtin_bswap16((uint16_t)((q >> 1) & 0x7BEF));
}

// ---------------- I2C: the IO expander resets the screen and the touch chip ----------------
static bool i2cHas(uint8_t a) { Wire.beginTransmission(a); return Wire.endTransmission() == 0; }
static int expRead(uint8_t reg) {
  Wire.beginTransmission(EXP_ADDR); Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return -1;
  if (Wire.requestFrom((int)EXP_ADDR, 1) != 1) return -1;
  return Wire.read();
}
static void expWrite(uint8_t reg, uint8_t v) { Wire.beginTransmission(EXP_ADDR); Wire.write(reg); Wire.write(v); Wire.endTransmission(); }
static void resetChips() {
  const uint8_t m = (1 << EXP_LCD_RST) | (1 << EXP_TP_RST);
  int out = expRead(0x01), conf = expRead(0x03);
  if (out < 0 || conf < 0) { Serial.println("LCD: no IO expander (TCA9554) answers"); return; }
  expWrite(0x01, out & ~m);                      // low = reset ...
  expWrite(0x03, conf & ~m);                     // ... as outputs
  delay(20);
  expWrite(0x01, (out & ~m) | m);
  delay(150);
}

// ---------------- the picture's place ----------------
static inline int samp(int i, int dst, int src) { return (2 * i + 1) * src / (2 * dst); }   // nearest picture pixel
static void layout() {
  const int k = turnNow & 3;
  // as big as it fits: the picture's size across and down the upright panel (sideways its width runs down the 448)
  const int pw = (k & 1) ? LCD_H : LCD_W, ph = (k & 1) ? LCD_W : LCD_H;
  if (AMOLED_W * ph <= AMOLED_H * pw) { cw = AMOLED_W; ch = (AMOLED_W * ph + pw / 2) / pw; }
  else { ch = AMOLED_H; cw = (AMOLED_H * pw + ph / 2) / ph; }
  cw &= ~1; ch &= ~1;
  cx = ((AMOLED_W - cw) / 2) & ~1; cy = ((AMOLED_H - ch) / 2) & ~1;
  int su = 0, sv = 0;                                        // burn-in: into the free space (never off the panel) ...
  if (cw < AMOLED_W - 4) cx += nudge * 2; else if (ch < AMOLED_H - 4) cy += nudge * 2;
  else { su = nudge; sv = nudge; }                           // ... or, filling the panel, sliding inside it
  for (int u0 = 0; u0 < cw; u0++) {
    const int u = constrain(u0 + su, 0, cw - 1);
    int fx = 0, fy = 0;
    if (k == 0) fx = samp(u, cw, LCD_W);
    else if (k == 1) fy = samp(cw - 1 - u, cw, LCD_H);
    else if (k == 2) fx = samp(cw - 1 - u, cw, LCD_W);
    else fy = samp(u, cw, LCD_H);
    A[u0] = (uint16_t)(fx + fy * LCD_W); dA[u0] = (k & 1) ? (fy & 1) : 0;
  }
  for (int v0 = 0; v0 < ch; v0++) {
    const int v = constrain(v0 + sv, 0, ch - 1);
    int fx = 0, fy = 0;
    if (k == 0) fy = samp(v, ch, LCD_H);
    else if (k == 1) fx = samp(v, ch, LCD_W);
    else if (k == 2) fy = samp(ch - 1 - v, ch, LCD_H);
    else fx = samp(ch - 1 - v, ch, LCD_W);
    B[v0] = (uint16_t)(fx + fy * LCD_W); dB[v0] = (k & 1) ? 0 : (fy & 1);
  }
  needClear = true;
}
bool lcdToFb(int px, int py, int* fx, int* fy) {
  int u = px - cx, v = py - cy;
  if (u < 0 || v < 0 || u >= cw || v >= ch) return false;
  int i = A[u] + B[v];
  *fx = i % LCD_W; *fy = i / LCD_W;
  return true;
}
void lcdTurn(int turn) { turnNow = turn & 3; layout(); Serial.printf("LCD: turned %d\n", turnNow); }
int lcdTurnNow() { return turnNow; }
bool lcdIsSh8601() { return sh; }
int lcdBacklightPin() { return -1; }

static void window(int x, int y, int w, int h) {
  const int xo = sh ? 0 : 16;                    // CO5300: the panel's 368 columns start at column 16
  const uint8_t ca[] = { (uint8_t)((x + xo) >> 8), (uint8_t)(x + xo), (uint8_t)((x + xo + w - 1) >> 8), (uint8_t)(x + xo + w - 1) };
  const uint8_t ra[] = { (uint8_t)(y >> 8), (uint8_t)y, (uint8_t)((y + h - 1) >> 8), (uint8_t)(y + h - 1) };
  cmd(0x2A, ca, 4); cmd(0x2B, ra, 4);            // (waits for the last frame's pieces)
}
static void clearAll() {
  for (int i = 0; i < 2; i++) xSemaphoreTake(freeBufs, portMAX_DELAY);
  memset(bufs[0], 0, AMOLED_W * BAND * 2);
  for (int i = 0; i < 2; i++) xSemaphoreGive(freeBufs);
  window(0, 0, AMOLED_W, AMOLED_H);
  for (int y = 0; y < AMOLED_H; y += BAND) {
    xSemaphoreTake(freeBufs, portMAX_DELAY);
    int n = min(BAND, AMOLED_H - y);
    esp_lcd_panel_io_tx_color(io, (0x32u << 24) | ((y ? 0x3Cu : 0x2Cu) << 8), bufs[0], AMOLED_W * n * 2);
  }
}

void lcdBacklight(int percent) {
  if (!io) return;
  percent = constrain(percent, 0, 100);
  if (!percent) {
    if (dispOn) { cmd1(0x51, 0); cmd(0x28); dispOn = false; }
    return;
  }
  if (!dispOn) { cmd(0x29); dispOn = true; }
  cmd1(0x51, (uint8_t)map(percent, 1, 100, 10, 255));
}

void lcdBegin(int turn) {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, 400000);
  resetChips();
  sh = !i2cHas(TOUCH_CST820) && i2cHas(TOUCH_FT3168);    // the touch chip tells which screen chip it is
  Serial.printf("LCD: %s AMOLED 368x448\n", sh ? "SH8601" : "CO5300");

  spi_bus_config_t bus = {};
  bus.sclk_io_num = PIN_AMOLED_CLK;
  bus.data0_io_num = PIN_AMOLED_D0; bus.data1_io_num = PIN_AMOLED_D1;
  bus.data2_io_num = PIN_AMOLED_D2; bus.data3_io_num = PIN_AMOLED_D3;
  bus.max_transfer_sz = AMOLED_W * BAND * 2 + 64;
  ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));

  freeBufs = xSemaphoreCreateCounting(2, 2);
  esp_lcd_panel_io_spi_config_t cfg = {};
  cfg.cs_gpio_num = PIN_AMOLED_CS; cfg.dc_gpio_num = -1;
  cfg.spi_mode = 0; cfg.pclk_hz = AMOLED_HZ; cfg.trans_queue_depth = 4;
  cfg.on_color_trans_done = doneCb; cfg.user_ctx = nullptr;
  cfg.lcd_cmd_bits = 32; cfg.lcd_param_bits = 8;
  cfg.flags.quad_mode = 1;                       // pixels on 4 lines, commands on 1
  ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &cfg, &io));
  for (int i = 0; i < 2; i++) bufs[i] = (uint16_t*)heap_caps_malloc(AMOLED_W * BAND * 2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);

  // start-up lists from Waveshare's board support package (brightness 0 until the first picture is there)
  cmd(0x01); delay(120);                         // software reset
  if (!sh) {
    cmd1(0xFE, 0x00); cmd1(0xC4, 0x80);            // page 0, SPI mode
    cmd1(0x36, 0x00); cmd1(0x3A, 0x55);            // RGB order, 16-bit colour
    cmd1(0x35, 0x00); cmd1(0x53, 0x20);            // tearing signal, brightness control on
    cmd1(0x51, 0x00); cmd1(0x63, 0xFF);
    cmd(0x11); delay(100);                         // awake
  } else {
    cmd(0x11); delay(120);
    const uint8_t tsl[] = { 0x01, 0xD1 }; cmd(0x44, tsl, 2);
    cmd1(0x36, 0x00); cmd1(0x3A, 0x55);
    cmd1(0x35, 0x00); cmd1(0x53, 0x20); delay(10);
    cmd1(0x51, 0x00); delay(10);
  }
  turnNow = turn & 3;
  layout();
  clearAll(); needClear = false;
  cmd(0x29); dispOn = true;                      // on (still black, brightness 0)
  delay(10);
}

void lcdPush(const uint8_t* fb, const uint16_t* lut, const uint16_t* lutDim, const uint16_t* plane16) {
  if (!io || !dispOn) return;                    // dark: nothing to send
  const uint8_t* plane = planePal ? (const uint8_t*)plane16 : nullptr;   // (8-bit: see lcdPlanePal)
  const uint16_t* PP = planePal;
  uint32_t now = millis();
  if (now - nudgeAt > 180000) {                  // every 3 minutes a few pixels further: 0 1 2 1 0 -1 -2 -1
    static const int8_t SEQ[8] = { 0, 1, 2, 1, 0, -1, -2, -1 };
    nudgeAt = now; nudgeStep = (nudgeStep + 1) & 7; nudge = SEQ[nudgeStep];
    layout();
  }
  if (needClear) { clearAll(); needClear = false; }
  window(cx, cy, cw, ch);
  int b = 0;
  for (int v0 = 0; v0 < ch; v0 += BAND, b ^= 1) {
    xSemaphoreTake(freeBufs, portMAX_DELAY);    // this buffer is free again
    int n = min(BAND, ch - v0);
    uint16_t* out = bufs[b];
    for (int r = 0; r < n; r++) {
      const int v = v0 + r;
      const uint8_t* src = fb + B[v];
      uint16_t* o = out + r * cw;
      if (!lutDim) {
        if (!plane) { for (int u = 0; u < cw; u++) o[u] = lut[src[A[u]]]; }
        else {
          const uint8_t* P = plane + B[v];
          for (int u = 0; u < cw; u++) { const int k = A[u]; const uint8_t i = src[k]; o[u] = i != 255 ? lut[i] : PP[P[k]]; }
        }
      } else {
        const bool rowDim = dB[v];
        const uint8_t* P = plane ? plane + B[v] : nullptr;
        for (int u = 0; u < cw; u++) {
          const int k = A[u]; const uint8_t i = src[k]; const bool d = rowDim || dA[u];
          o[u] = i != 255 ? (d ? lutDim[i] : lut[i]) : !P ? 0 : d ? dimPx(PP[P[k]]) : PP[P[k]];
        }
      }
    }
    esp_lcd_panel_io_tx_color(io, (0x32u << 24) | ((v0 ? 0x3Cu : 0x2Cu) << 8), out, cw * n * 2);
  }
}
#endif
