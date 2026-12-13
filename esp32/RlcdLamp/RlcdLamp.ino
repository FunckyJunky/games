// RLCD-LAMP (LAMP.EXE): a remote control for the RGB lamp, for the Waveshare ESP32-S3-RLCD-4.2 with an IR LED on its
// back header. The 24 keys of the lamp's own remote (the codes IR-LAMP learned from it, as error.blue/lamp) on the
// screen, laid out as on the real one; the lamp beside them as it should look now (colour, brightness, effect).
// Flash it from Chrome at error.blue/rlcd; that page also has the remote, the scenes and how to wire the IR LED.
//
// Wiring: an IR transmitter module: S = GPIO17 = pin 13 of the back header, + = 3.3 V = pin 1, - = GND = pin 3. A bare
// IR LED: pin 13 -> 100 ohm -> long leg, short leg -> pin 3 (a transistor reaches further: README.md). GPIO1 / 2 / 3
// = pins 7 / 9 / 11 can be chosen in SETTINGS. At start (and with IRTEST) it checks its own signal on the pin.
// Buttons: LEFT and RIGHT are BOOT and KEY (KEY and BOOT upside down; SWAP turns it round).
//          click LEFT / RIGHT = the key before / after, double LEFT = a row down, hold RIGHT = SEND that key (hold on
//          to keep dimming), double RIGHT = lamp ON / OFF, hold LEFT = MENU (SCENES, SYNC, SETTINGS, INFO).
//          MENU: LEFT / RIGHT = move, hold RIGHT = choose, hold LEFT = back.
// Scenes:  RAINBOW (a colour every 3 s), CANDLE (warm colours, flickering), PARTY (a colour every 0.7 s),
//          SLEEP (dims down over 10 minutes, then off). Any key sent by hand stops a scene.
// USB:     115200 baud, one command per line: HELLO, KEYS, SEND <key id | 1-24> [copies], CODE <hex> [copies], STATE,
//          SCENE RAINBOW|CANDLE|PARTY|SLEEP [minutes]|STOP, SYNC, PIN 17|1|2|3, COPIES 1-3, PAPER 0|1, ROT 0|1, SWAP 0|1,
//          H12 0|1, TZ <rule>, TIME <unix>, IRTEST (sends a frame the lamp ignores and measures the pin), INFO.
//
// Board: ESP32S3 Dev Module, USB CDC On Boot: Enabled, Flash Size: 16MB, PSRAM: OPI,
//        Partition Scheme: 16M Flash (3MB APP/9.9MB FATFS).
#include <Arduino.h>
#include <Preferences.h>
#include <Wire.h>
#include <sys/time.h>
#include <time.h>
#include "battery.h"
#include "gfx.h"
#include "irtx.h"
#include "lamp.h"
#include "menu.h"
#include "rlcd.h"

#define LAMP_VERSION "1.1"

static const int PIN_SDA = 13, PIN_SCL = 14, PIN_BAT = 4, PIN_BOOT = 0, PIN_KEY = 18;
static const uint8_t RTC_ADDR = 0x51;
static const char* DEFAULT_TZ = "CET-1CEST,M3.5.0,M10.5.0/3";
static const int PINS[4] = {17, 1, 2, 3}, HEADER[4] = {13, 7, 9, 11};

static Preferences prefs;
static String tzStr;
static bool paper = false, h12 = false, haveRtc = false, timeValid = false, rot = false, swapBtn = false;
static int irPin = 17, copies = 1;
static bool irOk = false;
static lamp::State st;
static lamp::View view;
static float tNow = 0;
static char toast[40] = "";
static uint32_t toastAt = 0;
static uint32_t stateDirtyAt = 0;
static bool leftIsBoot() { return rot == swapBtn; }
static int headerOf(int gpio) {
  for (int k = 0; k < 4; k++) if (PINS[k] == gpio) return HEADER[k];
  return 0;
}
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

// ---------------------------------------------------------------- sending
static void saveStateSoon() { stateDirtyAt = millis() | 1; }
static void sendKey(int k, int n = 0) {
  if (k < 0 || k >= lamp::NKEYS) return;
  if (n <= 0) n = lamp::KEYS[k].kind == lamp::K_DIM ? 1 : copies;  // (a dim key: each frame is a step)
  irtx::send(lamp::KEYS[k].code, n);
  lamp::apply(st, k);
  view.sentKey = k;
  view.sentAt = tNow;
  view.sentCopies = n;
  view.sentCount++;
  saveStateSoon();
}

