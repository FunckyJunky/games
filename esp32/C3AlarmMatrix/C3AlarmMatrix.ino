// ALARM MATRIX 1.0: when your iPhone's alarm goes off, the whole 16x16 LED panel turns bright orange.
// ESP32-C3 0.42" OLED board + 16x16 WS2812B panel (DIN on GPIO3). Install it in Chrome at error.blue/c3/flash
// (ALARM MATRIX); its settings are on that page too (over the same USB cable).
//
//  - Bluetooth: pair it once with the iPhone (Settings > Bluetooth > ALARM MATRIX > Pair, then Allow notifications).
//    The iPhone sends what it shows on the lock screen (Apple Notification Center Service), the Clock app's alarm
//    too: it lights the panel the moment the alarm rings (its colour, look and brightness set on the page), and when
//    you stop or snooze the alarm on the phone it stays lit a while (STAY LIT), then fades out.
//  - SUNRISE: the board learns when your alarm rings on each weekday (or you set the times) and lets the light rise
//    from deep red to full before it, like the sun; it can also light at that time without the phone (BACKUP).
//  - Also: the Clock's timers, calls (flash), any app you pick; a night light; a dim clock in between.
//  - BOOT: click = the light off (while lit) / the night light on or off; double-click = turn the clock 90 degrees;
//    hold 2 s = a 10-second test of the alarm.
//  - USB (115200, a command a line, for error.blue/c3/flash): @GET, @SET k=v ..., @INFO, @APPS, @WAKE bundle 0|1,
//    @TEST ALARM [s] | SUNRISE [s] | CALL, @NIGHT 0|1, @STOP, @LEARN day minute, @UNLEARN day|ALL, @LIVE 0|1, @CORNERS,
//    @NAME text, @FORGET, @DEFAULTS, @RESTART, @PING. Answers start with @ (@CFG {...}, @INFO {...}, @APPS [...], @F ...).
// Libraries: FastLED, U8g2, NimBLE-Arduino 2.x. Board: ESP32C3 Dev Module, USB CDC On Boot: Enabled,
// Partition Scheme: Minimal SPIFFS (as the installer, so the board keeps its saved settings).
#include <Arduino.h>
#include <FastLED.h>
#include <U8g2lib.h>
#include <Preferences.h>
#include <NimBLEDevice.h>
#include <stddef.h>
#include "alarm_fx.h"
#include "ancs.h"
#include "inbox.h"

#define FW_VERSION "1.0"
#define LED_PIN   3
#define BTN       9
#define BLUE_LED  8
#define FRAME_MS  33

using am::cfg;
CRGB leds[256];
uint16_t xyMap[16][16];
uint8_t gammaLut[1024];
U8G2_SSD1306_72X40_ER_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, /*SCL*/ 6, /*SDA*/ 5);
char btName[25] = "ALARM MATRIX";
char wakeApps[640] = "";       // other apps that wake it: bundle ids, one a line
int16_t learned[7] = { -1, -1, -1, -1, -1, -1, -1 };   // the phone's alarm per weekday (minutes after midnight), -1 none
int32_t learnedDay[7] = { 0 };                         // the day it was learned (only the day's first alarm counts)

