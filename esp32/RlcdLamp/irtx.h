// LAMP.EXE's IR LED: NEC frames on a 38 kHz carrier (33 % duty) from the ESP32-S3's RMT, exactly as IR-LAMP sends
// them (9 ms / 4.5 ms header, 32 bits highest first, 560 us marks, 1690 / 560 us spaces, a closing mark). A queue: a
// key can be sent several times (copies, 40 ms apart) and the next key waits until the last one is out.
#pragma once
#include <stdint.h>

namespace irtx {
bool begin(int pin);               // false: the RMT would not start on that pin
bool setPin(int pin);
int  pin();
bool send(uint32_t code, int copies = 1);  // false: the queue is full
void poll();                       // call often (from loop)
bool busy();                       // sending, or something waiting
uint32_t frames();                 // frames sent since start
void clear();                      // drop what waits
}
