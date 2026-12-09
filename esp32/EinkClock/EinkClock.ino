// EINK-CLOCK (CLOCK.EXE): a clock with 22 faces for the Elecrow CrowPanel ESP32 2.13" E-Paper HMI (DIE01021S).
// Flash it from Chrome at error.blue/eink. That page also sets the time from your computer over USB, gives the clock
// your WiFi, and picks the face.
//
// Time:    the ESP32 keeps it while it has power. Set it from error.blue/eink (SET TIME), or give the clock your WiFi
//          there and it fetches the time from the internet at start-up and every 6 hours (WiFi is off in between).
//          Without either: press the dial > SET TIME / SET DATE.
// Buttons: dial up / down = previous / next face, press the dial or MENU = the menu,
//          EXIT = a clean refresh, hold EXIT = paper / ink colours, hold BOOT = fetch the time now (WiFi).
//          In the menu: dial = move, press = change (dial up/down changes the value, press again = done), EXIT = back.
// USB:     115200 baud, one command per line (see handleLine): HELLO, TIME, TZ, WIFI, SYNC, SCAN, STYLE, STYLES, NEXT,
//          PREV, AUTO, MODE, DARK, LANG, FLIP, CLEAN, CHIP, LOC, CITY, REFRESH, SHOT, INFO.
//
// Board (arduino-esp32 3.x): ESP32S3 Dev Module, USB CDC On Boot: Disabled (the USB-C is a CH340 serial chip),
//        Flash Size: 8MB, Partition Scheme: 8M with spiffs (3MB APP/1.5MB SPIFFS), PSRAM: disabled.
#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <esp_sntp.h>
#include <sys/time.h>
#include <time.h>
#include "epd.h"
#include "faces.h"
#include "gfx.h"

#define CLOCK_VERSION "1.0"

static const int PIN_BOOT = 0, PIN_EXIT = 1, PIN_MENU = 2, PIN_DOWN = 4, PIN_OK = 5, PIN_UP = 6;
static const char* DEFAULT_TZ = "CET-1CEST,M3.5.0,M10.5.0/3";
static const uint32_t SYNC_EVERY_MS = 6UL * 3600UL * 1000UL, SYNC_GIVE_UP_MS = 40000;
static const int AUTO_MINS[] = {0, 1, 5, 15, 60, 1440};
static const char* const AUTO_NAMES[] = {"OFF", "EVERY MINUTE", "5 MIN", "15 MIN", "1 HOUR", "1 DAY"};
static const int CLEAN_MINS[] = {10, 30, 60};
static const char* const LANG_CODES[] = {"EN", "NL", "DE"};
static const char* const LANG_NAMES[] = {"ENGLISH", "NEDERLANDS", "DEUTSCH"};

struct CityCfg { String name, tz; };

static Preferences prefs;
static String tzStr, ssid, pass;
static int style = S_BIG, autoIdx = 0, lang = LANG_EN, cleanIdx = 1, chipPref = epd::AUTO;
static bool h12 = false, dark = false, flip = false;
static float lat = 52.52f, lon = 13.40f;
static CityCfg cities[4] = {{"NEW YORK", "EST5EDT,M3.2.0,M11.1.0"}, {"LONDON", "GMT0BST,M3.5.0/1,M10.5.0"},
                            {"TOKYO", "JST-9"}, {"SYDNEY", "AEST-10AEDT,M10.1.0,M4.1.0/3"}};

static bool timeValid = false;
static char timeSrc[32] = "NOT SET";
static char note[24] = "";
static int noteMin = -1;

// what's on the screen
enum Screen { SCR_CLOCK, SCR_MENU, SCR_INFO };
static Screen screen = SCR_CLOCK;
static bool needDraw = true, needFull = true;
static int lastMinDrawn = -1, minsSinceFull = 0;
static uint32_t lastInput = 0;

static void setNote(const char* s) {
  snprintf(note, sizeof note, "%s", s);
  noteMin = -2;  // shown until the next minute
  needDraw = true;
}

static void applyTz() {
  setenv("TZ", tzStr.c_str(), 1);
  tzset();
}

static void markSynced(const char* how) {
  time_t now = time(nullptr);
  struct tm lt;
  localtime_r(&now, &lt);
  char hm[8];
  strftime(hm, sizeof hm, "%H:%M", &lt);
  snprintf(timeSrc, sizeof timeSrc, "%s %s", how, hm);
  timeValid = true;
  needDraw = true;
}