// ---------------------------------------------------------------- settings
uint32_t saveAt = 0, cornersUntil = 0, rotNoteUntil = 0, restartAt = 0;
void rebuildMap() {
  for (int y0 = 0; y0 < 16; y0++)
    for (int x0 = 0; x0 < 16; x0++) {
      int x = x0, y = y0;
      for (uint8_t r = 0; r < (cfg.rot & 3); r++) { int t = x; x = 15 - y; y = t; }
      if (cfg.orient & 4) { int s = x; x = y; y = s; }
      if (cfg.orient & 1) x = 15 - x;
      if (cfg.orient & 2) y = 15 - y;
      if (y & 1) x = 15 - x;
      xyMap[y0][x0] = (uint16_t)(y * 16 + x);
    }
}
struct KeyDef { const char *k; uint8_t off, wide; int lo, hi; };
#define K8(n, f, lo, hi) { n, (uint8_t)offsetof(am::Cfg, f), 0, lo, hi }
#define K16(n, f, lo, hi) { n, (uint8_t)offsetof(am::Cfg, f), 1, lo, hi }
#define KAT(i) { "at" #i, (uint8_t)(offsetof(am::Cfg, at) + 2 * i), 1, 0, 1439 }
static const KeyDef KEYS[] = {
  K8("r", r, 0, 255), K8("g", g, 0, 255), K8("b", b, 0, 255), K8("look", look, 0, am::LK_N - 1), K8("bright", bright, 10, 255),
  K8("rise", riseSec, 0, 60), K8("speed", speed, 1, 10), K8("harder", harder, 0, 30), K8("stay", stayMin, 0, 60),
  K8("staypct", stayPct, 10, 100), K8("max", maxMin, 5, 120), K8("alarms", alarms, 0, 1), K8("timers", timers, 0, 1),
  K8("calls", calls, 0, 1), K8("sunrise", sunrise, 0, 2), K8("sunmin", sunMin, 5, 60), K8("sunhold", sunHold, 5, 90),
  K8("backup", backup, 0, 1), K8("days", days, 0, 127), KAT(0), KAT(1), KAT(2), KAT(3), KAT(4), KAT(5), KAT(6),
  K8("nr", nr, 0, 255), K8("ng", ng, 0, 255), K8("nb", nb, 0, 255), K8("nbright", nBright, 1, 120), K8("nmin", nMin, 0, 180),
  K8("idle", idle, 0, 2), K8("ibright", idleBright, 1, 40), K8("cr", cr, 0, 255), K8("cg", cg, 0, 255), K8("cb", cb, 0, 255),
  K8("h24", h24, 0, 1), K16("maxma", maxMa, 300, 3000), K8("rot", rot, 0, 3), K8("orient", orient, 0, 7),
  K8("oled", oled, 0, 2), K8("contrast", contrast, 1, 255), K8("oflip", oledFlip, 0, 1), K8("led", led, 0, 1),
};
int keyGet(const KeyDef &k) {
  uint8_t *b = (uint8_t *)&cfg + k.off;
  if (k.wide) { uint16_t v; memcpy(&v, b, 2); return v; }
  return *b;
}
void keyPut(const KeyDef &k, int v) {
  v = v < k.lo ? k.lo : v > k.hi ? k.hi : v;
  uint8_t *b = (uint8_t *)&cfg + k.off;
  if (k.wide) { uint16_t w = (uint16_t)v; memcpy(b, &w, 2); } else *b = (uint8_t)v;
}
void cfgClamp() { for (const KeyDef &k : KEYS) keyPut(k, keyGet(k)); cfg.ver = AM_CFG_VER; }
void cfgLoad() {
  cfg = am::CFG_DEFAULT;
  Preferences p;
  // the panel's wiring and turn as the other programs for this board had them (same board, same panel)
  if (p.begin("campfire", true)) { cfg.orient = p.getUChar("orient", cfg.orient) & 7; p.end(); }
  if (p.begin("c3music", true)) { cfg.orient = p.getUChar("orient", cfg.orient) & 7; p.end(); }
  if (p.begin("mmatrix", true)) { cfg.orient = p.getUChar("orient", cfg.orient) & 7; cfg.rot = p.getUChar("rot", cfg.rot) & 3; p.end(); }
  if (p.begin("c3alarm", true)) {
    am::Cfg c = am::CFG_DEFAULT;
    size_t n = p.getBytesLength("cfg");
    if (n && n <= sizeof c && p.getBytes("cfg", &c, n) == n && c.ver == AM_CFG_VER) cfg = c;
    p.getString("btname", btName, sizeof btName);
    p.getString("wake", wakeApps, sizeof wakeApps);
    if (p.getBytesLength("learned") == sizeof learned) p.getBytes("learned", learned, sizeof learned);
    if (p.getBytesLength("lday") == sizeof learnedDay) p.getBytes("lday", learnedDay, sizeof learnedDay);
    p.end();
  }
  if (!btName[0]) strcpy(btName, "ALARM MATRIX");
  cfgClamp();
}
void cfgSaveNow() {
  Preferences p;
  if (!p.begin("c3alarm", false)) return;
  p.putBytes("cfg", &cfg, sizeof cfg);
  p.putString("btname", btName);
  p.putString("wake", wakeApps);
  p.putBytes("learned", learned, sizeof learned);
  p.putBytes("lday", learnedDay, sizeof learnedDay);
  p.end();
  saveAt = 0;
}
void cfgSaveSoon() { saveAt = millis() + 1500; }

bool inList(const char *list, const char *bundle) {
  if (!bundle[0]) return false;
  size_t L = strlen(bundle);
  for (const char *p = list; *p;) {
    const char *e = strchr(p, '\n');
    size_t n = e ? (size_t)(e - p) : strlen(p);
    if (n == L && !strncmp(p, bundle, L)) return true;
    p += n + (e ? 1 : 0);
  }
  return false;
}
void setWake(const char *bundle, bool on) {
  if (!bundle[0] || strchr(bundle, '\n') || inList(wakeApps, bundle) == on) return;
  if (on) {
    if (strlen(wakeApps) + strlen(bundle) + 2 >= sizeof wakeApps) return;
    if (wakeApps[0]) strcat(wakeApps, "\n");
    strcat(wakeApps, bundle);
  } else {
    char out[sizeof wakeApps] = "";
    size_t L = strlen(bundle);
    for (const char *p = wakeApps; *p;) {
      const char *e = strchr(p, '\n');
      size_t n = e ? (size_t)(e - p) : strlen(p);
      if (!(n == L && !strncmp(p, bundle, L))) { if (out[0]) strcat(out, "\n"); strncat(out, p, n); }
      p += n + (e ? 1 : 0);
    }
    strcpy(wakeApps, out);
  }
  cfgSaveSoon();
}

// ---------------------------------------------------------------- the phone's clock (and the board's after it)
struct { bool known; int32_t days, daySec; uint32_t atMs; } clk = { false, 0, 0, 0 };
void clockTake() {
  ancs::PhoneTime pt;
  if (ancs::takeTime(pt)) {
    clk.known = true;
    clk.days = am::daysFromCivil(pt.year, pt.mon, pt.day);
    clk.daySec = pt.hh * 3600 + pt.mm * 60 + pt.ss;
    clk.atMs = millis();
  }
}
// now: days since 1970 and seconds into the day (false: not known yet)
bool nowIs(int32_t &days, int32_t &sec) {
  if (!clk.known) return false;
  int64_t s = clk.daySec + (int64_t)((millis() - clk.atMs) / 1000);
  days = clk.days + (int32_t)(s / 86400);
  sec = (int32_t)(s % 86400);
  return true;
}

