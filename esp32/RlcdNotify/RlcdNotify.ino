// RLCD-NOTIFY (NOTIFY.EXE): your iPhone's notifications on the Waveshare ESP32-S3-RLCD-4.2, over Bluetooth.
// Flash it with Chrome at error.blue/rlcd.
//
// Phone:   Bluetooth LE: a media remote (HID, so the iPhone lists it) + Apple Notification Center Service (ancs.cpp).
//          Pair once: iPhone Settings > Bluetooth > RLCD NOTIFY (under OTHER DEVICES) > Pair, then Allow notifications.
//          Every notification the phone shows comes to the board (app, title, text, time); when you clear one on the
//          phone it goes here too. The board's clock comes from the phone (Current Time Service) and the RTC keeps it.
// Screens: HOME (big clock, the newest notification), INBOX (all of them), one notification in full (and as a pop-up
//          for a few seconds when it comes in, with a chime), an incoming call (answer / decline), pairing.
// Buttons: KEY click = next (HOME -> INBOX, the next one, the next page), KEY hold = back to the clock (on the clock:
//          a test notification),
//          BOOT click = open / back, BOOT hold = clear the notification (on the phone too).
//          Incoming call: BOOT = answer, KEY = decline.
// USB:     115200 baud, one command per line: HELLO, INFO, LIST, TEST [0-11|CALL], CLEAR, DISMISS <n>, FORGET,
//          VOL <0-100>, CHIME <0-3> (off, bell, retro, soft), RING 0|1, QUIET <from hour> <to hour> | QUIET OFF,
//          POPUP <seconds, 0 = off>, PAPER 0|1, H12 0|1, TZ <POSIX rule>, TIME <unix seconds>.
//
// Board: ESP32S3 Dev Module, USB CDC On Boot: Enabled, Flash Size: 16MB, PSRAM: OPI,
//        Partition Scheme: 16M Flash (3MB APP/9.9MB FATFS). Library: NimBLE-Arduino 2.x.
#include <Arduino.h>
#include <Preferences.h>
#include <Wire.h>
#include <sys/time.h>
#include <time.h>
#include "ancs.h"
#include "battery.h"
#include "chime.h"
#include "font.h"
#include "gfx.h"
#include "inbox.h"
#include "rlcd.h"
#include "views.h"

#define NOTIFY_VERSION "1.1"

static const int PIN_BOOT = 0, PIN_KEY = 18, PIN_SDA = 13, PIN_SCL = 14, RTC_ADDR = 0x51;
static const char* DEFAULT_TZ = "CET-1CEST,M3.5.0,M10.5.0/3";
static const uint32_t IDLE_MS = 60000;

static Preferences prefs;
static bool paper = false, h12 = false, ringOn = true, haveRtc = false, timeOk = false;
static int popupSecs = 15, quietFrom = -1, quietTo = -1;
static String tzStr;

// ---------------------------------------------------------------- the clock chip (as CLOCK.EXE: UTC in the chip)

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
static void setClock(time_t utc) {
  struct timeval tv = {utc, 0};
  settimeofday(&tv, nullptr);
  if (haveRtc) rtcWrite(utc);
  timeOk = true;
}

// the phone's clock: its local time and (usually) its offset from UTC
static void phoneTime(const ancs::PhoneTime& p) {
  int64_t local = daysFromCivil(p.year, p.mon, p.day) * 86400 + p.hh * 3600 + p.mm * 60 + p.ss;
  time_t utc;
  if (p.hasOffset) {
    utc = (time_t)(local - p.offsetMin * 60);
    // does our time zone rule agree with the phone right now? If not, use the phone's offset
    struct tm lt, gt;
    localtime_r(&utc, &lt);
    gmtime_r(&utc, &gt);
    int64_t ours = (daysFromCivil(lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday) - daysFromCivil(gt.tm_year + 1900, gt.tm_mon + 1, gt.tm_mday)) * 1440 +
                   (lt.tm_hour - gt.tm_hour) * 60 + (lt.tm_min - gt.tm_min);
    if (ours != p.offsetMin) {
      int a = abs(p.offsetMin);
      char b[24];
      if (a % 60) snprintf(b, sizeof b, "UTC%c%d:%02d", p.offsetMin > 0 ? '-' : '+', a / 60, a % 60);
      else snprintf(b, sizeof b, "UTC%c%d", p.offsetMin > 0 ? '-' : '+', a / 60);
      tzStr = b;
      prefs.putString("tz", tzStr);
      applyTz();
      Serial.printf("TIME: the phone's time zone, %s\n", b);
    }
  } else {
    struct tm tm = {};
    tm.tm_year = p.year - 1900; tm.tm_mon = p.mon - 1; tm.tm_mday = p.day;
    tm.tm_hour = p.hh; tm.tm_min = p.mm; tm.tm_sec = p.ss; tm.tm_isdst = -1;
    utc = mktime(&tm);
  }
  setClock(utc);
  Serial.printf("TIME: from the phone %04d-%02d-%02d %02d:%02d:%02d\n", p.year, p.mon, p.day, p.hh, p.mm, p.ss);
}