// ---------------------------------------------------------------- scenes
enum Scene { SC_NONE, SC_RAINBOW, SC_CANDLE, SC_PARTY, SC_SLEEP };
static const char* const SCENE_NAME[] = {"", "RAINBOW", "CANDLE", "PARTY", "SLEEP"};
static Scene scene = SC_NONE;
static uint32_t sceneNext = 0, sceneStart = 0, sceneLen = 0;
static int sceneStep = 0;
static const char* const RAINBOW[] = {"r", "r1", "r2", "r3", "r4", "g", "g1", "g2", "g3", "g4", "b", "b1", "b2", "b3", "b4", "w"};
static const char* const WARM[] = {"r1", "r2", "r3", "r1"};

static void sceneStop(bool quiet = false) {
  if (scene != SC_NONE && !quiet) say("SCENE STOPPED");
  scene = SC_NONE;
}
static void sceneStart_(Scene s, int minutes = 10) {
  scene = s;
  sceneStep = 0;
  sceneStart = millis();
  sceneNext = millis();
  sceneLen = s == SC_SLEEP ? (uint32_t)minutes * 60000UL : 0;
  if (!st.on) sendKey(lamp::find("on"));
  char b[32];
  snprintf(b, sizeof b, "SCENE %s", SCENE_NAME[s]);
  say(b);
}
static void sceneTick() {
  if (scene == SC_NONE || (int32_t)(millis() - sceneNext) < 0 || irtx::busy()) return;
  switch (scene) {
    case SC_RAINBOW:
      sendKey(lamp::find(RAINBOW[sceneStep++ % 16]));
      sceneNext = millis() + 3000;
      break;
    case SC_PARTY:
      sendKey(4 + (int)(esp_random() % 20) / 4 * 4 + (int)(esp_random() % 3));  // a colour key (not the effects)
      sceneNext = millis() + 700;
      break;
    case SC_CANDLE: {
      uint32_t r = esp_random() % 100;
      if (r < 25 && st.level > 4) sendKey(lamp::find("down"));
      else if (r < 50 && st.level < lamp::LEVELS - 1) sendKey(lamp::find("up"));
      else sendKey(lamp::find(WARM[esp_random() % 4]));
      sceneNext = millis() + 500 + esp_random() % 900;
      break;
    }
    case SC_SLEEP: {
      uint32_t el = millis() - sceneStart;
      if (el >= sceneLen) { sendKey(lamp::find("off")); scene = SC_NONE; say("GOOD NIGHT"); break; }
      // a step dimmer every so often, so that it is at its dimmest near the end
      int want = lamp::LEVELS - 1 - (int)((float)el / sceneLen * lamp::LEVELS);
      if (want < 0) want = 0;
      if (st.level > want) sendKey(lamp::find("down"));
      sceneNext = millis() + 2000;
      break;
    }
    default: break;
  }
}
// SYNC: on, all the way down (then the brightness is known), back up, and the colour again
static void syncLamp() {
  sceneStop(true);
  int on = lamp::find("on"), down = lamp::find("down"), up = lamp::find("up");
  int col = st.mode >= 0 ? st.mode : st.key;
  sendKey(on);
  for (int i = 0; i < lamp::LEVELS; i++) irtx::send(lamp::KEYS[down].code, 1);  // (one press each)
  st.level = 0;
  for (int i = 0; i < lamp::LEVELS - 1; i++) irtx::send(lamp::KEYS[up].code, 1);
  st.level = lamp::LEVELS - 1;
  sendKey(col);
  st.known = true;
  say("SYNCED: ON, FULL, COLOUR");
}