// ---------------------------------------------------------------- the light's states
enum { S_IDLE, S_NIGHT, S_SUNRISE, S_ALARM, S_AFTER, S_FADE };
const char *const STATE_NAMES[] = { "IDLE", "NIGHT LIGHT", "SUNRISE", "ALARM", "STAYS LIT", "FADING" };
uint8_t state = S_IDLE, fadeKind = S_ALARM;
uint32_t stateAt = 0, sunLenMs = 0, sunHoldMs = 0, afterUntil = 0, nightUntil = 0, fadeMs = 60000, testUntil = 0;
float level = 0.f, fadeFrom = 1.f;
uint8_t curB = 0, fadeB = 0;    // the panel's brightness now / when the fade began
uint32_t alarmUid = 0;
bool alarmCall = false, alarmTest = false, sunTest = false;
int32_t sunDayDone = -1;        // the day a sunrise / backup alarm ran (one a day)
char alarmLabel[48] = "";
char lastClock[160] = "";       // what the Clock app sent last (shown on the page: is the phone's alarm coming through?)

void setState(uint8_t s) { state = s; stateAt = millis(); }
// the alarm: from the phone, a test, a call, or the sunrise's own time (BACKUP)
void alarmOn(uint32_t uid, const char *label, bool call) {
  uint32_t now = millis();
  bool wasLit = state == S_SUNRISE || state == S_AFTER || state == S_FADE || state == S_ALARM;
  float from = level;
  alarmUid = uid; alarmCall = call;
  strlcpy(alarmLabel, label, sizeof alarmLabel);
  setState(S_ALARM);
  if (wasLit && cfg.riseSec) stateAt = now - (uint32_t)(cfg.riseSec * 1000.f * sqrtf(am::clamp01(from)));   // no dip on the way
  Serial.printf("@ALARM on: %s\n", label);
}
// fades what is on the panel now (its picture and brightness) out over ms
void fadeOut(uint32_t ms) {
  fadeKind = state == S_SUNRISE ? S_SUNRISE : state == S_NIGHT ? S_NIGHT : S_ALARM;
  fadeFrom = level; fadeB = curB; fadeMs = ms;
  setState(S_FADE);
}
// the phone's alarm stopped (stopped or snoozed: it stays lit a while), or the light is turned off (byUser)
void alarmOff(bool byUser) {
  if (state != S_ALARM && state != S_AFTER && state != S_SUNRISE) return;
  alarmUid = 0;
  if (byUser || alarmTest || alarmCall) { alarmTest = alarmCall = false; fadeOut(byUser ? 1500 : 2500); return; }
  if (state == S_ALARM && cfg.stayMin) { afterUntil = millis() + cfg.stayMin * 60000u; setState(S_AFTER); }
  else fadeOut(60000);
  Serial.println("@ALARM off");
}
void nightLight(bool on) {
  if (on) { setState(S_NIGHT); nightUntil = cfg.nMin ? millis() + cfg.nMin * 60000u : 0; }
  else if (state == S_NIGHT) fadeOut(1500);
}
void sunriseStart(uint32_t lenMs, uint32_t alreadyMs, bool test) {
  sunLenMs = lenMs; sunHoldMs = test ? 6000 : cfg.sunHold * 60000u; sunTest = test;
  setState(S_SUNRISE);
  stateAt = millis() - alreadyMs;
}

// the next sunrise / alarm time from now (for the OLED and the page): false if there is none
bool nextTarget(int &wd, int &minute) {
  int32_t days, sec;
  if (!nowIs(days, sec) || cfg.sunrise == am::SUN_OFF) return false;
  for (int k = 0; k < 8; k++) {
    int d = am::weekdayOf(days + k), m = -1;
    if (cfg.sunrise == am::SUN_LEARNED) m = learned[d];
    else if ((cfg.days >> d) & 1) m = cfg.at[d];
    if (m < 0) continue;
    if (k == 0 && m * 60 <= sec) continue;
    wd = d; minute = m;
    return true;
  }
  return false;
}
// once a second: starts the sunrise (and the BACKUP alarm) when it is time
void schedule() {
  int32_t days, sec;
  if (!nowIs(days, sec) || cfg.sunrise == am::SUN_OFF || sunDayDone == days) return;
  int d = am::weekdayOf(days), m = -1;
  if (cfg.sunrise == am::SUN_LEARNED) m = learned[d];
  else if ((cfg.days >> d) & 1) m = cfg.at[d];
  if (m < 0) return;
  int32_t t = m * 60, s0 = t - cfg.sunMin * 60;
  if (sec >= s0 && sec < t && (state == S_IDLE || state == S_NIGHT)) {
    sunDayDone = days;
    sunriseStart(cfg.sunMin * 60000u, (uint32_t)(sec - s0) * 1000u, false);
    Serial.printf("@SUNRISE for %02d:%02d\n", m / 60, m % 60);
  } else if (cfg.backup && sec >= t && sec < t + 60 && (state == S_IDLE || state == S_NIGHT)) {
    sunDayDone = days;
    alarmOn(0, "WAKE UP", false);
  }
}