static bool quietNow() {
  if (quietFrom < 0 || !timeOk) return false;
  time_t now = time(nullptr);
  struct tm lt;
  localtime_r(&now, &lt);
  int h = lt.tm_hour;
  return quietFrom <= quietTo ? (h >= quietFrom && h < quietTo) : (h >= quietFrom || h < quietTo);
}

static Status makeStatus() {
  Status s;
  s.link = ancs::link();
  s.bonded = ancs::bonded();
  s.phone = ancs::phoneName();
  s.phoneBat = ancs::phoneBattery();
  time_t now = time(nullptr);
  s.timeOk = timeOk && now > 1700000000;
  struct tm lt;
  localtime_r(&now, &lt);
  s.year = lt.tm_year + 1900; s.mon = lt.tm_mon + 1; s.mday = lt.tm_mday; s.wday = lt.tm_wday;
  s.hh = lt.tm_hour; s.mm = lt.tm_min; s.ss = lt.tm_sec;
  s.nowLocal = daysFromCivil(s.year, s.mon, s.mday) * 86400 + s.hh * 3600 + s.mm * 60 + s.ss;
  s.h12 = h12;
  s.fresh = inbox::freshCount();
  s.total = inbox::count();
  s.mute = chime::style() == chime::OFF || chime::volume() == 0 || quietNow();
  s.addr = ancs::address();
  s.adv = s.link != 0 || ancs::advertising();
  return s;
}

// ---------------------------------------------------------------- what is on the screen

enum Scr { HOME, LIST, DETAIL };
static Scr scr = HOME, before = HOME;   // before: where a pop-up goes back to
static int sel = 0, page = 0, pages = 1;
static uint32_t openUid = 0, popUid = 0, popUntil = 0, popLen = 1, lastPress = 0, toastUntil = 0, callUid = 0;
static char toast[48] = "";
static bool dirty = true;

static void say(const char* s) {
  strlcpy(toast, s, sizeof toast);
  toastUntil = millis() + 1600;
  dirty = true;
}
static void endPopup() {
  if (!popUid) return;
  popUid = 0;
  scr = before;
  if (scr == DETAIL && !inbox::has(openUid)) scr = LIST;
  dirty = true;
}
static void openNote(uint32_t uid) {
  if (!uid) return;
  if (scr != DETAIL) before = scr;
  popUid = 0;
  openUid = uid;
  page = 0;
  scr = DETAIL;
  int i = inbox::indexOf(uid);
  if (i >= 0) sel = i;
  inbox::seen(uid);
  dirty = true;
}
static void goHome() {
  popUid = 0;
  scr = HOME;
  dirty = true;
}
static bool isFake(uint32_t uid) { return uid >= 0xF0000000u; }
// the pairing screen instead of the clock: a phone has never paired (and there is nothing to show), it is pairing for
// the first time, or it is paired but does not share its notifications
static bool pairScreen(const Status& s) {
  return s.link == 2 || (!s.bonded && s.link <= 1 && !s.total);
}

// clear a notification: on the phone (its "negative" action, which is Clear for most) and here
static void clearNote(uint32_t uid) {
  Note n;
  if (!inbox::get(uid, n)) return;
  bool phone = !isFake(uid) && (n.flags & NF_NEGATIVE) && ancs::act(uid, false);
  inbox::dropLocal(uid);
  chime::play(chime::CLICK);
  say(phone ? "Cleared on the phone" : "Cleared");
}