// ---------------------------------------------------------------- USB commands
static void printState(Print& o) {
  o.printf("STATE on=%d key=%s level=%d mode=%s known=%d scene=%s\n", st.on, lamp::KEYS[st.key].id, st.level,
           st.mode >= 0 ? lamp::KEYS[st.mode].id : "color", st.known, scene ? SCENE_NAME[scene] : "-");
}
static int keyArg(const String& a) {
  int k = lamp::find(a.c_str());
  if (k < 0) { int n = a.toInt(); if (n >= 1 && n <= lamp::NKEYS) k = n - 1; }
  return k;
}
static void printCheck(Print& o) {
  const irtx::Check& c = irtx::lastCheck();
  o.printf("IRTEST ok=%d khz=%.1f duty=%d mark=%u gap=%u why=%s\n", c.ok, c.khz, c.duty, c.markEdges, c.gapEdges, c.why);
}
static void runCheck() {
  irtx::Check c;
  irtx::check(c);
  char b[48];
  if (c.ok) snprintf(b, sizeof b, "IR OK: %.1f KHZ", c.khz);
  else snprintf(b, sizeof b, "IR CHECK: %s", c.why);
  say(b);
}
static void handleLine(String s, Print& o = Serial) {
  s.trim();
  if (!s.length()) return;
  int sp = s.indexOf(' ');
  String c = sp < 0 ? s : s.substring(0, sp);
  String arg = sp < 0 ? String() : s.substring(sp + 1);
  arg.trim();
  c.toUpperCase();
  char b[48];
  if (c == "HELLO" || c == "VER" || c == "?") {
    o.println("RLCD-LAMP " LAMP_VERSION);
  } else if (c == "KEYS") {
    for (int k = 0; k < lamp::NKEYS; k++)
      o.printf("KEY %d|%s|%08lX|%s\n", k + 1, lamp::KEYS[k].id, (unsigned long)lamp::KEYS[k].code, lamp::KEYS[k].name);
    o.printf("END KEYS %d\n", lamp::NKEYS);
  } else if (c == "SEND") {
    int s2 = arg.indexOf(' ');
    String a = s2 < 0 ? arg : arg.substring(0, s2);
    a.toLowerCase();
    int k = keyArg(a), n = s2 < 0 ? 0 : arg.substring(s2 + 1).toInt();
    if (k < 0) { o.printf("ERR SEND %s\n", a.c_str()); return; }
    sceneStop(true);
    sendKey(k, n);
    view.cursor = k;
    o.printf("OK SEND %s\n", lamp::KEYS[k].id);
    printState(o);
  } else if (c == "CODE") {
    int s2 = arg.indexOf(' ');
    uint32_t code = (uint32_t)strtoul((s2 < 0 ? arg : arg.substring(0, s2)).c_str(), nullptr, 16);
    int n = s2 < 0 ? 1 : arg.substring(s2 + 1).toInt();
    if (!code) { o.println("ERR CODE"); return; }
    irtx::send(code, n);
    int k = lamp::findCode(code);
    if (k >= 0) { lamp::apply(st, k); view.sentKey = k; view.sentAt = tNow; view.sentCopies = n; }
    o.printf("OK CODE %08lX\n", (unsigned long)code);
  } else if (c == "IRTEST" || c == "CHECK") {
    runCheck();
    printCheck(o);
  } else if (c == "STATE") {
    printState(o);
  } else if (c == "SCENE") {
    String a = arg;
    a.toUpperCase();
    int min = 10, s2 = a.indexOf(' ');
    if (s2 > 0) { min = a.substring(s2 + 1).toInt(); a = a.substring(0, s2); }
    if (a == "STOP" || a == "OFF") { sceneStop(); o.println("OK SCENE STOP"); return; }
    Scene sc = a == "RAINBOW" ? SC_RAINBOW : a == "CANDLE" ? SC_CANDLE : a == "PARTY" ? SC_PARTY : a == "SLEEP" ? SC_SLEEP : SC_NONE;
    if (sc == SC_NONE) { o.println("ERR SCENE"); return; }
    sceneStart_(sc, min < 1 ? 1 : min > 120 ? 120 : min);
    o.printf("OK SCENE %s\n", SCENE_NAME[sc]);
  } else if (c == "SYNC") {
    syncLamp();
    o.println("OK SYNC");
  } else if (c == "PIN") {
    int p = arg.toInt();
    if (!headerOf(p)) { o.println("ERR PIN 17|1|2|3"); return; }
    irPin = p;
    prefs.putInt("pin", irPin);
    irOk = irtx::setPin(irPin);
    runCheck();
    o.printf("OK PIN %d\n", irPin);
    printCheck(o);
  } else if (c == "COPIES") {
    copies = constrain(arg.toInt(), 1, 3);
    prefs.putInt("copies", copies);
    o.printf("OK COPIES %d\n", copies);
  } else if (c == "PAPER") {
    paper = arg.toInt() != 0;
    prefs.putBool("paper", paper);
    o.println("OK PAPER");
  } else if (c == "ROT" || c == "ROTATE") {
    rot = arg.toInt() != 0;
    prefs.putBool("rot", rot);
    o.printf("OK ROT %d\n", rot);
  } else if (c == "SWAP") {
    swapBtn = arg.toInt() != 0;
    prefs.putBool("swap", swapBtn);
    o.printf("OK SWAP %d\n", swapBtn);
  } else if (c == "H12") {
    h12 = arg.toInt() != 0;
    prefs.putBool("h12", h12);
    o.println("OK H12");
  } else if (c == "TZ") {
    if (!arg.length() || arg.length() > 60) { o.println("ERR TZ"); return; }
    tzStr = arg;
    prefs.putString("tz", tzStr);
    applyTz();
    o.println("OK TZ");
  } else if (c == "TIME") {
    double e = arg.toDouble();
    if (e < 1600000000.0) { o.println("ERR TIME"); return; }
    struct timeval tv;
    tv.tv_sec = (time_t)e;
    tv.tv_usec = (suseconds_t)((e - (double)tv.tv_sec) * 1e6);
    settimeofday(&tv, nullptr);
    if (haveRtc) rtcWrite(tv.tv_sec);
    timeValid = true;
    o.println("OK TIME");
  } else if (c == "INFO") {
    o.printf("INFO v=%s pin=%d header=%d ir=%d copies=%d paper=%d rot=%d swap=%d h12=%d frames=%lu rtc=%d time=%d heap=%u\n",
             LAMP_VERSION, irPin, headerOf(irPin), irOk, copies, paper, rot, swapBtn, h12, (unsigned long)irtx::frames(), haveRtc,
             timeValid, (unsigned)ESP.getFreeHeap());
    printCheck(o);
    printState(o);
    battery::describe(b, sizeof b);
    o.printf("BATTERY %s\n", b);
  } else {
    o.println("ERR ?");
  }
}
static void pollSerial() {
  static String line;
  while (Serial.available()) {
    char ch = (char)Serial.read();
    if (ch == '\n' || ch == '\r') {
      if (line.length()) handleLine(line);
      line = "";
    } else if (line.length() < 200) {
      line += ch;
    }
  }
}

