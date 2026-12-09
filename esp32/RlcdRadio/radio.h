// RADIO.EXE: the stream and the speaker. A network task reads the station's MP3 stream (HTTP, LiveATC's redirects
// followed), decodes it (libhelix) and resamples it to 16 kHz mono into a ring in PSRAM; a speaker task plays the ring
// through the ES8311 (as VOYAGE.EXE does: codec at full volume, the volume in software), levels it for the small
// speaker, listens for who is talking (squelch) and feeds the analysis the screen draws.
#pragma once
#include <stdint.h>
#include "analysis.h"
#include "screen.h"
#include "stations.h"

namespace radio {

bool begin(int vol);              // speaker + tasks; false: no speaker (the screen still runs)
const char* speaker();            // READY, NO CODEC (I2C), OPEN FAILED, NO MEMORY
void tune(const char* url);       // play this stream (switches over; "" = stop)
int state();                      // RS_TUNING, RS_PLAYING or RS_OFFLINE (RS_NOWIFI before a tune)
const char* problem();            // why it is offline ("HTTP 404", "NO DATA" ...)
float buffer();                   // 0..1 while it fills up
uint32_t bytesIn();               // stream bytes so far
void diag(char* out, int cap);    // what has come since tuning in (for the BUFFERING box)
const char* contentType();
uint32_t framesIn();              // MP3 frames decoded since tuning in
int sampleRate();                 // the stream's (0 = not known yet)
void setVol(int v);               // 0..100
int vol();
void snapshot(AudioFrame& a, bool& rx, float& level);
// transmissions that ended since the last call: start (unix time, 0 = clock not set) and length
bool heard(uint32_t& start, float& len);

// look up LiveATC's feeds for these airports ("LKPR,EKCH"): done by the network task; poll lookupDone()
void lookup(const char* icaos);
bool lookupBusy();
// true once when a lookup has finished: the stations found (n = 0: none, why says what went wrong)
bool lookupDone(Station* out, int max, int& n, char* why, int whyCap);

}  // namespace radio