// ---------------------------------------------------------------- notifications: the alarm comes in
static bool hasAny(const char *s, const char *const *words) {
  char low[200];
  size_t i = 0;
  for (; s[i] && i < sizeof low - 1; i++) low[i] = (char)tolower((unsigned char)s[i]);
  low[i] = 0;
  for (; *words; words++) if (strstr(low, *words)) return true;
  return false;
}
static const char *const TIMER_WORDS[] = { "timer", "minuteur", "temporizador", "temporizzatore", "zegar", "\xd1\x82\xd0\xb0\xd0\xb9\xd0\xbc\xd0\xb5\xd1\x80", nullptr };
void learn(const Note &n) {                        // the day's first phone alarm: its time, for that weekday's sunrise
  int y, mo, d, hh, mi;
  int32_t days = 0;
  int minute = -1;
  if (sscanf(n.date, "%4d%2d%2dT%2d%2d", &y, &mo, &d, &hh, &mi) == 5 && y > 2000) { days = am::daysFromCivil(y, mo, d); minute = hh * 60 + mi; }
  else { int32_t sec; if (nowIs(days, sec)) minute = sec / 60; }
  if (minute < 0) return;
  int wd = am::weekdayOf(days);
  if (learnedDay[wd] == days) return;              // a snooze rings again later: the first one counts
  learnedDay[wd] = days; learned[wd] = (int16_t)minute;
  cfgSaveSoon();
  Serial.printf("@LEARNED %s %02d:%02d\n", am::DAY_NAMES[wd], minute / 60, minute % 60);
}
void noteArrived(const Note &n) {
  bool clock = !strcmp(n.app, "com.apple.mobiletimer");
  if (clock) {
    snprintf(lastClock, sizeof lastClock, "%s | %s | %s | %s", n.title, n.sub, n.msg, n.date);
    for (char *p = lastClock; *p; p++) if (*p == '"' || *p == '\\' || (uint8_t)*p < 0x20) *p = ' ';
    char all[320];
    snprintf(all, sizeof all, "%s %s %s", n.title, n.sub, n.msg);
    bool timer = hasAny(all, TIMER_WORDS);
    Serial.printf("@CLOCK %s: %s\n", timer ? "timer" : "alarm", lastClock);
    if (!timer) learn(n);
    if (timer ? cfg.timers : cfg.alarms) alarmOn(n.uid, n.msg[0] ? n.msg : n.title[0] ? n.title : "ALARM", false);
    return;
  }
  if (n.cat == CAT_CALL && cfg.calls) {             // a call flashes it (not over a ringing alarm)
    if (state != S_ALARM || alarmCall) alarmOn(n.uid, n.title[0] ? n.title : "CALL", true);
    return;
  }
  if (inList(wakeApps, n.app)) alarmOn(n.uid, n.title[0] ? n.title : n.appName, false);
}
void eventsTake() {
  inbox::Event e;
  static Note n;
  while (inbox::takeEvent(e)) {
    if (e.type == 2) { if (e.uid && e.uid == alarmUid) alarmOff(false); continue; }   // stopped / snoozed / answered
    if (inbox::get(e.uid, n)) noteArrived(n);
  }
}