static void saveSettings() {
  prefs.putInt("style", style);
  prefs.putInt("auto", autoIdx);
  prefs.putBool("h12", h12);
  prefs.putBool("dark", dark);
  prefs.putInt("lang", lang);
  prefs.putBool("flip", flip);
  prefs.putInt("clean", cleanIdx);
  prefs.putInt("chip", chipPref);
}

// ---------------------------------------------------------------- time maths

static int64_t daysFromCivil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return (int64_t)era * 146097 + (int64_t)doe - 719468;
}

static int64_t asUtc(const struct tm& t) {
  return daysFromCivil(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday) * 86400 + t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec;
}

static void buildView(ClockView& v, time_t now) {
  struct tm lt;
  localtime_r(&now, &lt);
  v.valid = timeValid;
  v.year = lt.tm_year + 1900; v.mon = lt.tm_mon + 1; v.mday = lt.tm_mday; v.wday = lt.tm_wday; v.yday = lt.tm_yday;
  v.hour = lt.tm_hour; v.min = lt.tm_min; v.sec = lt.tm_sec;
  v.h12 = h12;
  v.lang = lang;
  v.utc = (long long)now;
  v.utcOffMin = (int)((asUtc(lt) - (int64_t)now) / 60);
  static char zone[12];
  strftime(zone, sizeof zone, "%Z", &lt);
  v.zone = zone;
  v.lat = lat; v.lon = lon;
  if (style == S_WORLD) {
    v.nCities = 0;
    const int64_t here = daysFromCivil(v.year, v.mon, v.mday);
    for (int i = 0; i < 4; i++) {
      if (!cities[i].name.length() || !cities[i].tz.length()) continue;
      setenv("TZ", cities[i].tz.c_str(), 1);
      tzset();
      struct tm ct;
      localtime_r(&now, &ct);
      City& c = v.city[v.nCities++];
      snprintf(c.name, sizeof c.name, "%s", cities[i].name.c_str());
      c.hour = ct.tm_hour; c.min = ct.tm_min;
      c.dayDiff = (int)(daysFromCivil(ct.tm_year + 1900, ct.tm_mon + 1, ct.tm_mday) - here);
    }
    applyTz();
  }
  if (noteMin == -2) noteMin = lt.tm_min;
  v.note = (noteMin == lt.tm_min) ? note : "";
  static char w[40];
  snprintf(w, sizeof w, "%s", ssid.c_str());
  v.wifi = w;
}

// ---------------------------------------------------------------- WiFi time (optional)

static volatile bool ntpGot = false;
static bool syncing = false;
static uint32_t syncStart = 0, lastSyncTry = 0;

static void onNtp(struct timeval*) { ntpGot = true; }

static void stopWifi() {
  esp_sntp_stop();
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  syncing = false;
}

static void startSync() {
  if (!ssid.length()) return;
  ntpGot = false;
  syncing = true;
  syncStart = lastSyncTry = millis();
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), pass.c_str());
  sntp_set_time_sync_notification_cb(onNtp);
  configTzTime(tzStr.c_str(), "pool.ntp.org", "time.google.com", "time.cloudflare.com");
  Serial.println("NTP START");
  if (!timeValid) needDraw = true;
}

static void pollSync() {
  if (syncing) {
    if (ntpGot) {
      markSynced("NTP");
      setNote("TIME OK (NTP)");
      Serial.println("OK NTP");
      stopWifi();
      needFull = true;
    } else if (millis() - syncStart > SYNC_GIVE_UP_MS) {
      const bool conn = WiFi.status() == WL_CONNECTED;
      Serial.println(conn ? "ERR NTP NO ANSWER" : "ERR NTP NO WIFI");
      setNote(conn ? "NTP: NO ANSWER" : "WIFI: NOT FOUND");
      stopWifi();
    }
  } else if (ssid.length() && millis() - lastSyncTry > SYNC_EVERY_MS) {
    startSync();
  }
}

static void scanWifi() {
  if (syncing) stopWifi();
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  const int n = WiFi.scanNetworks();
  // strongest first (scanNetworks already sorts by signal in IDF 5, but be sure)
  int idx[40];
  int m = n < 40 ? n : 40;
  for (int i = 0; i < m; i++) idx[i] = i;
  for (int i = 1; i < m; i++)
    for (int j = i; j > 0 && WiFi.RSSI(idx[j - 1]) < WiFi.RSSI(idx[j]); j--) { int t = idx[j]; idx[j] = idx[j - 1]; idx[j - 1] = t; }
  for (int k = 0; k < m; k++) {
    const int i = idx[k];
    if (!WiFi.SSID(i).length()) continue;
    Serial.printf("NET %d|%d|%d|%s\n", (int)WiFi.RSSI(i), (int)WiFi.channel(i), WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? 1 : 0,
                  WiFi.SSID(i).c_str());
  }
  WiFi.scanDelete();
  WiFi.mode(WIFI_OFF);
  Serial.println("END SCAN");
}

