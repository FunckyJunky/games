// RLCD-MP3 (MP3.EXE): an MP3 player for the Waveshare ESP32-S3-RLCD-4.2. Songs from the TF card, on the board's speaker.
// Flash it from Chrome at error.blue/rlcd; that page also lists the songs, plays them, sets the volume and the time.
//
// Card:    FAT32 (or exFAT), MP3 files anywhere on it (folders too), sorted by path. Titles from the ID3 tags, else from
//          the file name ("Artist - Title.mp3"). Put the card in before switching on (or RESCAN).
// Views:   DOT MATRIX (an LED dot panel: big clock, seconds, spectrum, the song running past), DOS (block clock,
//          spectrum window, C:\MUSIC> line), CASSETTE (a C-90 to scale, the reels turning, the tape going across),
//          TAPE DECK (smoked door, VU meters, rolling counter, VFD, LED meters, piano keys), TURNTABLE (the record
//          turning at 33 1/3, the label with the title, the tone arm in the groove where the song is); 1.9 (views2.cpp):
//          VU METERS, SPECTRUM (LED analyzer), OSCILLOSCOPE, REEL TO REEL, SPEAKER, SPECTROGRAM; 2.0 (views3.cpp), 3D,
//          each its own way: SKYLINE, SCULPTURE, PLANET, CRYSTAL; and the notes heard (notes.cpp): NOTES, COMETS.
// Buttons: (1.9) the board has three: BOOT, PWR and KEY. PWR only switches the board on and off (the chip cannot read
//          it), so LEFT and RIGHT are BOOT and KEY (KEY and BOOT when the screen is upside down; SWAP turns it round).
//          LEFT click = volume down, RIGHT click = volume up, LEFT double = the song before, RIGHT double = next song,
//          hold RIGHT = play / pause, hold LEFT = MENU.
//          MENU: LEFT / RIGHT = move along the row, hold RIGHT = choose, hold LEFT = back. VISUALIZER shows each one
//          live; SETTINGS: shuffle, repeat, colours, screen upside down, swap buttons, 12/24 h clock, sleep timer; INFO.
//          The alarm ringing: LEFT = snooze, RIGHT = stop.
// USB:     115200 baud, one command per line: HELLO, LIST, PLAY [n], PAUSE, RESUME, TOGGLE, NEXT, PREV, SEEK <0-100>,
//          VOL <0-100>, VIEW <1-5>, PAPER 0|1, SHUFFLE 0|1, REPEAT ALL|ONE|OFF, H12 0|1, RESCAN, TZ <rule>, TIME <unix>,
//          NOW, INFO; 1.2: PLAY </path>, LIST <from> <count> (with sizes), DEL <path>, REN <path><TAB><name>, WIFI <name><TAB><password> / WIFI OFF, SCAN,
//          NET, CODE [NEW]; 1.5: ALARMS, ALARM ... (the alarm clock, see alarms.h); 1.9: ROT 0|1 (upside down),
//          SWAP 0|1 (the buttons the other way round), SLEEP <minutes> (0 = off: pause the music after that time);
//          2.1: UPLOAD <bytes> <crc32 hex> <name.mp3> (over USB only): a song onto the card (/MUSIC). The board says READY,
//          takes the file's bytes as they are, says A <bytes so far> after every 4 KB (the page keeps at most 8 KB on
//          the way), and at the end OK UPLOAD </MUSIC/name.mp3> (its CRC-32 matched) or ERR UPLOAD <why>.
// WiFi:    (1.2, net.cpp) with WiFi the board keeps a link to error.blue, and error.blue/rlcd reaches it from anywhere
//          with its LINK CODE: the same commands (1.9: no uploads over WiFi; 2.1: songs go on over USB).
// Time:    the board's PCF85063 clock chip (as CLOCK.EXE; SET TIME on error.blue/rlcd sets it, and CLOCK.EXE's zone).
//
// Board: ESP32S3 Dev Module, USB CDC On Boot: Enabled, Flash Size: 16MB, PSRAM: OPI,
//        Partition Scheme: 16M Flash (3MB APP/9.9MB FATFS). Library: arduino-libhelix (pschatzmann).
#include <Arduino.h>
#include <Preferences.h>
#include <Wire.h>
#include "esp_sntp.h"
#include <sys/time.h>
#include <time.h>
#include "alarms.h"
#include "art.h"
#include "battery.h"
#include "gfx.h"
#include "menu.h"
#include "net.h"
#include "player.h"
#include "rlcd.h"
#include "views.h"

