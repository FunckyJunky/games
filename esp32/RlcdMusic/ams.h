// MUSIC.EXE <-> iPhone: Apple Media Service (AMS) over Bluetooth LE, with NimBLE.
// The board advertises as "RLCD MUSIC" and asks for AMS; pair it once in the iPhone's Settings > Bluetooth and the
// phone tells it what is playing in any app (Music, Spotify, YouTube, podcasts...), and takes play/pause/next.
#pragma once
#include <stdint.h>
#include "track.h"

namespace ams {

enum Cmd : uint8_t { PLAY = 0, PAUSE = 1, TOGGLE = 2, NEXT = 3, PREV = 4, VOL_UP = 5, VOL_DOWN = 6 };

void begin(const char* name);
void snapshot(Track& out);   // what is playing now (elapsed worked out to this moment)
bool command(Cmd c);         // false: no phone, or it said no
void forget();               // drop the pairing (and the connection); the phone has to pair again
const char* status();        // a word for the serial console: WAIT, PAIRING, NO-AMS, READY

}  // namespace ams