// ---------------------------------------------------------------- menu

enum { MI_STYLE, MI_AUTO, MI_HOURS, MI_COLOURS, MI_LANG, MI_SCREEN, MI_CLEAN, MI_TIME, MI_DATE, MI_WIFI, MI_CHIP, MI_INFO, MI_EXIT, MI_N };
static int menuSel = 0, menuTop = 0;
static bool editing = false;
static int editPart = 0;        // SET TIME: 0 hours, 1 minutes; SET DATE: 0 day, 1 month, 2 year
static struct tm editTm;
static int chipEdit = 0;

static int daysIn(int y, int m) {
  static const int D[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) return 29;
  return D[m - 1];
}

static void buildMenu(MenuView& m) {
  m.title = "SETUP";
  m.n = MI_N;
  m.sel = menuSel;
  m.top = menuTop;
  m.editing = editing;
  static const char* const labels[MI_N] = {"FACE", "AUTO CHANGE", "HOURS", "COLOURS", "LANGUAGE", "SCREEN", "CLEAN EVERY",
                                           "SET TIME", "SET DATE", "WIFI TIME", "SCREEN CHIP", "INFO", "EXIT"};
  for (int i = 0; i < MI_N; i++) { m.item[i].label = labels[i]; m.item[i].value[0] = 0; }
  snprintf(m.item[MI_STYLE].value, 24, "%02d %s", style + 1, styleName(style));
  snprintf(m.item[MI_AUTO].value, 24, "%s", AUTO_NAMES[autoIdx]);
  snprintf(m.item[MI_HOURS].value, 24, "%s", h12 ? "12H" : "24H");
  snprintf(m.item[MI_COLOURS].value, 24, "%s", dark ? "INK (DARK)" : "PAPER");
  snprintf(m.item[MI_LANG].value, 24, "%s", LANG_NAMES[lang]);
  snprintf(m.item[MI_SCREEN].value, 24, "%s", flip ? "UPSIDE DOWN" : "NORMAL");
  snprintf(m.item[MI_CLEAN].value, 24, "%d MIN", CLEAN_MINS[cleanIdx]);
  time_t now = time(nullptr);
  struct tm lt;
  localtime_r(&now, &lt);
  const struct tm& t = (editing && (menuSel == MI_TIME || menuSel == MI_DATE)) ? editTm : lt;
  if (editing && menuSel == MI_TIME)
    snprintf(m.item[MI_TIME].value, 24, editPart == 0 ? "[%02d]:%02d" : "%02d:[%02d]", t.tm_hour, t.tm_min);
  else
    snprintf(m.item[MI_TIME].value, 24, timeValid ? "%02d:%02d" : "--:--", t.tm_hour, t.tm_min);
  if (editing && menuSel == MI_DATE) {
    const char* f = editPart == 0 ? "[%02d].%02d.%04d" : editPart == 1 ? "%02d.[%02d].%04d" : "%02d.%02d.[%04d]";
    snprintf(m.item[MI_DATE].value, 24, f, t.tm_mday, t.tm_mon + 1, t.tm_year + 1900);
  } else {
    snprintf(m.item[MI_DATE].value, 24, timeValid ? "%02d.%02d.%04d" : "--.--.----", t.tm_mday, t.tm_mon + 1, t.tm_year + 1900);
  }
  if (syncing) snprintf(m.item[MI_WIFI].value, 24, "SYNCING...");
  else snprintf(m.item[MI_WIFI].value, 24, "%s", ssid.length() ? ssid.substring(0, 18).c_str() : "NOT SET");
  const int c = editing && menuSel == MI_CHIP ? chipEdit : chipPref;
  if (c == epd::AUTO) snprintf(m.item[MI_CHIP].value, 24, "AUTO: %s", epd::chipName());
  else snprintf(m.item[MI_CHIP].value, 24, "%s", c == epd::SSD1680 ? "SSD1680" : "JD79661");
  m.hint = editing ? "DIAL: CHANGE   PRESS: OK   EXIT: OK" : "DIAL: MOVE   PRESS: CHANGE   EXIT/MENU: CLOSE";
}

static void openMenu() {
  screen = SCR_MENU;
  menuSel = 0; menuTop = 0; editing = false;
  needDraw = true;
}

static void closeMenu() {
  screen = SCR_CLOCK;
  editing = false;
  saveSettings();
  needDraw = true;
  needFull = true;  // a clean picture after the menu
}

