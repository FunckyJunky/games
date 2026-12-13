// RLCD-WORLD (WORLD.EXE): a planet that your songs build, for the Waveshare ESP32-S3-RLCD-4.2. The songs come from the
// TF card and play on the board's speaker (MP3.EXE's player); every song is SCANNED ahead of the music (its length,
// beats and notes), the world is PLANNED from that before it is heard, BUILT beat by beat as it plays, and MOVED by the
// sound live (world.h). Flash it from Chrome at error.blue/rlcd; that page also plays, pauses and sets it.
//
// 1.2: the song's MOMENTS are planned from its scan (drops, breaks, the climax) and the camera's path round them: it
// dives in during a build, flies low over the city on a drop (flash, shockwave), down the street between the buildings
// on the climax, pulls back on a break. The live spectrum, filtered, is painted on the world as textures: the seas
// carry its spectrogram, tall buildings have LED walls, auroras round the poles are its bands. (Scores of 1.0/1.1 are
// made again: 1.2 also keeps the true loudness and the bass, for the moments.)
// The scan: a second MP3 decoder reads the song from the card on its own task, far faster than it plays (score.h,
// scanner.h). A song is scanned once: its score is kept in /WORLD on the card (100-300 KB), so the next time its world
// is planned the moment it starts. While a song plays, the next one is read ahead; SCAN CARD (menu) reads every song.
// Buttons: as MP3.EXE: LEFT and RIGHT are BOOT and KEY (KEY and BOOT upside down; SWAP turns it round).
//          LEFT click = volume down, RIGHT click = volume up, LEFT double = the song before, RIGHT double = next song,
//          hold RIGHT = play / pause, hold LEFT = MENU. MENU: LEFT / RIGHT = move, hold RIGHT = choose, hold LEFT = back.
//          MENU: SCAN CARD, SETTINGS (shuffle, repeat, note names, colours, screen upside down, buttons, clock, sleep
//          timer), INFO.
// USB:     115200 baud, one command per line: HELLO, LIST, PLAY [n | /path], PAUSE, RESUME, TOGGLE, NEXT, PREV,
//          SEEK <0-100>, VOL <0-100>, PAPER 0|1, ROT 0|1, SWAP 0|1, SHUFFLE 0|1, REPEAT ALL|ONE|OFF, H12 0|1,
//          LABELS 0|1, SLEEP <minutes>, SCANALL 0|1, FORGET (deletes the kept scores), RESCAN, TZ <rule>, TIME <unix>,
//          NOW, INFO; 1.1: UPLOAD <bytes> <crc32 hex> <name.mp3>: a song over USB onto the card (/MUSIC): the board says
//          READY, then takes the file's bytes as they are, saying A <bytes so far> after every 4 KB (the page keeps at most
//          8 KB on the way), and at the end OK UPLOAD </MUSIC/name.mp3> (the CRC-32 matched) or ERR UPLOAD <why>.
// Time:    the board's PCF85063 clock chip (as CLOCK.EXE; SET TIME on error.blue/rlcd sets it).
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
#include "menu.h"
#include "player.h"
#include "rlcd.h"
#include "scanner.h"
#include "world.h"

#define WORLD_VERSION "1.2"

static const int PIN_SDA = 13, PIN_SCL = 14, PIN_BAT = 4, PIN_BOOT = 0, PIN_KEY = 18;
static const uint8_t RTC_ADDR = 0x51;
static const char* DEFAULT_TZ = "CET-1CEST,M3.5.0,M10.5.0/3";

static Preferences prefs;
static String tzStr;
static bool paper = false, h12 = false, haveRtc = false, timeValid = false, labels = false;
static bool rot = false, swapBtn = false;
static uint32_t sleepUntil = 0;
static int sleepMin = 0;
static bool leftIsBoot() { return rot == swapBtn; }
static int sleepLeft() { return sleepUntil ? (int)((int32_t)(sleepUntil - millis()) / 60000) + 1 : 0; }
static void setSleep(int m) {
  sleepMin = m < 0 ? 0 : (m > 600 ? 600 : m);
  sleepUntil = sleepMin ? millis() + sleepMin * 60000UL : 0;
  if (sleepMin && !sleepUntil) sleepUntil = 1;
}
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

