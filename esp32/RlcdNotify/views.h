// NOTIFY.EXE screens (400x300, 1 bit, ERROR-DOS style): the clock with the newest notification, the inbox, one
// notification in full (also as the pop-up when one comes in), an incoming call, and pairing.
#pragma once
#include <stdint.h>
#include "inbox.h"

struct Status {
  int link = 0;            // 0 no phone, 1 phone connected and pairing, 2 paired but notifications not shared, 3 ready
  bool bonded = false;     // a phone has been paired before
  const char* phone = "";  // its name
  int phoneBat = -1;       // its battery, -1 = not known
  bool timeOk = false;
  int year = 2026, mon = 1, mday = 1, wday = 0, hh = 0, mm = 0, ss = 0;  // local time (wday 0 = Sunday)
  int64_t nowLocal = 0;    // local time in seconds (for "5 MIN" ago)
  bool h12 = false;
  int fresh = 0, total = 0;
  bool mute = false;       // no chimes now (sound off, or quiet hours)
  const char* addr = "";   // the board's Bluetooth address
  bool adv = true;         // showing itself to phones
};

void viewHome(const Status& s, const Note* latest, float t);
// rows: notes [first, first + n) of `total`; sel = the selected one (index in the whole list)
void viewList(const Status& s, const Note* rows, int n, int first, int sel, int total, float t);
// popupLeft: 0..1 of the pop-up time left, or < 0 when it is not a pop-up. Returns the number of pages.
int  viewDetail(const Status& s, const Note& n, int page, float popupLeft, int index, int total, float t);
void viewCall(const Status& s, const Note& n, float t);
void viewPair(const Status& s, float t);
void viewToast(const char* msg);  // a short message in a box over the screen

void iconDraw(int cat, int x, int y, int scale, bool lit);   // 16x16 category icons
void agoText(const Status& s, const char* date, char* out, int cap);  // NOW, 5 MIN, 14:32, YESTERDAY, MON, 12 DEC