static void startEdit() {
  time_t now = time(nullptr);
  if (!timeValid) {  // start from the day this program was built
    static const char* M = "JanFebMarAprMayJunJulAugSepOctNovDec";
    char mon[4] = {__DATE__[0], __DATE__[1], __DATE__[2], 0};
    struct tm b = {};
    b.tm_year = atoi(__DATE__ + 7) - 1900;
    b.tm_mon = (int)((strstr(M, mon) - M) / 3);
    b.tm_mday = atoi(__DATE__ + 4);
    b.tm_hour = 12;
    b.tm_isdst = -1;
    editTm = b;
  } else {
    localtime_r(&now, &editTm);
  }
  editPart = 0;
}

static void commitTime() {
  editTm.tm_sec = 0;
  editTm.tm_isdst = -1;
  time_t t = mktime(&editTm);  // local time, with the time zone's rules
  struct timeval tv = {t, 0};
  settimeofday(&tv, nullptr);
  markSynced("MANUAL");
  lastMinDrawn = -1;
}

static void menuChange(int d) {  // dial while editing
  switch (menuSel) {
    case MI_STYLE: style = (style + d + NSTYLES) % NSTYLES; break;
    case MI_AUTO: autoIdx = (autoIdx + d + 6) % 6; break;
    case MI_HOURS: h12 = !h12; break;
    case MI_COLOURS: dark = !dark; needFull = true; break;
    case MI_LANG: lang = (lang + d + NLANGS) % NLANGS; break;
    case MI_SCREEN: flip = !flip; needFull = true; break;
    case MI_CLEAN: cleanIdx = (cleanIdx + d + 3) % 3; break;
    case MI_CHIP: chipEdit = (chipEdit + d + 3) % 3; break;
    case MI_TIME:
      if (editPart == 0) editTm.tm_hour = (editTm.tm_hour + d + 24) % 24;
      else editTm.tm_min = (editTm.tm_min + d + 60) % 60;
      break;
    case MI_DATE:
      if (editPart == 0) editTm.tm_mday = (editTm.tm_mday - 1 + d + daysIn(editTm.tm_year + 1900, editTm.tm_mon + 1)) %
                                          daysIn(editTm.tm_year + 1900, editTm.tm_mon + 1) + 1;
      else if (editPart == 1) {
        editTm.tm_mon = (editTm.tm_mon + d + 12) % 12;
        const int dim = daysIn(editTm.tm_year + 1900, editTm.tm_mon + 1);
        if (editTm.tm_mday > dim) editTm.tm_mday = dim;
      } else {
        editTm.tm_year += d;
        if (editTm.tm_year < 124) editTm.tm_year = 124;
        if (editTm.tm_year > 199) editTm.tm_year = 199;
      }
      break;
  }
  needDraw = true;
}

static void menuPress() {
  if (!editing) {
    switch (menuSel) {
      case MI_EXIT: closeMenu(); return;
      case MI_INFO: screen = SCR_INFO; needDraw = true; return;
      case MI_WIFI:
        if (ssid.length()) { startSync(); needDraw = true; }
        return;
      case MI_TIME: case MI_DATE: startEdit(); break;
      case MI_CHIP: chipEdit = chipPref; break;
    }
    editing = true;
    needDraw = true;
    return;
  }
  // pressed while editing: next part, or done
  if (menuSel == MI_TIME && editPart < 1) { editPart++; needDraw = true; return; }
  if (menuSel == MI_DATE && editPart < 2) { editPart++; needDraw = true; return; }
  if (menuSel == MI_TIME || menuSel == MI_DATE) commitTime();
  if (menuSel == MI_CHIP && chipEdit != chipPref) {
    chipPref = chipEdit;
    epd::begin((epd::Chip)chipPref);
    needFull = true;
  }
  editing = false;
  saveSettings();
  needDraw = true;
}

static void menuBack() {
  if (editing) {  // EXIT while editing: keep what's set so far (for the time: set it)
    if (menuSel == MI_TIME || menuSel == MI_DATE) commitTime();
    if (menuSel == MI_CHIP && chipEdit != chipPref) { chipPref = chipEdit; epd::begin((epd::Chip)chipPref); needFull = true; }
    editing = false;
    saveSettings();
    needDraw = true;
  } else {
    closeMenu();
  }
}

static void menuMove(int d) {
  menuSel = (menuSel + d + MI_N) % MI_N;
  if (menuSel < menuTop) menuTop = menuSel;
  if (menuSel >= menuTop + 7) menuTop = menuSel - 6;
  needDraw = true;
}

// ---------------------------------------------------------------- buttons

