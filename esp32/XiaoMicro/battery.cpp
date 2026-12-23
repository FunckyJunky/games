// The battery. The XIAO ESP32S3 charges a cell on its BAT pads but can't measure it: two equal resistors (220k) bring half
// of the cell's voltage to D0 (GPIO1, an ADC1 pin, so it works next to WiFi).
#include "app.h"
namespace battery {
static const int PIN = 1;
static float avg = 0;
static uint32_t last = 0;
static int under = 0;

// a LiPo cell at a light load
int toPercent(int mv) {
  static const int T[][2] = {{4180, 100}, {4100, 92}, {4000, 81}, {3900, 69}, {3850, 60}, {3800, 50}, {3760, 40}, {3720, 30}, {3680, 20}, {3600, 11}, {3500, 6}, {3400, 3}, {3300, 0}};
  if (mv >= T[0][0]) return 100;
  for (int i = 1; i < 13; i++)
    if (mv >= T[i][0]) return T[i][1] + (T[i - 1][1] - T[i][1]) * (mv - T[i][0]) / (T[i - 1][0] - T[i][0]);
  return 0;
}
int readNow() {
  uint32_t s = 0;
  for (int i = 0; i < 32; i++) s += analogReadMilliVolts(PIN);
  return (int)(s / 32.0f * 2.0f * S.cal + 0.5f);
}
void begin() {
  analogReadResolution(12);
  analogSetPinAttenuation(PIN, ADC_11db);
  if (S.bat) avg = readNow();
}
void tick() {
  if (millis() - last < 2000) return;
  last = millis();
  if (!S.bat) { avg = 0; under = 0; return; }
  int v = readNow();
  avg = avg < 1000 ? v : avg * 0.85f + v * 0.15f;
  int p = percent();
  under = p >= 0 && p <= S.low && !usb() ? under + 1 : 0;
}
int milli() { return S.bat ? (int)avg : 0; }
int percent() { return !S.bat || avg < 2500 || avg > 4500 ? -1 : toPercent((int)avg); }   // out of range: nothing wired
bool usb() { return HWCDC::isPlugged(); }
bool empty() { return under >= 10; }
}
