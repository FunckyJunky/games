#include "irtx.h"
#include <Arduino.h>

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

static void build(uint32_t code) {
  frame[0].level0 = 1; frame[0].duration0 = 9000; frame[0].level1 = 0; frame[0].duration1 = 4500;
  for (int b = 31, i = 1; b >= 0; b--, i++) {
    frame[i].level0 = 1;
    frame[i].duration0 = 560;
    frame[i].level1 = 0;
    frame[i].duration1 = ((code >> b) & 1) ? 1690 : 560;
  }
  frame[33].level0 = 1; frame[33].duration0 = 560; frame[33].level1 = 0; frame[33].duration1 = 100;
}

bool begin(int p) {
  if (ready && txPin >= 0) rmtDeinit(txPin);
  ready = false;
  txPin = p;
  pinMode(p, OUTPUT);
  digitalWrite(p, LOW);
  if (!rmtInit(p, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_1, 1000000)) return false;  // 1 us a tick
  if (!rmtSetCarrier(p, true, true, 38000, 0.33f)) return false;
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
  build(j.code);
  if (!rmtWriteAsync(txPin, frame, 34)) return;
  inFlight = true;
  if (--j.left == 0) { qh = (qh + 1) % 24; qn--; lastWasCopy = false; }
  else lastWasCopy = true;
}

bool busy() { return inFlight || qn > 0; }
uint32_t frames() { return nFrames; }
void clear() { qn = 0; }

}  // namespace irtx
