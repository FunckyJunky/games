// faces.h: everything the clock draws, as pure drawing code (no Arduino): the clock faces, the menu, the boot and
// info screens. EinkClock.ino fills a ClockView and calls these; sim/ does the same on a PC for pictures.
#pragma once
#include <stdint.h>

enum { LANG_EN = 0, LANG_NL = 1, LANG_DE = 2, NLANGS = 3 };

struct City {
  char name[14];
  int hour, min;
  int dayDiff;  // -1, 0, +1 against here
};

struct ClockView {
  bool valid = true;      // false: the time isn't set yet
  int year = 2026, mon = 12, mday = 9, wday = 3, yday = 342;  // mon 1-12, wday 0 = Sunday, yday 0-365
  int hour = 17, min = 9, sec = 0;
  bool h12 = false;
  int lang = LANG_EN;
  long long utc = 0;      // unix seconds
  int utcOffMin = 60;     // local time minus UTC
  const char* zone = "CET";
  float lat = 52.52f, lon = 13.40f;  // for sunrise and sunset (24 HOUR)
  int nCities = 0;
  City city[4];
  const char* note = "";  // a short tag at the bottom (e.g. the style's name after changing it)
  const char* wifi = "";  // WiFi name, or "" (for the NOT SET screen)
  bool syncing = false;
  int bat = -1;           // battery: -1 = don't show, 0 = low, 1 = medium, 2 = full
  bool charging = false;  // on USB power and not full yet
};

enum {
  S_BIG, S_DOS, S_CLASSIC, S_ANALOG, S_BAUHAUS, S_FLIP, S_SEGMENT, S_MATRIX, S_NIXIE, S_WORDS, S_GRID,
  S_BINARY, S_ROMAN, S_SERIF, S_POSTER, S_CALENDAR, S_PROGRESS, S_RINGS, S_SUN, S_WORLD, S_GEEK, S_DOTS,
  NSTYLES
};

const char* styleName(int style);
void drawFace(int style, const ClockView& v);
void drawNotSet(const ClockView& v);

// ---------------------------------------------------------------- menu and other screens

struct MenuItem {
  const char* label;
  char value[24];
};
struct MenuView {
  const char* title;
  int n, sel, top;   // items, selected, first one shown
  MenuItem item[16];
  bool editing;      // the selected value is being changed (shown blinking-style: inverted value)
  const char* hint;
};
void drawMenu(const MenuView& m);

struct BootView {
  const char* lines[10];
  int n;
};
void drawBoot(const BootView& b);

// a full screen of key: value lines under a title bar (INFO)
void drawInfo(const char* title, const char* const* keys, const char* const* vals, int n, const char* foot);

// the little battery (right edge at rx, top at y); returns its left edge
int batteryIcon(const ClockView& v, int rx, int y);

// helpers the sketch uses too
int isoWeek(int year, int mon, int mday);
bool sunTimes(int year, int yday, float lat, float lon, int utcOffMin, int& riseMin, int& setMin);
const char* dayName(int lang, int wday);
const char* monName(int lang, int mon);
