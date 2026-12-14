// dev.h: MATRIX's own settings (saved on the board, "c3matrix"; the panel's wiring, turn, brightness, power and OLED
// are shared with the other C3 apps in "mmatrix"), the panel map, the looks, and one clock for every part.
#pragma once
#include <sys/time.h>
#include <time.h>

#define FW_VERSION "1.7"

// what the panel shows when no alarm and no notification is on: AUTO = the music while the iPhone plays, else the
// IN BETWEEN look
enum { LOOK_AUTO, LOOK_MUSIC, LOOK_FIRE, LOOK_CLOCK, LOOK_DIM, LOOK_BADGE, LOOK_STARS, LOOK_GLOW, LOOK_DARK, LOOK_N };
const char *const LOOK_NAMES[LOOK_N] = { "AUTO", "MUSIC", "FIRE", "CLOCK", "DIM CLOCK", "BADGE", "STARS", "GLOW", "DARK" };

struct DevSet {
  uint8_t ver;
  uint8_t mode;       // LOOK_*: what shows (AUTO: the music while it plays, else inb)
  uint8_t inb;        // LOOK_FIRE..LOOK_DARK: AUTO's look when no music plays
  uint8_t mback;      // 3-120 s: AUTO goes back to inb this long after the music stops
  uint8_t rot;        // 0-3 quarter turns
  uint8_t orient;     // 0-7 how the panel is wired (bits: 1 mirrored, 2 upside down, 4 turned)
  uint8_t bright;     // 10-255 the LEDs' brightness (music, notifications, fire; the clocks use a share of it)
  uint16_t maxMa;     // 300-3000 power limit (mA at 5 V)
  uint8_t oled;       // 1: the OLED on
  uint8_t oflip;      // 1: it upside down
  uint8_t h24;        // 1: 24-hour clock
  uint8_t led;        // 1: the blue LED blinks on a notification and while the alarm rings
  uint8_t nmusic;     // 1: notifications show over the music too (0: only on the OLED while music plays)
  uint8_t bpm;        // 60-200 the tempo when none was tapped
  uint8_t net;        // (unused: 1.0-1.2 had WiFi)
  uint8_t fade;       // 1: looks fade into each other
};
#define DEV_VER 1
const DevSet DEV_DEFAULT = { DEV_VER, LOOK_AUTO, LOOK_CLOCK, 8, 0, 1, 110, 500, 1, 0, 1, 1, 1, 120, 1, 1 };
DevSet dev = DEV_DEFAULT;
uint16_t xyMap[16][16];        // picture (x, y) -> LED number in the chain
uint32_t cornersUntil = 0, restartAt = 0, saveDevAt = 0;
bool standby = false;          // the LEDs off (hold BOOT, or the page); an alarm still lights
int16_t tzOff = 0;             // minutes east of UTC (from the iPhone's clock, or the page over USB)
uint32_t minHeap = 0xFFFFFFFF;
bool viaUsb = true;            // requests come over the USB cable
bool tzFromPhone = false;

