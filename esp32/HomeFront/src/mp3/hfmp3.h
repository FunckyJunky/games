// HOME FRONT's MP3 web app (the RLCD board: SD card + speaker). The player and the five views come from MP3.EXE
// (esp32/RlcdMp3): DOT MATRIX, DOS, CASSETTE, TAPE DECK, TURNTABLE. The phone (error.blue/thuisfront, MP3) chooses the
// view, volume, shuffle / repeat (state mp3), and plays, uploads and deletes songs through {t:"mp3"} messages.
#pragma once
#include <Arduino.h>
#include "../../screen.h"

void mp3Begin();                                   // setup: speaker, card, the last song (paused where it was)
void mp3Apply(const Mp3Set& m);                     // every frame: volume, shuffle, repeat from the state
void mp3Draw(const Mp3Set& m, const ClockSet& k, float t, float dt);   // the view into FB (screen side)
void mp3Button(bool key);                          // in the MP3 app: BOOT = play / pause, KEY = next song
// network task: a phone's {"t":"mp3","r":n,"a":...} -> the answer {"t":"mp3r","r":n,"j":{...}}
bool mp3Command(const uint8_t* msg, size_t n, String& reply);
// network task: "HFM1" (a piece of a song from a phone) -> {"t":"mp3up",...}
bool mp3Upload(const uint8_t* msg, size_t n, char* reply, size_t cap);
// network task: {"t":"mp3now","j":{...}} when something changed (and every 5 s while it plays)
bool mp3NowMsg(String& out);
