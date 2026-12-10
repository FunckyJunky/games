// RLCD-MP3 (MP3.EXE): an MP3 player for the Waveshare ESP32-S3-RLCD-4.2. Songs from the TF card, on the board's speaker.
// Flash it from Chrome at error.blue/rlcd; that page also lists the songs, plays them, sets the volume and the time.
//
// Card:    FAT32 (or exFAT), MP3 files anywhere on it (folders too), sorted by path. Titles from the ID3 tags, else from
//          the file name ("Artist - Title.mp3"). Put the card in before switching on (or RESCAN).
// Views:   DOT MATRIX (an LED dot panel: big clock, seconds, spectrum, the song running past), DOS (block clock,
//          spectrum window, C:\MUSIC> line), CASSETTE (a C-90 to scale, the reels turning, the tape going across),
//          TAPE DECK (smoked door, VU meters, rolling counter, VFD, LED meters, piano keys), TURNTABLE (the record
//          turning at 33 1/3, the label with the title, the tone arm in the groove where the song is).
// Buttons: BOOT click = play / pause, double click = back, hold = next song.
//          KEY click = next view, double click = the view before, hold = volume up in tens (after 100 back to 10).
//          Both held 1 s = PAPER (dark on light) / DOS (light on dark).
// USB:     115200 baud, one command per line: HELLO, LIST, PLAY [n], PAUSE, RESUME, TOGGLE, NEXT, PREV, SEEK <0-100>,
//          VOL <0-100>, VIEW <1-5>, PAPER 0|1, SHUFFLE 0|1, REPEAT ALL|ONE|OFF, H12 0|1, RESCAN, TZ <rule>, TIME <unix>,
//          NOW, INFO.
// Time:    the board's PCF85063 clock chip (as CLOCK.EXE; SET TIME on error.blue/rlcd sets it, and CLOCK.EXE's zone).
//
// Board: ESP32S3 Dev Module, USB CDC On Boot: Enabled, Flash Size: 16MB, PSRAM: OPI,
//        Partition Scheme: 16M Flash (3MB APP/9.9MB FATFS). Library: arduino-libhelix (pschatzmann).
#include <Arduino.h>
#include <Preferences.h>
#include <Wire.h>
#include <sys/time.h>
#include <time.h>
#include "battery.h"
#include "gfx.h"
#include "player.h"
#include "rlcd.h"
#include "views.h"

#define MP3_VERSION "1.0"

static const int PIN_SDA = 13, PIN_SCL = 14, PIN_BAT = 4, PIN_BOOT = 0, PIN_KEY = 18;
static const uint8_t RTC_ADDR = 0x51;
static const char* DEFAULT_TZ = "CET-1CEST,M3.5.0,M10.5.0/3";

static Preferences prefs;
static String tzStr;
static int view = V_DOTS;
static bool paper = false, h12 = false, haveRtc = false, timeValid = false;
static char toast[40] = "";
static uint32_t toastAt = 0;

static void say(const char* s) {
  snprintf(toast, sizeof toast, "%s", s);
  toastAt = millis();
}

// ---------------------------------------------------------------- the clock chip (as CLOCK.EXE)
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
static bool rtcRead(time_t& t) {
  Wire.beginTransmission(RTC_ADDR);
  Wire.write(0x04);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)RTC_ADDR, 7) != 7) return false;
  uint8_t r[7];
  for (int i = 0; i < 7; i++) r[i] = Wire.read();
  if (r[0] & 0x80) return false;
  int sec = bcd2bin(r[0] & 0x7F), min = bcd2bin(r[1] & 0x7F), hour = bcd2bin(r[2] & 0x3F);
  int day = bcd2bin(r[3] & 0x3F), mon = bcd2bin(r[5] & 0x1F), year = 2000 + bcd2bin(r[6]);
  if (mon < 1 || mon > 12 || day < 1 || day > 31 || hour > 23 || min > 59 || sec > 59) return false;
  t = (time_t)(daysFromCivil(year, mon, day) * 86400 + hour * 3600 + min * 60 + sec);
  return true;
}
static void rtcWrite(time_t t) {
  struct tm g;
  gmtime_r(&t, &g);
  Wire.beginTransmission(RTC_ADDR);
  Wire.write(0x04);
  Wire.write(bin2bcd(g.tm_sec));
  Wire.write(bin2bcd(g.tm_min));
  Wire.write(bin2bcd(g.tm_hour));
  Wire.write(bin2bcd(g.tm_mday));
  Wire.write(bin2bcd(g.tm_wday));
  Wire.write(bin2bcd(g.tm_mon + 1));
  Wire.write(bin2bcd(g.tm_year % 100));
  Wire.endTransmission();
}
static void applyTz() {
  setenv("TZ", tzStr.c_str(), 1);
  tzset();
}