#define MP3_VERSION "2.1"

static const int PIN_SDA = 13, PIN_SCL = 14, PIN_BAT = 4, PIN_BOOT = 0, PIN_KEY = 18;
static const uint8_t RTC_ADDR = 0x51;
static const char* DEFAULT_TZ = "CET-1CEST,M3.5.0,M10.5.0/3";

static Preferences prefs;
static String tzStr;
static int view = V_DOTS;
static bool paper = false, h12 = false, haveRtc = false, timeValid = false;
static bool rot = false, swapBtn = false;      // 1.9: the screen upside down; the buttons the other way round
static uint32_t sleepUntil = 0;                // 1.9: the sleep timer (millis), 0 = off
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
// LIST: every song, SONG n|path. LIST <from> <count> (error.blue/rlcd over WiFi): those, SONG n|path|KB.
// Then END LIST <songs> <list changes> <free MB> <card MB>.
static void listSongs(Print& o, int from = 0, int cnt = 0) {
  char nm[300];
  int total = player::count();
  bool sizes = cnt > 0;
  int a = sizes ? max(0, from - 1) : 0, z = sizes ? min(total, a + cnt) : total;
  for (int i = a; i < z; i++) {
    player::path(i, nm, sizeof nm);
    if (sizes) o.printf("SONG %d|%s|%u\n", i + 1, nm, (unsigned)(player::fileSize(i) >> 10));
    else o.printf("SONG %d|%s\n", i + 1, nm);
  }
  o.printf("END LIST %d %u %u %u\n", total, (unsigned)player::listChanges(), (unsigned)(player::cardFree() >> 20),
           (unsigned)(player::cardTotal() >> 20));
}
static void printNow(Print& o) {
  player::Now n;
  player::now(n);
  o.printf("NOW %d|%d|%s|%s|%s|%.1f|%.1f|%d|%d|%d|%d|%s\n", n.index + 1, n.total, n.title, n.artist, n.album, n.elapsed,
                n.duration, n.playing, n.paused, player::vol(), view + 1, viewName(view));
}