static void showNew(uint32_t uid) {
  Note n;
  if (!inbox::get(uid, n)) return;
  Serial.printf("NEW %s | %s | %s\n", n.appName, n.title, n.msg);
  if (n.cat == CAT_CALL) return;  // the call screen takes it
  bool sound = !(n.flags & NF_SILENT) && !quietNow();
  if (sound) chime::play(n.cat == CAT_EMAIL ? chime::MAIL : (n.cat == CAT_SCHEDULE ? chime::CALENDAR : chime::MESSAGE));
  if (popupSecs > 0) {
    if (!popUid) before = scr;
    popUid = uid;  // (what was open stays open underneath: openUid and its page)
    scr = DETAIL;
    popLen = popupSecs * 1000;
    popUntil = millis() + popLen;
    inbox::seen(uid);
  }
  dirty = true;
}

// ---------------------------------------------------------------- buttons

struct Button {
  int pin;
  bool down = false, held = false;
  uint32_t t0 = 0;
};
static Button keyBtn{PIN_KEY}, bootBtn{PIN_BOOT};

static int pollButton(Button& b) {  // 1 = click, 2 = held 0.7 s
  bool d = digitalRead(b.pin) == LOW;
  uint32_t now = millis();
  if (d && !b.down) { b.down = true; b.held = false; b.t0 = now; return 0; }
  if (d && b.down && !b.held && now - b.t0 > 700) { b.held = true; return 2; }
  if (!d && b.down) { b.down = false; if (!b.held && now - b.t0 > 30) return 1; }
  return 0;
}

static void testNote(int cat);

static void pollButtons() {
  int k = pollButton(keyBtn), b = pollButton(bootBtn);
  if (!k && !b) return;
  lastPress = millis();
  dirty = true;
  if (callUid) {  // a call: BOOT answers, KEY declines
    if (b) {
      if (isFake(callUid)) inbox::dropLocal(callUid);
      else ancs::act(callUid, true);
      say("Answering");
    } else {
      if (isFake(callUid)) inbox::dropLocal(callUid);
      else ancs::act(callUid, false);
      say("Declined");
    }
    chime::stopRing();
    return;
  }
  int total = inbox::count();
  Status s = makeStatus();
  if (pairScreen(s) && scr == HOME) {
    if (k == 2) testNote(-1);
    return;
  }
  if (popUid) {  // a pop-up: KEY closes it, BOOT keeps it open, hold BOOT clears it
    uint32_t u = popUid;
    if (k) endPopup();
    else if (b == 1) { popUid = 0; openNote(u); }
    else if (b == 2) { endPopup(); clearNote(u); }
    return;
  }
  if (k == 2) {  // back to the clock; on the clock: a test notification
    if (scr == HOME) testNote(-1);
    goHome();
    return;
  }
  switch (scr) {
    case HOME:
      if (k == 1 && total) { scr = LIST; sel = 0; }
      if (b == 1 && total) openNote(inbox::uidAt(0));
      break;
    case LIST:
      if (k == 1) sel = total ? (sel + 1) % total : 0;
      if (b == 1) openNote(inbox::uidAt(sel));
      if (b == 2) { clearNote(inbox::uidAt(sel)); if (sel >= inbox::count()) sel = inbox::count() - 1; if (sel < 0) sel = 0; if (!inbox::count()) scr = HOME; }
      break;
    case DETAIL:
      if (k == 1) {
        if (page + 1 < pages) page++;
        else {
          int i = inbox::indexOf(openUid) + 1;
          if (i > 0 && i < total) openNote(inbox::uidAt(i));
          else goHome();
        }
      }
      if (b == 1) { scr = LIST; int i = inbox::indexOf(openUid); sel = i < 0 ? 0 : i; if (!total) scr = HOME; }
      if (b == 2) {
        int i = inbox::indexOf(openUid);
        clearNote(openUid);
        sel = i < 0 ? 0 : i;
        if (sel >= inbox::count()) sel = inbox::count() - 1;
        if (sel < 0) sel = 0;
        scr = inbox::count() ? LIST : HOME;
      }
      break;
  }
}

// ---------------------------------------------------------------- USB commands