// ---------------------------------------------------------------- saving where we are
static char savedPath[256] = "";
static void saveState() {
  player::Now n;
  player::now(n);
  char p[256];
  if (!player::path(n.index, p, sizeof p)) return;
  prefs.putString("path", p);
  prefs.putFloat("pos", n.duration > 0 ? n.elapsed / n.duration : 0);
  prefs.putBool("playing", n.playing);
}

// ---------------------------------------------------------------- USB commands
static void listSongs() {
  char nm[160];
  for (int i = 0; i < player::count(); i++) {
    player::path(i, nm, sizeof nm);
    Serial.printf("SONG %d|%s\n", i + 1, nm);
  }
  Serial.printf("END LIST %d\n", player::count());
}
static void printNow() {
  player::Now n;
  player::now(n);
  Serial.printf("NOW %d|%d|%s|%s|%s|%.1f|%.1f|%d|%d|%d|%d|%s\n", n.index + 1, n.total, n.title, n.artist, n.album, n.elapsed,
                n.duration, n.playing, n.paused, player::vol(), view + 1, viewName(view));
}

static void handleLine(String s) {
  s.trim();
  if (!s.length()) return;
  int sp = s.indexOf(' ');
  String c = sp < 0 ? s : s.substring(0, sp);
  String arg = sp < 0 ? String() : s.substring(sp + 1);
  arg.trim();
  c.toUpperCase();
  char b[48];
  if (c == "HELLO" || c == "VER" || c == "?") {
    Serial.println("RLCD-MP3 " MP3_VERSION);
  } else if (c == "LIST") {
    listSongs();
  } else if (c == "PLAY") {
    if (arg.length()) player::play(arg.toInt() - 1);
    else player::pause(false);
    Serial.println("OK PLAY");
  } else if (c == "PAUSE") {
    player::pause(true);
    saveState();
    Serial.println("OK PAUSE");
  } else if (c == "RESUME") {
    player::pause(false);
    Serial.println("OK RESUME");
  } else if (c == "TOGGLE") {
    player::toggle();
    Serial.println("OK TOGGLE");
  } else if (c == "NEXT") {
    player::next();
    Serial.println("OK NEXT");
  } else if (c == "PREV" || c == "BACK") {
    player::prev();
    Serial.println("OK PREV");
  } else if (c == "SEEK") {
    player::seek(arg.toFloat() / 100.0f);
    Serial.println("OK SEEK");
  } else if (c == "VOL") {
    player::setVol(arg.toInt());
    prefs.putInt("vol", player::vol());
    snprintf(b, sizeof b, "VOLUME %d", player::vol());
    say(b);
    Serial.printf("OK VOL %d\n", player::vol());
  } else if (c == "VIEW" || c == "MODE") {
    int v = arg.toInt();
    if (v < 1 || v > V_COUNT) { Serial.println("ERR VIEW"); return; }
    view = v - 1;
    prefs.putInt("view", view);
    say(viewName(view));
    Serial.printf("OK VIEW %d %s\n", view + 1, viewName(view));
  } else if (c == "PAPER") {
    paper = arg.toInt() != 0;
    prefs.putBool("paper", paper);
    Serial.println("OK PAPER");
  } else if (c == "SHUFFLE") {
    player::setShuffle(arg.toInt() != 0);
    prefs.putBool("shuffle", player::shuffle());
    say(player::shuffle() ? "SHUFFLE ON" : "SHUFFLE OFF");
    Serial.println("OK SHUFFLE");
  } else if (c == "REPEAT") {
    arg.toUpperCase();
    player::Repeat r = arg == "ONE" ? player::REP_ONE : arg == "OFF" ? player::REP_OFF : player::REP_ALL;
    player::setRepeat(r);
    prefs.putInt("repeat", (int)r);
    say(r == player::REP_ONE ? "REPEAT ONE" : r == player::REP_OFF ? "PLAY ONCE" : "REPEAT ALL");
    Serial.println("OK REPEAT");
  } else if (c == "H12") {
    h12 = arg.toInt() != 0;
    prefs.putBool("h12", h12);
    Serial.println("OK H12");
  } else if (c == "RESCAN") {
    player::rescan();
    if (player::count() > 0) player::play(0);
    Serial.printf("OK RESCAN %s\n", player::card());
  } else if (c == "TZ") {
    if (!arg.length() || arg.length() > 60) { Serial.println("ERR TZ"); return; }
    tzStr = arg;
    prefs.putString("tz", tzStr);
    applyTz();
    Serial.println("OK TZ");
  } else if (c == "TIME") {
    double e = arg.toDouble();
    if (e < 1600000000.0) { Serial.println("ERR TIME"); return; }
    struct timeval tv;
    tv.tv_sec = (time_t)e;
    tv.tv_usec = (suseconds_t)((e - (double)tv.tv_sec) * 1e6);
    settimeofday(&tv, nullptr);
    if (haveRtc) rtcWrite(tv.tv_sec);
    timeValid = true;
    Serial.println("OK TIME");
  } else if (c == "NOW") {
    printNow();
  } else if (c == "INFO") {
    player::Now n;
    player::now(n);
    Serial.printf("INFO v=%s view=%d paper=%d vol=%d shuffle=%d repeat=%d card=%s speaker=%s rtc=%d time=%d heap=%u psram=%u\n",
                  MP3_VERSION, view + 1, paper, player::vol(), player::shuffle(), (int)player::repeat(), player::card(),
                  player::speaker(), haveRtc, timeValid, (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getFreePsram());
    Serial.printf("SONG %d/%d %s | %s | %s | %.0f/%.0f s | %d kbps %d Hz %d ch\n", n.index + 1, n.total, n.title, n.artist,
                  n.album, n.elapsed, n.duration, n.kbps, n.rate, n.chans);
    battery::describe(b, sizeof b);
    Serial.printf("BATTERY %s\n", b);
  } else {
    Serial.println("ERR ?");
  }
}

static void pollSerial() {
  static String line;
  while (Serial.available()) {
    char ch = (char)Serial.read();
    if (ch == '\n' || ch == '\r') {
      if (line.length()) handleLine(line);
      line = "";
    } else if (line.length() < 300) {
      line += ch;
    }
  }
}

// ---------------------------------------------------------------- buttons
// returns 1 click, 2 double click, 3 hold (once, at 600 ms), 4 still held (every 400 ms after that)
struct Button {
  int pin;
  bool down = false;
  uint32_t at = 0, upAt = 0, lastRep = 0;
  int clicks = 0;
  bool held = false;
  int poll() {
    bool d = digitalRead(pin) == LOW;
    uint32_t now = millis();
    int ev = 0;
    if (d && !down) { down = true; at = now; held = false; }
    else if (!d && down) {
      down = false;
      if (!held && now - at > 30) { clicks++; upAt = now; }
    }
    if (down && !held && now - at > 600) { held = true; lastRep = now; clicks = 0; ev = 3; }
    else if (down && held && now - lastRep > 400) { lastRep = now; ev = 4; }
    if (!down && clicks && now - upAt > 280) { ev = clicks >= 2 ? 2 : 1; clicks = 0; }
    return ev;
  }
};
static Button bootB{PIN_BOOT}, keyB{PIN_KEY};

static void volStep() {
  int v = player::vol() + 10;
  if (v > 100) v = 10;
  player::setVol(v);
  prefs.putInt("vol", v);
  char b[24];
  snprintf(b, sizeof b, "VOLUME %d", v);
  say(b);
}

static void pollButtons() {
  int eb = bootB.poll(), ek = keyB.poll();
  static uint32_t bothAt = 0;
  bool both = bootB.down && keyB.down;
  if (both) {
    if (!bothAt) bothAt = millis();
    if (millis() - bothAt > 1000 && bothAt != 1) {
      paper = !paper;
      prefs.putBool("paper", paper);
      bothAt = 1;  // once per press
    }
    return;
  }
  if (!bootB.down && !keyB.down) bothAt = 0;
  if (bothAt) return;  // (the release after both: nothing)
  switch (eb) {
    case 1: player::toggle(); say(player::paused() ? "PAUSE" : "PLAY"); saveState(); break;
    case 2: player::prev(); say("BACK"); break;
    case 3: player::next(); say("NEXT"); break;
  }
  switch (ek) {
    case 1: view = (view + 1) % V_COUNT; prefs.putInt("view", view); say(viewName(view)); break;
    case 2: view = (view + V_COUNT - 1) % V_COUNT; prefs.putInt("view", view); say(viewName(view)); break;
    case 3: case 4: volStep(); break;
  }
}

// ---------------------------------------------------------------- start

static void bootScreen(const char* const* lines, int n) {
  gfx::clear(false);
  for (int i = 0; i < n; i++) gfx::text(0, i, lines[i]);
  rlcd::show(paper);
}

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  pinMode(PIN_KEY, INPUT_PULLUP);
  prefs.begin("mp3", false);
  view = prefs.getInt("view", V_DOTS) % V_COUNT;
  paper = prefs.getBool("paper", false);
  h12 = prefs.getBool("h12", false);
  tzStr = prefs.getString("tz", "");
  if (!tzStr.length()) {  // CLOCK.EXE's zone, if it has one
    Preferences cp;
    if (cp.begin("clock", true)) { tzStr = cp.getString("tz", ""); cp.end(); }
  }
  if (!tzStr.length()) tzStr = DEFAULT_TZ;
  applyTz();
  snprintf(savedPath, sizeof savedPath, "%s", prefs.getString("path", "").c_str());

  rlcd::begin(20000000);
  battery::begin(PIN_BAT);
  const char* lines[12];
  int n = 0;
  lines[n++] = "ERROR-BIOS 1.0  (C) error.blue";
  lines[n++] = "";
  lines[n++] = "ESP32-S3 240 MHz ........... OK";
  lines[n++] = "RLCD 400x300 ST7305 ........ OK";
  bootScreen(lines, n);

  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  Wire.beginTransmission(RTC_ADDR);
  haveRtc = Wire.endTransmission() == 0;
  time_t t;
  if (haveRtc && rtcRead(t) && t > 1600000000) {
    struct timeval tv = {t, 0};
    settimeofday(&tv, nullptr);
    timeValid = true;
  }
  lines[n++] = timeValid ? "RTC PCF85063A .............. OK" : "RTC PCF85063A ...... NO TIME YET";
  bootScreen(lines, n);

  player::setShuffle(prefs.getBool("shuffle", false));
  player::setRepeat((player::Repeat)prefs.getInt("repeat", 0));
  bool spk = player::begin(prefs.getInt("vol", 60));
  static char cardLine[48];
  snprintf(cardLine, sizeof cardLine, "TF CARD ...... %s", player::card());
  lines[n++] = spk ? "SPEAKER ES8311 ............. OK" : "SPEAKER ES8311 ......... FAILED";
  lines[n++] = cardLine;
  lines[n++] = "";
  lines[n++] = "C:\\>MP3.EXE";
  bootScreen(lines, n);
  delay(500);

  // where we were: that song at that point, playing or paused as it was
  int idx = savedPath[0] ? player::find(savedPath) : -1;
  if (player::count() > 0) {
    if (idx >= 0) {
      player::play(idx, prefs.getFloat("pos", 0));
      if (!prefs.getBool("playing", true)) player::pause(true);
    } else {
      player::play(0);
    }
  }
  Serial.println("RLCD-MP3 " MP3_VERSION " READY");
}