// ---------------------------------------------------------------- JSON out
void jsonStr(String &o, const char *s) {
  o += '"';
  for (const uint8_t *p = (const uint8_t *)s; *p; p++) {
    if (*p == '"' || *p == '\\') { o += '\\'; o += (char)*p; }
    else if (*p < 0x20) o += ' ';
    else o += (char)*p;
  }
  o += '"';
}
void sendCfg() {
  String o = "@CFG {";
  for (const KeyDef &k : KEYS) { o += '"'; o += k.k; o += "\":"; o += keyGet(k); o += ','; }
  o += "\"name\":"; jsonStr(o, btName);
  o += ",\"fw\":\"" FW_VERSION "\"}";
  Serial.println(o);
}
uint32_t frames = 0, fpsAt = 0;
float fps = 0.f;
void sendInfo() {
  uint32_t now = millis();
  String o = "@INFO {\"fw\":\"" FW_VERSION "\",\"name\":";
  jsonStr(o, btName);
  o += ",\"addr\":\""; o += ancs::address();
  o += "\",\"link\":"; o += ancs::link();
  o += ",\"phone\":"; jsonStr(o, ancs::phoneName());
  o += ",\"bat\":"; o += ancs::phoneBattery();
  o += ",\"bonded\":"; o += ancs::bonded() ? 1 : 0;
  int32_t days, sec;
  char tb[24] = "";
  if (nowIs(days, sec)) snprintf(tb, sizeof tb, "%s %02d:%02d:%02d", am::DAY_NAMES[am::weekdayOf(days)], (int)(sec / 3600), (int)(sec / 60 % 60), (int)(sec % 60));
  o += ",\"time\":\""; o += tb;
  o += "\",\"state\":\""; o += STATE_NAMES[state];
  o += "\",\"label\":"; jsonStr(o, alarmLabel);
  o += ",\"level\":"; o += (int)(level * 100);
  int wd, m;
  char nx[24] = "";
  if (nextTarget(wd, m)) snprintf(nx, sizeof nx, "%s %02d:%02d", am::DAY_NAMES[wd], m / 60, m % 60);
  o += ",\"next\":\""; o += nx;
  o += "\",\"learned\":[";
  for (int i = 0; i < 7; i++) { if (i) o += ','; o += learned[i]; }
  o += "],\"clock\":"; jsonStr(o, lastClock);
  o += ",\"night\":"; o += state == S_NIGHT && nightUntil ? (int)((nightUntil - now) / 60000 + 1) : state == S_NIGHT ? 0 : -1;
  o += ",\"uptime\":"; o += now / 1000;
  o += ",\"heap\":"; o += ESP.getFreeHeap();
  o += ",\"fps\":"; o += (int)lroundf(fps);
  o += "}";
  Serial.println(o);
}
void sendApps() {
  struct A { char b[64]; char n[32]; };
  static A list[32];
  int n = 0;
  static Note nt;
  for (int i = 0; i < inbox::CAP; i++) {
    if (inbox::list(&nt, 1, i) != 1) break;
    bool dup = false;
    for (int k = 0; k < n; k++) dup |= !strcmp(list[k].b, nt.app);
    if (!dup && n < 32 && nt.app[0]) { strlcpy(list[n].b, nt.app, 64); strlcpy(list[n].n, nt.appName, 32); n++; }
  }
  for (const char *p = wakeApps; *p && n < 32;) {
    const char *e = strchr(p, '\n');
    size_t L = e ? (size_t)(e - p) : strlen(p);
    char b[64];
    strlcpy(b, p, L + 1 < sizeof b ? L + 1 : sizeof b);
    bool dup = false;
    for (int k = 0; k < n; k++) dup |= !strcmp(list[k].b, b);
    if (!dup) { strlcpy(list[n].b, b, 64); const char *d = strrchr(b, '.'); strlcpy(list[n].n, d ? d + 1 : b, 32); n++; }
    p += L + (e ? 1 : 0);
  }
  String o = "@APPS [";
  for (int k = 0; k < n; k++) {
    if (k) o += ',';
    o += "{\"id\":"; jsonStr(o, list[k].b);
    o += ",\"name\":"; jsonStr(o, list[k].n);
    o += ",\"wake\":"; o += inList(wakeApps, list[k].b) ? 1 : 0;
    o += '}';
  }
  o += ']';
  Serial.println(o);
}