// ---------------------------------------------------------------- buttons (as MP3.EXE)
// 1 click, 2 double click, 3 hold (once, at 600 ms), 4 still held (every 400 ms after that); fast: no double clicks
struct Button {
  int pin;
  bool down = false;
  uint32_t at = 0, upAt = 0, lastRep = 0;
  int clicks = 0;
  bool held = false;
  int poll(bool fast) {
    bool d = digitalRead(pin) == LOW;
    uint32_t now = millis();
    int ev = 0;
    if (d && !down) { down = true; at = now; held = false; }
    else if (!d && down) {
      down = false;
      if (!held && now - at > 30) {
        if (fast) { ev = 1; clicks = 0; }
        else { clicks++; upAt = now; }
      }
    }
    if (down && !held && now - at > 600) { held = true; lastRep = now; clicks = 0; ev = 3; }
    else if (down && held && now - lastRep > 400) { lastRep = now; ev = 4; }
    if (!down && clicks && now - upAt > 280) { ev = clicks >= 2 ? 2 : 1; clicks = 0; }
    return ev;
  }
};
static Button bootB{PIN_BOOT}, keyB{PIN_KEY};

// ---------------------------------------------------------------- the menu (menu.h)
enum { M_OFF, M_TOP, M_SCENES, M_SET, M_INFO };
static int mState = M_OFF, mSel = 0;
static float mSlide = 0;
static uint32_t mAt = 0;
static const int SET_N = 6, SC_N = 5;