void loop() {
  static uint32_t lastUs = micros(), lastSave = 0, lastChanges = 0;
  static float t = 0;
  static AudioFrame a;
  pollSerial();
  pollButtons();
  battery::update();

  uint32_t nowUs = micros();
  float dt = (nowUs - lastUs) / 1e6f;
  lastUs = nowUs;
  t += dt;

  player::Now n;
  player::now(n);
  player::sound(a);
  if (n.changes != lastChanges) {
    lastChanges = n.changes;
    printNow();
    saveState();
  }
  if (n.playing && millis() - lastSave > 20000) {
    lastSave = millis();
    saveState();
  }

  Song s;
  s.title = n.title; s.artist = n.artist; s.album = n.album; s.file = n.file;
  s.elapsed = n.elapsed; s.duration = n.duration; s.playing = n.playing; s.paused = n.paused;
  s.index = n.index; s.total = n.total; s.kbps = n.kbps; s.rate = n.rate; s.vol = player::vol();
  s.shuffle = player::shuffle(); s.repeat = (int)player::repeat(); s.changes = n.changes; s.card = player::card();

  Clock c;
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  c.valid = timeValid || tv.tv_sec > 1600000000;
  if (c.valid) {
    struct tm lt;
    localtime_r(&tv.tv_sec, &lt);
    c.hour = lt.tm_hour; c.min = lt.tm_min; c.sec = lt.tm_sec; c.ms = tv.tv_usec / 1000;
    c.year = lt.tm_year + 1900; c.mon = lt.tm_mon + 1; c.mday = lt.tm_mday; c.wday = lt.tm_wday;
  }
  c.h12 = h12;

  viewDraw(view, s, c, a, t, dt);
  toastDraw(toast, (millis() - toastAt) / 1000.0f);
  rlcd::show(paper);

  uint32_t spent = (micros() - nowUs) / 1000;  // about 30 frames a second
  if (spent < 33) delay(33 - spent);
}