void rebuildMap() {
  for (int y0 = 0; y0 < 16; y0++)
    for (int x0 = 0; x0 < 16; x0++) {
      int x = x0, y = y0;
      for (uint8_t r = 0; r < (dev.rot & 3); r++) { int t = x; x = 15 - y; y = t; }   // a quarter turn clockwise
      if (dev.orient & 4) { int s = x; x = y; y = s; }
      if (dev.orient & 1) x = 15 - x;
      if (dev.orient & 2) y = 15 - y;
      if (y & 1) x = 15 - x;                                                         // serpentine rows
      xyMap[y0][x0] = (uint16_t)(y * 16 + x);
    }
}
void devClamp() {
  DevSet &d = dev;
  d.ver = DEV_VER;
  if (d.mode >= LOOK_N) d.mode = LOOK_AUTO;
  if (d.inb < LOOK_FIRE || d.inb >= LOOK_N) d.inb = LOOK_CLOCK;
  d.mback = constrain(d.mback, 3, 120); d.rot &= 3; d.orient &= 7; d.bright = constrain(d.bright, 10, 255);
  d.maxMa = constrain(d.maxMa, 300, 3000); d.oled = d.oled ? 1 : 0; d.oflip = d.oflip ? 1 : 0; d.h24 = d.h24 ? 1 : 0;
  d.led = d.led ? 1 : 0; d.nmusic = d.nmusic ? 1 : 0; d.bpm = constrain(d.bpm, 60, 200); d.net = d.net ? 1 : 0;
  d.fade = d.fade ? 1 : 0;
}
void devLoad() {
  dev = DEV_DEFAULT;
  Preferences p;
  if (p.begin("campfire", true)) { dev.orient = p.getUChar("orient", dev.orient) & 7; p.end(); }
  if (p.begin("mmatrix", true)) {              // the board's settings as the other apps left them
    dev.rot = p.getUChar("rot", dev.rot) & 3;
    dev.orient = p.getUChar("orient", dev.orient) & 7;
    dev.bright = p.getUChar("bright", dev.bright);
    dev.maxMa = p.getUShort("maxma", dev.maxMa);
    dev.oled = p.getUChar("oled", dev.oled);
    dev.oflip = p.getUChar("oflip", dev.oflip);
    dev.bpm = p.getUChar("bpm", dev.bpm);
    p.end();
  }
  if (p.begin("c3matrix", true)) {
    DevSet d;
    if (p.getBytes("dev", &d, sizeof d) == sizeof d && d.ver == DEV_VER) {
      uint8_t r = dev.rot, o = dev.orient;     // the wiring and turn: the board's shared ones win
      dev = d; dev.rot = r; dev.orient = o;
    }
    p.getString("btname", btName, sizeof btName);
    tzOff = p.getShort("tz", 0);
    tzFromPhone = p.getBool("tzph", false);
    p.end();
  }
  if (!btName[0]) strcpy(btName, "MATRIX");
  devClamp();
  bpmDef = dev.bpm;
  rebuildMap();
}
void devSaveNow() {
  Preferences p;
  if (p.begin("c3matrix", false)) { p.putBytes("dev", &dev, sizeof dev); p.putString("btname", btName); p.end(); }
  if (p.begin("mmatrix", false)) {
    p.putUChar("rot", dev.rot); p.putUChar("orient", dev.orient); p.putUChar("bright", dev.bright);
    p.putUShort("maxma", dev.maxMa > 1500 ? 1500 : dev.maxMa); p.putUChar("oled", dev.oled); p.putUChar("oflip", dev.oflip);
    p.putUChar("bpm", dev.bpm);
    p.end();
  }
  saveDevAt = 0;
}
void devSaveSoon() { saveDevAt = millis() + 1500; }   // a slider sends many: the flash is written once they stop

// ---------------------------------------------------------------- one clock (the system time, UTC)
// Set from the iPhone (its Current Time Service, with its time zone); until then the page over USB gives the zone.
// Local time = UTC + tzOff, the iPhone's offset (summer time included) as it last said.
void tzSave() { Preferences p; if (p.begin("c3matrix", false)) { p.putShort("tz", tzOff); p.putBool("tzph", tzFromPhone); p.end(); } }
void timeFromPhone(const ancs::PhoneTime &pt) {
  if (pt.hasOffset && (pt.offsetMin != tzOff || !tzFromPhone)) { tzOff = (int16_t)pt.offsetMin; tzFromPhone = true; tzSave(); }
  int64_t local = (int64_t)am::daysFromCivil(pt.year, pt.mon, pt.day) * 86400 + pt.hh * 3600 + pt.mm * 60 + pt.ss;
  struct timeval tv = { (time_t)(local - tzOff * 60), 0 };
  settimeofday(&tv, nullptr);
}
bool timeKnown() { return time(nullptr) > 1700000000; }
// now, local: days since 1970 and seconds into the day (false: not known yet)
bool localNow(int32_t &days, int32_t &sec) {
  time_t t = time(nullptr);
  if (t < 1700000000) return false;
  int64_t l = (int64_t)t + tzOff * 60;
  days = (int32_t)(l / 86400);
  sec = (int32_t)(l % 86400);
  return true;
}
int32_t nowSec() { int32_t d, s; return localNow(d, s) ? s : -1; }

// ---------------------------------------------------------------- JSON
void jstr(String &o, const char *s) {
  o += '"';
  for (const uint8_t *p = (const uint8_t *)s; *p; p++) {
    if (*p == '"' || *p == '\\') { o += '\\'; o += (char)*p; }
    else if (*p < 0x20) o += ' ';
    else o += (char)*p;
  }
  o += '"';
}

// set further down (the .ino): what the panel shows now
uint8_t lookNow();            // the base look in effect (LOOK_MUSIC .. LOOK_DARK)
bool fireShows();             // the fire is the look (FIRE, or AUTO with FIRE in between)
bool musicPlaying();