// ---------------------------------------------------------------- USB commands
bool liveOn = false;
uint32_t lastCmdAt = 0;
static const char B64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
void sendLive(float lv) {                          // the picture as the panel shows it (its level applied, before gamma)
  static char out[1030];
  uint8_t px[768];
  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 16; x++) {
      am::Col c = am::img[y][x];
      px[(y * 16 + x) * 3] = (uint8_t)(am::clamp01(c.r * lv) * 255.f);
      px[(y * 16 + x) * 3 + 1] = (uint8_t)(am::clamp01(c.g * lv) * 255.f);
      px[(y * 16 + x) * 3 + 2] = (uint8_t)(am::clamp01(c.b * lv) * 255.f);
    }
  int o = 0;
  for (int i = 0; i < 768; i += 3) {
    uint32_t v = (px[i] << 16) | (px[i + 1] << 8) | px[i + 2];
    out[o++] = B64[(v >> 18) & 63]; out[o++] = B64[(v >> 12) & 63]; out[o++] = B64[(v >> 6) & 63]; out[o++] = B64[v & 63];
  }
  out[o] = 0;
  Serial.print("@F ");
  Serial.println(out);
}
void command(char *line) {
  lastCmdAt = millis();
  while (*line == ' ') line++;
  if (*line != '@') return;
  char *arg = strchr(line, ' ');
  if (arg) { *arg++ = 0; while (*arg == ' ') arg++; } else arg = (char *)"";
  const char *c = line + 1;
  uint32_t now = millis();
  if (!strcmp(c, "PING")) { Serial.println("@PONG"); return; }
  if (!strcmp(c, "GET") || !strcmp(c, "HELLO")) { sendCfg(); sendInfo(); return; }
  if (!strcmp(c, "INFO")) { sendInfo(); return; }
  if (!strcmp(c, "APPS")) { sendApps(); return; }
  if (!strcmp(c, "SET")) {
    uint8_t oldRot = cfg.rot, oldOrient = cfg.orient, oldFlip = cfg.oledFlip, oldContrast = cfg.contrast;
    uint16_t oldMa = cfg.maxMa;
    for (char *tok = strtok(arg, " "); tok; tok = strtok(nullptr, " ")) {
      char *eq = strchr(tok, '=');
      if (!eq) continue;
      *eq = 0;
      bool known = false;
      for (const KeyDef &k : KEYS) if (!strcmp(k.k, tok)) { keyPut(k, atoi(eq + 1)); known = true; }
      if (!known) Serial.printf("@ERR unknown setting %s: this board has ALARM MATRIX " FW_VERSION ", update it\n", tok);
    }
    if (cfg.rot != oldRot || cfg.orient != oldOrient) rebuildMap();
    if (cfg.orient != oldOrient) cornersUntil = now + 15000;
    if (cfg.maxMa != oldMa) FastLED.setMaxPowerInVoltsAndMilliamps(5, cfg.maxMa);
    if (cfg.oledFlip != oldFlip) oled.setDisplayRotation(cfg.oledFlip ? U8G2_R2 : U8G2_R0);
    if (cfg.contrast != oldContrast) oled.setContrast(cfg.contrast);
    if (state == S_NIGHT && cfg.nMin) nightUntil = now + cfg.nMin * 60000u;
    cfgSaveSoon();
    sendCfg();
    return;
  }
  if (!strcmp(c, "TEST")) {                        // ALARM [s] | SUNRISE [s] | CALL
    char *sp = strchr(arg, ' ');
    int sec = sp ? atoi(sp + 1) : 0;
    if (sp) *sp = 0;
    if (!strcmp(arg, "SUNRISE")) { sunriseStart((uint32_t)(sec > 0 ? sec : 30) * 1000u, 0, true); Serial.println("@OK TEST SUNRISE"); }
    else if (!strcmp(arg, "CALL")) { alarmOn(0, "TEST CALL", true); alarmTest = true; testUntil = now + 8000; Serial.println("@OK TEST CALL"); }
    else { alarmOn(0, "TEST", false); alarmTest = true; testUntil = now + (uint32_t)(sec > 0 ? sec : 10) * 1000u; Serial.println("@OK TEST ALARM"); }
    return;
  }
  if (!strcmp(c, "NIGHT")) { nightLight(atoi(arg) != 0 && state != S_ALARM); Serial.println("@OK NIGHT"); sendInfo(); return; }
  if (!strcmp(c, "STOP")) { alarmTest = false; if (state == S_NIGHT) nightLight(false); else alarmOff(true); Serial.println("@OK STOP"); return; }
  if (!strcmp(c, "WAKE")) {                        // bundle 0|1
    char *sp = strrchr(arg, ' ');
    if (sp) { *sp = 0; setWake(arg, atoi(sp + 1) != 0); }
    sendApps();
    return;
  }
  if (!strcmp(c, "LEARN")) {                       // day minute (-1: none)
    int d = -1, m = -1;
    if (sscanf(arg, "%d %d", &d, &m) == 2 && d >= 0 && d < 7 && m >= -1 && m < 1440) { learned[d] = (int16_t)m; learnedDay[d] = 0; cfgSaveSoon(); }
    sendInfo();
    return;
  }
  if (!strcmp(c, "UNLEARN")) {
    for (int d = 0; d < 7; d++) if (!strcmp(arg, "ALL") || atoi(arg) == d) { learned[d] = -1; learnedDay[d] = 0; }
    cfgSaveSoon(); sendInfo();
    return;
  }
  if (!strcmp(c, "NAME")) {
    char nm[25];
    strlcpy(nm, arg, sizeof nm);
    for (char *p = nm; *p; p++) if ((uint8_t)*p < 0x20 || *p == '"') *p = ' ';
    if (nm[0]) { strcpy(btName, nm); cfgSaveNow(); Serial.println("@OK NAME (restarting)"); restartAt = now + 600; }
    return;
  }
  if (!strcmp(c, "LIVE")) { liveOn = atoi(arg) != 0; Serial.println(liveOn ? "@OK LIVE 1" : "@OK LIVE 0"); return; }
  if (!strcmp(c, "CORNERS")) { cornersUntil = now + 15000; Serial.println("@OK CORNERS"); return; }
  if (!strcmp(c, "FORGET")) { ancs::forget(); Serial.println("@OK FORGET: forget ALARM MATRIX on the iPhone too, then pair again"); return; }
  if (!strcmp(c, "DEFAULTS")) {
    uint8_t r = cfg.rot, o = cfg.orient;
    cfg = am::CFG_DEFAULT; cfg.rot = r; cfg.orient = o;
    rebuildMap();
    FastLED.setMaxPowerInVoltsAndMilliamps(5, cfg.maxMa);
    oled.setDisplayRotation(U8G2_R0); oled.setContrast(cfg.contrast);
    cfgSaveNow(); sendCfg();
    return;
  }
  if (!strcmp(c, "RESTART")) { if (saveAt) cfgSaveNow(); Serial.println("@OK RESTART"); restartAt = now + 300; return; }
  Serial.printf("@ERR unknown command %s\n", c);
}
void serialPoll() {
  static char buf[400];
  static int n = 0;
  int budget = 512;
  while (Serial.available() && budget-- > 0) {
    char ch = (char)Serial.read();
    if (ch == '\r') continue;
    if (ch == '\n') { buf[n] = 0; if (n) command(buf); n = 0; continue; }
    if (n < (int)sizeof buf - 1) buf[n++] = ch;
  }
}

// ---------------------------------------------------------------- BOOT
void button(uint32_t now) {
  static bool was = false, held = false;
  static uint32_t downAt = 0, upAt = 0;
  static uint8_t clicks = 0;
  bool down = digitalRead(BTN) == LOW;
  if (down && !was) { downAt = now; held = false; }
  if (down && !held && now - downAt > 2000) {       // hold: a 10-second test
    held = true; clicks = 0;
    alarmOn(0, "TEST", false); alarmTest = true; testUntil = now + 10000;
  }
  if (!down && was && !held && now - downAt > 30 && now - downAt < 700) { clicks++; upAt = now; }
  was = down;
  if (clicks && !down && now - upAt > 330) {
    if (clicks == 1) {
      if (state == S_ALARM || state == S_AFTER || state == S_SUNRISE || state == S_FADE) { alarmTest = false; alarmOff(true); }
      else nightLight(state != S_NIGHT);
    } else { cfg.rot = (cfg.rot + 1) & 3; rebuildMap(); cfgSaveSoon(); rotNoteUntil = now + 1500; }
    clicks = 0;
  }
}