static void menuButtons(int L, int R) {
  mAt = millis();
  const int dir = (R == 1) - (L == 1);
  const bool choose = R == 3, back = L == 3;
  auto move = [&](int n) { if (dir && mSel + dir >= 0 && mSel + dir < n) { mSel += dir; mSlide = (float)dir; } };
  switch (mState) {
    case M_TOP:
      move(4);
      if (back) mState = M_OFF;
      if (choose) {
        if (mSel == 0) { mState = M_SCENES; mSel = 0; mSlide = 0; }
        else if (mSel == 1) { syncLamp(); mState = M_OFF; }
        else if (mSel == 2) { mState = M_SET; mSel = 0; mSlide = 0; }
        else mState = M_INFO;
      }
      break;
    case M_SCENES:
      move(SC_N);
      if (back) { mState = M_TOP; mSel = 0; mSlide = 0; }
      if (choose) {
        if (mSel == 4) sceneStop();
        else sceneStart_((Scene)(mSel + 1));
        mState = M_OFF;
      }
      break;
    case M_SET:
      move(SET_N);
      if (back) { mState = M_TOP; mSel = 2; mSlide = 0; }
      if (choose) {
        switch (mSel) {
          case 0: {
            int k = 0;
            for (int q = 0; q < 4; q++) if (PINS[q] == irPin) k = q;
            irPin = PINS[(k + 1) % 4];
            prefs.putInt("pin", irPin);
            irOk = irtx::setPin(irPin);
            break;
          }
          case 1: copies = copies % 3 + 1; prefs.putInt("copies", copies); break;
          case 2: paper = !paper; prefs.putBool("paper", paper); break;
          case 3: rot = !rot; prefs.putBool("rot", rot); break;
          case 4: swapBtn = !swapBtn; prefs.putBool("swap", swapBtn); break;
          case 5: h12 = !h12; prefs.putBool("h12", h12); break;
        }
      }
      break;
    case M_INFO:
      if (back || choose) { mState = M_TOP; mSel = 3; mSlide = 0; }
      break;
  }
}
static void pollButtons() {
  const bool fast = mState != M_OFF;
  const int eb = bootB.poll(fast), ek = keyB.poll(fast);
  const int L = leftIsBoot() ? eb : ek, R = leftIsBoot() ? ek : eb;
  if (!L && !R) return;
  if (mState != M_OFF) { menuButtons(L, R); return; }
  const int n = lamp::NKEYS;
  switch (L) {
    case 1: view.cursor = (view.cursor + n - 1) % n; break;
    case 2: view.cursor = (view.cursor + lamp::COLS) % n; break;
    case 3: mState = M_TOP; mSel = 0; mSlide = 0; mAt = millis(); break;
  }
  switch (R) {
    case 1: view.cursor = (view.cursor + 1) % n; break;
    case 2: sceneStop(true); sendKey(lamp::find(st.on ? "off" : "on")); say(st.on ? "LAMP ON" : "LAMP OFF"); break;
    case 3: sceneStop(true); sendKey(view.cursor); break;
    case 4:  // still holding: the dim keys go on
      if (lamp::KEYS[view.cursor].kind == lamp::K_DIM && !irtx::busy()) sendKey(view.cursor, 1);
      break;
  }
}
static void menuShow(float t) {
  static char v[SET_N][24];
  if (mState == M_TOP) {
    MenuTile top[4] = {{"SCENES", scene ? SCENE_NAME[scene] : "", IC_VIS}, {"SYNC LAMP", "", IC_REPEAT},
                       {"SETTINGS", "", IC_SET}, {"INFO", "", IC_INFO}};
    menuDraw("MENU", top, 4, mSel, mSlide, t);
  } else if (mState == M_SCENES) {
    MenuTile sc[SC_N] = {{"RAINBOW", "A COLOUR EVERY 3 S", IC_VIS}, {"CANDLE", "WARM, FLICKERING", IC_PAPER},
                         {"PARTY", "FAST COLOURS", IC_SHUFFLE}, {"SLEEP", "DIMS, OFF IN 10 MIN", IC_SLEEP},
                         {"STOP", scene ? SCENE_NAME[scene] : "NOTHING RUNS", IC_ROTATE}};
    menuDraw("MENU > SCENES", sc, SC_N, mSel, mSlide, t);
  } else if (mState == M_SET) {
    snprintf(v[0], 24, "GPIO%d = PIN %d", irPin, headerOf(irPin));
    snprintf(v[1], 24, "%d X EACH KEY", copies);
    snprintf(v[2], 24, "%s", paper ? "DARK ON LIGHT" : "LIGHT ON DARK");
    snprintf(v[3], 24, "%s", rot ? "UPSIDE DOWN" : "NORMAL");
    snprintf(v[4], 24, "%s", leftIsBoot() ? "BOOT IS LEFT" : "KEY IS LEFT");
    snprintf(v[5], 24, "%s", h12 ? "12 HOURS" : "24 HOURS");
    MenuTile set[SET_N] = {{"IR PIN", v[0], IC_BUTTONS}, {"SEND", v[1], IC_REPEAT}, {"COLOURS", v[2], IC_PAPER},
                           {"SCREEN", v[3], IC_ROTATE}, {"BUTTONS", v[4], IC_BUTTONS}, {"CLOCK", v[5], IC_CLOCK}};
    menuDraw("MENU > SETTINGS", set, SET_N, mSel, mSlide, t);
  } else {
    static char l[12][48];
    char bat[40];
    battery::describe(bat, sizeof bat);
    snprintf(l[0], 48, "LAMP.EXE %s  (C) error.blue", LAMP_VERSION);
    snprintf(l[1], 48, "IR LED ...... GPIO%d = HEADER PIN %d %s", irPin, headerOf(irPin), irOk ? "" : "(!)");
    snprintf(l[2], 48, "SENT ........ %lu FRAMES", (unsigned long)irtx::frames());
    snprintf(l[3], 48, "THE LAMP .... %s, LIGHT %d/8", lamp::showing(st), st.level + 1);
    snprintf(l[4], 48, "BATTERY ..... %.30s", bat);
    const irtx::Check& ck = irtx::lastCheck();
    if (ck.ok) snprintf(l[5], 48, "IR SIGNAL ... %.1f KHZ, %d %%, OK", ck.khz, ck.duty);
    else snprintf(l[5], 48, "IR SIGNAL ... %.30s", ck.why);
    snprintf(l[6], 48, "BUTTONS: LEFT = %s, RIGHT = %s", leftIsBoot() ? "BOOT" : "KEY", leftIsBoot() ? "KEY" : "BOOT");
    snprintf(l[7], 48, "  CLICK L / R ..... KEY BEFORE / AFTER");
    snprintf(l[8], 48, "  DOUBLE L ........ A ROW DOWN");
    snprintf(l[9], 48, "  HOLD R .......... SEND (HOLD: DIM ON)");
    snprintf(l[10], 48, "  DOUBLE R ........ LAMP ON / OFF");
    snprintf(l[11], 48, "  HOLD L .......... MENU");
    const char* lines[12] = {l[0], l[1], l[2], l[3], l[4], l[5], l[6], l[7], l[8], l[9], l[10], l[11]};
    pageDraw("MENU > INFO", lines, 12);
  }
}