struct Button {
  int pin;
  bool down = false, held = false;
  uint32_t t0 = 0, lastRep = 0;
};
static Button bUp{PIN_UP}, bDown{PIN_DOWN}, bOk{PIN_OK}, bMenu{PIN_MENU}, bExit{PIN_EXIT}, bBoot{PIN_BOOT};

// 1 = click, 2 = held 0.7 s (once), 3 = auto-repeat while held (when repeat is on)
static int pollButton(Button& b, bool repeat = false) {
  const bool d = digitalRead(b.pin) == LOW;
  const uint32_t now = millis();
  if (d && !b.down) { b.down = true; b.held = false; b.t0 = b.lastRep = now; return 0; }
  if (d && b.down) {
    if (!b.held && now - b.t0 > 700) { b.held = true; b.lastRep = now; return repeat ? 3 : 2; }
    if (b.held && repeat && now - b.lastRep > 180) { b.lastRep = now; return 3; }
    return 0;
  }
  if (!d && b.down) {
    b.down = false;
    if (!b.held && now - b.t0 > 25) return 1;
  }
  return 0;
}

static void showStyleNote() {
  char s[24];
  snprintf(s, sizeof s, "%02d %s", style + 1, styleName(style));
  setNote(s);
}

static void pollButtons() {
  const bool editingNow = screen == SCR_MENU && editing;
  const int up = pollButton(bUp, editingNow), dn = pollButton(bDown, editingNow);
  const int ok = pollButton(bOk), mn = pollButton(bMenu), ex = pollButton(bExit), bt = pollButton(bBoot);
  if (up || dn || ok || mn || ex || bt) lastInput = millis();

  if (screen == SCR_INFO) {
    if (up == 1 || dn == 1 || ok == 1 || mn == 1 || ex == 1) { screen = SCR_MENU; needDraw = true; }
    return;
  }
  if (screen == SCR_MENU) {
    if (editing) {
      if (up == 1 || up == 3) menuChange(+1);
      if (dn == 1 || dn == 3) menuChange(-1);
    } else {
      if (up == 1) menuMove(-1);
      if (dn == 1) menuMove(+1);
    }
    if (ok == 1) menuPress();
    if (ex == 1) menuBack();
    if (mn == 1) closeMenu();
    return;
  }
  // the clock
  if (up == 1) { style = (style + NSTYLES - 1) % NSTYLES; prefs.putInt("style", style); showStyleNote(); }
  if (dn == 1) { style = (style + 1) % NSTYLES; prefs.putInt("style", style); showStyleNote(); }
  if (ok == 1 || mn == 1) openMenu();
  if (ex == 1) { needDraw = true; needFull = true; }
  if (ex == 2) { dark = !dark; prefs.putBool("dark", dark); needDraw = true; needFull = true; }
  if (bt == 2) {
    if (ssid.length()) { startSync(); setNote("WIFI TIME..."); }
    else setNote("NO WIFI: error.blue/eink");
  }
}

// ---------------------------------------------------------------- the screen

static void draw() {
  time_t now = time(nullptr);
  bool full = needFull;
  if (screen == SCR_MENU) {
    MenuView m = {};
    buildMenu(m);
    drawMenu(m);
  } else if (screen == SCR_INFO) {
    char up[24], mem[24], ver[40], chip[40], wifi[40], mac[24];
    const uint32_t s = millis() / 1000;
    snprintf(up, sizeof up, "%lud %02luh %02lum", (unsigned long)(s / 86400), (unsigned long)(s / 3600 % 24), (unsigned long)(s / 60 % 60));
    snprintf(mem, sizeof mem, "%u KB free", (unsigned)(ESP.getFreeHeap() / 1024));
    snprintf(ver, sizeof ver, "CLOCK.EXE %s", CLOCK_VERSION);
    snprintf(chip, sizeof chip, "%s%s, %lu ms", epd::chipName(), epd::autoDetected() ? " (auto)" : "", (unsigned long)epd::lastMs());
    snprintf(wifi, sizeof wifi, "%s", ssid.length() ? ssid.c_str() : "not set (error.blue/eink)");
    uint8_t m6[6];
    WiFi.macAddress(m6);
    snprintf(mac, sizeof mac, "%02X:%02X:%02X:%02X:%02X:%02X", m6[0], m6[1], m6[2], m6[3], m6[4], m6[5]);
    const char* keys[] = {"PROGRAM", "SCREEN", "TIME FROM", "WIFI", "ZONE", "UP", "MEMORY", "MAC"};
    const char* vals[] = {ver, chip, timeSrc, wifi, tzStr.c_str(), up, mem, mac};
    drawInfo("INFO", keys, vals, 8, "ANY KEY: BACK");
  } else {
    ClockView v;
    buildView(v, now);
    if (!timeValid) {
      v.syncing = syncing;
      drawNotSet(v);
    } else {
      drawFace(style, v);
    }
    struct tm lt;
    localtime_r(&now, &lt);
    lastMinDrawn = lt.tm_min;
  }
  const bool partialOk = epd::chip() == epd::SSD1680;
  if (screen == SCR_CLOCK && minsSinceFull >= CLEAN_MINS[cleanIdx]) full = true;
  if (!epd::show(g::fb, full, flip, dark)) Serial.println("ERR SCREEN (no answer)");
  if (full || !partialOk) minsSinceFull = 0;
  needDraw = needFull = false;
}

