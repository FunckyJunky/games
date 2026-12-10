// Battery for the ESP32-S3-RLCD-4.2: reading, percentage, "on power" and the little indicator. See battery.h.
// Master copy: esp32/common/rlcd_battery/ (tools/rlcd-battery-sync.sh copies it into each sketch).
#include "battery.h"
#include <stdio.h>
#include <string.h>

#ifdef ARDUINO
#include <Arduino.h>
#include "driver/usb_serial_jtag.h"
static inline uint32_t nowMs() { return millis(); }
#else  // the PC simulators: values come from battery::simSet()
#include <chrono>
static inline uint32_t nowMs() {
  using namespace std::chrono;
  return (uint32_t)duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}
#endif

namespace battery {

static int pin_ = 4;
static bool started = false, have = false;
static float v_ = 0;                        // smoothed voltage (time constant about 1 s)
static uint32_t lastRead = 0, lastSlot = 0;
static float slotSum = 0;
static int slotN = 0;
constexpr int NS = 96;                      // 2 s means: the last 192 s
static float slots[NS];
static int nSlots = 0, head = 0;
static bool usb_ = false, plug = false, rising = false, high = false, present_ = false, power_ = false;
static uint32_t plugAt = 0, highSince = 0, shownAt = 0, lastStep = 0;
static int shown = -1;
static uint32_t stamp_ = 1;

#ifndef ARDUINO
static float simV = 3.9f;
static bool simPower = false;
void simSet(float v, bool pw) { simV = v; simPower = pw; have = false; shown = -1; }
#endif

// an 18650 under a light load; the top is Waveshare's own 4.12 V = 100 %
static const float CURVE[][2] = {{3.30f, 0},  {3.50f, 5},  {3.61f, 10}, {3.69f, 20}, {3.73f, 30}, {3.77f, 40},
                                 {3.81f, 50}, {3.87f, 60}, {3.93f, 70}, {3.99f, 80}, {4.06f, 90}, {4.12f, 100}};
static int pctOf(float v) {
  const int n = sizeof CURVE / sizeof CURVE[0];
  if (v <= CURVE[0][0]) return 0;
  if (v >= CURVE[n - 1][0]) return 100;
  for (int i = 1; i < n; i++)
    if (v < CURVE[i][0]) {
      float f = (v - CURVE[i - 1][0]) / (CURVE[i][0] - CURVE[i - 1][0]);
      return (int)(CURVE[i - 1][1] + f * (CURVE[i][1] - CURVE[i - 1][1]) + 0.5f);
    }
  return 100;
}

static float readVolts() {
#ifdef ARDUINO
  uint32_t s = 0;
  for (int i = 0; i < 16; i++) s += analogReadMilliVolts(pin_);
  return s / 16.0f * 3.0f / 1000.0f;  // 1:3 divider
#else
  return simV;
#endif
}

static float slot(int k) { return slots[(head - 1 - k + NS * 4) % NS]; }  // k slots ago (0 = newest)
static float mean(int k0, int k1) {
  float s = 0;
  for (int k = k0; k <= k1; k++) s += slot(k);
  return s / (k1 - k0 + 1);
}

static void judge(uint32_t now) {
  // a charger plugged in / pulled out: a step of 30+ mV that holds for 4 s
  if (nSlots >= 7) {
    float a0 = slot(0), a1 = slot(1);
    float bmax = slot(3), bmin = slot(3);
    for (int k = 4; k <= 6; k++) {
      if (slot(k) > bmax) bmax = slot(k);
      if (slot(k) < bmin) bmin = slot(k);
    }
    float amin = a0 < a1 ? a0 : a1, amax = a0 > a1 ? a0 : a1;
    if (amin - bmax >= 0.030f && !plug) { plug = true; plugAt = now; }
    if (bmin - amax >= 0.030f) plug = false;
  }
  // rising for minutes: charging (also when it was plugged in before we started)
  if (nSlots >= 90) {
    float d = mean(0, 14) - mean(75, 89);
    rising = d >= 0.012f;
    if (d <= -0.008f && plug && now - plugAt > 300000) plug = false;  // falling: it isn't on a charger
  }
}

void begin(int pin) {
  pin_ = pin;
#ifdef ARDUINO
  analogReadResolution(12);
  analogSetPinAttenuation(pin_, ADC_11db);
#endif
  started = true;
  update();
}

void update() {
  if (!started) return;
  uint32_t now = nowMs();
  if (have && now - lastRead < 250) return;
  lastRead = now;
  float v = readVolts();
  if (!have) {
    v_ = v;
    have = true;
    lastSlot = now;
  } else {
    v_ += (v - v_) * 0.25f;
  }
  slotSum += v;
  slotN++;
  if (now - lastSlot >= 2000) {
    slots[head] = slotSum / slotN;
    head = (head + 1) % NS;
    if (nSlots < NS) nSlots++;
    slotSum = 0;
    slotN = 0;
    lastSlot = now;
    judge(now);
  }
#ifdef ARDUINO
  usb_ = usb_serial_jtag_is_connected();
#else
  usb_ = simPower;
#endif
  present_ = v_ > 2.6f && v_ < 4.6f;
  if (v_ >= 4.19f) {
    if (!highSince) highSince = now ? now : 1;
    if (now - highSince > 20000) high = true;
  } else {
    highSince = 0;
    if (v_ < 4.15f) high = false;
  }
  bool was = power_;
  power_ = !present_ || usb_ || plug || rising || high;
  if (was && !power_) shown = -1;  // off the charger: show the real level again

  // the percentage on the icon
  int target = pctOf(power_ ? v_ - 0.08f : v_);  // a charger lifts the voltage by about 80 mV
  if (!present_) target = 0;
  if (shown < 0) {
    shown = target;
    shownAt = lastStep = now;
  } else if (power_) {
    // on power it only goes up, 1 % at a time (at most every 30 s), and on to 100 once it holds 4.2 V
    if ((target > shown || high) && shown < 100 && now - lastStep >= 30000) {
      shown++;
      lastStep = now;
    }
  } else if (target <= shown - 2 || target >= shown + 3) {
    shown = target;
    shownAt = now;
  } else if (target != shown) {
    if (now - shownAt > 60000) {
      shown = target;
      shownAt = now;
    }
  } else {
    shownAt = now;
  }
  uint32_t st = (uint32_t)shown * 8 + (power_ ? 1 : 0) + (present_ ? 2 : 0) + (full() ? 4 : 0) + 1;
  stamp_ = st;
}

bool  present() { return present_; }
float volts() { return v_; }
int   percent() { return shown < 0 ? 0 : shown; }
bool  power() { return power_; }
bool  full() { return power_ && present_ && shown >= 100; }
bool  charging() { return power_ && present_ && shown < 100; }
bool  usbHost() { return usb_; }
uint32_t stamp() { return stamp_; }

const char* status() {
  if (!present_) return "NO BATTERY";
  if (full()) return "FULL";
  if (power_) return "CHARGING";
  return "ON BATTERY";
}

void describe(char* out, size_t n) {
  if (!present_) {
    snprintf(out, n, "%.2f V  NO BATTERY%s", v_, usb_ ? " (USB)" : "");
    return;
  }
  snprintf(out, n, "%.2f V  %d %%  %s%s", v_, percent(), status(), usb_ ? " (USB)" : "");
}

// ------------------------------------------------------------------ the indicator

// 5x7 digits, '%' and '-' (rows top to bottom, bit 4 = left)
static const uint8_t DIG[12][7] = {
    {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}, {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E},
    {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}, {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E},
    {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}, {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E},
    {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}, {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08},
    {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}, {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C},
    {0x18, 0x19, 0x02, 0x04, 0x08, 0x13, 0x03},  // %
    {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00},  // -
};
// lightning bolts: 5x8 (small) and 6x12 (tall)
static const uint8_t BOLT[8] = {0x03, 0x06, 0x0C, 0x1F, 0x06, 0x0C, 0x18, 0x10};
static const uint8_t BOLT_T[12] = {0x03, 0x06, 0x06, 0x0C, 0x18, 0x3F, 0x3F, 0x06, 0x0C, 0x18, 0x18, 0x30};

static void label(char* t, size_t n) {
  if (!present_) snprintf(t, n, "--%%");
  else snprintf(t, n, "%d%%", percent() > 100 ? 100 : percent());
}
static int glyph(char c) { return c >= '0' && c <= '9' ? c - '0' : c == '%' ? 10 : 11; }

// size 1: 11 px high, 5x7 digits. size 2: 14 px high with double-height digits (fits the 8x16 text bars)
struct Lay { int h, dy, ty, boltW, boltY, bodyW, nubY, nubH, fillW, fillH; };
static const Lay LAY[2] = {{11, 1, 2, 5, 1, 20, 3, 5, 16, 7}, {14, 2, 0, 6, 1, 22, 4, 6, 18, 10}};
static const Lay& lay(int size) { return LAY[size >= 2 ? 1 : 0]; }

int height(int size) { return lay(size).h; }

int width(int size) {
  const Lay& L = lay(size);
  char t[16];
  label(t, sizeof t);
  int w = (int)strlen(t) * 6 - 1 + 3 + L.bodyW + 2;
  if (power_) w += L.boltW + 2;
  return w;
}

int draw(int x, int y, Px px, bool ink, int size) {
  const Lay& L = lay(size);
  const int w = width(size), h = L.h;
  auto dot = [&](int dx, int dy, bool on) { px(x + dx, y + dy, on ? ink : !ink); };
  for (int dy = -1; dy <= h; dy++)
    for (int dx = -1; dx <= w; dx++) dot(dx, dy, false);
  int cx = 0;
  if (power_) {
    int rows = size >= 2 ? 12 : 8;
    for (int r = 0; r < rows; r++)
      for (int c = 0; c < L.boltW; c++) {
        bool on = size >= 2 ? (BOLT_T[r] & (0x20 >> c)) : (BOLT[r] & (0x10 >> c));
        if (on) dot(cx + c, L.boltY + r, true);
      }
    cx += L.boltW + 2;
  }
  char t[16];
  label(t, sizeof t);
  for (const char* p = t; *p; p++) {
    const uint8_t* g = DIG[glyph(*p)];
    for (int r = 0; r < 7 * L.dy; r++)
      for (int c = 0; c < 5; c++)
        if (g[r / L.dy] & (0x10 >> c)) dot(cx + c, L.ty + r, true);
    cx += 6;
  }
  cx += 2;
  // the battery: body, nub, and the fill inside it
  uint32_t now = nowMs();
  const int bw = L.bodyW;
  bool lowBlink = present_ && !power_ && percent() < 10 && (now / 500) % 2;
  if (!lowBlink) {
    for (int i = 0; i < bw; i++) dot(cx + i, 0, true), dot(cx + i, h - 1, true);
    for (int j = 0; j < h; j++) dot(cx, j, true), dot(cx + bw - 1, j, true);
    for (int j = L.nubY; j < L.nubY + L.nubH; j++) dot(cx + bw, j, true), dot(cx + bw + 1, j, true);
  }
  int fw = present_ ? (percent() * L.fillW + 50) / 100 : 0;
  if (present_ && percent() > 0 && fw < 1) fw = 1;
  if (charging()) {  // the empty part fills up over and over
    fw += (int)((now % 2000) * (L.fillW + 1 - fw) / 2000);
    if (fw > L.fillW) fw = L.fillW;
  }
  for (int j = 0; j < L.fillH; j++)
    for (int i = 0; i < fw; i++) dot(cx + 2 + i, 2 + j, true);
  if (!present_) {  // an X: no battery
    int n = L.fillH, x0 = cx + 2 + (L.fillW - n) / 2;
    for (int i = 0; i < n; i++) dot(x0 + i, 2 + i, true), dot(x0 + n - 1 - i, 2 + i, true);
  }
  return w;
}

int drawRight(int xr, int y, Px px, bool ink, int size) {
  int x = xr - width(size) + 1;
  draw(x, y, px, ink, size);
  return x;
}

}  // namespace battery