// ---------------------------------------------------------------- the OLED (72 x 40)
void drawOled(uint32_t now) {
  bool lit = state != S_IDLE || cfg.idle != am::IDLE_DARK;
  static bool asleep = false;
  bool sleep = cfg.oled == 0 || (cfg.oled == 2 && !lit && (int32_t)(rotNoteUntil - now) <= 0);
  if (sleep != asleep) { oled.setPowerSave(sleep ? 1 : 0); asleep = sleep; }
  if (sleep) return;
  oled.clearBuffer();
  int link = ancs::link();
  oled.drawBox(0, 0, 72, 7);
  oled.setDrawColor(0);
  oled.setFont(u8g2_font_4x6_tf);
  oled.drawStr(1, 6, "ALARM");
  const char *st = link == 3 ? "READY" : link == 2 ? "ALLOW?" : link == 1 ? "PAIRING" : "NO PHONE";
  oled.drawStr(71 - (int)strlen(st) * 4, 6, st);
  oled.setDrawColor(1);
  char l[40];
  int32_t days, sec;
  bool known = nowIs(days, sec);
  if ((int32_t)(cornersUntil - now) > 0) {
    snprintf(l, sizeof l, "WIRING %d", cfg.orient);
    oled.setFont(u8g2_font_7x13B_tf); oled.drawStr(0, 24, l);
    oled.setFont(u8g2_font_4x6_tf); oled.drawStr(0, 36, "RED = TOP LEFT");
  } else if ((int32_t)(rotNoteUntil - now) > 0) {
    snprintf(l, sizeof l, "TURN %d", cfg.rot * 90);
    oled.setFont(u8g2_font_7x13B_tf); oled.drawStr(0, 26, l);
  } else if (state == S_ALARM) {
    oled.setFont(u8g2_font_7x13B_tf); oled.drawStr(0, 22, alarmCall ? "CALL" : "WAKE UP");
    oled.setFont(u8g2_font_5x8_tf); strlcpy(l, alarmLabel, 15); oled.drawStr(0, 34, l);
  } else if (state == S_SUNRISE) {
    float p = am::clamp01((now - stateAt) / (float)(sunLenMs ? sunLenMs : 1));
    oled.setFont(u8g2_font_7x13B_tf); oled.drawStr(0, 22, "SUNRISE");
    oled.setFont(u8g2_font_5x8_tf); snprintf(l, sizeof l, "%d%%", (int)(p * 100)); oled.drawStr(0, 34, l);
  } else if (state == S_AFTER) {
    oled.setFont(u8g2_font_7x13B_tf); oled.drawStr(0, 22, "MORNING");
    oled.setFont(u8g2_font_4x6_tf); snprintf(l, sizeof l, "LIGHT ON %lu MIN", (unsigned long)((afterUntil - now) / 60000 + 1)); oled.drawStr(0, 34, l);
  } else if (state == S_NIGHT) {
    oled.setFont(u8g2_font_7x13B_tf); oled.drawStr(0, 22, "NIGHT");
    oled.setFont(u8g2_font_4x6_tf);
    if (nightUntil) { snprintf(l, sizeof l, "OFF IN %lu MIN", (unsigned long)((nightUntil - now) / 60000 + 1)); oled.drawStr(0, 34, l); }
    else oled.drawStr(0, 34, "BOOT: OFF");
  } else if (link < 3 && !ancs::bonded()) {
    oled.setFont(u8g2_font_4x6_tf);
    oled.drawStr(0, 15, "PAIR THE iPHONE:");
    oled.drawStr(0, 22, "SETTINGS >");
    oled.drawStr(0, 29, "BLUETOOTH >");
    oled.drawStr(0, 36, btName);
  } else {
    if (known) {
      int hh = sec / 3600, mm = sec / 60 % 60;
      if (!cfg.h24) hh = hh % 12 == 0 ? 12 : hh % 12;
      snprintf(l, sizeof l, "%d:%02d", hh, mm);
      oled.setFont(u8g2_font_logisoso16_tn); oled.drawStr(0, 27, l);
    }
    oled.setFont(u8g2_font_4x6_tf);
    int wd, m;
    if (nextTarget(wd, m)) { snprintf(l, sizeof l, "SUN %s %02d:%02d", am::DAY_NAMES[wd], m / 60, m % 60); oled.drawStr(0, 39, l); }
    else oled.drawStr(0, 39, cfg.sunrise == am::SUN_LEARNED ? "LEARNS YOUR ALARM" : cfg.sunrise ? "NO TIMES SET" : "PHONE ALARM ONLY");
  }
  oled.sendBuffer();
}

