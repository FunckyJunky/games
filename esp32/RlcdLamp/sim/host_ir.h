// irtx.cpp on a PC (sim/irtest.cpp): the RMT, the pin and the clock, simulated. The pin follows the frame the way the
// ESP32-S3 RMT does: carrier on the high parts when polarity_active_low is 0, on the low parts when it is 1.
#pragma once
#include <stdint.h>
#include <string.h>
#include <vector>

typedef struct {
  uint16_t duration0 : 15;
  uint16_t level0 : 1;
  uint16_t duration1 : 15;
  uint16_t level1 : 1;
} rmt_data_t;
enum { RMT_TX_MODE = 1, RMT_MEM_NUM_BLOCKS_1 = 1, OUTPUT = 3, LOW = 0 };

namespace host {
inline uint64_t ns = 0;                    // simulated time
inline bool inited = false, carrierOn = false, activeLow = false, padDriven = true;
inline uint32_t carrierHz = 0;
inline float duty = 0;
inline int initPin = -1, carrierCalls = 0, inputPin = -1;
inline std::vector<uint32_t> seg;          // the frame in flight: us per half-item
inline std::vector<int> lvl;
inline uint64_t start = 0, end = 0;
inline std::vector<std::vector<rmt_data_t>> sent;  // every frame written, with its start time
inline std::vector<uint64_t> sentAt;
inline int out(uint64_t t) {               // the pad at time t
  if (!padDriven || t < start || t >= end) return 0;
  uint64_t a = start;
  for (size_t i = 0; i < seg.size(); i++) {
    uint64_t b = a + (uint64_t)seg[i] * 1000;
    if (t < b) {
      const int base = lvl[i];
      if (!carrierOn || !carrierHz) return base;
      const uint64_t period = 1000000000ull / carrierHz;
      const bool hi = (double)((t - a) % period) < duty * period;
      return activeLow ? (base ? 1 : hi) : (base ? hi : 0);
    }
    a = b;
  }
  return 0;
}
}  // namespace host

inline uint32_t millis() { host::ns += 1000; return (uint32_t)(host::ns / 1000000); }
inline void delay(uint32_t ms) { host::ns += (uint64_t)ms * 1000000; }
inline void pinMode(int, int) {}
inline void digitalWrite(int, int) {}
inline uint32_t getCpuFrequencyMhz() { return 240; }
inline bool rmtInit(int pin, int, int, uint32_t hz) { host::inited = hz == 1000000; host::initPin = pin; return host::inited; }
inline bool rmtDeinit(int) { host::inited = false; return true; }
inline bool rmtSetCarrier(int, bool en, bool level, uint32_t hz, float d) {
  host::carrierCalls++; host::carrierOn = en; host::activeLow = level; host::carrierHz = hz; host::duty = d; return true;
}
inline bool rmtWriteAsync(int, rmt_data_t* d, size_t n) {
  if (!host::inited || host::ns < host::end) return false;
  host::seg.clear(); host::lvl.clear();
  for (size_t i = 0; i < n; i++) {
    host::seg.push_back(d[i].duration0); host::lvl.push_back(d[i].level0);
    host::seg.push_back(d[i].duration1); host::lvl.push_back(d[i].level1);
  }
  host::start = host::ns + 4000;  // a few us until it is on the pin
  uint64_t len = 0;
  for (uint32_t s : host::seg) len += (uint64_t)s * 1000;
  host::end = host::start + len;
  host::sent.emplace_back(d, d + n);
  host::sentAt.push_back(host::start);
  return true;
}
inline bool rmtTransmitCompleted(int) { host::ns += 1000; return host::ns >= host::end; }
inline int padLevel(int) { host::ns += 40; return host::out(host::ns); }
inline uint32_t cycles() { host::ns += 25; return (uint32_t)(host::ns * 240 / 1000); }
inline void inputOn(int p) { host::inputPin = p; }
#define IR_CRIT_ENTER() do {} while (0)
#define IR_CRIT_EXIT() do {} while (0)