// ---------------------------------------------------------------- start
static void bootScreen(const char* const* lines, int n) {
  gfx::clear(false);
  for (int i = 0; i < n; i++) gfx::text(0, i, lines[i]);
  rlcd::show(paper, rot);
}

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  pinMode(PIN_KEY, INPUT_PULLUP);
  prefs.begin("lamp", false);
  paper = prefs.getBool("paper", false);
  rot = prefs.getBool("rot", false);
  swapBtn = prefs.getBool("swap", false);
  h12 = prefs.getBool("h12", false);
  irPin = prefs.getInt("pin", 17);
  if (!headerOf(irPin)) irPin = 17;
  copies = constrain(prefs.getInt("copies", 1), 1, 3);
  st.on = prefs.getBool("on", true);
  st.key = constrain(prefs.getInt("key", 7), 0, lamp::NKEYS - 1);
  st.level = constrain(prefs.getInt("level", lamp::LEVELS - 1), 0, lamp::LEVELS - 1);
  st.mode = prefs.getInt("mode", -1);
  if (st.mode >= lamp::NKEYS) st.mode = -1;
  view.cursor = constrain(prefs.getInt("cursor", 4), 0, lamp::NKEYS - 1);
  tzStr = prefs.getString("tz", "");
  if (!tzStr.length()) {
    Preferences cp;
    if (cp.begin("clock", true)) { tzStr = cp.getString("tz", ""); cp.end(); }
  }
  if (!tzStr.length()) tzStr = DEFAULT_TZ;
  applyTz();

  rlcd::begin(20000000);
  battery::begin(PIN_BAT);
  const char* lines[12];
  int n = 0;
  lines[n++] = "ERROR-BIOS 1.0  (C) error.blue";
  lines[n++] = "";
  lines[n++] = "ESP32-S3 240 MHz ........... OK";
  lines[n++] = "RLCD 400x300 ST7305 ........ OK";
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
  irOk = irtx::begin(irPin);
  static char irLine[48], ckLine[48];
  snprintf(irLine, sizeof irLine, "IR LED GPIO%d (PIN %d) ...... %s", irPin, headerOf(irPin), irOk ? "OK" : "??");
  lines[n++] = irLine;
  irtx::Check ck;
  irtx::check(ck);  // one frame the lamp ignores, read back from the pin
  if (ck.ok) snprintf(ckLine, sizeof ckLine, "IR SIGNAL %4.1f KHZ ......... OK", ck.khz);
  else snprintf(ckLine, sizeof ckLine, "IR SIGNAL %.21s", ck.why);
  lines[n++] = ckLine;
  lines[n++] = "";
  lines[n++] = "C:\\>LAMP.EXE";
  bootScreen(lines, n);
  delay(500);
  Serial.println("RLCD-LAMP " LAMP_VERSION " READY");
}