// ---------------------------------------------------------------- where we are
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
static void listSongs(Print& o) {
  char nm[300];
  int total = player::count();
  for (int i = 0; i < total; i++) {
    player::path(i, nm, sizeof nm);
    o.printf("SONG %d|%s\n", i + 1, nm);
  }
  o.printf("END LIST %d\n", total);
}
static void printNow(Print& o) {
  player::Now n;
  player::now(n);
  o.printf("NOW %d|%d|%s|%s|%s|%.1f|%.1f|%d|%d|%d\n", n.index + 1, n.total, n.title, n.artist, n.album, n.elapsed,
           n.duration, n.playing, n.paused, player::vol());
}
static void printWorld(Print& o) {
  char st[48];
  scanner::status(st, sizeof st);
  const score::Score* s = scanner::lock();
  if (s) o.printf("WORLD planned=%d scanned=%.1f length=%.1f exact=%d beats=%d bpm=%.1f notes=%d", s->done, s->scanned, s->duration,
                  s->done, s->nBeats, s->bpm, s->nNotes);
  else o.printf("WORLD planned=0 scanned=0");
  scanner::unlock();
  o.printf(" buildings=%d machines=%d satellites=%d population=%u scores=%d all=%d scan=%s\n", worldBuildings(), worldMachines(),
           worldSatellites(), (unsigned)worldPopulation(), scanner::scores(), scanner::scanningAll(), st[0] ? st : "-");
}

