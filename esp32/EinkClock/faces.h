// faces.h: everything the clock draws, as pure drawing code (no Arduino): the clock face (NEXT HOURS: the time big,
// the weather now and in 3, 6 and 9 hours), and the ERROR-DOS menu, boot, info and message screens. EinkClock.ino
// fills a ClockView and calls these; sim/ does the same on a PC for pictures.
#pragma once
#include <stdint.h>

// the weather (Open-Meteo), as the sketch got it. Temperatures in tenths of a degree C.
struct WeatherView {
  bool valid = false;
  int temp10 = 0, code = 0;  // now
  bool isDay = true;
  int nHours = 0;            // the coming hours, from the current one
  int hHour[24] = {};        // local hour of day
  int hTemp10[24] = {}, hCode[24] = {};
  bool hDay[24] = {};
};

struct ClockView {
  bool valid = true;         // false: the time isn't set yet
  int hour = 17, min = 9;
  bool h12 = false;
  const char* note = "";     // a short message (POWER SAVE ON, TIME OK...): a tag at the bottom left, or ""
  const char* timeSrc = "";  // where the time came from, e.g. "NTP 14:02"
  const char* wifi = "";     // WiFi name, or ""
  bool syncing = false;      // WiFi on right now
  WeatherView wx;
  int bat = -1;              // battery: -1 = don't show, 0 = low, 1 = medium, 2 = full
  bool usb = false;          // on USB power (a computer has talked to it)
  bool charging = false;     // on USB power and not full yet
  bool saving = false;       // power save is on: a little moon next to the battery
};

// the clock
void drawFace(const ClockView& v);
// no time yet: how to set it
void drawNotSet(const ClockView& v);
// the battery ran out (it restarted from a voltage dip): a last picture before it sleeps
void drawEmpty(const ClockView& v);

// ---------------------------------------------------------------- menu and other screens

struct MenuItem {
  const char* label;
  char value[24];
};
struct MenuView {
  const char* title;
  int n, sel, top;   // items, selected, first one shown
  MenuItem item[16];
  bool editing;      // the selected value is being changed (shown inverted)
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