// ---------------------------------------------------------------- songs over USB (2.1)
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
  String raw = s;                                // (WIFI keeps its password exactly as sent)
  while (raw.length() && raw[0] == ' ') raw.remove(0, 1);
  s.trim();
  if (!s.length()) return;
  int sp = s.indexOf(' ');
  String c = sp < 0 ? s : s.substring(0, sp);
  String arg = sp < 0 ? String() : s.substring(sp + 1);
  arg.trim();
  c.toUpperCase();
  char b[48];
  if (c == "HELLO" || c == "VER" || c == "?") {
    o.println("RLCD-MP3 " MP3_VERSION);
  } else if (c == "LIST") {
    int sp2 = arg.indexOf(' ');
    if (arg.length()) listSongs(o, arg.toInt(), sp2 > 0 ? arg.substring(sp2 + 1).toInt() : 300);
    else listSongs(o);
  } else if (c == "PLAY") {                      // PLAY <n> / PLAY </path/of/the.mp3> (1.2) / PLAY: go on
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
  } else if (c == "VIEW" || c == "MODE") {
    int v = arg.toInt();
    if (v < 1 || v > V_COUNT) { o.println("ERR VIEW"); return; }
    view = v - 1;
    prefs.putInt("view", view);
    say(viewName(view));
    o.printf("OK VIEW %d %s\n", view + 1, viewName(view));
  } else if (c == "PAPER") {
    paper = arg.toInt() != 0;
    prefs.putBool("paper", paper);
    o.println("OK PAPER");
  } else if (c == "ROT" || c == "ROTATE") {     // 1.9: the screen upside down (the buttons follow)
    rot = arg.toInt() != 0;
    prefs.putBool("rot", rot);
    say(rot ? "UPSIDE DOWN" : "SCREEN NORMAL");
    o.printf("OK ROT %d\n", rot);
  } else if (c == "SWAP") {                      // 1.9: LEFT and RIGHT the other way round
    swapBtn = arg.toInt() != 0;
    prefs.putBool("swap", swapBtn);
    say(leftIsBoot() ? "BOOT = LEFT" : "KEY = LEFT");
    o.printf("OK SWAP %d\n", swapBtn);
  } else if (c == "SLEEP") {                     // 1.9: pause the music after so many minutes (0 = off)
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
    o.printf("INFO v=%s view=%d views=%d paper=%d rot=%d swap=%d sleep=%d vol=%d shuffle=%d repeat=%d h12=%d card=%s "
             "speaker=%s rtc=%d time=%d heap=%u psram=%u\n",
                  MP3_VERSION, view + 1, (int)V_COUNT, paper, rot, swapBtn, sleepLeft(), player::vol(), player::shuffle(),
                  (int)player::repeat(), h12, player::card(), player::speaker(), haveRtc, timeValid, (unsigned)ESP.getFreeHeap(),
                  (unsigned)ESP.getFreePsram());
    o.printf("SONG %d/%d %s | %s | %s | %.0f/%.0f s | %d kbps %d Hz %d ch\n", n.index + 1, n.total, n.title, n.artist,
                  n.album, n.elapsed, n.duration, n.kbps, n.rate, n.chans);
    battery::describe(b, sizeof b);
    o.printf("BATTERY %s\n", b);
    net::status(o);
  } else if (c == "ALARMS") {                    // the alarm clock (alarms.h)
    alm::list(o);
  } else if (c == "ALARM") {
    alm::command(arg, o);
  } else if (c == "UPLOAD") {                    // 2.1: UPLOAD <bytes> <crc32 hex> <name.mp3>: a song over USB onto the card
    if (&o != &Serial) { o.println("ERR UPLOAD ONLY OVER USB"); return; }
    usbUpload(arg, o);
  } else if (c == "DEL") {                       // DEL <path>: delete that song from the card
    if (!arg.length()) { o.println("ERR DEL no path"); return; }
    if (player::remove(arg.c_str())) { say("SONG DELETED"); o.printf("OK DEL %s\n", arg.c_str()); }
    else o.printf("ERR DEL %s\n", arg.c_str());
  } else if (c == "REN") {                       // REN <path><TAB><new name>: a new name, in the same folder
    int tab = arg.indexOf('\t');
    if (tab < 0) { o.println("ERR REN path<TAB>name"); return; }
    String from = arg.substring(0, tab), to = arg.substring(tab + 1);
    char np[300];
    if (player::rename(from.c_str(), to.c_str(), np, sizeof np)) { say("RENAMED"); o.printf("OK REN %s\n", np); }
    else o.printf("ERR REN %s\n", from.c_str());
  } else if (c == "WIFI") {                      // WIFI <name><TAB><password>  /  WIFI OFF
    if (arg == "OFF" || arg == "FORGET") {
      net::setWifi("", "");
      o.println("WIFI: off (MP3.EXE's own forgotten; what other programs saved still counts)");
      return;
    }
    String a2 = raw.substring(raw.indexOf(' ') + 1);
    int tab = a2.indexOf('\t');
    String nm = tab < 0 ? a2 : a2.substring(0, tab), pw = tab < 0 ? String() : a2.substring(tab + 1);
    nm.trim();
    if (!nm.length()) { o.println("WIFI: ERR no name"); return; }
    net::setWifi(nm, pw);
    say("JOINING WIFI");
    o.printf("WIFI: saved, joining %s (code %s)\n", nm.c_str(), net::code());
  } else if (c == "SCAN") {
    say("SCANNING WIFI...");
    net::scan(o);
  } else if (c == "NET") {
    net::status(o);
  } else if (c == "CODE") {                      // CODE: the link code; CODE NEW: a new one (pages must type it again)
    arg.toUpperCase();
    if (arg == "NEW") { net::newCode(); say("NEW LINK CODE"); }
    o.printf("CODE %s\n", net::code());
  } else {
    o.println("ERR ?");
  }
}

