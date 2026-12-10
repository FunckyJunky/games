// MP3.EXE 1.5: the alarm clock. Up to 4 alarms, set on error.blue/rlcd (over WiFi or USB), kept on the board (NVS
// "mp3al"). An alarm rings with a song from the card: the player plays it over and over, louder over its fade-in;
// BOOT = snooze, KEY = stop (or STOP / SNOOZE on the page). When it stops, the player gets back the song it had,
// where it was, paused. It stops by itself after 10 minutes; 3 snoozes at most.
//
// USB / WiFi commands (see RlcdMp3.ino):
//   ALARMS                          ALARM n|on|minutes|days|vol|fade|snooze|path ... END ALARMS <count> <state>
//                                   (days: bit 0 = Sunday .. 6, 0 = once; state: IDLE, RING n, SNOOZE n <seconds>)
//   ALARM n<TAB>on<TAB>minutes<TAB>days<TAB>vol<TAB>fade<TAB>snooze<TAB>path     set alarm n (1..4; count+1 adds one)
//   ALARM DEL n / ALARM TEST n / ALARM STOP / ALARM SNOOZE
#pragma once
#include <Arduino.h>

namespace alm {

static const int MAX = 4;
struct Alarm {
  uint8_t on = 1, days = 62, vol = 70, fade = 30, snooze = 9;   // days 62 = Monday to Friday
  uint16_t t = 420;                                              // minutes after midnight (07:00)
  char path[200] = "";                                           // the song ("" = the one the player has)
};

void begin();
void tick(bool timeValid);         // every frame: rings at its minute, fades in, snooze ends, stops by itself
bool ringing();
bool snoozing();
int  which();                      // the alarm that rings / is snoozed (0..), -1
int  snoozeLeft();                 // seconds
void snooze();                     // (no snoozes left: stop)
void stop();
int  count();
const Alarm& get(int i);
bool command(const String& arg, Print& o);   // ALARM ...
void list(Print& o);                         // ALARMS
bool news(char* out, size_t cap);            // "ALARM RING 1" etc. for the pages, once
int  next(int& minutesAway);                 // the next alarm (0..) and how far away it is; -1 none

}  // namespace alm
