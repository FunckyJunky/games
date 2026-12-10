// MUSIC.EXE <-> iPhone: Apple Media Service (AMS) over Bluetooth LE, with NimBLE.
// The board advertises as "RLCD MUSIC", a Bluetooth media remote (HID, so the iPhone lists it in Settings > Bluetooth),
// and asks for AMS. Pair it once there and the phone tells it what is playing in any app (Music, Spotify, YouTube,
// podcasts...), and takes play/pause/next (through AMS, or as media keys).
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
void setBattery(uint8_t pct); // the board's battery, for the phone (Bluetooth battery service)

}  // namespace ams
