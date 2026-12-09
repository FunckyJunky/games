// board.cpp: see board.h
#include "board.h"
#include <Wire.h>
#include <driver/gpio.h>
#include <soc/gpio_reg.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_rgb.h>
#include <esp_partition.h>
#include "tex.h"

namespace board {

// ---------- PCF8574 at 0x21 ----------
// P0 touch reset, P1 -, P2 touch INT, P3 LED-ON (backlight power, low = on), P4 LCD reset, P5 knob switch,
// P6/P7 inputs. Inputs have to be written high.
static constexpr uint8_t PCF = 0x21, TOUCH = 0x15;
static uint8_t pcfOut = 0xFF;
static void pcfWrite(uint8_t v) {
  pcfOut = v;
  Wire.beginTransmission(PCF);
  Wire.write(v);
  Wire.endTransmission();
}
static void pcfPin(int pin, bool hi) { pcfWrite(hi ? (pcfOut | (1 << pin)) : (pcfOut & ~(1 << pin))); }

bool knobPressed() {
  if (Wire.requestFrom(PCF, (uint8_t)1) != 1) return false;
  return !(Wire.read() & (1 << 5));
}

// ---------- ST7701 set-up over 9-bit software SPI (CS 16, SCK 2, SDA 1) ----------
static constexpr int LCD_CS = 16, LCD_SCK = 2, LCD_SDA = 1;
static void spi9(bool data, uint8_t v) {
  auto bit = [](int b) {
    gpio_set_level((gpio_num_t)LCD_SDA, b);
    gpio_set_level((gpio_num_t)LCD_SCK, 1);
    gpio_set_level((gpio_num_t)LCD_SCK, 0);
  };
  bit(data);
  for (int i = 7; i >= 0; i--) bit((v >> i) & 1);
}
static void lcdCmd(uint8_t c, const uint8_t *d, int n) {
  gpio_set_level((gpio_num_t)LCD_CS, 0);
  spi9(false, c);
  for (int i = 0; i < n; i++) spi9(true, d[i]);
  gpio_set_level((gpio_num_t)LCD_CS, 1);
}
// ELECROW's sequence (Arduino_GFX st7701_type5_init_operations): command, count, data...; 0xFF count = page select
static const uint8_t ST7701_INIT[] = {
  0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x10,
  0xC0, 2, 0x3B, 0x00,
  0xC1, 2, 0x0B, 0x02,
  0xC2, 2, 0x00, 0x02,
  0xCC, 1, 0x10,
  0xCD, 1, 0x08,
  0xB0, 16, 0x02, 0x13, 0x1B, 0x0D, 0x10, 0x05, 0x08, 0x07, 0x07, 0x24, 0x04, 0x11, 0x0E, 0x2C, 0x33, 0x1D,
  0xB1, 16, 0x05, 0x13, 0x1B, 0x0D, 0x11, 0x05, 0x08, 0x07, 0x07, 0x24, 0x04, 0x11, 0x0E, 0x2C, 0x33, 0x1D,
  0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x11,
  0xB0, 1, 0x5D,
  0xB1, 1, 0x43,
  0xB2, 1, 0x81,
  0xB3, 1, 0x80,
  0xB5, 1, 0x43,
  0xB7, 1, 0x85,
  0xB8, 1, 0x20,
  0xC1, 1, 0x78,
  0xC2, 1, 0x78,
  0xD0, 1, 0x88,
  0xE0, 3, 0x00, 0x00, 0x02,
  0xE1, 11, 0x03, 0xA0, 0x00, 0x00, 0x04, 0xA0, 0x00, 0x00, 0x00, 0x20, 0x20,
  0xE2, 13, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0xE3, 4, 0x00, 0x00, 0x11, 0x00,
  0xE4, 2, 0x22, 0x00,
  0xE5, 16, 0x05, 0xEC, 0xA0, 0xA0, 0x07, 0xEE, 0xA0, 0xA0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0xE6, 4, 0x00, 0x00, 0x11, 0x00,
  0xE7, 2, 0x22, 0x00,
  0xE8, 16, 0x06, 0xED, 0xA0, 0xA0, 0x08, 0xEF, 0xA0, 0xA0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0xEB, 7, 0x00, 0x00, 0x40, 0x40, 0x00, 0x00, 0x00,
  0xED, 16, 0xFF, 0xFF, 0xFF, 0xBA, 0x0A, 0xBF, 0x45, 0xFF, 0xFF, 0x54, 0xFB, 0xA0, 0xAB, 0xFF, 0xFF, 0xFF,
  0xEF, 6, 0x10, 0x0D, 0x04, 0x08, 0x3F, 0x1F,
  0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x13,
  0xEF, 1, 0x08,
  0xFF, 5, 0x77, 0x01, 0x00, 0x00, 0x00,
  0x36, 1, 0x08,     // BGR
  0x3A, 1, 0x60,     // 18-bit interface (the 16 data lines are wired onto it)
};
static void st7701Init() {
  for (int p : {LCD_CS, LCD_SCK, LCD_SDA}) {
    gpio_reset_pin((gpio_num_t)p);
    gpio_set_direction((gpio_num_t)p, GPIO_MODE_OUTPUT);
  }
  gpio_set_level((gpio_num_t)LCD_CS, 1);
  gpio_set_level((gpio_num_t)LCD_SCK, 0);
  gpio_set_level((gpio_num_t)LCD_SDA, 0);
  lcdCmd(0x01, nullptr, 0);   // software reset
  delay(120);
  for (size_t i = 0; i < sizeof ST7701_INIT;) {
    uint8_t c = ST7701_INIT[i], n = ST7701_INIT[i + 1];
    lcdCmd(c, ST7701_INIT + i + 2, n);
    i += 2 + n;
  }
  lcdCmd(0x11, nullptr, 0);   // sleep out
  delay(100);
  lcdCmd(0x29, nullptr, 0);   // display on
  delay(50);
}

// ---------- RGB panel, three frame buffers in PSRAM ----------
static esp_lcd_panel_handle_t panel;
static uint16_t *fbs[3];
static volatile uint32_t frames;
static uint32_t reqAt;

static bool IRAM_ATTR onFrame(esp_lcd_panel_handle_t, const esp_lcd_rgb_panel_event_data_t *, void *) {
  frames++;
  return false;
}

static bool panelStart() {
  esp_lcd_rgb_panel_config_t cfg = {};
  cfg.clk_src = LCD_CLK_SRC_DEFAULT;
  cfg.timings.pclk_hz = 12000000;
  cfg.timings.h_res = 480;
  cfg.timings.v_res = 480;
  cfg.timings.hsync_pulse_width = 4;
  cfg.timings.hsync_back_porch = 20;
  cfg.timings.hsync_front_porch = 10;
  cfg.timings.vsync_pulse_width = 4;
  cfg.timings.vsync_back_porch = 20;
  cfg.timings.vsync_front_porch = 10;
  cfg.timings.flags.hsync_idle_low = 0;
  cfg.timings.flags.vsync_idle_low = 0;
  cfg.timings.flags.de_idle_high = 0;
  cfg.timings.flags.pclk_active_neg = 0;
  cfg.timings.flags.pclk_idle_high = 0;
  cfg.data_width = 16;
  cfg.bits_per_pixel = 16;
  cfg.num_fbs = 3;
  cfg.bounce_buffer_size_px = 480 * 20;
  cfg.dma_burst_size = 64;
  cfg.hsync_gpio_num = 15;
  cfg.vsync_gpio_num = 7;
  cfg.de_gpio_num = 40;
  cfg.pclk_gpio_num = 41;
  cfg.disp_gpio_num = -1;
  const int data[16] = {5, 45, 48, 47, 21,          // B0..B4
                        14, 13, 12, 11, 10, 9,      // G0..G5
                        46, 3, 8, 18, 17};          // R0..R4
  for (int i = 0; i < 16; i++) cfg.data_gpio_nums[i] = data[i];
  cfg.flags.fb_in_psram = 1;
  if (esp_lcd_new_rgb_panel(&cfg, &panel) != ESP_OK) return false;
  esp_lcd_rgb_panel_event_callbacks_t cbs = {};
  cbs.on_frame_buf_complete = onFrame;
  esp_lcd_rgb_panel_register_event_callbacks(panel, &cbs, nullptr);
  if (esp_lcd_panel_reset(panel) != ESP_OK || esp_lcd_panel_init(panel) != ESP_OK) return false;
  void *a, *b, *c;
  if (esp_lcd_rgb_panel_get_frame_buffer(panel, 3, &a, &b, &c) != ESP_OK) return false;
  fbs[0] = (uint16_t *)a; fbs[1] = (uint16_t *)b; fbs[2] = (uint16_t *)c;
  for (auto f : fbs) memset(f, 0, 480 * 480 * 2);
  return true;
}

uint16_t *frame(int i) { return fbs[i]; }
uint32_t refreshes() { return frames; }

void present(int i) {
  esp_lcd_panel_draw_bitmap(panel, 0, 0, 480, 480, fbs[i]);   // one of its own buffers: the driver just switches
  reqAt = frames;   // read after the switch was requested: any refresh counted from here shows the new frame
}

void waitShown() {
  uint32_t t0 = millis();
  while (frames == reqAt && millis() - t0 < 80) vTaskDelay(1);
}

// ---------- touch (CST8xx) ----------
bool touch(int &x, int &y) {
  Wire.beginTransmission(TOUCH);
  Wire.write(0x02);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(TOUCH, (uint8_t)5) != 5) return false;
  uint8_t n = Wire.read(), xh = Wire.read(), xl = Wire.read(), yh = Wire.read(), yl = Wire.read();
  if (n == 0 || n > 2) return false;
  x = ((xh & 0x0F) << 8) | xl;
  y = ((yh & 0x0F) << 8) | yl;
  return x < 480 && y < 480;
}

