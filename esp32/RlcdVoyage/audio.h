// VOYAGE.EXE: the board's speaker (ES8311 + the amplifier on GPIO 46, Waveshare's codec code in src/ExternLib, as
// VISUAL.EXE uses it). The game page sends what ground control and GLOVIA say as IMA ADPCM, 16 kHz mono ("LVA1",
// src/voyage_link.js); it is played as it comes.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace audio {
bool begin(int vol);                 // the codec; false: no speaker (the rest works on)
bool ok();
void setVol(int vol);                // 0 (off) .. 100 (full); in software, each 20 less is 6 dB less
int vol();
void feed(const uint8_t* d, size_t n);   // one "LVA1" chunk (the network task)
bool playing();                      // something is being said now
void beep(int hz, int ms);           // a short tone (the volume, when it changes)
uint32_t heard();                    // how many lines' voices came
const char* status();                // READY, NO CODEC (I2C), OPEN FAILED, NO MEMORY ...
void chime();                        // two notes (switched on, a test)
void silence(int ms);
}