// ---------------------------------------------------------------- songs over USB (1.1)
static uint32_t crcTab[256];
static uint32_t crc32Update(uint32_t c, const uint8_t* d, size_t n) {
  if (!crcTab[1])
    for (uint32_t i = 0; i < 256; i++) {
      uint32_t r = i;
      for (int k = 0; k < 8; k++) r = (r >> 1) ^ (r & 1 ? 0xEDB88320u : 0);
      crcTab[i] = r;
    }
  for (size_t i = 0; i < n; i++) c = crcTab[(c ^ d[i]) & 255] ^ (c >> 8);
  return c;
}
static void uploadScreen(const char* name, uint32_t got, uint32_t total, float kbps) {
  gfx::clear(false);
  gfx::text(0, 0, "C:\\>COPY USB: A:\\MUSIC");
  gfx::text(0, 2, "RECEIVING A SONG OVER USB");
  char b[64];
  snprintf(b, sizeof b, "%.48s", name);
  gfx::text(0, 4, b);
  snprintf(b, sizeof b, "%u OF %u KB   %.0f KB/S", (unsigned)(got >> 10), (unsigned)(total >> 10), kbps);
  gfx::text(0, 6, b);
  int w = (int)(48.0f * got / (total ? total : 1));
  gfx::box(0, 8, 49, 10, false);
  for (int c = 1; c <= w && c < 49; c++) gfx::cell(c, 9, 0xDB);
  gfx::text(0, 12, "THE MUSIC KEEPS PLAYING. DON'T PULL THE CABLE.");
  rlcd::show(paper, rot);
}
// UPLOAD <bytes> <crc32 hex> <name>
static void usbUpload(String arg, Print& o) {
  int s1 = arg.indexOf(' '), s2 = s1 < 0 ? -1 : arg.indexOf(' ', s1 + 1);
  if (s2 < 0) { o.println("ERR UPLOAD bytes crc name"); return; }
  uint32_t total = (uint32_t)strtoul(arg.substring(0, s1).c_str(), nullptr, 10);
  uint32_t want = (uint32_t)strtoul(arg.substring(s1 + 1, s2).c_str(), nullptr, 16);
  String name = arg.substring(s2 + 1);
  name.trim();
  // the name as the player keeps it (plain letters), for the answer and for taking it away again
  char nm[100];
  int k = 0;
  for (unsigned i = 0; i < name.length() && k < 90; i++) {
    char c = name[i];
    if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || strchr(" -_.()&',!", c)) nm[k++] = c;
  }
  nm[k] = 0;
  if (!total || total > 400u * 1024 * 1024) { o.println("ERR UPLOAD size"); return; }
  if (k < 5 || strcasecmp(nm + k - 4, ".mp3")) { o.println("ERR UPLOAD NOT AN MP3 NAME"); return; }
  if (player::count() < 0 || player::cardTotal() == 0) { o.println("ERR UPLOAD NO CARD"); return; }
  if ((uint64_t)total + 65536 > player::cardFree()) { o.println("ERR UPLOAD CARD FULL"); return; }
  static uint8_t piece[17 + 100 + 4096];
  const int nl = k, hdr = 17 + nl;
  const uint32_t id = millis() | 1;
  memcpy(piece, "MP3U", 4);
  piece[4] = id; piece[5] = id >> 8; piece[6] = id >> 16; piece[7] = id >> 24;
  piece[12] = total; piece[13] = total >> 8; piece[14] = total >> 16; piece[15] = total >> 24;
  piece[16] = (uint8_t)nl;
  memcpy(piece + 17, nm, nl);
  o.println("READY 4096");
  Serial.flush();
  uint32_t got = 0, crc = 0xFFFFFFFFu, last = millis(), drawn = 0, t0 = millis();
  const char* err = nullptr;
  char reply[120];
  uploadScreen(nm, 0, total, 0);
  while (got < total && !err) {
    int need = (int)min<uint32_t>(4096, total - got), have = 0;
    while (have < need) {
      int av = Serial.available();
      if (av > 0) {
        have += (int)Serial.readBytes(piece + hdr + have, min(av, need - have));
        last = millis();
      } else if (millis() - last > 8000) { err = "TIMEOUT"; break; }
      else vTaskDelay(1);
    }
    if (err) break;
    crc = crc32Update(crc, piece + hdr, have);
    piece[8] = got; piece[9] = got >> 8; piece[10] = got >> 16; piece[11] = got >> 24;
    reply[0] = 0;
    player::upload(piece, hdr + have, reply, sizeof reply);
    const char* e = strstr(reply, "\"e\":\"");
    if (e && e[5] != '"') {  // the player said what went wrong
      static char why[40];
      int q = 0;
      for (const char* p = e + 5; *p && *p != '"' && q < 39; p++) why[q++] = *p;
      why[q] = 0;
      err = why;
      break;
    }
    got += have;
    o.printf("A %u\n", (unsigned)got);
    if (millis() - drawn > 500) {
      drawn = millis();
      uploadScreen(nm, got, total, got / 1024.0f / fmaxf(0.001f, (millis() - t0) / 1000.0f));
    }
  }
  char path[120];
  snprintf(path, sizeof path, "/MUSIC/%s", nm);
  if (!err && (crc ^ 0xFFFFFFFFu) != want) { player::remove(path); err = "CHECK FAILED (CRC)"; }
  if (err) {
    player::uploadCancel();
    o.printf("ERR UPLOAD %s\n", err);
    say("SONG NOT SAVED");
    // whatever is still on its way is not a command: let it run out
    uint32_t q = millis();
    while (millis() - q < 1000) { if (Serial.available()) { Serial.read(); q = millis(); } else vTaskDelay(2); }
    return;
  }
  o.printf("OK UPLOAD %s\n", path);
  char b[40];
  snprintf(b, sizeof b, "SONG SAVED (%u KB)", (unsigned)(total >> 10));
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
    o.println("RLCD-WORLD " WORLD_VERSION);
  } else if (c == "LIST") {
    listSongs(o);
  } else if (c == "PLAY") {
    if (arg.startsWith("/")) {
      int i = player::find(arg.c_str());
      if (i < 0) { o.printf("ERR PLAY %s\n", arg.c_str()); return; }
      player::play(i);
    } else if (arg.length()) player::play(arg.toInt() - 1);
    else player::pause(false);
    o.println("OK PLAY");
  } else if (c == "PAUSE") {
    player::pause(true);
    saveState();
    o.println("OK PAUSE");
  } else if (c == "RESUME") {
    player::pause(false);
    o.println("OK RESUME");
  } else if (c == "TOGGLE") {
    player::toggle();
    o.println("OK TOGGLE");
  } else if (c == "NEXT") {
    player::next();
    o.println("OK NEXT");
  } else if (c == "PREV" || c == "BACK") {
    player::prev();
    o.println("OK PREV");
  } else if (c == "SEEK") {
    player::seek(arg.toFloat() / 100.0f);
    o.println("OK SEEK");
  } else if (c == "VOL") {
    player::setVol(arg.toInt());
    prefs.putInt("vol", player::vol());
    snprintf(b, sizeof b, "VOLUME %d", player::vol());
    say(b);
    o.printf("OK VOL %d\n", player::vol());
  } else if (c == "PAPER") {
    paper = arg.toInt() != 0;
    prefs.putBool("paper", paper);
    o.println("OK PAPER");
  } else if (c == "ROT" || c == "ROTATE") {
    rot = arg.toInt() != 0;
    prefs.putBool("rot", rot);
    say(rot ? "UPSIDE DOWN" : "SCREEN NORMAL");
    o.printf("OK ROT %d\n", rot);
  } else if (c == "SWAP") {
    swapBtn = arg.toInt() != 0;
    prefs.putBool("swap", swapBtn);
    say(leftIsBoot() ? "BOOT = LEFT" : "KEY = LEFT");
    o.printf("OK SWAP %d\n", swapBtn);
  } else if (c == "LABELS") {
    labels = arg.toInt() != 0;
    prefs.putBool("labels", labels);
    say(labels ? "NOTE NAMES ON" : "NOTE NAMES OFF");
    o.printf("OK LABELS %d\n", labels);
  } else if (c == "SLEEP") {
    setSleep(arg.toInt());
    snprintf(b, sizeof b, sleepMin ? "SLEEP IN %d MIN" : "SLEEP OFF", sleepMin);
    say(b);
    o.printf("OK SLEEP %d\n", sleepMin);
  } else if (c == "SHUFFLE") {
    player::setShuffle(arg.toInt() != 0);
    prefs.putBool("shuffle", player::shuffle());
    say(player::shuffle() ? "SHUFFLE ON" : "SHUFFLE OFF");
    o.println("OK SHUFFLE");
  } else if (c == "REPEAT") {
    arg.toUpperCase();
    player::Repeat r = arg == "ONE" ? player::REP_ONE : arg == "OFF" ? player::REP_OFF : player::REP_ALL;
    player::setRepeat(r);
    prefs.putInt("repeat", (int)r);
    say(r == player::REP_ONE ? "REPEAT ONE" : r == player::REP_OFF ? "PLAY ONCE" : "REPEAT ALL");
    o.println("OK REPEAT");
  } else if (c == "H12") {
    h12 = arg.toInt() != 0;
    prefs.putBool("h12", h12);
    o.println("OK H12");
  } else if (c == "SCANALL") {
    bool on = !arg.length() || arg.toInt() != 0;
    scanner::scanAll(on);
    say(on ? "SCANNING THE CARD" : "SCAN STOPPED");
    o.printf("OK SCANALL %d\n", on);
  } else if (c == "FORGET") {
    scanner::forget();
    say("SCORES DELETED");
    o.println("OK FORGET");
  } else if (c == "UPLOAD") {
    usbUpload(arg, o);
  } else if (c == "WORLD") {
    printWorld(o);
  } else if (c == "RESCAN") {
    player::rescan();
    if (player::count() > 0) player::play(0);
    o.printf("OK RESCAN %s\n", player::card());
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
  } else if (c == "NOW") {
    printNow(o);
  } else if (c == "INFO") {
    player::Now n;
    player::now(n);
    o.printf("INFO v=%s paper=%d rot=%d swap=%d labels=%d sleep=%d vol=%d shuffle=%d repeat=%d h12=%d card=%s speaker=%s "
             "rtc=%d time=%d heap=%u psram=%u free=%u\n",
             WORLD_VERSION, paper, rot, swapBtn, labels, sleepLeft(), player::vol(), player::shuffle(), (int)player::repeat(), h12,
             player::card(), player::speaker(), haveRtc, timeValid, (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getFreePsram(),
             (unsigned)(player::cardFree() >> 20));
    o.printf("SONG %d/%d %s | %s | %s | %.0f/%.0f s | %d kbps %d Hz %d ch\n", n.index + 1, n.total, n.title, n.artist,
             n.album, n.elapsed, n.duration, n.kbps, n.rate, n.chans);
    printWorld(o);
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
    } else if (line.length() < 300) {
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

static void volBy(int d) {
  int v = player::vol() + d;
  v = v < 0 ? 0 : (v > 100 ? 100 : v);
  player::setVol(v);
  prefs.putInt("vol", v);
  char b[24];
  snprintf(b, sizeof b, "VOLUME %d", v);
  say(b);
}

// ---------------------------------------------------------------- the menu (menu.h)
enum { M_OFF, M_TOP, M_SET, M_INFO };
static int mState = M_OFF, mSel = 0;
static float mSlide = 0;
static uint32_t mAt = 0;
static const int SET_N = 8;
static const int SLEEPS[] = {0, 15, 30, 60, 90};

static void menuClose() { mState = M_OFF; }
static void settingApply(int i) {
  switch (i) {
    case 0: player::setShuffle(!player::shuffle()); prefs.putBool("shuffle", player::shuffle()); break;
    case 1: { int r = ((int)player::repeat() + 1) % 3; player::setRepeat((player::Repeat)r); prefs.putInt("repeat", r); break; }
    case 2: labels = !labels; prefs.putBool("labels", labels); break;
    case 3: paper = !paper; prefs.putBool("paper", paper); break;
    case 4: rot = !rot; prefs.putBool("rot", rot); break;
    case 5: swapBtn = !swapBtn; prefs.putBool("swap", swapBtn); break;
    case 6: h12 = !h12; prefs.putBool("h12", h12); break;
    case 7: {
      int k = 0;
      for (int j = 0; j < 5; j++) if (SLEEPS[j] == sleepMin) k = j;
      setSleep(SLEEPS[(k + 1) % 5]);
      break;
    }
  }
}
static void menuButtons(int L, int R) {
  mAt = millis();
  const int dir = (R == 1) - (L == 1);
  const bool choose = R == 3, back = L == 3;
  switch (mState) {
    case M_TOP:
      if (dir && mSel + dir >= 0 && mSel + dir < 3) { mSel += dir; mSlide = (float)dir; }
      if (back) menuClose();
      if (choose) {
        if (mSel == 0) { scanner::scanAll(!scanner::scanningAll()); say(scanner::scanningAll() ? "SCANNING THE CARD" : "SCAN STOPPED"); }
        else if (mSel == 1) { mState = M_SET; mSel = 0; mSlide = 0; }
        else mState = M_INFO;
      }
      break;
    case M_SET:
      if (dir && mSel + dir >= 0 && mSel + dir < SET_N) { mSel += dir; mSlide = (float)dir; }
      if (back) { mState = M_TOP; mSel = 1; mSlide = 0; }
      if (choose) settingApply(mSel);
      break;
    case M_INFO:
      if (back || choose) { mState = M_TOP; mSel = 2; mSlide = 0; }
      break;
  }
}
static void pollButtons() {
  const bool fast = mState != M_OFF;
  const int eb = bootB.poll(fast), ek = keyB.poll(fast);
  const int L = leftIsBoot() ? eb : ek, R = leftIsBoot() ? ek : eb;
  if (!L && !R) return;
  if (mState != M_OFF) { menuButtons(L, R); return; }
  switch (L) {
    case 1: volBy(-5); break;
    case 2: player::prev(); say("BACK"); break;
    case 3: mState = M_TOP; mSel = 0; mSlide = 0; mAt = millis(); break;
  }
  switch (R) {
    case 1: volBy(5); break;
    case 2: player::next(); say("NEXT"); break;
    case 3: player::toggle(); say(player::paused() ? "PAUSE" : "PLAY"); saveState(); break;
  }
}
static void menuShow(float t) {
  static char v[SET_N][24], sc[24];
  if (mState == M_TOP) {
    if (scanner::scanningAll()) snprintf(sc, sizeof sc, "SCANNING...");
    else snprintf(sc, sizeof sc, "%d OF %d KEPT", min(scanner::scores(), player::count()), player::count());
    MenuTile top[3] = {{"SCAN CARD", sc, IC_VIS}, {"SETTINGS", "", IC_SET}, {"INFO", "", IC_INFO}};
    menuDraw("MENU", top, 3, mSel, mSlide, t);
  } else if (mState == M_SET) {
    int r = (int)player::repeat();
    snprintf(v[0], 24, "%s", player::shuffle() ? "ON" : "OFF");
    snprintf(v[1], 24, "%s", r == 1 ? "ONE SONG" : r == 2 ? "OFF" : "ALL SONGS");
    snprintf(v[2], 24, "%s", labels ? "SHOWN" : "HIDDEN");
    snprintf(v[3], 24, "%s", paper ? "DARK ON LIGHT" : "LIGHT ON DARK");
    snprintf(v[4], 24, "%s", rot ? "UPSIDE DOWN" : "NORMAL");
    snprintf(v[5], 24, "%s", leftIsBoot() ? "BOOT IS LEFT" : "KEY IS LEFT");
    snprintf(v[6], 24, "%s", h12 ? "12 HOURS" : "24 HOURS");
    if (sleepUntil) snprintf(v[7], 24, "%d MIN LEFT", sleepLeft());
    else snprintf(v[7], 24, "OFF");
    MenuTile set[SET_N] = {{"SHUFFLE", v[0], IC_SHUFFLE}, {"REPEAT", v[1], IC_REPEAT}, {"NOTE NAMES", v[2], IC_INFO},
                           {"COLOURS", v[3], IC_PAPER}, {"SCREEN", v[4], IC_ROTATE}, {"BUTTONS", v[5], IC_BUTTONS},
                           {"CLOCK", v[6], IC_CLOCK}, {"SLEEP TIMER", v[7], IC_SLEEP}};
    menuDraw("MENU > SETTINGS", set, SET_N, mSel, mSlide, t);
  } else {
    static char l[13][48];
    char bat[40], st[40];
    battery::describe(bat, sizeof bat);
    scanner::status(st, sizeof st);
    const score::Score* s = scanner::lock();
    if (s && s->done) snprintf(l[3], 48, "THIS SONG ... PLANNED, %d:%02d EXACT", (int)s->duration / 60, (int)s->duration % 60);
    else if (s) snprintf(l[3], 48, "THIS SONG ... SCANNED %d S", (int)s->scanned);
    else snprintf(l[3], 48, "THIS SONG ... NOT YET");
    if (s) snprintf(l[4], 48, "  %d BEATS (%d BPM), %d NOTES", s->nBeats, (int)(s->bpm + 0.5f), s->nNotes);
    else l[4][0] = 0;
    scanner::unlock();
    snprintf(l[0], 48, "WORLD.EXE %s  (C) error.blue", WORLD_VERSION);
    snprintf(l[1], 48, "CARD ........ %s", player::card());
    snprintf(l[2], 48, "SCORES KEPT . %d (/WORLD)", scanner::scores());
    snprintf(l[5], 48, "SCANNER ..... %.30s", st[0] ? st : "RESTING");
    snprintf(l[6], 48, "CITY ........ %d BUILDINGS, %d MACHINES", worldBuildings(), worldMachines());
    snprintf(l[7], 48, "BATTERY ..... %.30s", bat);
    snprintf(l[8], 48, "BUTTONS: LEFT = %s, RIGHT = %s", leftIsBoot() ? "BOOT" : "KEY", leftIsBoot() ? "KEY" : "BOOT");
    snprintf(l[9], 48, "  CLICK L / R ..... VOLUME - / +");
    snprintf(l[10], 48, "  DOUBLE L / R .... BACK / NEXT SONG");
    snprintf(l[11], 48, "  HOLD R .......... PLAY / PAUSE");
    snprintf(l[12], 48, "  HOLD L .......... MENU");
    const char* lines[13] = {l[0], l[1], l[2], l[3], l[4], l[5], l[6], l[7], l[8], l[9], l[10], l[11], l[12]};
    pageDraw("MENU > INFO", lines, 13);
  }
}

static void toastDraw() {
  float age = (millis() - toastAt) / 1000.0f;
  if (!toast[0] || age > 1.6f) return;
  int w = (int)strlen(toast) * 8 + 16, x = (gfx::W - w) / 2, y = gfx::H - 58;
  gfx::fill(x, y, w, 16, true);
  gfx::rect(x - 1, y - 1, w + 2, 18, false);
  gfx::textSmall(x + 8, y + 4, toast, false);
}

// ---------------------------------------------------------------- start
static void bootScreen(const char* const* lines, int n) {
  gfx::clear(false);
  for (int i = 0; i < n; i++) gfx::text(0, i, lines[i]);
  rlcd::show(paper, rot);
}

void setup() {
  Serial.setRxBufferSize(16384);  // (1.1: songs over USB come in 4 KB pieces, two on the way)
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  pinMode(PIN_KEY, INPUT_PULLUP);
  prefs.begin("world", false);
  paper = prefs.getBool("paper", false);
  rot = prefs.getBool("rot", false);
  swapBtn = prefs.getBool("swap", false);
  h12 = prefs.getBool("h12", false);
  labels = prefs.getBool("labels", false);
  tzStr = prefs.getString("tz", "");
  if (!tzStr.length()) {
    Preferences cp;
    if (cp.begin("clock", true)) { tzStr = cp.getString("tz", ""); cp.end(); }
  }
  if (!tzStr.length()) tzStr = DEFAULT_TZ;
  applyTz();
  snprintf(savedPath, sizeof savedPath, "%s", prefs.getString("path", "").c_str());

  rlcd::begin(20000000);
  battery::begin(PIN_BAT);
  const char* lines[14];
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
  bootScreen(lines, n);
  worldBegin();  // the planet's map, the 3D table, the plots
  lines[n++] = "PLANET ..................... OK";
  scanner::begin();
  static char scoreLine[48];
  delay(50);
  snprintf(scoreLine, sizeof scoreLine, "SCANNER ........... %d SCORES", scanner::scores());
  lines[n++] = scoreLine;
  lines[n++] = "";
  lines[n++] = "C:\\>WORLD.EXE";
  bootScreen(lines, n);
  delay(400);

  int idx = savedPath[0] ? player::find(savedPath) : -1;
  if (player::count() > 0) {
    if (idx >= 0) {
      player::play(idx, prefs.getFloat("pos", 0));
      if (!prefs.getBool("playing", true)) player::pause(true);
    } else {
      player::play(0);
    }
  }
  Serial.println("RLCD-WORLD " WORLD_VERSION " READY");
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
  if (dt > 0.2f) dt = 0.2f;
  t += dt;

  player::Now n;
  player::now(n);
  player::sound(a);
  if (n.changes != lastChanges) {
    lastChanges = n.changes;
    scanner::songChanged(n.index, n.duration);
    printNow(Serial);
    saveState();
  }
  if (n.playing && millis() - lastSave > 20000) {
    lastSave = millis();
    saveState();
  }
  if (sleepUntil && (int32_t)(millis() - sleepUntil) >= 0) {
    sleepUntil = 0;
    sleepMin = 0;
    if (n.playing && !n.paused) { player::pause(true); saveState(); }
    say("SLEEP: GOOD NIGHT");
  }
  if (mState != M_OFF && millis() - mAt > 30000) menuClose();
  mSlide *= expf(-dt * 14.0f);
  if (fabsf(mSlide) < 0.01f) mSlide = 0;

  if (mState == M_OFF) {
    WorldInfo w;
    w.title = n.title[0] ? n.title : (n.index < 0 ? player::card() : n.file);
    w.artist = n.artist;
    w.elapsed = n.elapsed;
    w.duration = n.duration;
    w.playing = n.playing;
    w.paused = n.paused;
    w.labels = labels;
    w.h12 = h12;
    struct timeval tv;
    gettimeofday(&tv, nullptr);
    w.clockValid = timeValid || tv.tv_sec > 1600000000;
    if (w.clockValid) {
      struct tm lt;
      localtime_r(&tv.tv_sec, &lt);
      w.hour = lt.tm_hour;
      w.min = lt.tm_min;
    }
    static char st[48];
    scanner::status(st, sizeof st);
    w.scanLine = st;
    const score::Score* s = scanner::lock();
    worldSetScore(s);
    worldDraw(w, a, n.elapsed, t, dt);
    worldSetScore(nullptr);
    scanner::unlock();
  } else {
    menuShow(t);
  }
  toastDraw();
  rlcd::show(paper, rot);

  uint32_t spent = (micros() - nowUs) / 1000;  // up to about 30 frames a second
  if (spent < 33) delay(33 - spent);
}