static void bootScreen() {
  char l2[40], l3[40], l4[40], l5[40];
  snprintf(l2, sizeof l2, "ESP32-S3 %d MHz .......... OK", (int)getCpuFrequencyMhz());
  snprintf(l3, sizeof l3, "E-PAPER 250x122 %s .. OK", epd::chipName());
  snprintf(l4, sizeof l4, "WIFI ..... %s", ssid.length() ? ssid.c_str() : "NOT SET");
  snprintf(l5, sizeof l5, "TIME ..... %s", timeValid ? "OK" : (ssid.length() ? "FROM WIFI" : "NOT SET"));
  BootView b = {};
  const char* lines[] = {"ERROR-BIOS 1.0  (C) error.blue", "", l2, l3, l4, l5, "", "C:\\>CLOCK.EXE"};
  b.n = 8;
  for (int i = 0; i < b.n; i++) b.lines[i] = lines[i];
  drawBoot(b);
  epd::show(g::fb, true, flip, false);
}

// ---------------------------------------------------------------- USB commands

static void sendShot() {  // the drawing as hex, 32 bytes per row, 122 rows
  Serial.print("SHOT ");
  static const char* H = "0123456789abcdef";
  for (int i = 0; i < g::H * g::STRIDE; i++) { Serial.write(H[g::fb[i] >> 4]); Serial.write(H[g::fb[i] & 15]); }
  Serial.printf(" dark=%d\n", dark);
}