// what a command prints, for a page over WiFi
class StrOut : public Print {
 public:
  String s;
  size_t write(uint8_t c) override { s += (char)c; return 1; }
  size_t write(const uint8_t* b, size_t n) override { s.concat((const char*)b, n); return n; }
};
// what plays, to the open pages (when it changes, and now and then while it plays)
static void nowToPages() {
  if (net::state() != net::LINKED || net::pages() <= 0) return;
  StrOut o;
  printNow(o);
  net::event(o.s);
}
// the time from the internet once the board is on WiFi (and into the clock chip), for the clock and the alarms
static void pollTime() {
  static bool asked = false, done = false;
  static uint32_t lastCheck = 0;
  if (done || net::state() < net::LINKING || millis() - lastCheck < 1000) return;
  lastCheck = millis();
  if (!asked) { configTzTime(tzStr.c_str(), "pool.ntp.org", "time.google.com"); asked = true; return; }
  if (sntp_get_sync_status() != SNTP_SYNC_STATUS_COMPLETED) return;
  time_t t = time(nullptr);
  if (t < 1600000000) return;
  if (haveRtc) rtcWrite(t);
  timeValid = true;
  done = true;
  Serial.println("TIME: from the internet");
}

// commands from error.blue/rlcd over WiFi: run here, as if they came over USB
static void pollNet() {
  static int r;
  static char line[400];
  for (int k = 0; k < 2 && net::nextCmd(r, line, sizeof line); k++) {
    StrOut o;
    handleLine(String(line), o);
    net::reply(r, o.s);
  }
  char b[48];
  if (net::news(b, sizeof b)) say(b);
  if (alm::news(b, sizeof b)) {                  // the alarm rang / snoozed / stopped: the pages show it
    Serial.println(b);
    net::event(b);
  }
  static uint32_t lastLc = 0;
  if (player::listChanges() != lastLc) {
    lastLc = player::listChanges();
    if (net::state() == net::LINKED && net::pages() > 0) {
      char e[48];
      snprintf(e, sizeof e, "LIST CHANGED %u %d", (unsigned)lastLc, player::count());
      net::event(e);
    }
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
// returns 1 click, 2 double click, 3 hold (once, at 600 ms), 4 still held (every 400 ms after that).
// fast: a click straight away (no waiting to see if it becomes a double click), for moving through the menu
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

// ---------------------------------------------------------------- the menu (1.9, menu.h)
enum { M_OFF, M_TOP, M_VIS, M_SET, M_INFO };
static int mState = M_OFF, mSel = 0, mVis = 0;
static float mSlide = 0;
static uint32_t mAt = 0;
static const int SET_N = 7;
static const int SLEEPS[] = {0, 15, 30, 60, 90};

static void menuClose() { mState = M_OFF; }

static void settingApply(int i) {
  switch (i) {
    case 0: player::setShuffle(!player::shuffle()); prefs.putBool("shuffle", player::shuffle()); break;
    case 1: { int r = ((int)player::repeat() + 1) % 3; player::setRepeat((player::Repeat)r); prefs.putInt("repeat", r); break; }
    case 2: paper = !paper; prefs.putBool("paper", paper); break;
    case 3: rot = !rot; prefs.putBool("rot", rot); break;
    case 4: swapBtn = !swapBtn; prefs.putBool("swap", swapBtn); break;
    case 5: h12 = !h12; prefs.putBool("h12", h12); break;
    case 6: {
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
        if (mSel == 0) { mState = M_VIS; mVis = view; mSlide = 0; }
        else if (mSel == 1) { mState = M_SET; mSel = 0; mSlide = 0; }
        else mState = M_INFO;
      }
      break;
    case M_VIS:
      if (dir) { mVis = (mVis + dir + V_COUNT) % V_COUNT; mSlide = (float)dir; }
      if (back) { mState = M_TOP; mSel = 0; mSlide = 0; }
      if (choose) {
        view = mVis;
        prefs.putInt("view", view);
        say(viewName(view));
        menuClose();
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
  if (alm::ringing()) {                          // the alarm: LEFT snoozes, RIGHT stops it
    menuClose();
    if (L >= 1 && L <= 3) { alm::snooze(); say("SNOOZE"); }
    if (R >= 1 && R <= 3) { alm::stop(); say("ALARM OFF"); }
    return;
  }
  if (alm::snoozing() && R == 1 && mState == M_OFF) { alm::stop(); say("ALARM OFF"); return; }  // RIGHT while it snoozes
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

static void menuShow(const Song& s, const Clock& c, const AudioFrame& a, float t, float dt) {
  static char v[SET_N][24], vis[24];
  if (mState == M_VIS) {
    viewDraw(mVis, s, c, a, t, dt);
    pickerDraw(viewName(mVis), mVis, V_COUNT, mSlide, t);
  } else if (mState == M_TOP) {
    snprintf(vis, sizeof vis, "%s", viewName(view));
    MenuTile top[3] = {{"VISUALIZER", vis, IC_VIS}, {"SETTINGS", "", IC_SET}, {"INFO", "", IC_INFO}};
    menuDraw("MENU", top, 3, mSel, mSlide, t);
  } else if (mState == M_SET) {
    int r = (int)player::repeat();
    snprintf(v[0], 24, "%s", player::shuffle() ? "ON" : "OFF");
    snprintf(v[1], 24, "%s", r == 1 ? "ONE SONG" : r == 2 ? "OFF" : "ALL SONGS");
    snprintf(v[2], 24, "%s", paper ? "DARK ON LIGHT" : "LIGHT ON DARK");
    snprintf(v[3], 24, "%s", rot ? "UPSIDE DOWN" : "NORMAL");
    snprintf(v[4], 24, "%s", leftIsBoot() ? "BOOT IS LEFT" : "KEY IS LEFT");
    snprintf(v[5], 24, "%s", h12 ? "12 HOURS" : "24 HOURS");
    if (sleepUntil) snprintf(v[6], 24, "%d MIN LEFT", sleepLeft());
    else snprintf(v[6], 24, "OFF");
    MenuTile set[SET_N] = {{"SHUFFLE", v[0], IC_SHUFFLE}, {"REPEAT", v[1], IC_REPEAT}, {"COLOURS", v[2], IC_PAPER},
                           {"SCREEN", v[3], IC_ROTATE}, {"BUTTONS", v[4], IC_BUTTONS}, {"CLOCK", v[5], IC_CLOCK},
                           {"SLEEP TIMER", v[6], IC_SLEEP}};
    menuDraw("MENU > SETTINGS", set, SET_N, mSel, mSlide, t);
  } else {
    static char l[12][48];
    char bat[40];
    battery::describe(bat, sizeof bat);
    int mins = 0, nx = alm::next(mins);
    snprintf(l[0], 48, "MP3.EXE %s  (C) error.blue", MP3_VERSION);
    snprintf(l[1], 48, "CARD ........ %s", player::card());
    snprintf(l[2], 48, "BATTERY ..... %.30s", bat);
    if (net::state() == net::NOWIFI) snprintf(l[3], 48, "WIFI ........ NOT SET");
    else snprintf(l[3], 48, "WIFI ........ %.14s %s", net::wifiName(), net::state() == net::LINKED ? "(ONLINE)" : "(...)");
    snprintf(l[4], 48, "LINK CODE ... %s", net::code());
    if (nx >= 0) {
      const alm::Alarm& al = alm::get(nx);
      snprintf(l[5], 48, "NEXT ALARM .. %02d:%02d (IN %d:%02d)", al.t / 60, al.t % 60, mins / 60, mins % 60);
    } else snprintf(l[5], 48, "NEXT ALARM .. NONE");
    if (sleepUntil) snprintf(l[6], 48, "SLEEP TIMER . %d MIN LEFT", sleepLeft());
    else snprintf(l[6], 48, "SLEEP TIMER . OFF");
    snprintf(l[7], 48, "BUTTONS: LEFT = %s, RIGHT = %s", leftIsBoot() ? "BOOT" : "KEY", leftIsBoot() ? "KEY" : "BOOT");
    snprintf(l[8], 48, "  CLICK L / R ..... VOLUME - / +");
    snprintf(l[9], 48, "  DOUBLE L / R .... BACK / NEXT SONG");
    snprintf(l[10], 48, "  HOLD R .......... PLAY / PAUSE");
    snprintf(l[11], 48, "  HOLD L .......... MENU");
    const char* lines[13] = {l[0], l[1], l[2], l[3], l[4], l[5], l[6], "", l[7], l[8], l[9], l[10], l[11]};
    pageDraw("MENU > INFO", lines, 13);
  }
}

// ---------------------------------------------------------------- start

static void bootScreen(const char* const* lines, int n) {
  gfx::clear(false);
  for (int i = 0; i < n; i++) gfx::text(0, i, lines[i]);
  rlcd::show(paper, rot);
}

void setup() {
  Serial.setRxBufferSize(16384);  // (2.1: songs over USB come in 4 KB pieces, two on the way)
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  pinMode(PIN_KEY, INPUT_PULLUP);
  prefs.begin("mp3", false);
  view = prefs.getInt("view", V_DOTS) % V_COUNT;
  paper = prefs.getBool("paper", false);
  rot = prefs.getBool("rot", false);
  swapBtn = prefs.getBool("swap", false);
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
  art::begin();                                  // the songs' covers, for the cassette
  alm::begin();                                  // the alarm clock
  net::begin(MP3_VERSION);
  static char wifiLine[48], codeLine[48];
  snprintf(wifiLine, sizeof wifiLine, "WIFI ......... %.17s", net::state() == net::NOWIFI ? "NOT SET (USB)" : net::wifiName());
  snprintf(codeLine, sizeof codeLine, "LINK CODE .......... %s", net::code());
  lines[n++] = wifiLine;
  lines[n++] = codeLine;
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
  pollNet();
  pollButtons();
  battery::update();
  pollTime();
  alm::tick(timeValid);

  uint32_t nowUs = micros();
  float dt = (nowUs - lastUs) / 1e6f;
  lastUs = nowUs;
  t += dt;

  player::Now n;
  player::now(n);
  player::sound(a);
  if (n.changes != lastChanges) {
    lastChanges = n.changes;
    printNow(Serial);
    saveState();
    nowToPages();
  }
  {                                              // play / pause / volume for the pages, and the time every 10 s
    static int lastState = -1, lastVol = -1;
    static uint32_t lastEv = 0;
    int stt = n.playing ? (n.paused ? 2 : 1) : 0;
    if (stt != lastState || player::vol() != lastVol || (n.playing && !n.paused && millis() - lastEv > 10000)) {
      lastState = stt; lastVol = player::vol(); lastEv = millis();
      nowToPages();
    }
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
  const int shown = mState == M_VIS ? mVis : view;
  if (shown == V_CASSETTE && n.index >= 0) {     // the cover on the cassette's label (when the song has one)
    art::want(n.changes, n.index, n.artOff, n.artLen, n.artType);
    const uint8_t* ap = nullptr;
    if (art::get(n.changes, ap)) { s.art = ap; s.artN = art::ART_N; }
  }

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

  // the sleep timer: the music pauses when it runs out
  if (sleepUntil && (int32_t)(millis() - sleepUntil) >= 0) {
    sleepUntil = 0;
    sleepMin = 0;
    if (n.playing && !n.paused) { player::pause(true); saveState(); }
    say("SLEEP: GOOD NIGHT");
  }
  if (mState != M_OFF && millis() - mAt > 30000) menuClose();  // left alone for 30 s: back to the music
  mSlide *= expf(-dt * 14.0f);
  if (fabsf(mSlide) < 0.01f) mSlide = 0;
  if (mState == M_OFF) viewDraw(view, s, c, a, t, dt);
  else menuShow(s, c, a, t, dt);
  if (alm::ringing() || alm::snoozing()) {        // the alarm: over whatever view
    const alm::Alarm& al = alm::get(alm::which());
    char hm[12];
    int hh = al.t / 60, mm = al.t % 60;
    if (h12) snprintf(hm, sizeof hm, "%d:%02d %s", hh % 12 ? hh % 12 : 12, mm, hh < 12 ? "AM" : "PM");
    else snprintf(hm, sizeof hm, "%02d:%02d", hh, mm);
    alarmDraw(hm, n.title, alm::snoozing(), alm::snoozeLeft(), t);
  }
  toastDraw(toast, (millis() - toastAt) / 1000.0f);
  rlcd::show(paper, rot);

  uint32_t spent = (micros() - nowUs) / 1000;  // about 30 frames a second
  if (spent < 33) delay(33 - spent);
}
