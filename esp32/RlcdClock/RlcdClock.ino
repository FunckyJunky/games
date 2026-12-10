// RLCD-CLOCK (CLOCK.EXE): an ERROR-DOS clock for the Waveshare ESP32-S3-RLCD-4.2.
// Flash it from Chrome at error.blue/rlcd. That page also sets the time from your computer over USB.
//
// Time:    the board's PCF85063A clock chip keeps it. Set it from error.blue/rlcd (SET TIME), or give the
//          clock your WiFi there and it fetches the time from the internet every 6 hours (WiFi is off in between).
// Buttons: KEY click = 12/24 hour, KEY hold = PAPER (dark text on light) / DOS (light text on dark),
//          BOOT click = SYSTEM INFO, BOOT hold = fetch the time now (with WiFi).
// USB:     115200 baud, one command per line (see handleLine): HELLO, TIME, TZ, WIFI, SYNC, MODE, PAPER, INFO.
//
// Board: ESP32S3 Dev Module, USB CDC On Boot: Enabled, Flash Size: 16MB, PSRAM: OPI,
//        Partition Scheme: 16M Flash (3MB APP/9.9MB FATFS).
#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <Preferences.h>
#include <esp_sntp.h>
#include <sys/time.h>
#include <time.h>
#include "gfx.h"
#include "rlcd.h"
#include "screen.h"
#include "battery.h"

#define CLOCK_VERSION "1.1"

static const int PIN_SDA = 13, PIN_SCL = 14, PIN_BAT = 4, PIN_BOOT = 0, PIN_KEY = 18;
static const uint8_t RTC_ADDR = 0x51, SHT_ADDR = 0x70;
static const char* DEFAULT_TZ = "CET-1CEST,M3.5.0,M10.5.0/3";
static const uint32_t SYNC_EVERY_MS = 6UL * 3600UL * 1000UL, SYNC_GIVE_UP_MS = 45000;

static Preferences prefs;
static String tzStr, ssid, pass;
static bool h12 = false, paper = false;
static bool haveRtc = false, haveSht = false, shtOk = false;
static bool timeValid = false, infoOpen = false, dirty = true;
static char timeSrc[32] = "NOT SET";
static char prompt[64] = "";
static float tempC = 0, hum = 0, batV = 0;

static void setPrompt(const char* s) {
  snprintf(prompt, sizeof prompt, "%s", s);
  dirty = true;
}

// ---------------------------------------------------------------- clock chip (PCF85063A, keeps UTC)

static int64_t daysFromCivil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return (int64_t)era * 146097 + (int64_t)doe - 719468;
}

static uint8_t bcd2bin(uint8_t v) { return (v >> 4) * 10 + (v & 15); }
static uint8_t bin2bcd(int v) { return (uint8_t)(((v / 10) << 4) | (v % 10)); }

static bool i2cProbe(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

static bool rtcRead(time_t& t) {
  Wire.beginTransmission(RTC_ADDR);
  Wire.write(0x04);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)RTC_ADDR, 7) != 7) return false;
  uint8_t r[7];
  for (int i = 0; i < 7; i++) r[i] = Wire.read();
  if (r[0] & 0x80) return false;  // the oscillator stopped (no power): the time is gone
  int sec = bcd2bin(r[0] & 0x7F), min = bcd2bin(r[1] & 0x7F), hour = bcd2bin(r[2] & 0x3F);
  int day = bcd2bin(r[3] & 0x3F), mon = bcd2bin(r[5] & 0x1F), year = 2000 + bcd2bin(r[6]);
  if (mon < 1 || mon > 12 || day < 1 || day > 31 || hour > 23 || min > 59 || sec > 59) return false;
  t = (time_t)(daysFromCivil(year, mon, day) * 86400 + hour * 3600 + min * 60 + sec);
  return true;
}

static void rtcWrite(time_t t) {
  if (!haveRtc) return;
  struct tm g;
  gmtime_r(&t, &g);
  Wire.beginTransmission(RTC_ADDR);
  Wire.write(0x04);
  Wire.write(bin2bcd(g.tm_sec));  // also clears the oscillator-stopped flag
  Wire.write(bin2bcd(g.tm_min));
  Wire.write(bin2bcd(g.tm_hour));
  Wire.write(bin2bcd(g.tm_mday));
  Wire.write(bin2bcd(g.tm_wday));
  Wire.write(bin2bcd(g.tm_mon + 1));
  Wire.write(bin2bcd(g.tm_year % 100));
  Wire.endTransmission();
}

