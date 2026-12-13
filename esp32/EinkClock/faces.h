// faces.h: everything the clock draws, as pure drawing code (no Arduino): the one clock face (ERROR-DOS, like the
// boot screen), the menu, the boot and info screens. EinkClock.ino fills a ClockView and calls these; sim/ does the
// same on a PC for pictures.
#pragma once
#include <stdint.h>

struct ClockView {
  bool valid = true;      // false: the time isn't set yet
  int hour = 17, min = 9;
  bool h12 = false;
  const char* note = "";     // a short message on the prompt line (e.g. POWER SAVE ON), or ""
  const char* timeSrc = "";  // where the time came from, e.g. "NTP 14:02"
  const char* wifi = "";     // WiFi name, or ""
  bool syncing = false;      // WiFi on right now
  int bat = -1;              // battery: -1 = don't show, 0 = low, 1 = medium, 2 = full
  bool usb = false;          // on USB power
  bool charging = false;     // on USB power and not full yet
  bool saving = false;       // power save is on: a little moon next to the battery
};

// the clock: big time, the battery and power save, where the time came from
void drawFace(const ClockView& v);
// no time yet: how to set it
void drawNotSet(const ClockView& v);
// the battery ran out (it restarted from a voltage dip): a last picture before it sleeps for good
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