static void handleLine(String s) {
  s.trim();
  if (!s.length()) return;
  int sp = s.indexOf(' ');
  String c = sp < 0 ? s : s.substring(0, sp);
  String arg = sp < 0 ? String() : s.substring(sp + 1);
  c.toUpperCase();

  if (c == "HELLO" || c == "VER" || c == "?") {
    Serial.printf("EINK-CLOCK %s chip=%s valid=%d\n", CLOCK_VERSION, epd::chipName(), timeValid ? 1 : 0);
  } else if (c == "TIME") {  // TIME <unix seconds, UTC, may have decimals>
    double e = arg.toDouble();
    if (e < 1600000000.0) { Serial.println("ERR TIME"); return; }
    struct timeval tv;
    tv.tv_sec = (time_t)e;
    tv.tv_usec = (suseconds_t)((e - (double)tv.tv_sec) * 1e6);
    settimeofday(&tv, nullptr);
    markSynced("PC");
    lastMinDrawn = -1;
    needFull = true;
    Serial.println("OK TIME");
  } else if (c == "TZ") {  // TZ <POSIX zone>, e.g. CET-1CEST,M3.5.0,M10.5.0/3
    arg.trim();
    if (!arg.length() || arg.length() > 60) { Serial.println("ERR TZ"); return; }
    tzStr = arg;
    prefs.putString("tz", tzStr);
    applyTz();
    needDraw = true;
    Serial.println("OK TZ");
  } else if (c == "WIFI") {  // WIFI <name><TAB><password>  /  WIFI OFF
    if (!arg.length() || arg.equalsIgnoreCase("OFF")) {
      ssid = pass = "";
      prefs.putString("ssid", "");
      prefs.putString("pass", "");
      if (syncing) stopWifi();
      Serial.println("OK WIFI OFF");
    } else {
      int t = arg.indexOf('\t');
      ssid = t < 0 ? arg : arg.substring(0, t);
      pass = t < 0 ? String() : arg.substring(t + 1);
      if (ssid.length() > 32 || pass.length() > 64) { Serial.println("ERR WIFI TOO LONG"); return; }
      prefs.putString("ssid", ssid);
      prefs.putString("pass", pass);
      Serial.println("OK WIFI");
      startSync();
    }
    needDraw = true;
  } else if (c == "SYNC") {
    if (ssid.length()) { startSync(); Serial.println("OK SYNC"); }
    else Serial.println("ERR NO WIFI");
  } else if (c == "SCAN") {
    scanWifi();
  } else if (c == "STYLES") {
    for (int i = 0; i < NSTYLES; i++) Serial.printf("STYLE %d %s\n", i + 1, styleName(i));
    Serial.printf("END STYLES %d\n", style + 1);
  } else if (c == "STYLE" || c == "NEXT" || c == "PREV") {
    int n = c == "NEXT" ? style + 1 : c == "PREV" ? style - 1 : arg.toInt() - 1;
    if (c == "STYLE" && (n < 0 || n >= NSTYLES)) { Serial.println("ERR STYLE"); return; }
    style = (n + NSTYLES) % NSTYLES;
    prefs.putInt("style", style);
    if (screen != SCR_CLOCK) { screen = SCR_CLOCK; needFull = true; }
    showStyleNote();
    Serial.printf("OK STYLE %d %s\n", style + 1, styleName(style));
  } else if (c == "AUTO") {  // AUTO <minutes: 0, 1, 5, 15, 60, 1440>
    const int m = arg.toInt();
    int k = 0;
    for (int i = 0; i < 6; i++) if (AUTO_MINS[i] == m) k = i;
    autoIdx = k;
    prefs.putInt("auto", autoIdx);
    Serial.printf("OK AUTO %s\n", AUTO_NAMES[autoIdx]);
  } else if (c == "MODE") {
    h12 = arg.toInt() == 12;
    prefs.putBool("h12", h12);
    needDraw = true;
    Serial.println("OK MODE");
  } else if (c == "DARK" || c == "PAPER") {
    dark = c == "DARK" ? arg.toInt() != 0 : arg.toInt() == 0;
    prefs.putBool("dark", dark);
    needDraw = needFull = true;
    Serial.println("OK DARK");
  } else if (c == "LANG") {
    arg.toUpperCase();
    int k = -1;
    for (int i = 0; i < NLANGS; i++) if (arg == LANG_CODES[i]) k = i;
    if (k < 0) { Serial.println("ERR LANG (EN, NL or DE)"); return; }
    lang = k;
    prefs.putInt("lang", lang);
    needDraw = true;
    Serial.printf("OK LANG %s\n", LANG_CODES[lang]);
  } else if (c == "FLIP") {
    flip = arg.toInt() != 0;
    prefs.putBool("flip", flip);
    needDraw = needFull = true;
    Serial.println("OK FLIP");
  } else if (c == "CLEAN") {
    const int m = arg.toInt();
    cleanIdx = m <= 10 ? 0 : m <= 30 ? 1 : 2;
    prefs.putInt("clean", cleanIdx);
    Serial.printf("OK CLEAN %d\n", CLEAN_MINS[cleanIdx]);
  } else if (c == "CHIP") {  // CHIP AUTO / SSD1680 / JD79661
    arg.toUpperCase();
    chipPref = arg == "SSD1680" ? epd::SSD1680 : arg == "JD79661" ? epd::JD79661 : epd::AUTO;
    prefs.putInt("chip", chipPref);
    epd::begin((epd::Chip)chipPref);
    needDraw = needFull = true;
    Serial.printf("OK CHIP %s%s\n", epd::chipName(), epd::autoDetected() ? " (auto)" : "");
  } else if (c == "LOC") {  // LOC <latitude> <longitude>
    int k = arg.indexOf(' ');
    if (k < 0) { Serial.println("ERR LOC"); return; }
    float a = arg.substring(0, k).toFloat(), b = arg.substring(k + 1).toFloat();
    if (a < -90 || a > 90 || b < -180 || b > 180) { Serial.println("ERR LOC"); return; }
    lat = a; lon = b;
    prefs.putFloat("lat", lat);
    prefs.putFloat("lon", lon);
    needDraw = true;
    Serial.println("OK LOC");
  } else if (c == "CITY") {  // CITY <1-4> <NAME>|<POSIX zone>   (CITY 3 - = none)
    int k = arg.indexOf(' ');
    const int n = (k < 0 ? arg : arg.substring(0, k)).toInt();
    if (n < 1 || n > 4 || k < 0) { Serial.println("ERR CITY"); return; }
    String rest = arg.substring(k + 1);
    int bar = rest.indexOf('|');
    if (rest == "-") { cities[n - 1].name = ""; cities[n - 1].tz = ""; }
    else if (bar < 1) { Serial.println("ERR CITY"); return; }
    else {
      cities[n - 1].name = rest.substring(0, bar).substring(0, 13);
      cities[n - 1].name.toUpperCase();
      cities[n - 1].tz = rest.substring(bar + 1).substring(0, 60);
    }
    char key[8];
    snprintf(key, sizeof key, "city%d", n);
    prefs.putString(key, cities[n - 1].name + "|" + cities[n - 1].tz);
    needDraw = true;
    Serial.println("OK CITY");
  } else if (c == "REFRESH") {
    needDraw = needFull = true;
    Serial.println("OK REFRESH");
  } else if (c == "SHOT") {
    sendShot();
  } else if (c == "INFO") {
    Serial.printf("INFO v=%s chip=%s auto=%d valid=%d utc=%ld src=%s tz=%s wifi=%s style=%d h12=%d dark=%d lang=%s flip=%d "
                  "autoMin=%d clean=%d lat=%.2f lon=%.2f ms=%lu heap=%u\n",
                  CLOCK_VERSION, epd::chipName(), epd::autoDetected(), timeValid, (long)time(nullptr), timeSrc, tzStr.c_str(),
                  ssid.length() ? ssid.c_str() : "-", style + 1, h12, dark, LANG_CODES[lang], flip, AUTO_MINS[autoIdx],
                  CLEAN_MINS[cleanIdx], lat, lon, (unsigned long)epd::lastMs(), (unsigned)ESP.getFreeHeap());
  } else {
    Serial.println("ERR ?");
  }
}