static const char* const TESTS[][4] = {
  // category: app, title, subtitle, message
  {"Reminders", "Water the plants", "", "Every Wednesday"},
  {"Phone", "Test Caller", "mobile", "Incoming Call"},
  {"Phone", "Missed call", "", "Test Caller \xE2\x80\x94 mobile"},
  {"Phone", "Voicemail", "", "New voicemail from Test Caller (0:42)"},
  {"WhatsApp", "Anna", "", "Are we still on for tonight? \xF0\x9F\x98\x8A"},
  {"Calendar", "Team meeting", "In 15 minutes", "Room 3 / video call"},
  {"Mail", "error.blue", "Your test mail", "This is what an email looks like on NOTIFY.EXE."},
  {"News", "Test headline", "", "Something happened somewhere. Read more on the phone."},
  {"Health", "Stand up", "", "Time to stand and move a little."},
  {"Bank", "Payment received", "", "\xE2\x82\xAC 25,00 from A. de Vries"},
  {"Find My", "Keys left behind", "", "Your keys are no longer with you."},
  {"Music", "New release", "", "An album you might like is out now."},
};

static void testNote(int cat) {
  static int next = 4;
  if (cat < 0) { cat = next; next = next == 4 ? 6 : (next == 6 ? 5 : 4); }
  if (cat >= CAT_COUNT) cat = 4;
  time_t now = time(nullptr);
  struct tm lt;
  localtime_r(&now, &lt);
  char date[20];
  snprintf(date, sizeof date, "%04d%02d%02dT%02d%02d%02d", lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday, lt.tm_hour, lt.tm_min, lt.tm_sec);
  uint8_t flags = NF_NEGATIVE | (cat == CAT_CALL ? NF_POSITIVE : 0);
  inbox::fake(cat, TESTS[cat][0], TESTS[cat][1], TESTS[cat][2], TESTS[cat][3], date, true, flags);
}

static void line(const char* k, const char* v) { Serial.printf("%s %s\n", k, v); }

static void handleLine(String s) {
  s.trim();
  if (!s.length()) return;
  int sp = s.indexOf(' ');
  String c = sp < 0 ? s : s.substring(0, sp);
  String arg = sp < 0 ? String() : s.substring(sp + 1);
  arg.trim();
  c.toUpperCase();
  if (c == "HELLO" || c == "VER" || c == "?") {
    Serial.println("RLCD-NOTIFY " NOTIFY_VERSION);
  } else if (c == "INFO") {
    char b[64];
    battery::describe(b, sizeof b);
    line("BATTERY", b);
    time_t now = time(nullptr);
    struct tm lt;
    localtime_r(&now, &lt);
    char tb[32];
    strftime(tb, sizeof tb, "%Y-%m-%d %H:%M:%S", &lt);
    Serial.printf("BT %s address=%s advertising=%d\n", ancs::status(), ancs::address(), ancs::advertising());
    Serial.printf("INFO v=%s bt=%s bonded=%d phone=%s pbat=%d notes=%d new=%d events=%u vol=%d chime=%d ring=%d quiet=%d-%d "
                  "popup=%d paper=%d h12=%d speaker=%s time=%s timeok=%d rtc=%d tz=%s heap=%u psram=%u\n",
                  NOTIFY_VERSION, ancs::status(), ancs::bonded(), ancs::phoneName(), ancs::phoneBattery(), inbox::count(),
                  inbox::freshCount(), (unsigned)ancs::received(), chime::volume(), chime::style(), ringOn, quietFrom, quietTo,
                  popupSecs, paper, h12, chime::state(), tb, timeOk, haveRtc, tzStr.c_str(), (unsigned)ESP.getFreeHeap(),
                  (unsigned)ESP.getFreePsram());
  } else if (c == "LIST") {
    static Note rows[8];
    int total = inbox::count(), from = 0;
    while (from < total) {
      int n = inbox::list(rows, 8, from);
      if (!n) break;
      for (int i = 0; i < n; i++) {
        const Note& m = rows[i];
        String msg = m.msg;
        msg.replace("\n", " ");
        msg.replace("|", "/");
        String title = m.title;
        title.replace("|", "/");
        Serial.printf("NOTE %d|%d|%d|%s|%s|%s|%s\n", from + i + 1, m.cat, m.fresh, m.appName, title.c_str(), msg.c_str(), m.date);
      }
      from += n;
    }
    Serial.printf("END LIST %d\n", total);
  } else if (c == "TEST") {
    String a = arg;
    a.toUpperCase();
    testNote(a == "CALL" ? CAT_CALL : (a.length() ? a.toInt() : -1));
    Serial.println("OK TEST");
  } else if (c == "CLEAR") {
    inbox::clear();
    goHome();
    Serial.println("OK CLEAR");
  } else if (c == "DISMISS") {
    uint32_t u = inbox::uidAt(arg.toInt() - 1);
    if (!u) { Serial.println("ERR DISMISS"); return; }
    clearNote(u);
    Serial.println("OK DISMISS");
  } else if (c == "FORGET") {
    ancs::forget();
    goHome();
    Serial.println("OK FORGET");
  } else if (c == "VOL") {
    chime::setVolume(arg.toInt());
    prefs.putInt("vol", chime::volume());
    chime::play(chime::TEST);
    Serial.printf("OK VOL %d\n", chime::volume());
  } else if (c == "CHIME") {
    chime::setStyle(arg.toInt());
    prefs.putInt("style", chime::style());
    if (chime::style() != chime::OFF) chime::play(chime::TEST);
    Serial.printf("OK CHIME %d %s\n", chime::style(), chime::styleName(chime::style()));
  } else if (c == "RING") {
    ringOn = arg.toInt() != 0;
    prefs.putBool("ring", ringOn);
    Serial.println("OK RING");
  } else if (c == "QUIET") {
    String a = arg;
    a.toUpperCase();
    if (a == "OFF" || !a.length()) quietFrom = quietTo = -1;
    else {
      int sp2 = a.indexOf(' ');
      int f = a.toInt(), t = sp2 < 0 ? -1 : a.substring(sp2 + 1).toInt();
      if (f < 0 || f > 23 || t < 0 || t > 23 || f == t) { Serial.println("ERR QUIET"); return; }
      quietFrom = f;
      quietTo = t;
    }
    prefs.putInt("qf", quietFrom);
    prefs.putInt("qt", quietTo);
    Serial.printf("OK QUIET %d %d\n", quietFrom, quietTo);
  } else if (c == "POPUP") {
    int v = arg.toInt();
    popupSecs = v < 0 ? 0 : (v > 120 ? 120 : v);
    prefs.putInt("popup", popupSecs);
    Serial.printf("OK POPUP %d\n", popupSecs);
  } else if (c == "PAPER") {
    paper = arg.toInt() != 0;
    prefs.putBool("paper", paper);
    Serial.println("OK PAPER");
  } else if (c == "H12") {
    h12 = arg.toInt() != 0;
    prefs.putBool("h12", h12);
    Serial.println("OK H12");
  } else if (c == "TZ") {
    if (!arg.length() || arg.length() > 60) { Serial.println("ERR TZ"); return; }
    tzStr = arg;
    prefs.putString("tz", tzStr);
    applyTz();
    Serial.println("OK TZ");
  } else if (c == "TIME") {
    double t = arg.toDouble();
    if (t < 1600000000) { Serial.println("ERR TIME"); return; }
    setClock((time_t)t);
    Serial.println("OK TIME");
  } else {
    Serial.println("ERR ?");
  }
  dirty = true;
}