void setup() {
  Serial.setTxBufferSize(2048);
  Serial.begin(115200);
  Serial.setTxTimeoutMs(20);
  pinMode(BTN, INPUT_PULLUP);
  pinMode(BLUE_LED, OUTPUT);
  digitalWrite(BLUE_LED, HIGH);
  for (int i = 0; i < 1024; i++) gammaLut[i] = (uint8_t)(powf(i / 1023.f, 2.2f) * 255.f + 0.5f);
  cfgLoad();
  rebuildMap();
  FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, 256);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, cfg.maxMa);
  FastLED.setBrightness(0);
  FastLED.clear(true);
  oled.setBusClock(400000);
  oled.begin();
  oled.setContrast(cfg.contrast);
  oled.setDisplayRotation(cfg.oledFlip ? U8G2_R2 : U8G2_R0);
  inbox::begin();
  ancs::begin(btName);
  Serial.printf("@HELLO ALARM MATRIX %s, Bluetooth \"%s\" %s\n", FW_VERSION, btName, ancs::address());
}

void loop() {
  static uint32_t lastFrame = millis(), oledAt = 0, schedAt = 0, liveFrame = 0;
  uint32_t now = millis();
  serialPoll();
  button(now);
  clockTake();
  eventsTake();
  if (now - schedAt >= 1000) { schedAt = now; schedule(); }
  if (testUntil && (int32_t)(now - testUntil) >= 0) { testUntil = 0; if (alarmTest) alarmOff(false); }
  if (saveAt && (int32_t)(now - saveAt) >= 0) cfgSaveNow();
  if (restartAt && (int32_t)(now - restartAt) >= 0) ESP.restart();
  if (liveOn && now - lastCmdAt > 20000) liveOn = false;
  if (now - lastFrame < FRAME_MS) { vTaskDelay(1); return; }
  float dt = (now - lastFrame) / 1000.f;
  lastFrame = now;
  float t = now / 1000.f, ts = (now - stateAt) / 1000.f;
  uint8_t B = cfg.bright;                          // the panel's brightness for this state (times level)
  // the state's picture and level
  if ((int32_t)(cornersUntil - now) > 0) { am::cornersFrame(); level = 1.f; B = 60; }
  else switch (state) {
    case S_ALARM: {
      bool harder = alarmCall || (cfg.harder && ts > cfg.harder * 60.f);
      level = am::alarmFrame(ts, harder);
      if (!alarmTest && !alarmCall && ts > cfg.maxMin * 60.f) { alarmUid = 0; fadeOut(60000); }   // never stopped: it ends anyway
      if (alarmCall && ts > 60.f) alarmOff(true);
      break;
    }
    case S_AFTER:
      level = am::alarmFrame(1000.f, false) * cfg.stayPct / 100.f;
      if ((int32_t)(now - afterUntil) >= 0) fadeOut(60000);
      break;
    case S_SUNRISE: {
      float p = (now - stateAt) / (float)(sunLenMs ? sunLenMs : 1);
      level = am::sunriseFrame(p, t);
      if (p >= 1.f) {
        if (sunTest) { sunTest = false; alarmOn(0, "TEST", false); alarmTest = true; testUntil = now + 6000; }
        else if (cfg.backup) alarmOn(0, "WAKE UP", false);
        else if ((now - stateAt) > sunLenMs + sunHoldMs) fadeOut(60000);
      }
      break;
    }
    case S_FADE: {                                 // what was on fades out (its own picture and brightness)
      float f = am::clamp01((now - stateAt) / (float)fadeMs);
      if (fadeKind == S_SUNRISE) am::sunriseFrame(1.f, t);
      else if (fadeKind == S_NIGHT) am::nightFrame();
      else am::alarmFrame(1000.f, false);
      level = fadeFrom * (1.f - f) * (1.f - f);
      B = fadeB;
      if (f >= 1.f) { setState(S_IDLE); level = 0.f; }
      break;
    }
    case S_NIGHT:
      am::nightFrame(); level = 1.f; B = cfg.nBright;
      if (nightUntil && (int32_t)(now - nightUntil) >= 0) fadeOut(3000);
      break;
    default: {
      int32_t days, sec;
      bool known = nowIs(days, sec);
      if (cfg.idle == am::IDLE_CLOCK) am::clockFrame(known ? sec / 3600 : -1, known ? sec / 60 % 60 : 0, t);
      else if (cfg.idle == am::IDLE_GLOW) am::glowFrame(t);
      else am::fill(am::col(0, 0, 0));
      level = cfg.idle == am::IDLE_DARK ? 0.f : 1.f;
      B = cfg.idle == am::IDLE_GLOW ? cfg.idleBright * 3 : cfg.idleBright;
    }
  }
  curB = B;
  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 16; x++) {
      am::Col c = am::img[y][x];
      leds[xyMap[y][x]] = CRGB(gammaLut[(int)(am::clamp01(c.r) * 1023.f)], gammaLut[(int)(am::clamp01(c.g) * 1023.f)],
                               gammaLut[(int)(am::clamp01(c.b) * 1023.f)]);
    }
  float lv = am::clamp01(level);
  FastLED.setBrightness((uint8_t)(B * lv + 0.5f));
  FastLED.show();
  bool ring = state == S_ALARM && cfg.led;
  digitalWrite(BLUE_LED, ring && ((now / 250) & 1) ? LOW : HIGH);
  if (liveOn && ++liveFrame % 3 == 0) sendLive(lv * B / 255.f);
  frames++;
  if (now - fpsAt >= 1000) { fps = frames * 1000.f / (now - fpsAt); frames = 0; fpsAt = now; }
  if (now - oledAt >= 200) { oledAt = now; drawOled(now); }
  (void)dt;
}
