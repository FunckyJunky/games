// MP3.EXE's screens, drawn into gfx::fb. No Arduino code here, so sim/ can draw them on a PC.
#pragma once
#include <stdint.h>
#include "analysis.h"

enum ViewId { V_DOTS, V_DOS, V_CASSETTE, V_DECK, V_TURNTABLE,
              V_VU, V_SPECTRUM, V_SCOPE, V_REEL, V_SPEAKER, V_SPECTRO,  // 1.9 (views2.cpp)
              V_SKYLINE, V_SCULPTURE, V_PLANET, V_CRYSTAL, V_NOTES, V_COMETS,  // 2.0 (views3.cpp)
              V_COUNT };

struct Song {
  const char* title = "";
  const char* artist = "";
  const char* album = "";
  const char* file = "";
  float elapsed = 0, duration = 0;
  bool playing = false, paused = false;
  int index = -1, total = 0;
  int kbps = 0, rate = 0, vol = 70;
  bool shuffle = false;
  int repeat = 0;              // 0 all, 1 one, 2 off
  uint32_t changes = 0;        // a new song: things that show its name are made again
  const char* card = "";       // "NO CARD", "NO MP3 FILES", "12 SONGS"
  const uint8_t* art = nullptr;  // its cover, grey artN x artN (0 dark .. 255 light), or none
  int artN = 0;
};

struct Clock {
  bool valid = false;
  int hour = 0, min = 0, sec = 0, ms = 0;
  int year = 2026, mon = 1, mday = 1, wday = 0;
  bool h12 = false;
};

const char* viewName(int v);
void views2Draw(int v, const struct Song& s, const struct Clock& c, const AudioFrame& a, float t, float dt);  // views2.cpp
void views3Draw(int v, const struct Song& s, const struct Clock& c, const AudioFrame& a, float t, float dt);  // views3.cpp
void viewDraw(int v, const Song& s, const Clock& c, const AudioFrame& a, float t, float dt);
// a short message over the view (volume, next song...), age in seconds (shown for 2 s)
void toastDraw(const char* msg, float age);
// the alarm clock (1.5): ringing = a big box over the view with the time and the song; snoozing = a strip at the top
void alarmDraw(const char* hhmm, const char* song, bool snoozing, int snoozeSecs, float t);