static void markSynced(const char* how) {
  time_t now = time(nullptr);
  struct tm lt;
  localtime_r(&now, &lt);
  char hm[8];
  strftime(hm, sizeof hm, "%H:%M", &lt);
  snprintf(timeSrc, sizeof timeSrc, "%s %s", how, hm);
  timeValid = true;
  dirty = true;
}

static void applyTz() {
  setenv("TZ", tzStr.c_str(), 1);
  tzset();
}

// ---------------------------------------------------------------- room sensor (SHTC3) and battery

static bool shtCmd(uint16_t c) {
  Wire.beginTransmission(SHT_ADDR);
  Wire.write(c >> 8);
  Wire.write(c & 0xFF);
  return Wire.endTransmission() == 0;
}

static uint8_t crc8(const uint8_t* d, int n) {
  uint8_t c = 0xFF;
  for (int i = 0; i < n; i++) {
    c ^= d[i];
    for (int b = 0; b < 8; b++) c = (c & 0x80) ? (uint8_t)((c << 1) ^ 0x31) : (uint8_t)(c << 1);
  }
  return c;
}

static bool shtRead() {
  if (!shtCmd(0x3517)) return false;  // wake up
  delayMicroseconds(300);
  if (!shtCmd(0x7866)) return false;  // measure, temperature first, no clock stretching
  delay(14);
  if (Wire.requestFrom((int)SHT_ADDR, 6) != 6) return false;
  uint8_t b[6];
  for (int i = 0; i < 6; i++) b[i] = Wire.read();
  shtCmd(0xB098);  // sleep
  if (crc8(b, 2) != b[2] || crc8(b + 3, 2) != b[5]) return false;
  tempC = -45.0f + 175.0f * ((b[0] << 8) | b[1]) / 65536.0f;
  hum = 100.0f * ((b[3] << 8) | b[4]) / 65536.0f;
  return true;
}

static void readSensors() {
  if (haveSht) shtOk = shtRead();
  batV = battery::volts();
  dirty = true;
}

// ---------------------------------------------------------------- WiFi time (optional)

static volatile bool ntpGot = false;
static bool syncing = false;
static uint32_t syncStart = 0, lastSyncTry = 0;

static void onNtp(struct timeval*) { ntpGot = true; }

static void stopWifi() {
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
  setPrompt("TIME /SYNC NTP ...");
}

static void pollSync() {
  if (syncing) {
    if (ntpGot) {
      rtcWrite(time(nullptr));
      markSynced("NTP");
      setPrompt("TIME /SYNC NTP   OK");
      Serial.println("OK NTP");
      stopWifi();
    } else if (millis() - syncStart > SYNC_GIVE_UP_MS) {
      setPrompt(WiFi.status() == WL_CONNECTED ? "TIME /SYNC NTP   NO ANSWER" : "TIME /SYNC NTP   NO WIFI");
      stopWifi();
    }
  } else if (ssid.length() && millis() - lastSyncTry > SYNC_EVERY_MS) {
    startSync();
  }
}

// ---------------------------------------------------------------- USB commands

