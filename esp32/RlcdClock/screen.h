// RLCD-CLOCK screens, drawn into gfx::fb. No Arduino code here, so sim/ can draw the same screens on a PC.
#pragma once
#include <stdint.h>

struct ClockView {
  bool valid = false;                 // false: the clock doesn't know the time yet
  int year = 2026, mon = 1, mday = 1;  // mon 1-12
  int wday = 0, yday = 0;             // wday 0 = Sunday, yday 0-365
  int hour = 0, min = 0, sec = 0;
  const char* zone = "";              // "CET", "CEST" ...
  bool h12 = false;                   // 12-hour clock
  bool blinkOn = true;                // first half of the second: colon and cursor visible
  bool haveSensor = false;
  float tempC = 0, hum = 0;
  float batV = 0;                     // 0: no reading
  const char* prompt = "";            // text after C:\CLOCK>
  const char* version = "1.0";

  // SYSTEM INFO window (BOOT button)
  bool info = false;
  const char* timeSrc = "";
  const char* tz = "";
  const char* wifi = "";
  uint32_t uptimeS = 0;
};

void drawClock(const ClockView& v);
void drawBoot(const char* const* lines, int n, bool cursorOn);
int  isoWeek(int year, int yday, int wday);
int  batteryPercent(float v);