static void pollSerial() {
  static String ln;
  while (Serial.available()) {
    char ch = (char)Serial.read();
    if (ch == '\n') { handleLine(ln); ln = ""; }
    else if (ch != '\r' && ln.length() < 300) ln += ch;
  }
}

// ---------------------------------------------------------------- start

static void bootScreen(const char* const* lines, int n) {
  gfx::clear(false);
  for (int k = 0; k < n; k++) gfx::text(0, k, lines[k]);
  gfx::cursor((int)strlen(lines[n - 1]), n - 1);
  rlcd::show(paper);
  delay(n == 1 ? 150 : 90);
}

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  pinMode(PIN_KEY, INPUT_PULLUP);

  prefs.begin("notify", false);
  paper = prefs.getBool("paper", false);
  h12 = prefs.getBool("h12", false);
  ringOn = prefs.getBool("ring", true);
  popupSecs = prefs.getInt("popup", 15);
  quietFrom = prefs.getInt("qf", -1);
  quietTo = prefs.getInt("qt", -1);
  tzStr = prefs.getString("tz", "");
  if (!tzStr.length()) {  // the time zone another RLCD program was given
    Preferences cp;
    if (cp.begin("clock", true)) { tzStr = cp.getString("tz", ""); cp.end(); }
    if (!tzStr.length() && cp.begin("mp3", true)) { tzStr = cp.getString("tz", ""); cp.end(); }
    if (!tzStr.length()) tzStr = DEFAULT_TZ;
  }
  applyTz();

  rlcd::begin(20000000);
  battery::begin(4);
  const char* lines[10];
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
    timeOk = true;
  }
  lines[n++] = timeOk ? "RTC PCF85063A .............. OK" : "RTC PCF85063A ...... NO TIME YET";
  bootScreen(lines, n);

  inbox::begin();
  chime::setVolume(prefs.getInt("vol", 60));
  chime::setStyle(prefs.getInt("style", chime::BELL));
  bool spk = chime::begin();
  lines[n++] = spk ? "SPEAKER ES8311 ............. OK" : "SPEAKER ES8311 ............. --";
  bootScreen(lines, n);

  ancs::begin("RLCD NOTIFY");
  lines[n++] = "BLUETOOTH LE \"RLCD NOTIFY\" . OK";
  lines[n++] = "";
  lines[n++] = "C:\\>NOTIFY.EXE";
  bootScreen(lines, n);
  delay(400);
  Serial.println("RLCD-NOTIFY " NOTIFY_VERSION " READY");
}

