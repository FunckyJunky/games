// The C6 board's touch chip on I2C (after lcdBegin: it resets it and starts I2C): a CST820 at 0x15 (V2 / V3 board),
// or an FT3168 at 0x38 (the first version). Both keep the first finger at registers 0x02 (count), 0x03-0x06 (X, Y),
// in upright panel coordinates (0-367, 0-447).
#include "config.h"
#if HF_C6
#include <Arduino.h>
#include <Wire.h>
#include "touch.h"

static uint8_t addr = 0;
static uint32_t lastRead = 0;
static bool down = false;
static int lx = 0, ly = 0;

bool touchBegin() {
  for (uint8_t a : { (uint8_t)TOUCH_CST820, (uint8_t)TOUCH_FT3168 }) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { addr = a; break; }
  }
  if (!addr) { Serial.println("TOUCH: no touch chip"); return false; }
  if (addr == TOUCH_CST820) { Wire.beginTransmission(addr); Wire.write(0xFE); Wire.write(0x01); Wire.endTransmission(); }   // don't fall asleep
  pinMode(PIN_TOUCH_INT, INPUT_PULLUP);
  Serial.printf("TOUCH: %s at 0x%02X\n", addr == TOUCH_CST820 ? "CST820" : "FT3168", addr);
  return true;
}
const char* touchName() { return addr == TOUCH_CST820 ? "CST820" : addr == TOUCH_FT3168 ? "FT3168" : "NONE"; }

// ---------------- the PWR button, through the AXP2101 ----------------
// IRQ enable 2 (0x41) / IRQ status 2 (0x49): bit 3 = a short press of PWRON (write 1 to clear)
#define PMU_ADDR 0x34
static bool pmuOk = false;
static uint32_t pmuAt = 0;
static int pmuRead(uint8_t r) {
  Wire.beginTransmission(PMU_ADDR); Wire.write(r);
  if (Wire.endTransmission(false) != 0 || Wire.requestFrom((int)PMU_ADDR, 1) != 1) return -1;
  return Wire.read();
}
static void pmuWrite(uint8_t r, uint8_t v) { Wire.beginTransmission(PMU_ADDR); Wire.write(r); Wire.write(v); Wire.endTransmission(); }
bool pwrKeyBegin() {
  int en = pmuRead(0x41);
  if (en < 0) { Serial.println("PWR: no AXP2101"); return false; }
  pmuWrite(0x41, en | 0x08);                     // short press IRQ on
  pmuWrite(0x48, 0xFF); pmuWrite(0x49, 0xFF); pmuWrite(0x4A, 0xFF);   // clear old ones
  pmuOk = true;
  return true;
}
bool pwrKeyShort() {
  if (!pmuOk) return false;
  uint32_t now = millis();
  if (now - pmuAt < 60) return false;
  pmuAt = now;
  int st = pmuRead(0x49);
  if (st <= 0) return false;
  pmuWrite(0x49, st);                            // clear what was there
  return st & 0x08;
}

bool touchRead(int* x, int* y) {
  if (!addr) return false;
  uint32_t now = millis();
  if (now - lastRead >= 15) {
    lastRead = now;
    uint8_t b[5];
    Wire.beginTransmission(addr); Wire.write(0x02);
    bool ok = Wire.endTransmission(false) == 0 && Wire.requestFrom((int)addr, 5) == 5;
    if (ok) {
      for (int i = 0; i < 5; i++) b[i] = Wire.read();
      int n = b[0] & 0x0F;
      int tx = (b[1] & 0x0F) << 8 | b[2], ty = (b[3] & 0x0F) << 8 | b[4];
      down = n > 0 && n < 6 && tx < AMOLED_W && ty < AMOLED_H;
      if (down) { lx = tx; ly = ty; }
    } else down = false;                         // asleep or busy: no finger
  }
  *x = lx; *y = ly;
  return down;
}
#endif