static void pollSerial() {
  static String line;
  while (Serial.available()) {
    char ch = (char)Serial.read();
    if (ch == '\n') {
      handleLine(line);
      line = "";
    } else if (ch != '\r' && line.length() < 200) {
      line += ch;
    }
  }
}

// ----------------------------------------------------------------

void setup() {
  Serial.begin(115200);
  setCpuFrequencyMhz(80);  // plenty for a clock, and WiFi still works
  for (int p : {PIN_BOOT, PIN_EXIT, PIN_MENU, PIN_DOWN, PIN_OK, PIN_UP}) pinMode(p, INPUT_PULLUP);

  prefs.begin("eclock", false);
  tzStr = prefs.getString("tz", DEFAULT_TZ);
  ssid = prefs.getString("ssid", "");
  pass = prefs.getString("pass", "");
  style = prefs.getInt("style", S_BIG);
  if (style < 0 || style >= NSTYLES) style = S_BIG;
  autoIdx = constrain(prefs.getInt("auto", 0), 0, 5);
  h12 = prefs.getBool("h12", false);
  dark = prefs.getBool("dark", false);
  lang = constrain(prefs.getInt("lang", LANG_EN), 0, NLANGS - 1);
  flip = prefs.getBool("flip", false);
  cleanIdx = constrain(prefs.getInt("clean", 1), 0, 2);
  chipPref = constrain(prefs.getInt("chip", epd::AUTO), 0, 2);
  lat = prefs.getFloat("lat", 52.52f);
  lon = prefs.getFloat("lon", 13.40f);
  for (int i = 0; i < 4; i++) {
    char key[8];
    snprintf(key, sizeof key, "city%d", i + 1);
    String s = prefs.getString(key, "");
    int bar = s.indexOf('|');
    if (s.length() && bar >= 0) { cities[i].name = s.substring(0, bar); cities[i].tz = s.substring(bar + 1); }
  }
  applyTz();
  // a soft restart keeps the ESP32's clock running
  if (time(nullptr) > 1700000000) { timeValid = true; snprintf(timeSrc, sizeof timeSrc, "KEPT"); }

  epd::begin((epd::Chip)chipPref);
  bootScreen();
  if (ssid.length()) startSync();
  Serial.printf("EINK-CLOCK %s READY chip=%s%s\n", CLOCK_VERSION, epd::chipName(), epd::autoDetected() ? " (auto)" : "");
  needDraw = true;
  needFull = true;  // from the black boot screen: a clean picture
}

void loop() {
  pollSerial();
  pollButtons();
  pollSync();

  if (screen != SCR_CLOCK && millis() - lastInput > 90000) closeMenu();  // left open: back to the clock

  if (screen == SCR_CLOCK) {
    time_t now = time(nullptr);
    struct tm lt;
    localtime_r(&now, &lt);
    if (timeValid && lt.tm_min != lastMinDrawn) {
      minsSinceFull++;
      const int am = AUTO_MINS[autoIdx];
      const int dayMin = lt.tm_hour * 60 + lt.tm_min;
      if (am && lastMinDrawn >= 0 && dayMin % am == 0) style = (style + 1) % NSTYLES;
      needDraw = true;
    }
    // not set yet: redraw when WiFi starts or stops trying
    static bool lastSyncing = false;
    if (!timeValid && syncing != lastSyncing) { lastSyncing = syncing; needDraw = true; }
  }
  if (needDraw) draw();
  delay(15);
}
