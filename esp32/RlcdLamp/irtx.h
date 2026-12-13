// LAMP.EXE's IR LED: NEC frames on a 38 kHz carrier (33 % duty) from the ESP32-S3's RMT, exactly as IR-LAMP sends
// them (9 ms / 4.5 ms header, 32 bits highest first, 560 us marks, 1690 / 560 us spaces, a closing mark; the carrier
// only in the marks). A queue: a key can be sent several times (copies, 40 ms apart) and the next key waits until the
// last one is out. check() proves it on the board: it sends one frame the lamp ignores and reads the pin back.
#pragma once
#include <stdint.h>

#ifdef ARDUINO
#include <Arduino.h>  // (rmt_data_t)
#else
#include "host_ir.h"  // the PC test: rmt_data_t and a simulated RMT
#endif

namespace irtx {
static const uint32_t TEST_CODE = 0x12ED34CBu;  // the self-check's frame: not the lamp's 00F7 address, so it is ignored

struct Check {
  bool ok;
  float khz;            // carrier in the header mark
  int duty;             // % of the mark the pin is high (33 expected)
  uint16_t markEdges;   // level changes inside the 9 ms mark (about 620 at 38 kHz)
  uint16_t gapEdges;    // level changes inside the 4.5 ms gap (0 expected)
  const char* why;      // "OK" or what is wrong
};

bool begin(int pin);               // false: the RMT would not start on that pin
bool setPin(int pin);
int  pin();
bool send(uint32_t code, int copies = 1);  // false: the queue is full
void poll();                       // call often (from loop)
bool busy();                       // sending, or something waiting
uint32_t frames();                 // frames sent since start
void clear();                      // drop what waits
bool check(Check& c);              // about 80 ms; blocks
const Check& lastCheck();
void build(uint32_t code, rmt_data_t* f34);  // one NEC frame as 34 RMT items (the PC test reads these)
}
