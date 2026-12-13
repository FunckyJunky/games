// LAMP.EXE's IR on a PC: every key's frame against IR-LAMP's (which controls the lamp), the carrier setting, the
// queue's gaps, and the self-check against a good pin and against LAMP.EXE 1.0's inverted carrier.
#include <stdio.h>
#include <vector>
#include "../irtx.h"
#include "../lamp.h"

static int fails = 0;
#define EXPECT(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d  ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// IR-LAMP's necRaw(), copied from esp32/IrLamp/IrLamp.ino: mark, space, mark, ... in us
static std::vector<uint16_t> irLampNec(uint32_t code) {
  std::vector<uint16_t> r;
  r.push_back(9000); r.push_back(4500);
  for (int b = 31; b >= 0; b--) { r.push_back(560); r.push_back(((code >> b) & 1) ? 1690 : 560); }
  r.push_back(560);
  return r;
}

static void frames() {
  for (int k = 0; k < lamp::NKEYS; k++) {
    const uint32_t code = lamp::KEYS[k].code;
    rmt_data_t f[34];
    irtx::build(code, f);
    std::vector<uint16_t> ours;
    bool levelsOk = true;
    for (int i = 0; i < 34; i++) {
      levelsOk &= f[i].level0 == 1 && f[i].level1 == 0;
      ours.push_back(f[i].duration0);
      if (i < 33) ours.push_back(f[i].duration1);  // (the last item's 100 us low is idle, not part of the signal)
    }
    EXPECT(levelsOk, "%s: a mark is not high", lamp::KEYS[k].id);
    EXPECT(ours == irLampNec(code), "%s %08X: timing differs from IR-LAMP", lamp::KEYS[k].id, code);
    uint32_t back = 0;  // read it the way a receiver does: a long gap is a 1, first bit = highest
    for (int i = 1; i <= 32; i++) back = back << 1 | (f[i].duration1 > 1125 ? 1u : 0u);
    EXPECT(back == code, "%s: decodes as %08X", lamp::KEYS[k].id, back);
    EXPECT((code >> 16) == 0x00F7, "%s: address %04X", lamp::KEYS[k].id, code >> 16);
    EXPECT((((code >> 8) ^ code) & 0xFF) == 0xFF, "%s: command byte and its inverse don't match", lamp::KEYS[k].id);
  }
  EXPECT((irtx::TEST_CODE >> 16) != 0x00F7, "the test frame would reach the lamp");
  printf("frames: %d keys, same as IR-LAMP\n", lamp::NKEYS);
}

static void setup() {
  EXPECT(irtx::begin(17), "begin");
  EXPECT(host::initPin == 17 && host::inputPin == 17, "pin");
  EXPECT(host::carrierOn && host::carrierHz == 38000 && host::duty > 0.32f && host::duty < 0.34f, "carrier settings");
  EXPECT(!host::activeLow, "carrier on the gaps (polarity_active_low)");
  printf("carrier: 38 kHz, 33 %%, on the marks\n");
}

static void queue() {
  host::sent.clear(); host::sentAt.clear();
  irtx::send(lamp::KEYS[4].code, 2);  // red, twice
  irtx::send(lamp::KEYS[5].code, 1);  // then green
  for (int i = 0; i < 4000 && (irtx::busy()); i++) { irtx::poll(); delay(1); }
  EXPECT(host::sent.size() == 3, "%zu frames", host::sent.size());
  if (host::sent.size() == 3) {
    auto len = [](const std::vector<rmt_data_t>& f) { double us = 0; for (auto& d : f) us += d.duration0 + d.duration1; return us / 1000; };
    const double gap1 = (host::sentAt[1] - host::sentAt[0]) / 1e6 - len(host::sent[0]);
    const double gap2 = (host::sentAt[2] - host::sentAt[1]) / 1e6 - len(host::sent[1]);
    EXPECT(gap1 >= 40 && gap1 < 50, "copy gap %.1f ms", gap1);
    EXPECT(gap2 >= 150 && gap2 < 160, "key gap %.1f ms", gap2);
    printf("queue: copy gap %.0f ms, key gap %.0f ms\n", gap1, gap2);
  }
}

static void selfCheck() {
  irtx::Check c;
  host::activeLow = false; host::padDriven = true; host::carrierOn = true;
  bool ok = irtx::check(c);
  printf("self-check, good pin:      ok=%d %.1f kHz %d %% mark=%u gap=%u %s\n", ok, c.khz, c.duty, c.markEdges, c.gapEdges, c.why);
  EXPECT(ok && c.khz > 37 && c.khz < 39 && c.duty > 28 && c.duty < 38, "good pin");

  host::activeLow = true;  // LAMP.EXE 1.0
  ok = irtx::check(c);
  printf("self-check, 1.0's carrier: ok=%d %.1f kHz %d %% mark=%u gap=%u %s\n", ok, c.khz, c.duty, c.markEdges, c.gapEdges, c.why);
  EXPECT(!ok && !strcmp(c.why, "CARRIER IN THE GAPS"), "inverted carrier not caught");

  host::activeLow = false; host::carrierOn = false;
  ok = irtx::check(c);
  printf("self-check, no carrier:    ok=%d %s\n", ok, c.why);
  EXPECT(!ok && !strcmp(c.why, "NO CARRIER (STEADY)"), "missing carrier not caught");

  host::carrierOn = true; host::padDriven = false;
  ok = irtx::check(c);
  printf("self-check, dead pin:      ok=%d %s\n", ok, c.why);
  EXPECT(!ok && !strcmp(c.why, "NO SIGNAL ON THE PIN"), "dead pin not caught");
  host::padDriven = true;
  EXPECT(host::sent.empty() || (host::sent.back()[1].duration1 == ((irtx::TEST_CODE >> 31) & 1 ? 1690 : 560)), "test frame");
}

int main() {
  frames();
  setup();
  queue();
  selfCheck();
  printf(fails ? "\n%d FAILED\n" : "\nALL PASSED\n", fails);
  return fails ? 1 : 0;
}
