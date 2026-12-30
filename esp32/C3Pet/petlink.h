// petlink: what the pet gets from the iPhone, over the Bluetooth link of MATRIX (ble.cpp, ancsproto.cpp: the same files,
// with MATRIX's Bluetooth address and name, so a phone paired with MATRIX needs no new pairing):
// the music (playing, where in the song), the alarm of the Clock app, and that a message came. The messages' texts are
// not kept. The song's tempo: from Deezer over WiFi (title and artist go there), as the LED MATRIX does; else 120.
#pragma once
#include <stdint.h>
namespace petlink {
void begin();                          // after ble's begin: the tempo task
bool playing();
float beat(uint32_t now);              // beats since the song began
float bpm();
void title(char* out, int cap);
void command(int c);                   // 2 play/pause, 3 next song, 4 the one before (Apple Media Service)
bool takeAlarm();                      // the iPhone's alarm went off (once)
bool takeNote();                       // a message came (once)
}
