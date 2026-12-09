// RADIO.EXE: the stations (air traffic control feeds) and reading LiveATC's airport page. No Arduino code here.
#pragma once
#include <stddef.h>

struct Station {
  char icao[8];    // EPWA
  char city[24];   // WARSAW
  char name[40];   // TOWER
  char freq[12];   // 118.300 ("" = not known)
  char mount[96];  // LiveATC mount (epwa_twr2) or a whole http:// URL of an MP3 stream
  bool down;       // LiveATC listed it as DOWN when it was looked up
};

static const int MAX_STATIONS = 24;

// the list it starts with: the nearest LiveATC feeds to Berlin (LiveATC carries no German ones)
int stationDefaults(Station* out, int max);
// one line each: icao|city|name|freq|mount|down
int stationsToText(const Station* s, int n, char* out, size_t cap);
int stationsFromText(const char* text, Station* out, int max);
// the stream's URL
void stationUrl(const Station& s, char* out, size_t cap);
// MHz as a number (0 when not known)
float stationMHz(const Station& s);

// LiveATC's search page for one airport (https://www.liveatc.net/search/?icao=XXXX): the feeds on it, UP ones first
int parseLiveAtc(const char* html, const char* icao, Station* out, int max);
