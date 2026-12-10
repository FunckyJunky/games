// sim.cpp: draws EinkClock's screens on a PC (same gfx.cpp and faces.cpp as the board) into PBM files.
//   sim/build.sh    -> sim/out/*.png and sim/out/sheet.png
// Usage: sim <outdir> [hour min lang h12]
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../faces.h"
#include "../gfx.h"

static void save(const char* path) {
  FILE* f = fopen(path, "wb");
  fprintf(f, "P4\n%d %d\n", g::W, g::H);
  for (int y = 0; y < g::H; y++) fwrite(&g::fb[y * g::STRIDE], 1, (g::W + 7) / 8, f);
  fclose(f);
}

static ClockView view(int hour, int min, int lang, bool h12) {
  ClockView v;
  v.year = 2026; v.mon = 12; v.mday = 9; v.wday = 3; v.yday = 342;
  v.hour = hour; v.min = min; v.lang = lang; v.h12 = h12;
  v.utcOffMin = 60;
  // 2026-12-09 hh:mm CET
  struct tm t = {};
  t.tm_year = 126; t.tm_mon = 11; t.tm_mday = 9; t.tm_hour = hour; t.tm_min = min;
  v.utc = (long long)timegm(&t) - 3600;
  v.zone = "CET";
  // a December day in Brandenburg
  WeatherView& w = v.wx;
  w.valid = !getenv("NOWX");
  w.place = "BRÜCK/LEHNIN";
  w.temp10 = 43; w.feels10 = 12; w.humidity = 87; w.code = getenv("WXCODE") ? atoi(getenv("WXCODE")) : 3;
  w.wind = 18; w.windDir = 230; w.gust = 35; w.isDay = hour >= 8 && hour < 16;
  w.updHour = hour - hour % 3; w.updMin = 2;
  w.day[0] = {3, 72, 21, 40, 12}; w.day[1] = {61, 55, 18, 80, 42}; w.day[2] = {71, 12, -34, 60, 15};
  static const int codes[24] = {3, 3, 2, 2, 1, 0, 0, 1, 2, 3, 61, 61, 63, 61, 80, 3, 45, 45, 3, 71, 73, 0, 95, 1};
  w.nHours = 24;
  for (int i = 0; i < 24; i++) {
    const int hr = (hour + i) % 24;
    w.hHour[i] = hr;
    w.hTemp10[i] = (int)(30 + 35 * __builtin_sin((hr - 9) * 3.14159 / 12) + (i > 14 ? -15 : 0));
    w.hPop[i] = (i >= 9 && i <= 14) ? 60 + i * 2 : (i * 7) % 25;
    w.hCode[i] = codes[(i + (getenv("WXSHIFT") ? atoi(getenv("WXSHIFT")) : 0)) % 24];
    w.hDay[i] = hr >= 8 && hr < 16;
  }
  v.nCities = 4;
  const char* names[4] = {"NEW YORK", "LONDON", "TOKYO", "SYDNEY"};
  const int offs[4] = {-6 * 60, -60, 8 * 60, 10 * 60};
  for (int i = 0; i < 4; i++) {
    snprintf(v.city[i].name, sizeof v.city[i].name, "%s", names[i]);
    int m = hour * 60 + min + offs[i];
    int dd = 0;
    if (m < 0) { m += 1440; dd = -1; }
    if (m >= 1440) { m -= 1440; dd = 1; }
    v.city[i].hour = m / 60; v.city[i].min = m % 60; v.city[i].dayDiff = dd;
  }
  return v;
}

int main(int argc, char** argv) {
  const char* out = argc > 1 ? argv[1] : "out";
  int hour = argc > 2 ? atoi(argv[2]) : 17, min = argc > 3 ? atoi(argv[3]) : 9;
  int lang = argc > 4 ? atoi(argv[4]) : 0;
  bool h12 = argc > 5 && atoi(argv[5]);
  const int bat = argc > 6 ? atoi(argv[6]) : 1;
  const bool chg = argc > 7 && atoi(argv[7]);
  char path[256];
  for (int s = 0; s < NSTYLES; s++) {
    ClockView v = view(hour, min, lang, h12);
    v.bat = bat; v.charging = chg;
    drawFace(s, v);
    snprintf(path, sizeof path, "%s/face%02d.pbm", out, s);
    save(path);
  }
  {
    ClockView v = view(hour, min, lang, h12);
    v.note = "04 ANALOG";
    drawFace(S_ANALOG, v);
    snprintf(path, sizeof path, "%s/tag.pbm", out);
    save(path);
    v.valid = false; v.note = "";
    drawNotSet(v);
    snprintf(path, sizeof path, "%s/notset.pbm", out);
    save(path);
  }
  {
    MenuView m = {};
    m.title = "SETUP";
    const char* labels[] = {"STYLE", "AUTO CHANGE", "HOURS", "COLOURS", "LANGUAGE", "SCREEN", "CLEAN EVERY", "SET TIME", "SET DATE",
                            "WIFI SYNC", "SCREEN CHIP", "INFO", "EXIT"};
    const char* vals[] = {"04 ANALOG", "OFF", "24H", "PAPER", "ENGLISH", "NORMAL", "30 MIN", "17:09", "09.12.2026", "COM 1", "AUTO: SSD1680", "", ""};
    m.n = 13;
    for (int i = 0; i < m.n; i++) { m.item[i].label = labels[i]; snprintf(m.item[i].value, 24, "%s", vals[i]); }
    m.sel = 2; m.top = 0; m.editing = false;
    m.hint = "DIAL: MOVE   PRESS: CHANGE   EXIT: BACK";
    drawMenu(m);
    snprintf(path, sizeof path, "%s/menu.pbm", out);
    save(path);
  }
  {
    BootView b = {};
    const char* l[] = {"ERROR-BIOS 1.0  (C) error.blue", "", "ESP32-S3 80 MHz .......... OK", "E-PAPER 250x122 SSD1680 .. OK",
                       "WIFI COM 1", "TIME ..... NOT SET", "", "C:\\>CLOCK.EXE"};
    b.n = 8;
    for (int i = 0; i < b.n; i++) b.lines[i] = l[i];
    drawBoot(b);
    snprintf(path, sizeof path, "%s/boot.pbm", out);
    save(path);
  }
  return 0;
}
