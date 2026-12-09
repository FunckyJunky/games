// RADIO.EXE: the screen, an old-school airband receiver: LCD frequency with ghost segments, RX lamp and S-meter, a log of
// who spoke when, an LED spectrum analyzer with falling peaks, a scope and a tuning dial whose needle glides to the
// station. No Arduino code (sim/ draws the same on a PC).
#pragma once
#include <stdint.h>
#include "analysis.h"
#include "stations.h"

enum RadioState { RS_NOWIFI, RS_JOINING, RS_TUNING, RS_PLAYING, RS_OFFLINE, RS_LOOKUP, RS_NOSPEAKER };

struct TxEntry {
  char when[10];  // "14:51:58" (UTC) or "" when the time is not known yet
  float len;      // seconds
};

struct RadioView {
  int state = RS_NOWIFI;
  const Station* st = nullptr;
  int index = 0, count = 0;      // which station of how many
  const char* utc = "";           // "14:52:07Z" ("" before the time is known)
  bool rx = false;                // somebody is talking
  float level = 0;                // 0..1 (the S-meter)
  int vol = 70;
  float volAge = 99;              // seconds since the volume changed (the big volume box shows for a moment)
  int rssi = 0;                   // WiFi dBm (0 = none)
  const AudioFrame* a = nullptr;
  TxEntry log[3];                 // newest first
  int nlog = 0;
  const char* line = "";          // what the bottom of a message box says (the WiFi name, the feed's trouble...)
  const char* line2 = "";         // and under that (why the WiFi doesn't join)
  float tuneAge = 0;              // seconds since this station was picked
  float buffer = 0;               // 0..1 while it fills up before playing
  const char* lookup = "";        // the airports being looked up
  const char* diag = "";          // what has come in since tuning (under BUFFERING)
  bool scan = false;              // the scanner is on
};

void radioDraw(const RadioView& v, float t, float dt);
