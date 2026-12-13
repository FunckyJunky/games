#include "irtx.h"

#ifdef ARDUINO
#include "driver/gpio.h"
#include "esp_cpu.h"
#include "soc/gpio_reg.h"
#include "soc/soc.h"
static portMUX_TYPE irMux = portMUX_INITIALIZER_UNLOCKED;
static inline int padLevel(int p) { return (int)((REG_READ(GPIO_IN_REG) >> p) & 1); }  // (pins 1, 2, 3, 17: all < 32)
static inline uint32_t cycles() { return (uint32_t)esp_cpu_get_cycle_count(); }
static inline void inputOn(int p) { gpio_input_enable((gpio_num_t)p); }  // read the pad back; the RMT keeps driving it
#define IR_CRIT_ENTER() portENTER_CRITICAL(&irMux)
#define IR_CRIT_EXIT() portEXIT_CRITICAL(&irMux)
#endif  // (on a PC, host_ir.h from irtx.h gives the same names over a simulated pin and clock)

namespace irtx {

static const uint32_t COPY_GAP_MS = 40, KEY_GAP_MS = 150;  // (a NEC frame is about 68 ms)
static int txPin = -1;
static bool ready = false;
static rmt_data_t frame[34];
struct Job { uint32_t code; uint8_t left; };
static Job q[24];
static int qh = 0, qn = 0;
static bool inFlight = false;
static uint32_t doneAt = 0, nFrames = 0;
static bool lastWasCopy = false;
static Check last = {false, 0, 0, 0, 0, "NOT RUN"};

void build(uint32_t code, rmt_data_t* f) {
  f[0].level0 = 1; f[0].duration0 = 9000; f[0].level1 = 0; f[0].duration1 = 4500;
  for (int b = 31, i = 1; b >= 0; b--, i++) {
    f[i].level0 = 1;
    f[i].duration0 = 560;
    f[i].level1 = 0;
    f[i].duration1 = ((code >> b) & 1) ? 1690 : 560;
  }
  f[33].level0 = 1; f[33].duration0 = 560; f[33].level1 = 0; f[33].duration1 = 100;
}

bool begin(int p) {
  if (ready && txPin >= 0) rmtDeinit(txPin);
  ready = false;
  txPin = p;
  pinMode(p, OUTPUT);
  digitalWrite(p, LOW);
  if (!rmtInit(p, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_1, 1000000)) return false;  // 1 us a tick
  // The carrier goes on the HIGH parts (the marks): carrier_level = false. In this core, true sets ESP-IDF's
  // polarity_active_low and puts the 38 kHz in the gaps instead, which no lamp understands (LAMP.EXE 1.0 did that).
  if (!rmtSetCarrier(p, true, false, 38000, 0.33f)) return false;
  inputOn(p);
  ready = true;
  inFlight = false;
  return true;
}
bool setPin(int p) { clear(); return begin(p); }
int pin() { return txPin; }

bool send(uint32_t code, int copies) {
  if (qn >= 24) return false;
  if (copies < 1) copies = 1;
  if (copies > 10) copies = 10;
  q[(qh + qn) % 24] = {code, (uint8_t)copies};
  qn++;
  return true;
}

void poll() {
  if (!ready) return;
  if (inFlight) {
    if (!rmtTransmitCompleted(txPin)) return;
    inFlight = false;
    doneAt = millis();
    nFrames++;
  }
  if (!qn) return;
  Job& j = q[qh];
  uint32_t gap = lastWasCopy ? COPY_GAP_MS : KEY_GAP_MS;
  if (nFrames && millis() - doneAt < gap) return;
  build(j.code, frame);
  if (!rmtWriteAsync(txPin, frame, 34)) return;
  inFlight = true;
  if (--j.left == 0) { qh = (qh + 1) % 24; qn--; lastWasCopy = false; }
  else lastWasCopy = true;
}

bool busy() { return inFlight || qn > 0; }
uint32_t frames() { return nFrames; }
void clear() { qn = 0; }

// ---------------------------------------------------------------- the self-check
// One frame with an address the lamp ignores goes out while the pin is read back: in the 9 ms header mark there must
// be a 38 kHz carrier (about 33 % high), in the 4.5 ms header gap nothing at all.
bool check(Check& c) {
  c = {false, 0, 0, 0, 0, "IR DID NOT START"};
  if (!ready) { last = c; return false; }
  uint32_t t = millis();
  while (inFlight && !rmtTransmitCompleted(txPin) && millis() - t < 300) delay(1);
  if (inFlight) { inFlight = false; doneAt = millis(); nFrames++; }
  while (nFrames && millis() - doneAt < KEY_GAP_MS) delay(1);

  static rmt_data_t tf[34];
  build(TEST_CODE, tf);
  if (!rmtWriteAsync(txPin, tf, 34)) { c.why = "RMT WOULD NOT SEND"; last = c; return false; }
  const uint32_t perUs = getCpuFrequencyMhz();
  uint32_t aEdges = 0, bEdges = 0, aHigh = 0, aN = 0, bHigh = 0, bN = 0;
  bool seen = false;
  IR_CRIT_ENTER();
  uint32_t c0 = cycles();
  while (cycles() - c0 < 3000 * perUs) {  // the frame starts within a few microseconds
    if (padLevel(txPin)) { seen = true; break; }
  }
  if (seen) {
    c0 = cycles();
    int prev = 1;
    for (;;) {
      const int v = padLevel(txPin);
      const uint32_t us = (cycles() - c0) / perUs;
      if (us > 13200) break;
      if (us >= 300 && us <= 8500) { aN++; aHigh += v; if (v != prev) aEdges++; }
      else if (us >= 9400 && us <= 13100) { bN++; bHigh += v; if (v != prev) bEdges++; }
      prev = v;
    }
  }
  IR_CRIT_EXIT();
  t = millis();
  while (!rmtTransmitCompleted(txPin) && millis() - t < 200) delay(1);
  doneAt = millis();

  c.markEdges = aEdges > 65535 ? 65535 : (uint16_t)aEdges;
  c.gapEdges = bEdges > 65535 ? 65535 : (uint16_t)bEdges;
  c.khz = aEdges / 2.0f / 8.2f;
  c.duty = aN ? (int)(aHigh * 100 / aN) : 0;
  if (!seen) c.why = "NO SIGNAL ON THE PIN";
  else if (aEdges < 10 && bEdges > 100) c.why = "CARRIER IN THE GAPS";
  else if (aEdges < 10) c.why = aHigh * 10 > aN * 9 ? "NO CARRIER (STEADY)" : "NO CARRIER";
  else if (c.khz < 34 || c.khz > 42) c.why = "WRONG CARRIER";
  else if (bEdges > 4 || bHigh * 20 > bN) c.why = "NOISE IN THE GAPS";
  else if (c.duty < 20 || c.duty > 50) c.why = "ODD DUTY";
  else { c.ok = true; c.why = "OK"; }
  last = c;
  return c.ok;
}
const Check& lastCheck() { return last; }

}  // namespace irtx