// ---------------------------------------------------------------- run

static Note rows[5];

void loop() {
  static uint32_t lastDraw = 0;
  static float t = 0;
  static uint32_t lastUs = micros();
  uint32_t nowUs = micros();
  t += (nowUs - lastUs) / 1e6f;
  lastUs = nowUs;

  pollSerial();
  pollButtons();
  battery::update();
  static int batSent = -1;
  if (battery::percent() != batSent) { batSent = battery::percent(); ancs::setBattery(batSent); }
  ancs::PhoneTime pt;
  if (ancs::takeTime(pt)) { phoneTime(pt); dirty = true; }

  inbox::Event e;
  while (inbox::takeEvent(e)) {
    if (e.type == 1) showNew(e.uid);
    else {
      if (e.uid == popUid) endPopup();
      if (scr == DETAIL && !popUid && e.uid == openUid) { scr = inbox::count() ? LIST : HOME; dirty = true; }
    }
  }
  // a call ringing?
  uint32_t ring = inbox::ringing();
  if (ring != callUid) {
    callUid = ring;
    if (ring) {
      Note n;
      if (inbox::get(ring, n)) Serial.printf("CALL %s\n", n.title);
      if (ringOn && !quietNow()) chime::play(chime::RING);
    } else chime::stopRing();
    dirty = true;
  }
  if (popUid && (int32_t)(millis() - popUntil) > 0) endPopup();
  if ((scr == LIST || (scr == DETAIL && !popUid)) && millis() - lastPress > IDLE_MS) goHome();

  Status s = makeStatus();
  int total = s.total;
  if (sel >= total) sel = total ? total - 1 : 0;
  bool pairing = !callUid && pairScreen(s);
  bool anim = callUid || popUid || pairing || (int32_t)(toastUntil - millis()) > 0;
  // redraw when something changed, every second for the clock, or often for moving screens
  static uint32_t key = 0;
  uint32_t k2 = inbox::stamp() * 31 + scr * 7 + sel * 131 + page * 17 + s.ss + s.link * 1000 + (s.phoneBat + 1) * 7919 +
                battery::stamp() * 13 + (callUid ? 1 : 0) + (popUid ? 2 : 0);
  if (k2 != key) { key = k2; dirty = true; }
  if (!(dirty || (anim && millis() - lastDraw >= 60))) { delay(10); return; }
  dirty = false;
  lastDraw = millis();

  Note n;
  if (callUid && inbox::get(callUid, n)) viewCall(s, n, t);
  else if (pairing && scr == HOME) viewPair(s, t);
  else if (scr == DETAIL && inbox::get(popUid ? popUid : openUid, n)) {
    float left = popUid ? (float)(int32_t)(popUntil - millis()) / popLen : -1.0f;
    if (popUid && left < 0) left = 0;
    int pg = viewDetail(s, n, popUid ? 0 : page, left, inbox::indexOf(n.uid), total, t);
    if (!popUid) {
      pages = pg;
      if (page >= pages) page = pages - 1;
    }
  } else if (scr == LIST && total) {
    int first = sel - 2;
    if (first > total - 5) first = total - 5;
    if (first < 0) first = 0;
    int cnt = inbox::list(rows, 5, first);
    viewList(s, rows, cnt, first, sel, total, t);
  } else {
    if (scr != HOME) scr = HOME;
    bool have = total && inbox::list(rows, 1, 0) == 1;
    viewHome(s, have ? &rows[0] : nullptr, t);
  }
  if ((int32_t)(toastUntil - millis()) > 0) viewToast(toast);
  rlcd::show(paper);
}