static void handleLine(String s) {
  while (s.length() && (s[0] == ' ' || s[0] == '\t')) s.remove(0, 1);
  if (!s.length()) return;
  int sp = s.indexOf(' ');
  String c = sp < 0 ? s : s.substring(0, sp);
  String arg = sp < 0 ? String() : s.substring(sp + 1);
  c.toUpperCase();

  if (c == "HELLO" || c == "VER" || c == "?") {
    Serial.println("RLCD-CLOCK " CLOCK_VERSION);
  } else if (c == "TIME") {  // TIME <unix seconds, UTC, may have decimals>
    double e = arg.toDouble();
    if (e < 1600000000.0) { Serial.println("ERR TIME"); return; }
    struct timeval tv;
    tv.tv_sec = (time_t)e;
    tv.tv_usec = (suseconds_t)((e - (double)tv.tv_sec) * 1e6);
    settimeofday(&tv, nullptr);
    rtcWrite(tv.tv_sec);
    markSynced("PC");
    setPrompt("TIME /SYNC PC   OK");
    Serial.println("OK TIME");
  } else if (c == "TZ") {  // TZ <POSIX zone>, e.g. CET-1CEST,M3.5.0,M10.5.0/3
    arg.trim();
    if (!arg.length() || arg.length() > 60) { Serial.println("ERR TZ"); return; }
    tzStr = arg;
    prefs.putString("tz", tzStr);
    applyTz();
    Serial.println("OK TZ");
  } else if (c == "WIFI") {  // WIFI <name><TAB><password>  /  WIFI OFF
    if (!arg.length() || arg.equalsIgnoreCase("OFF")) {
      ssid = pass = "";
      prefs.putString("ssid", "");
      prefs.putString("pass", "");
      if (syncing) stopWifi();
      setPrompt("WIFI OFF");
      Serial.println("OK WIFI OFF");
    } else {
      int t = arg.indexOf('\t');
      ssid = t < 0 ? arg : arg.substring(0, t);
      pass = t < 0 ? String() : arg.substring(t + 1);
      prefs.putString("ssid", ssid);
      prefs.putString("pass", pass);
      Serial.println("OK WIFI");
      startSync();
    }
  } else if (c == "SYNC") {
    if (ssid.length()) { startSync(); Serial.println("OK SYNC"); }
    else Serial.println("ERR NO WIFI");
  } else if (c == "MODE") {
    h12 = arg.toInt() == 12;
    prefs.putBool("h12", h12);
    setPrompt(h12 ? "MODE 12H" : "MODE 24H");
    Serial.println("OK MODE");
  } else if (c == "PAPER") {
    paper = arg.toInt() != 0;
    prefs.putBool("paper", paper);
    setPrompt(paper ? "COLOR PAPER" : "COLOR DOS");
    Serial.println("OK PAPER");
  } else if (c == "INFO") {
    Serial.printf("INFO v=%s valid=%d utc=%ld src=%s tz=%s wifi=%s h12=%d paper=%d rtc=%d sht=%d temp=%.1f hum=%.0f bat=%.2f\n",
                  CLOCK_VERSION, timeValid, (long)time(nullptr), timeSrc, tzStr.c_str(),
                  ssid.length() ? ssid.c_str() : "-", h12, paper, haveRtc, haveSht, tempC, hum, battery::volts());
    char b[64];
    battery::describe(b, sizeof b);
    Serial.printf("BATTERY %s\n", b);
  } else {
    Serial.println("ERR ?");
  }
  dirty = true;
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

// ---------------------------------------------------------------- buttons

struct Button {
  int pin;
  bool down = false, held = false;
  uint32_t t0 = 0;
};
static Button keyBtn{PIN_KEY}, bootBtn{PIN_BOOT};

// 1 = click, 2 = held for 0.7 s (once)
static int pollButton(Button& b) {
  bool d = digitalRead(b.pin) == LOW;
  uint32_t now = millis();
  if (d && !b.down) { b.down = true; b.held = false; b.t0 = now; return 0; }
  if (d && b.down && !b.held && now - b.t0 > 700) { b.held = true; return 2; }
  if (!d && b.down) {
    b.down = false;
    if (!b.held && now - b.t0 > 30) return 1;
  }
  return 0;
}

static void pollButtons() {
  switch (pollButton(keyBtn)) {
    case 1:
      h12 = !h12;
      prefs.putBool("h12", h12);
      setPrompt(h12 ? "MODE 12H" : "MODE 24H");
      break;
    case 2:
      paper = !paper;
      prefs.putBool("paper", paper);
      setPrompt(paper ? "COLOR PAPER" : "COLOR DOS");
      break;
  }
  switch (pollButton(bootBtn)) {
    case 1:
      infoOpen = !infoOpen;
      dirty = true;
      break;
    case 2:
      if (ssid.length()) startSync();
      else setPrompt("NO WIFI. SET IT ON error.blue/rlcd");
      break;
  }
}

// ---------------------------------------------------------------- screen

static void render(const struct timeval& tv) {
  ClockView v;
  struct tm lt;
  time_t t = tv.tv_sec;
  localtime_r(&t, &lt);
  char zone[12] = "";
  strftime(zone, sizeof zone, "%Z", &lt);
  v.valid = timeValid && t > 1600000000;
  v.year = lt.tm_year + 1900; v.mon = lt.tm_mon + 1; v.mday = lt.tm_mday;
  v.wday = lt.tm_wday; v.yday = lt.tm_yday;
  v.hour = lt.tm_hour; v.min = lt.tm_min; v.sec = lt.tm_sec;
  v.zone = zone;
  v.h12 = h12;
  v.blinkOn = tv.tv_usec < 500000;
  v.haveSensor = shtOk; v.tempC = tempC; v.hum = hum;
  v.batV = batV;
  v.prompt = prompt;
  v.version = CLOCK_VERSION;
  v.info = infoOpen;
  v.timeSrc = timeSrc;
  v.tz = tzStr.c_str();
  String w = ssid.length() ? ssid + (syncing ? " ..." : "") : String("OFF");
  v.wifi = w.c_str();
  v.uptimeS = millis() / 1000;
  drawClock(v);
  rlcd::show(paper);
}

static void bootScreen() {
  char l[6][40];
  snprintf(l[0], 40, "ESP32-S3 %d MHz ........... OK", (int)getCpuFrequencyMhz());
  if (psramFound()) snprintf(l[1], 40, "PSRAM %uK ................ OK", (unsigned)(ESP.getPsramSize() / 1024));
  else snprintf(l[1], 40, "PSRAM ................... NONE");
  snprintf(l[2], 40, "RLCD 400x300 ST7305 ........ OK");
  snprintf(l[3], 40, "RTC PCF85063A ............ %s", haveRtc ? "  OK" : "NONE");
  snprintf(l[4], 40, "SENSOR SHTC3 ............. %s", haveSht ? "  OK" : "NONE");
  snprintf(l[5], 40, "TIME %s", timeValid ? "FROM CLOCK CHIP" : "NOT SET");
  const char* lines[] = {"ERROR-BIOS 1.0  (C) error.blue", "", l[0], l[1], l[2], l[3], l[4], l[5], "", "C:\\>CLOCK.EXE"};
  const int n = sizeof lines / sizeof lines[0];
  for (int i = 1; i <= n; i++) {
    drawBoot(lines, i, true);
    rlcd::show(paper);
    delay(i == n ? 500 : 90);
  }
}

// ----------------------------------------------------------------

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);  // don't wait when nothing reads the USB port
  pinMode(PIN_BOOT, INPUT_PULLUP);
  pinMode(PIN_KEY, INPUT_PULLUP);

  prefs.begin("clock", false);
  tzStr = prefs.getString("tz", DEFAULT_TZ);
  ssid = prefs.getString("ssid", "");
  pass = prefs.getString("pass", "");
  h12 = prefs.getBool("h12", false);
  paper = prefs.getBool("paper", false);
  applyTz();

  rlcd::begin();

  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  haveRtc = i2cProbe(RTC_ADDR);
  haveSht = i2cProbe(SHT_ADDR);
  time_t t;
  if (haveRtc && rtcRead(t) && t > 1600000000) {
    struct timeval tv = {t, 0};
    settimeofday(&tv, nullptr);
    timeValid = true;
    snprintf(timeSrc, sizeof timeSrc, "CLOCK CHIP");
  }
  battery::begin(PIN_BAT);
  readSensors();

  bootScreen();

  if (ssid.length()) startSync();
  else if (!timeValid) setPrompt("TIME NOT SET. GO TO error.blue/rlcd");
  Serial.println("RLCD-CLOCK " CLOCK_VERSION " READY");
}

void loop() {
  static int64_t lastHalf = -1;
  static uint32_t lastSensors = 0;

  pollSerial();
  pollButtons();
  pollSync();

  if (millis() - lastSensors > 10000) {
    lastSensors = millis();
    readSensors();
  }
  static uint32_t batStamp = 0;
  battery::update();
  if (battery::stamp() != batStamp) {
    batStamp = battery::stamp();
    dirty = true;
  }

  struct timeval tv;
  gettimeofday(&tv, nullptr);
  int64_t half = (int64_t)tv.tv_sec * 2 + (tv.tv_usec >= 500000 ? 1 : 0);
  if (half != lastHalf || dirty) {
    lastHalf = half;
    dirty = false;
    render(tv);
  }
  delay(10);
}