// ---------- knob ----------
static volatile int32_t enc;
static void IRAM_ATTR encIsr() {   // registers read directly: nothing here may live in flash
  static_assert(ENC_A >= 32 && ENC_B < 32, "pin registers below");
  int a = (REG_READ(GPIO_IN1_REG) >> (ENC_A - 32)) & 1, b = (REG_READ(GPIO_IN_REG) >> ENC_B) & 1;
  enc += (a == b) ? 1 : -1;     // ELECROW: A rising with B high = clockwise
}
int32_t knobCount() { return enc; }

// ---------- backlight ----------
void backlight(int percent) {
  percent = percent < 0 ? 0 : (percent > 100 ? 100 : percent);
  ledcWrite(BACKLIGHT, percent * 255 / 100);
}
void screenOn() { pcfPin(3, false); }

// ---------- all of it ----------
bool begin() {
  Wire.begin(I2C_SDA, I2C_SCL, 100000);   // the PCF8574 is a 100 kHz part
  pinMode(BACKLIGHT, OUTPUT);
  digitalWrite(BACKLIGHT, LOW);
  pinMode(LED, OUTPUT);
  digitalWrite(LED, LOW);
  // ELECROW's power-up order: backlight power off, LCD reset, touch reset, touch INT high
  pcfWrite(0xFF);
  delay(100);
  pcfPin(4, true); delay(100); pcfPin(4, false); delay(120); pcfPin(4, true); delay(120);
  pcfPin(0, true); delay(100); pcfPin(0, false); delay(120); pcfPin(0, true); delay(120);
  pcfPin(2, true); delay(120);
  st7701Init();
  bool ok = panelStart();
  ledcAttach(BACKLIGHT, 5000, 8);
  ledcWrite(BACKLIGHT, 0);
  pinMode(ENC_A, INPUT_PULLUP);
  pinMode(ENC_B, INPUT_PULLUP);
  attachInterrupt(ENC_A, encIsr, CHANGE);
  return ok;
}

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