void loop() {
  static uint32_t lastUs = micros();
  pollSerial();
  pollButtons();
  irtx::poll();
  sceneTick();
  irtx::poll();
  battery::update();
  uint32_t nowUs = micros();
  float dt = (nowUs - lastUs) / 1e6f;
  lastUs = nowUs;
  if (dt > 0.2f) dt = 0.2f;
  tNow += dt;
  if (mState != M_OFF && millis() - mAt > 30000) mState = M_OFF;
  mSlide *= expf(-dt * 14.0f);
  if (fabsf(mSlide) < 0.01f) mSlide = 0;
  if (stateDirtyAt && millis() - stateDirtyAt > 3000) {  // what the lamp is doing, kept (not on every press)
    stateDirtyAt = 0;
    prefs.putBool("on", st.on);
    prefs.putInt("key", st.key);
    prefs.putInt("level", st.level);
    prefs.putInt("mode", st.mode);
    prefs.putInt("cursor", view.cursor);
  }

  if (mState == M_OFF) {
    struct timeval tv;
    gettimeofday(&tv, nullptr);
    view.clockValid = timeValid || tv.tv_sec > 1600000000;
    if (view.clockValid) {
      struct tm lt;
      localtime_r(&tv.tv_sec, &lt);
      view.hour = lt.tm_hour;
      view.min = lt.tm_min;
    }
    view.h12 = h12;
    view.pin = irPin;
    view.headerPin = headerOf(irPin);
    view.scene = SCENE_NAME[scene];
    view.sceneLeft = scene == SC_SLEEP ? (float)(int32_t)(sceneLen - (millis() - sceneStart)) / 1000.0f : 0;
    view.toast = toast;
    view.toastAge = (millis() - toastAt) / 1000.0f;
    lamp::draw(st, view, tNow);
  } else {
    menuShow(tNow);
    float age = (millis() - toastAt) / 1000.0f;
    if (toast[0] && age < 1.6f) {
      int w = (int)strlen(toast) * 8 + 16, x = (gfx::W - w) / 2, y = gfx::H - 58;
      gfx::fill(x, y, w, 16, true);
      gfx::textSmall(x + 8, y + 4, toast, false);
    }
  }
  rlcd::show(paper, rot);
  irtx::poll();
  uint32_t spent = (micros() - nowUs) / 1000;  // about 25 frames a second; the IR goes on between them
  for (uint32_t w = spent; w < 40; w += 2) { irtx::poll(); delay(2); }
}
