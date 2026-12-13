// sim.cpp: draws EinkClock's screens on a PC (same gfx.cpp and faces.cpp as the board) into PBM files.
//   sim/build.sh [hour min h12 bat charging usb saving]   -> sim/out/*.png
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../faces.h"
#include "../gfx.h"

static void save(const char* dir, const char* name) {
  char path[256];
  snprintf(path, sizeof path, "%s/%s.pbm", dir, name);
  FILE* f = fopen(path, "wb");
  fprintf(f, "P4\n%d %d\n", g::W, g::H);
  for (int y = 0; y < g::H; y++) fwrite(&g::fb[y * g::STRIDE], 1, (g::W + 7) / 8, f);
  fclose(f);
}

int main(int argc, char** argv) {
  const char* out = argc > 1 ? argv[1] : "out";
  ClockView v;
  v.hour = argc > 2 ? atoi(argv[2]) : 17;
  v.min = argc > 3 ? atoi(argv[3]) : 9;
  v.h12 = argc > 4 && atoi(argv[4]);
  v.bat = argc > 5 ? atoi(argv[5]) : 2;
  v.charging = argc > 6 && atoi(argv[6]);
  v.usb = argc > 7 ? atoi(argv[7]) : v.charging;
  v.saving = argc > 8 ? atoi(argv[8]) : 1;
  v.timeSrc = "NTP 14:02";
  v.wifi = "COM 1";
  // a December day in Brandenburg (env NOWX=1: no weather yet, WXSHIFT=n: other skies)
  WeatherView& w = v.wx;
  w.valid = !getenv("NOWX");
  w.temp10 = 34; w.code = 61; w.isDay = v.hour >= 8 && v.hour < 16;
  static const int codes[24] = {61, 3, 2, 63, 61, 3, 2, 1, 0, 61, 73, 71, 3, 2, 1, 0, 45, 45, 3, 80, 61, 95, 1, 2};
  const int sh = getenv("WXSHIFT") ? atoi(getenv("WXSHIFT")) : 0;
  w.nHours = 24;
  for (int i = 0; i < 24; i++) {
    const int hr = (v.hour + i) % 24;
    w.hHour[i] = hr;
    w.hTemp10[i] = (int)(30 + 35 * __builtin_sin((hr - 9) * 3.14159 / 12) + (i > 14 ? -15 : 0));
    w.hCode[i] = codes[(i + sh) % 24];
    w.hDay[i] = hr >= 8 && hr < 16;
  }
  w.hTemp10[0] = w.temp10;
  drawFace(v);
  save(out, "face00");
  {
    ClockView n = v;
    n.note = "POWER SAVE ON";
    drawFace(n);
    save(out, "note");
    n.note = "";
    n.valid = false;
    n.syncing = true;
    drawNotSet(n);
    save(out, "notset");
    n.bat = 0; n.usb = false; n.charging = false;
    drawEmpty(n);
    save(out, "empty");
  }
  {
    MenuView m = {};
    m.title = "SETUP";
    const char* labels[] = {"HOURS", "COLOURS", "SCREEN", "CLEAN EVERY", "SET TIME", "SET DATE", "WIFI TIME", "POWER SAVE",
                            "BATTERY", "BATTERY FULL", "SCREEN CHIP", "INFO", "EXIT"};
    const char* vals[] = {"24H", "PAPER", "NORMAL", "30 MIN", "17:09", "13.12.2026", "COM 1", "ON (SLEEPS)",
                          "FULL 500 MAH", "PRESS: IT IS", "AUTO: JD79661", "", ""};
    m.n = 13;
    for (int i = 0; i < m.n; i++) { m.item[i].label = labels[i]; snprintf(m.item[i].value, 24, "%s", vals[i]); }
    m.sel = 7; m.top = 3;
    m.hint = "DIAL=MOVE PRESS=SET EXIT=BACK";
    drawMenu(m);
    save(out, "menu");
  }
  {
    const char* keys[] = {"PROGRAM", "SCREEN", "NAPPED", "TIME FROM", "WEATHER", "WIFI", "BATTERY", "POWER"};
    const char* vals[] = {"CLOCK.EXE 1.6", "JD79661 auto 1420ms", "1185 of 1420 ms", "NTP 14:02", "42 min old",
                          "COM 1", "FULL ~91% 500mAh", "sleeps, min by min"};
    drawInfo("INFO", keys, vals, 8, "ANY KEY: BACK");
    save(out, "info");
  }
  {
    BootView b = {};
    const char* lines[] = {"ERROR-BIOS 1.1  (C) error.blue", "", "ESP32-S3 80 MHz .......... OK", "E-PAPER 250x122 JD79661 .. OK",
                           "POWER .... USB", "WIFI ..... COM 1", "TIME ..... FROM WIFI", "", "C:\\>CLOCK.EXE"};
    b.n = 9;
    for (int i = 0; i < b.n; i++) b.lines[i] = lines[i];
    drawBoot(b);
    save(out, "boot");
  }
  return 0;
}
