// NOTIFY MATRIX 1.4: your iPhone's notifications as 3D word art on a 16x16 LED panel.
// ESP32-C3 0.42" OLED board + 16x16 WS2812B panel (DIN on GPIO3). Install it in Chrome at error.blue/c3/flash
// (INSTALL NOTIFY MATRIX); its settings are on that page too (over the same USB cable).
//
//  - Bluetooth: pair it once with the iPhone (Settings > Bluetooth > NOTIFY MATRIX > Pair, then Allow notifications).
//    The iPhone then sends every notification it shows (Apple Notification Center Service): app, who, the text.
//    No WiFi, no app.
//  - The panel: each new notification becomes 3D word art (notify_art.h): the app's icon spins in as a solid block,
//    then who sent it and the message in one of six 3D styles (BLOCKS, DRUM, WAVE, TWIST, ZOOM, FLIP; AUTO picks).
//    Calls ring (a shaking handset, the caller's name) until answered or declined. In between: a clock, the number
//    of new notifications, slow stars, nothing, or a FIRE (fire.h: campfire, fireplace, candle, 3 candles and more) with a
//    burn timer: lit for a time you set, it burns down as the time runs out, ends as glowing coals, then all black.
//    FED BY NOTIFICATIONS: a notification lights it, each further one throws wood on and adds time; when the time is
//    up but new ones still wait on the phone, embers or a small fire stay until they are read. Lit from cold by the first
//    one, it can start weak: it smoulders and smokes, small flames struggle, then it takes hold.
//    THE iPHONE: it can light when the iPhone connects, and go out (in 20 s, or as set) when the connection breaks.
//  - The OLED: the notification in plain text (Latin and Cyrillic), the link to the phone, the time.
//  - BOOT: click = turn the picture 90 degrees, double-click = show the last notification again,
//    triple-click = next style, hold 2 s = mute / unmute (do not disturb). Once the fire is out: click = light it again.
//  - USB (115200, one command a line, used by error.blue/c3/flash): @GET, @SET k=v ..., @TEST cat|bundle|app|who|text,
//    @CALL name, @REPLAY, @STOP, @APPS, @MUTE bundle 0|1, @NAME text, @INFO, @LIVE 0|1, @CORNERS, @FORGET,
//    @DEFAULTS, @RESTART, @PING, @FIRE LIGHT [min] | OUT | OFF | ADD min | WOOD 0-7 | POKE | BLOW ms | MM. Answers start with @ too (@CFG {...}, @INFO {...}, @APPS [...], @F <picture>).
// Libraries: FastLED, U8g2, NimBLE-Arduino 2.x. Board: ESP32C3 Dev Module, USB CDC On Boot: Enabled,
// Partition Scheme: Minimal SPIFFS (as the installer, so the board keeps its saved settings).
#include <Arduino.h>
#include <FastLED.h>
#include <U8g2lib.h>
#include <Preferences.h>
#include <NimBLEDevice.h>
#include <stddef.h>
#include "notify_art.h"
#include "fire.h"
#include "ancs.h"
#include "inbox.h"

#define FW_VERSION "1.4"
#define LED_PIN   3          // the panel's DIN
#define BTN       9          // BOOT, pressed = LOW
#define BLUE_LED  8          // the board's blue LED, lit when LOW
#define FRAME_MS  33
#define QMAX      6          // notifications waiting their turn

using na::cfg;
CRGB leds[256];
uint16_t xyMap[16][16];      // picture (x, y) -> LED number in the chain
uint8_t gammaLut[1024];
U8G2_SSD1306_72X40_ER_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, /*SCL*/ 6, /*SDA*/ 5);
char btName[25] = "NOTIFY MATRIX";
char muted[640] = "";        // muted apps: bundle ids, one a line

// ---------------------------------------------------------------- settings (saved on the board, "c3notify")
uint32_t saveAt = 0, cornersUntil = 0, rotNoteUntil = 0, styleNoteUntil = 0, dndNoteUntil = 0, restartAt = 0;
bool dnd = false;            // muted with BOOT (until unmuted or a restart)

void rebuildMap() {
  for (int y0 = 0; y0 < 16; y0++)
    for (int x0 = 0; x0 < 16; x0++) {
      int x = x0, y = y0;
      for (uint8_t r = 0; r < (cfg.rot & 3); r++) { int t = x; x = 15 - y; y = t; }   // a quarter turn clockwise
      if (cfg.orient & 4) { int s = x; x = y; y = s; }
      if (cfg.orient & 1) x = 15 - x;
      if (cfg.orient & 2) y = 15 - y;
      if (y & 1) x = 15 - x;                                                         // serpentine rows
      xyMap[y0][x0] = (uint16_t)(y * 16 + x);
    }
}

struct KeyDef { const char *k; uint8_t off, wide, fire; int lo, hi; };
#define K8(n, f, lo, hi) { n, (uint8_t)offsetof(na::Cfg, f), 0, 0, lo, hi }
#define K16(n, f, lo, hi) { n, (uint8_t)offsetof(na::Cfg, f), 1, 0, lo, hi }
#define F8(n, f, lo, hi) { n, (uint8_t)offsetof(fs::FireSet, f), 0, 1, lo, hi }
#define F16(n, f, lo, hi) { n, (uint8_t)offsetof(fs::FireSet, f), 1, 1, lo, hi }
static const KeyDef KEYS[] = {
  K8("style", style, 0, 6), K8("amask", autoMask, 0, 127), K8("speed", speed, 1, 10), K8("rep", repeats, 1, 5),
  K8("intro", intro, 0, 2), K8("colors", colors, 0, 9), K8("depth", depth, 0, 4), K8("motion", motion, 1, 10),
  K8("back", backdrop, 0, 2), K8("bold", bold, 0, 1), K8("glint", glint, 0, 1), K8("show", show, 0, 3),
  K16("maxch", maxChars, 20, 400), K8("idle", idle, 0, 4), K8("ibright", idleBright, 0, 100), K8("bright", bright, 10, 255),
  K16("maxma", maxMa, 300, 1500), K8("rot", rot, 0, 3), K8("orient", orient, 0, 7), K8("quiet", quiet, 0, 1),
  K8("qfrom", quietFrom, 0, 23), K8("qto", quietTo, 0, 23), K8("qbright", quietBright, 0, 100), K16("cats", cats, 0, 4095),
  K8("silent", skipSilent, 0, 1), K8("calls", calls, 0, 1), K8("oled", oled, 0, 1), K8("oflip", oledFlip, 0, 1),
  K8("led", led, 0, 1), K8("h24", h24, 0, 1),
  // the FIRE (fire.h FireSet)
  F8("fscene", scene, 0, 10), F8("fcolor", fcolor, 0, 13), F8("fheight", flame, 1, 10), F8("fsparks", embers, 0, 10),
  F8("fflicker", flicker, 1, 10), F8("fwind", wind, 0, 10), F8("fglow", glow, 0, 10), F8("fbright", fbright, 1, 10),
  F8("flogs", logs, 0, 1), F16("fmin", burnMin, 0, 1440), F8("fcurve", curve, 0, 2), F8("fcoal", coalPct, 5, 50),
  F8("fauto", autoLight, 0, 1), F8("fnotes", notes, 0, 1), F8("fcrack", crackle, 0, 10), F8("fsmoke", smoke, 0, 10),
  F8("fweak", weakStart, 0, 1), F8("fweaksec", weakSec, 10, 180),
  F8("fbtlight", btLight, 0, 1), F8("fbtout", btOut, 0, 1), F16("fbtsec", btOutSec, 5, 600),
  F8("ffeed", feed, 0, 1), F8("ffirst", feedFirst, 1, 240), F8("fadd", feedAdd, 1, 120), F16("ffmax", feedMax, 5, 720),
  F8("ffwood", feedWood, 0, 9), F8("fremain", remain, 0, 2), F8("fsmall", smallSize, 1, 10), F8("fgrow", grow, 0, 1),
};
static inline uint8_t *keyBase(const KeyDef &k) { return k.fire ? (uint8_t *)&fs::set : (uint8_t *)&cfg; }
int keyGet(const KeyDef &k) {
  uint8_t *b = keyBase(k) + k.off;
  if (k.wide) { uint16_t v; memcpy(&v, b, 2); return v; }
  return *b;
}
void keyPut(const KeyDef &k, int v) {
  v = v < k.lo ? k.lo : v > k.hi ? k.hi : v;
  uint8_t *b = keyBase(k) + k.off;
  if (k.wide) { uint16_t w = (uint16_t)v; memcpy(b, &w, 2); } else *b = (uint8_t)v;
}
void cfgClamp() { for (const KeyDef &k : KEYS) keyPut(k, keyGet(k)); cfg.ver = NA_CFG_VER; fs::set.ver = FS_VER; }

void cfgLoad() {
  cfg = na::CFG_DEFAULT;
  fs::set = fs::FS_DEFAULT;
  Preferences p;
  // the panel's wiring and turn as the other programs for this board had them (same board, same panel)
  if (p.begin("campfire", true)) { cfg.orient = p.getUChar("orient", cfg.orient) & 7; p.end(); }
  if (p.begin("c3music", true)) { cfg.orient = p.getUChar("orient", cfg.orient) & 7; p.end(); }
  if (p.begin("mmatrix", true)) { cfg.orient = p.getUChar("orient", cfg.orient) & 7; cfg.rot = p.getUChar("rot", cfg.rot) & 3; p.end(); }
  if (p.begin("c3notify", true)) {
    na::Cfg c;
    if (p.getBytes("cfg", &c, sizeof c) == sizeof c && c.ver == NA_CFG_VER) cfg = c;
    fs::FireSet f = fs::FS_DEFAULT;                // an older (shorter) block: the newer settings keep their defaults
    size_t n = p.getBytesLength("fire");
    if (n && n <= sizeof f && p.getBytes("fire", &f, n) == n && f.ver == FS_VER) fs::set = f;
    p.getString("btname", btName, sizeof btName);
    p.getString("muted", muted, sizeof muted);
    p.end();
  }
  if (!btName[0]) strcpy(btName, "NOTIFY MATRIX");
  cfgClamp();
}
void cfgSaveNow() {
  Preferences p;
  if (!p.begin("c3notify", false)) return;
  p.putBytes("cfg", &cfg, sizeof cfg);
  p.putBytes("fire", &fs::set, sizeof fs::set);
  p.putString("btname", btName);
  p.putString("muted", muted);
  p.end();
  saveAt = 0;
}
void cfgSaveSoon() { saveAt = millis() + 1500; }   // a slider sends many: the flash is written once they stop

bool isMuted(const char *bundle) {
  if (!bundle[0]) return false;
  size_t L = strlen(bundle);
  for (const char *p = muted; *p;) {
    const char *e = strchr(p, '\n');
    size_t n = e ? (size_t)(e - p) : strlen(p);
    if (n == L && !strncmp(p, bundle, L)) return true;
    p += n + (e ? 1 : 0);
  }
  return false;
}
void setMuted(const char *bundle, bool on) {
  if (!bundle[0] || strchr(bundle, '\n') || isMuted(bundle) == on) return;
  if (on) {
    if (strlen(muted) + strlen(bundle) + 2 >= sizeof muted) return;
    if (muted[0]) strcat(muted, "\n");
    strcat(muted, bundle);
  } else {
    char out[sizeof muted] = "";
    size_t L = strlen(bundle);
    for (const char *p = muted; *p;) {
      const char *e = strchr(p, '\n');
      size_t n = e ? (size_t)(e - p) : strlen(p);
      if (!(n == L && !strncmp(p, bundle, L))) { if (out[0]) strcat(out, "\n"); strncat(out, p, n); }
      p += n + (e ? 1 : 0);
    }
    strcpy(muted, out);
  }
  cfgSaveSoon();
}

// ---------------------------------------------------------------- the phone's clock
struct { bool known; int32_t daySec; uint32_t atMs; } clk = { false, 0, 0 };
void clockTake() {
  ancs::PhoneTime pt;
  if (ancs::takeTime(pt)) { clk.known = true; clk.daySec = pt.hh * 3600 + pt.mm * 60 + pt.ss; clk.atMs = millis(); }
}
int32_t nowSec() { return clk.known ? (int32_t)((clk.daySec + (millis() - clk.atMs) / 1000) % 86400) : -1; }
bool quietNow() {
  if (!cfg.quiet || !clk.known) return false;
  int h = nowSec() / 3600, a = cfg.quietFrom, b = cfg.quietTo;
  if (a == b) return false;
  return a < b ? (h >= a && h < b) : (h >= a || h < b);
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
uint32_t frames = 0, fpsAt = 0, drawUs = 0;
float fps = 0.f;
void sendInfo() {
  String o = "@INFO {\"fw\":\"" FW_VERSION "\",\"name\":";
  jsonStr(o, btName);
  o += ",\"addr\":\""; o += ancs::address();
  o += "\",\"link\":"; o += ancs::link();
  o += ",\"status\":\""; o += ancs::status();
  o += "\",\"phone\":"; jsonStr(o, ancs::phoneName());
  o += ",\"bat\":"; o += ancs::phoneBattery();
  o += ",\"bonded\":"; o += ancs::bonded() ? 1 : 0;
  o += ",\"notes\":"; o += inbox::count();
  o += ",\"fresh\":"; o += inbox::freshCount();
  o += ",\"events\":"; o += ancs::received();
  o += ",\"dnd\":"; o += dnd ? 1 : 0;
  o += ",\"quiet\":"; o += quietNow() ? 1 : 0;
  int32_t s = nowSec();
  char tb[8] = "";
  if (s >= 0) snprintf(tb, sizeof tb, "%02d:%02d", (int)(s / 3600), (int)(s / 60 % 60));
  o += ",\"time\":\""; o += tb;
  o += "\",\"uptime\":"; o += millis() / 1000;
  o += ",\"heap\":"; o += ESP.getFreeHeap();
  o += ",\"fps\":"; o += (int)lroundf(fps);
  o += ",\"drawms\":"; o += (int)(drawUs / 1000);
  o += ",\"style\":\""; o += na::active() ? na::STYLE_NAMES[na::play.style] : "-";
  o += "\",\"fire\":{\"state\":\""; o += fs::BURN_NAMES[fs::burn.state];
  o += "\",\"left\":"; o += fs::leftMs(millis()) / 1000;
  o += ",\"len\":"; o += fs::burn.lenMs / 1000;
  o += ",\"type\":\""; o += fs::SCENE_NAMES[fs::set.scene < fs::SC_N ? fs::set.scene : 0];
  o += "\",\"fed\":"; o += fs::burn.fed;
  o += ",\"waiting\":"; o += fs::waitingNotes;
  o += "}}";
  Serial.println(o);
}
// the apps the phone has notifications from (now, or muted before)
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
  for (const char *p = muted; *p && n < 32;) {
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
    o += ",\"muted\":"; o += isMuted(list[k].b) ? 1 : 0;
    o += '}';
  }
  o += ']';
  Serial.println(o);
}

// ---------------------------------------------------------------- notifications: the queue, the call, the last one
na::NoteIn queue[QMAX];
int qn = 0;
na::NoteIn last;
bool haveLast = false, playQuiet = false;
na::NoteIn oledNote;                     // a notification kept off the panel (the fire burns): the OLED shows it a while
uint32_t oledNoteUntil = 0;
uint32_t callUid = 0, callTestUntil = 0, ledUntil = 0;
na::Col latestAccent = na::col(0.3f, 0.6f, 1.f);

void toIn(const Note &n, na::NoteIn &in) {
  memset(&in, 0, sizeof in);
  in.uid = n.uid;
  in.cat = n.cat;
  strlcpy(in.app, n.appName, sizeof in.app);
  strlcpy(in.bundle, n.app, sizeof in.bundle);
  strlcpy(in.title, n.title[0] ? n.title : n.sub, sizeof in.title);
  strlcpy(in.msg, n.msg[0] ? n.msg : (n.title[0] ? n.sub : ""), sizeof in.msg);
}
void blink() { if (cfg.led) ledUntil = millis() + 900; }
void queuePush(const na::NoteIn &in) {
  if (qn == QMAX) { memmove(&queue[0], &queue[1], (QMAX - 1) * sizeof(na::NoteIn)); qn--; }   // full: the oldest goes
  queue[qn++] = in;
}
void queueDrop(uint32_t uid) {
  for (int i = 0; i < qn; i++)
    if (queue[i].uid == uid) { memmove(&queue[i], &queue[i + 1], (qn - i - 1) * sizeof(na::NoteIn)); qn--; i--; }
}
void logNote(const na::NoteIn &in, const char *what) {
  String o = "@NOTE {\"app\":";
  jsonStr(o, in.app); o += ",\"id\":"; jsonStr(o, in.bundle); o += ",\"who\":"; jsonStr(o, in.title);
  o += ",\"cat\":"; o += in.cat; o += ",\"shown\":"; jsonStr(o, what); o += '}';
  Serial.println(o);
}
void noteArrived(const Note &n) {
  na::NoteIn in;
  toIn(n, in);
  int ic;
  na::appLook(in.bundle, in.cat, latestAccent, ic);
  const char *why = nullptr;
  if (!(cfg.cats & (1u << (n.cat < 12 ? n.cat : 0)))) why = "category off";
  else if (cfg.skipSilent && (n.flags & NF_SILENT)) why = "silent";
  else if (isMuted(in.bundle)) why = "app muted";
  if (!why && cfg.idle == na::IDLE_FIRE) fs::feed(millis(), n.cat);   // FED BY NOTIFICATIONS (also when muted or quiet)
  if (why) {}                                       // (dropped above)
  else if (dnd) why = "muted (BOOT)";
  else if (quietNow() && cfg.quietBright == 0) why = "quiet hours";
  else if (cfg.idle == na::IDLE_FIRE && fs::burning() && !fs::set.notes && !(n.cat == CAT_CALL && cfg.calls)) {
    why = "the fire burns: OLED only";
    oledNote = in; oledNoteUntil = millis() + 20000;
    blink();
  }
  if (why) { logNote(in, why); return; }
  last = in; haveLast = true;
  blink();
  if (n.cat == CAT_CALL && cfg.calls) {        // a call: now, over anything else
    callUid = n.uid;
    playQuiet = quietNow();
    na::start(in, true);
    logNote(in, "call");
    return;
  }
  queuePush(in);
  logNote(in, "yes");
}
void eventsTake() {
  inbox::Event e;
  static Note n;
  while (inbox::takeEvent(e)) {
    if (e.type == 2) {                            // gone from the phone: a call that stopped ringing, or read
      if (e.uid == callUid) { na::callEnd(); callUid = 0; }
      queueDrop(e.uid);
      continue;
    }
    if (inbox::get(e.uid, n)) noteArrived(n);
  }
}
void playNext() {
  if (na::active() || !qn) return;
  na::NoteIn in = queue[0];
  memmove(&queue[0], &queue[1], (qn - 1) * sizeof(na::NoteIn));
  qn--;
  playQuiet = quietNow();
  na::start(in);
}
void playTest(uint8_t cat, const char *bundle, const char *app, const char *who, const char *msg) {
  na::NoteIn in;
  memset(&in, 0, sizeof in);
  in.uid = 0xFFFF0000u + (millis() & 0xFFFF);
  in.cat = cat;
  strlcpy(in.bundle, bundle, sizeof in.bundle);
  strlcpy(in.app, app, sizeof in.app);
  strlcpy(in.title, who, sizeof in.title);
  strlcpy(in.msg, msg, sizeof in.msg);
  int ic;
  na::appLook(in.bundle, in.cat, latestAccent, ic);
  last = in; haveLast = true;
  blink();
  playQuiet = false;
  if (cfg.idle == na::IDLE_FIRE) fs::feed(millis(), cat);   // a test feeds the fire too
  if (cat == CAT_CALL) { na::start(in, true); callTestUntil = millis() + 11000; }
  else { na::stop(); na::start(in); }
}

// ---------------------------------------------------------------- USB commands (error.blue/c3/flash)
bool liveOn = false;
uint32_t liveAt = 0, lastCmdAt = 0;
static const char B64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
void sendLive() {                                  // the picture as the panel shows it (before gamma), 768 bytes
  static char out[1030];
  uint8_t px[768];
  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 16; x++) {
      na::Col c = na::img[y][x];
      px[(y * 16 + x) * 3] = (uint8_t)(na::clamp01(c.r) * 255.f);
      px[(y * 16 + x) * 3 + 1] = (uint8_t)(na::clamp01(c.g) * 255.f);
      px[(y * 16 + x) * 3 + 2] = (uint8_t)(na::clamp01(c.b) * 255.f);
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
// ---------------------------------------------------------------- the FIRE (fire.h)
void fireLight(int minutes = -1) {
  if (minutes < 0) minutes = fs::set.burnMin;
  if (minutes > 1440) minutes = 1440;
  fs::light(millis(), (uint32_t)minutes * 60000u);
}
void sendFire(const char *what) { Serial.printf("@OK FIRE %s\n", what); sendInfo(); }
void fireCommand(char *arg) {
  uint32_t now = millis();
  char *val = strchr(arg, ' ');
  if (val) *val++ = 0; else val = (char *)"";
  if (!strcmp(arg, "LIGHT")) {                     // [minutes]: shows the fire in between notifications and lights it
    if (cfg.idle != na::IDLE_FIRE) { cfg.idle = na::IDLE_FIRE; cfgSaveSoon(); sendCfg(); }
    fireLight(*val ? atoi(val) : -1);
    sendFire("LIGHT");
  } else if (!strcmp(arg, "OUT")) { fs::putOut(now); sendFire("OUT"); }       // the flames die, the coals glow and fade
  else if (!strcmp(arg, "OFF")) { fs::stopNow(); sendFire("OFF"); }           // black now
  else if (!strcmp(arg, "ADD")) { fs::addTime(now, atoi(val) * 60000); sendFire("ADD"); }   // minutes (may be negative)
  else if (!strcmp(arg, "WOOD")) {                 // throw on: 0 kindling 1 log 2 big log 3 pine cone 4 birch 5 driftwood 6 paper 7 tree
    int k = atoi(val);
    if (k < 0 || k >= fs::WOOD_N) k = fs::WOOD_LOG;
    if (!fs::burning()) fireLight();
    fs::fireQueue((uint8_t)k);
    fs::addTime(now, (int32_t)(fs::WOOD[k].fuel * 20.f * 60000.f));   // more wood, it burns longer
    sendFire("WOOD");
  } else if (!strcmp(arg, "POKE")) { fs::cfg.pokes++; sendFire("POKE"); }
  else if (!strcmp(arg, "BLOW")) { int ms = atoi(val); fs::cfg.blowStr = 75; fs::cfg.blowUntil = now + (uint32_t)(ms > 0 && ms < 5000 ? ms : 800); }
  else if (!strcmp(arg, "MM")) { fs::cfg.mmRev++; sendFire("MARSHMALLOW"); }
  else Serial.println("@ERR FIRE: LIGHT [min] | OUT | OFF | ADD min | WOOD k | POKE | BLOW ms | MM");
}

// THE iPHONE: lights the fire when it connects, puts it out (over btOutSec) when the connection breaks
void phoneLink(uint32_t now) {
  static bool was = false;
  bool on = ancs::link() >= 1;
  if (on == was) return;
  was = on;
  if (on && fs::set.btLight) {
    if (cfg.idle != na::IDLE_FIRE) { cfg.idle = na::IDLE_FIRE; cfgSaveSoon(); }
    uint32_t len = (uint32_t)fs::set.burnMin * 60000u;
    if (fs::burn.state == fs::BURN_GOING || fs::burn.state == fs::BURN_WAITING) fs::rekindle(now, len);   // it was going out: it catches again
    else if (!fs::burning()) fireLight();
    Serial.println("@OK FIRE lit: the iPhone connected");
  } else if (!on && fs::set.btOut && cfg.idle == na::IDLE_FIRE && fs::burning()) {
    fs::goOut(now, (uint32_t)fs::set.btOutSec * 1000u);
    Serial.printf("@OK FIRE going out in %u s: the iPhone is gone\n", (unsigned)fs::set.btOutSec);
  }
}

void command(char *line) {
  lastCmdAt = millis();
  while (*line == ' ') line++;
  if (*line != '@') return;
  char *arg = strchr(line, ' ');
  if (arg) { *arg++ = 0; while (*arg == ' ') arg++; } else arg = (char *)"";
  const char *c = line + 1;
  if (!strcmp(c, "PING")) { Serial.println("@PONG"); return; }
  if (!strcmp(c, "GET") || !strcmp(c, "HELLO")) { sendCfg(); sendInfo(); return; }
  if (!strcmp(c, "INFO")) { sendInfo(); return; }
  if (!strcmp(c, "APPS")) { sendApps(); return; }
  if (!strcmp(c, "FIRE")) { fireCommand(arg); return; }
  if (!strcmp(c, "SET")) {                         // k=v k=v ...
    uint8_t oldRot = cfg.rot, oldOrient = cfg.orient, oldFlip = cfg.oledFlip, oldOled = cfg.oled, oldIdle = cfg.idle, oldFeed = fs::set.feed;
    uint8_t oldBt = fs::set.btLight;
    uint16_t oldMa = cfg.maxMa;
    for (char *tok = strtok(arg, " "); tok; tok = strtok(nullptr, " ")) {
      char *eq = strchr(tok, '=');
      if (!eq) continue;
      *eq = 0;
      bool known = false;
      for (const KeyDef &k : KEYS) if (!strcmp(k.k, tok)) { keyPut(k, atoi(eq + 1)); known = true; }
      if (!known) Serial.printf("@ERR unknown setting %s: this board has NOTIFY MATRIX " FW_VERSION ", update it\n", tok);
    }
    if (cfg.rot != oldRot || cfg.orient != oldOrient) rebuildMap();
    if (cfg.orient != oldOrient) cornersUntil = millis() + 15000;
    if (cfg.maxMa != oldMa) FastLED.setMaxPowerInVoltsAndMilliamps(5, cfg.maxMa);
    if (cfg.oledFlip != oldFlip) oled.setDisplayRotation(cfg.oledFlip ? U8G2_R2 : U8G2_R0);
    if (cfg.oled != oldOled) oled.setPowerSave(cfg.oled ? 0 : 1);
    if (fs::set.feed && !oldFeed) cfg.idle = na::IDLE_FIRE;   // FED BY NOTIFICATIONS: the fire is what shows in between
    if (fs::set.btLight && !oldBt) {                 // LIGHTS WHEN THE iPHONE CONNECTS: the fire shows in between, and if
      cfg.idle = na::IDLE_FIRE;                      // the iPhone is here already, it lights now
      if (ancs::link() >= 1 && !fs::burning()) fireLight();
    }
    if (cfg.idle == na::IDLE_FIRE && oldIdle != na::IDLE_FIRE && !fs::burning() && !fs::set.feed) fireLight();   // FIRE picked: it lights
    cfgSaveSoon();
    sendCfg();
    return;
  }
  if (!strcmp(c, "TEST")) {                        // cat|bundle|app|who|text
    char *f[5] = { arg, nullptr, nullptr, nullptr, nullptr };
    for (int i = 1; i < 5; i++) { f[i] = f[i - 1] ? strchr(f[i - 1], '|') : nullptr; if (f[i]) *f[i]++ = 0; }
    playTest((uint8_t)atoi(f[0]), f[1] ? f[1] : "", f[2] ? f[2] : "Test", f[3] ? f[3] : "NOTIFY MATRIX", f[4] ? f[4] : "");
    Serial.println("@OK TEST");
    return;
  }
  if (!strcmp(c, "CALL")) { playTest(CAT_CALL, "com.apple.mobilephone", "Phone", *arg ? arg : "Test call", ""); Serial.println("@OK CALL"); return; }
  if (!strcmp(c, "REPLAY")) { if (haveLast) { na::stop(); playQuiet = false; na::start(last); } Serial.println("@OK REPLAY"); return; }
  if (!strcmp(c, "STOP")) { na::stop(); qn = 0; Serial.println("@OK STOP"); return; }
  if (!strcmp(c, "MUTE")) {                        // bundle 0|1
    char *sp = strrchr(arg, ' ');
    if (sp) { *sp = 0; setMuted(arg, atoi(sp + 1) != 0); }
    sendApps();
    return;
  }
  if (!strcmp(c, "NAME")) {                        // a new Bluetooth name: saved, then a restart
    char nm[25];
    strlcpy(nm, arg, sizeof nm);
    for (char *p = nm; *p; p++) if ((uint8_t)*p < 0x20 || *p == '"') *p = ' ';
    if (nm[0]) { strcpy(btName, nm); cfgSaveNow(); Serial.println("@OK NAME (restarting)"); restartAt = millis() + 600; }
    return;
  }
  if (!strcmp(c, "LIVE")) { liveOn = atoi(arg) != 0; Serial.println(liveOn ? "@OK LIVE 1" : "@OK LIVE 0"); return; }
  if (!strcmp(c, "CORNERS")) { cornersUntil = millis() + 15000; Serial.println("@OK CORNERS"); return; }
  if (!strcmp(c, "FORGET")) { ancs::forget(); Serial.println("@OK FORGET: forget NOTIFY MATRIX on the iPhone too, then pair again"); return; }
  if (!strcmp(c, "DEFAULTS")) {
    uint8_t r = cfg.rot, o = cfg.orient;
    cfg = na::CFG_DEFAULT; cfg.rot = r; cfg.orient = o;
    fs::set = fs::FS_DEFAULT;
    rebuildMap();
    FastLED.setMaxPowerInVoltsAndMilliamps(5, cfg.maxMa);
    oled.setDisplayRotation(U8G2_R0); oled.setPowerSave(0);
    cfgSaveNow();
    sendCfg();
    return;
  }
  if (!strcmp(c, "RESTART")) { if (saveAt) cfgSaveNow(); Serial.println("@OK RESTART"); restartAt = millis() + 300; return; }
  Serial.printf("@ERR unknown command %s\n", c);
}
void serialPoll() {
  static char buf[720];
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
  if (down && !held && now - downAt > 2000) {          // hold: mute / unmute
    held = true; clicks = 0;
    dnd = !dnd;
    if (dnd) { na::stop(); qn = 0; }
    dndNoteUntil = now + 2000;
  }
  if (!down && was && !held && now - downAt > 30 && now - downAt < 700) { clicks++; upAt = now; }
  was = down;
  if (clicks && !down && now - upAt > 330) {
    if (clicks == 1 && cfg.idle == na::IDLE_FIRE && !fs::burning() && !na::active()) fireLight();   // out: light it again
    else if (clicks == 1) { cfg.rot = (cfg.rot + 1) & 3; rebuildMap(); cfgSaveSoon(); rotNoteUntil = now + 1500; }
    else if (clicks == 2) { if (haveLast) { na::stop(); playQuiet = quietNow(); na::start(last); } }
    else {
      cfg.style = (uint8_t)((cfg.style + 1) % na::ST_N);
      cfgSaveSoon();
      styleNoteUntil = now + 2500;
      na::stop();
      if (haveLast) na::start(last);
      else playTest(CAT_SOCIAL, "", "NOTIFY", na::STYLE_NAMES[cfg.style], "");
    }
    clicks = 0;
  }
}

// ---------------------------------------------------------------- the OLED (72 x 40): the notification as plain text
// Latin-1 from one font, Cyrillic from its twin (both 5x8 / 4x6, fixed width); anything else (emoji) is left out.
static const uint8_t *const F_SMALL_L = u8g2_font_4x6_tf, *const F_SMALL_C = u8g2_font_4x6_t_cyrillic;
static const uint8_t *const F_TEXT_L = u8g2_font_5x8_tf, *const F_TEXT_C = u8g2_font_5x8_t_cyrillic;
uint32_t oledCp(uint32_t cp) {
  if (cp == 0x2018 || cp == 0x2019) return '\'';
  if (cp == 0x201C || cp == 0x201D || cp == 0x201E) return '"';
  if (cp == 0x2013 || cp == 0x2014) return '-';
  if (cp == 0x2026) return '.';
  if (cp == '\n' || cp == '\r' || cp == '\t') return ' ';
  if (cp < 0x20 || (cp >= 0x7F && cp < 0xA0)) return 0;
  if (cp < 0x100 || (cp >= 0x400 && cp < 0x500)) return cp;
  return 0;
}
// draws up to maxCh characters of s from character `from`; returns how many characters s has (drawn or not)
int oledText(int x, int y, const char *s, bool big, int from = 0, int maxCh = 99) {
  const uint8_t *p = (const uint8_t *)s;
  int i = 0, w = big ? 5 : 4;
  uint32_t prev = ' ';
  while (*p) {
    uint32_t cp = oledCp(na::utf8Next(p));
    if (!cp || (cp == ' ' && prev == ' ')) continue;
    prev = cp;
    if (i >= from && i < from + maxCh) {
      oled.setFont(cp >= 0x400 ? (big ? F_TEXT_C : F_SMALL_C) : (big ? F_TEXT_L : F_SMALL_L));
      oled.drawGlyph(x + (i - from) * w, y, (uint16_t)cp);
    }
    i++;
  }
  return i;
}
// the message wrapped at words into lines of 14 characters: line k starts at character starts[k]
int wrapLines(const char *s, int *starts, int maxLines) {
  int n = 0, i = 0, lineStart = 0, lastSpace = -1;
  const uint8_t *p = (const uint8_t *)s;
  uint32_t prev = ' ';
  starts[n++] = 0;
  while (*p && n < maxLines) {
    uint32_t cp = oledCp(na::utf8Next(p));
    if (!cp || (cp == ' ' && prev == ' ')) continue;
    prev = cp;
    if (cp == ' ') lastSpace = i;
    if (i - lineStart >= 14) {
      lineStart = (lastSpace > lineStart && cp != ' ') ? lastSpace + 1 : i + (cp == ' ' ? 1 : 0);
      starts[n++] = lineStart;
    }
    i++;
  }
  starts[n] = i + 1;
  return n;
}
void drawOled(uint32_t now) {
  oled.clearBuffer();
  int link = ancs::link();
  // the top bar
  oled.drawBox(0, 0, 72, 7);
  oled.setDrawColor(0);
  oled.setFont(F_SMALL_L);
  oled.drawStr(1, 6, "NOTIFY");
  const char *st = dnd ? "MUTED" : quietNow() ? "QUIET" : link == 3 ? "READY" : link == 2 ? "ALLOW?" : link == 1 ? "PAIRING" : "NO PHONE";
  oled.drawStr(71 - (int)strlen(st) * 4, 6, st);
  oled.setDrawColor(1);
  char l[40];
  if ((int32_t)(cornersUntil - now) > 0) {
    snprintf(l, sizeof l, "WIRING %d", cfg.orient);
    oled.setFont(u8g2_font_7x13B_tf); oled.drawStr(0, 22, l);
    oled.setFont(F_SMALL_L); oled.drawStr(0, 32, "RED = TOP LEFT"); oled.drawStr(0, 39, "ARROW = UP");
  } else if ((int32_t)(rotNoteUntil - now) > 0) {
    snprintf(l, sizeof l, "TURN %d", cfg.rot * 90);
    oled.setFont(u8g2_font_7x13B_tf); oled.drawStr(0, 26, l);
  } else if ((int32_t)(styleNoteUntil - now) > 0) {
    oled.setFont(F_SMALL_L); oled.drawStr(0, 15, "STYLE");
    oled.setFont(u8g2_font_7x13B_tf); oled.drawStr(0, 30, na::STYLE_NAMES[cfg.style]);
  } else if ((int32_t)(dndNoteUntil - now) > 0) {
    oled.setFont(u8g2_font_7x13B_tf); oled.drawStr(0, 24, dnd ? "MUTED" : "UNMUTED");
    oled.setFont(F_SMALL_L); oled.drawStr(0, 36, dnd ? "HOLD BOOT: ON" : "SHOWS THEM AGAIN");
  } else if (na::active()) {                    // what is on the panel, in plain text
    const na::NoteIn &nt = na::play.note;
    oledText(0, 14, nt.app[0] ? nt.app : "", false, 0, 18);
    oledText(0, 23, nt.title, true, 0, 14);
    static int starts[24];
    int lines = wrapLines(nt.msg, starts, 23);
    int top = 0;
    if (lines > 2) top = (int)((now / 1600) % (lines - 1));   // longer: a line further every 1.6 s
    for (int k = 0; k < 2 && top + k < lines; k++) {
      int a = starts[top + k], b = starts[top + k + 1];
      oledText(0, 31 + 8 * k, nt.msg, true, a, b - a);
    }
  } else if ((int32_t)(oledNoteUntil - now) > 0) {   // came while the fire burns (FIRE ONLY): here instead
    oledText(0, 14, oledNote.app, false, 0, 18);
    oledText(0, 23, oledNote.title, true, 0, 14);
    static int st2[24];
    int lines = wrapLines(oledNote.msg, st2, 23), top = lines > 2 ? (int)((now / 1600) % (lines - 1)) : 0;
    for (int k = 0; k < 2 && top + k < lines; k++) oledText(0, 31 + 8 * k, oledNote.msg, true, st2[top + k], st2[top + k + 1] - st2[top + k]);
  } else if (cfg.idle == na::IDLE_FIRE && (link == 3 || fs::burning() || ancs::bonded())) {   // the fire: its type, time left
    oled.setFont(F_SMALL_L);
    oled.drawStr(0, 14, fs::SCENE_NAMES[fs::set.scene < fs::SC_N ? fs::set.scene : 0]);
    uint32_t left = fs::leftMs(now) / 1000;
    if (fs::burn.state == fs::BURN_ENDLESS) { oled.setFont(u8g2_font_7x13B_tf); oled.drawStr(0, 29, "BURNING"); }
    else if (!fs::burning()) {
      oled.setFont(u8g2_font_7x13B_tf); oled.drawStr(0, 29, "OUT");
      oled.setFont(F_SMALL_L); oled.drawStr(0, 39, fs::set.btLight && link == 0 ? "THE iPHONE LIGHTS IT" : fs::set.feed ? "A NOTIFICATION LIGHTS IT" : "BOOT: LIGHT IT");
    } else if (fs::burn.state == fs::BURN_GOING && fs::burn.embers) {   // the iPhone left
      uint32_t s2 = (fs::burn.fadeLen - (now - fs::burn.fadeMs)) / 1000;
      oled.setFont(u8g2_font_7x13B_tf); oled.drawStr(0, 29, "GOING OUT");
      oled.setFont(F_SMALL_L); snprintf(l, sizeof l, "NO iPHONE: %lu S", (unsigned long)(s2 < 600 ? s2 : 0)); oled.drawStr(0, 39, l);
    } else if (fs::burn.state == fs::BURN_WAITING || fs::burn.state == fs::BURN_GOING) {
      oled.setFont(u8g2_font_7x13B_tf);
      oled.drawStr(0, 29, fs::burn.state == fs::BURN_GOING ? "GOING OUT" : fs::set.remain == 1 ? "EMBERS" : "SMALL FIRE");
      oled.setFont(F_SMALL_L);
      snprintf(l, sizeof l, "%d WAITING", fs::waitingNotes);
      if (fs::burn.state == fs::BURN_WAITING) oled.drawStr(0, 39, l);
    } else {
      if (left >= 3600) snprintf(l, sizeof l, "%lu:%02lu:%02lu", (unsigned long)(left / 3600), (unsigned long)(left / 60 % 60), (unsigned long)(left % 60));
      else snprintf(l, sizeof l, "%lu:%02lu", (unsigned long)(left / 60), (unsigned long)(left % 60));
      oled.setFont(u8g2_font_logisoso16_tn); oled.drawStr(0, 33, l);
      oled.setFont(F_SMALL_L);
      oled.drawStr(0, 40, fs::burn.state == fs::BURN_COALS ? "COALS" : fs::burn.state == fs::BURN_LIGHTING ? "LIGHTING" : "LEFT");
      if (fs::set.feed && fs::burn.fed) { snprintf(l, sizeof l, "FED %u", (unsigned)fs::burn.fed); oled.drawStr(44, 40, l); }
    }
  } else if (link < 3) {                        // how to pair
    oled.setFont(F_SMALL_L);
    if (link == 2) {
      oled.drawStr(0, 15, "ALMOST THERE:");
      oled.drawStr(0, 22, "iPHONE BLUETOOTH");
      oled.drawStr(0, 29, "(i) > SHARE SYSTEM");
      oled.drawStr(0, 36, "NOTIFICATIONS ON");
    } else if (link == 1) {
      oled.drawStr(0, 15, "PAIRING...");
      oled.drawStr(0, 22, "TAP PAIR, THEN");
      oled.drawStr(0, 29, "ALLOW ON THE");
      oled.drawStr(0, 36, "iPHONE");
    } else {
      oled.drawStr(0, 15, "PAIR THE iPHONE:");
      oled.drawStr(0, 22, "SETTINGS >");
      oled.drawStr(0, 29, "BLUETOOTH >");
      oled.drawStr(0, 36, btName);
    }
  } else {                                      // the time, how many are new
    int32_t s = nowSec();
    if (s >= 0) {
      int hh = s / 3600, mm = s / 60 % 60;
      if (!cfg.h24) hh = hh % 12 == 0 ? 12 : hh % 12;
      snprintf(l, sizeof l, "%d:%02d", hh, mm);
      oled.setFont(u8g2_font_logisoso16_tn);
      oled.drawStr(0, 27, l);
    }
    oled.setFont(F_SMALL_L);
    int f = inbox::freshCount();
    snprintf(l, sizeof l, f ? "%d NEW" : "NO NEW", f);
    oled.drawStr(0, 39, l);
    if (haveLast) oledText(32, 39, last.app, false, 0, 10);
  }
  oled.sendBuffer();
}

// the corner test (wiring): red top left, green top right, blue bottom left, white bottom right, an arrow up
void drawCorners() {
  na::clearImg();
  for (int d = 0; d < 4; d++) {
    int dx = d & 1, dy = d >> 1;
    na::img[dy][dx] = na::col(1, 0, 0); na::img[dy][15 - dx] = na::col(0, 1, 0);
    na::img[15 - dy][dx] = na::col(0, 0, 1); na::img[15 - dy][15 - dx] = na::col(1, 1, 1);
  }
  for (int y = 4; y <= 12; y++) { na::img[y][7] = na::img[y][8] = na::col(1, 0.75f, 0); }
  for (int r = 0; r < 4; r++) for (int x = 7 - r; x <= 8 + r; x++) na::img[3 + r][x] = na::col(1, 0.75f, 0);
}

void setup() {
  Serial.setTxBufferSize(2048);
  Serial.begin(115200);
  Serial.setTxTimeoutMs(20);                      // no PC reading: don't hold up the picture
  pinMode(BTN, INPUT_PULLUP);
  pinMode(BLUE_LED, OUTPUT);
  digitalWrite(BLUE_LED, HIGH);
  na::rng ^= esp_random();
  for (int i = 0; i < 1024; i++) gammaLut[i] = (uint8_t)(powf(i / 1023.f, 2.2f) * 255.f + 0.5f);
  cfgLoad();
  rebuildMap();
  FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, 256);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, cfg.maxMa);
  FastLED.setBrightness(0);
  FastLED.clear(true);
  oled.setBusClock(400000);
  oled.begin();
  oled.setPowerSave(cfg.oled ? 0 : 1);
  oled.setDisplayRotation(cfg.oledFlip ? U8G2_R2 : U8G2_R0);
  inbox::begin();
  ancs::begin(btName);
  fs::heatLutInit();
  if (cfg.idle == na::IDLE_FIRE && fs::set.autoLight) fireLight();   // plugged in: the fire lights itself
  else { playTest(CAT_OTHER, "", "", "NOTIFY MATRIX", ""); haveLast = false; }   // hello: the name in 3D
  Serial.printf("@HELLO NOTIFY MATRIX %s, Bluetooth \"%s\" %s\n", FW_VERSION, btName, ancs::address());
}

void loop() {
  static uint32_t lastFrame = millis(), oledAt = 0, bootMs = millis(), liveFrame = 0;
  uint32_t now = millis();
  serialPoll();
  button(now);
  clockTake();
  eventsTake();
  if (callTestUntil && (int32_t)(now - callTestUntil) >= 0) { callTestUntil = 0; na::callEnd(); }
  if (!dnd) playNext();
  if (saveAt && (int32_t)(now - saveAt) >= 0) cfgSaveNow();
  if (restartAt && (int32_t)(now - restartAt) >= 0) ESP.restart();
  if (liveOn && now - lastCmdAt > 20000) liveOn = false;   // the page went away
  digitalWrite(BLUE_LED, (int32_t)(ledUntil - now) > 0 && ((ledUntil - now) / 150) % 2 ? LOW : HIGH);
  if (now - lastFrame < FRAME_MS) { vTaskDelay(1); return; }
  float dt = (now - lastFrame) / 1000.f;
  if (dt > 0.1f) dt = 0.1f;
  lastFrame = now;
  float t = now / 1000.f, scale = 1.f;
  uint32_t t0 = micros();
  fs::waitingNotes = inbox::freshCount();          // new ones still on the phone: they keep embers / a small fire
  phoneLink(now);
  fs::burnUpdate(now);                             // the burn timer runs on while a notification shows
  if ((int32_t)(cornersUntil - now) > 0) drawCorners();
  else if (na::active()) {
    na::frame(t, dt);
    if (playQuiet) scale = cfg.quietBright / 100.f;
  } else if (cfg.idle == na::IDLE_FIRE) {          // the fire (all black once it is out)
    na::clearImg();
    if (fs::burning()) {
      fs::fireDraw(t, dt, now);
      for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++) na::img[y][x] = na::col(fs::outBuf[y][x].r, fs::outBuf[y][x].g, fs::outBuf[y][x].b);
    }
    if (quietNow() && cfg.quietBright < 100) scale = cfg.quietBright / 100.f;
  } else {
    int32_t s = nowSec();
    na::idleFrame(t, dt, s >= 0 ? s / 3600 : -1, s >= 0 ? s / 60 % 60 : 0, s >= 0 ? s % 60 : 0, inbox::freshCount(), latestAccent);
    scale = cfg.idleBright / 100.f;
    if (quietNow() && cfg.quietBright < cfg.idleBright) scale = cfg.quietBright / 100.f;
    int link = ancs::link();
    if (link < 3) {                                // waiting for the phone: a blue dot breathes in the corner
      float b = (0.35f + 0.35f * sinf(t * 3.f)) / fmaxf(scale, 0.15f);
      na::img[15][15] = na::col(0.05f * b, 0.25f * b, link == 2 ? 0.4f * b : b);
      if (scale < 0.15f) scale = 0.15f;
    }
  }
  drawUs = (drawUs * 7 + (micros() - t0)) / 8;
  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 16; x++) {
      na::Col c = na::img[y][x];
      leds[xyMap[y][x]] = CRGB(gammaLut[(int)(na::clamp01(c.r) * 1023.f)], gammaLut[(int)(na::clamp01(c.g) * 1023.f)],
                               gammaLut[(int)(na::clamp01(c.b) * 1023.f)]);
    }
  float fade = now - bootMs >= 1000 ? 1.f : (now - bootMs) / 1000.f;   // fade in after a start: no surge
  FastLED.setBrightness((uint8_t)(cfg.bright * fade * scale));
  FastLED.show();
  if (liveOn && ++liveFrame % 3 == 0) sendLive();
  frames++;
  if (now - fpsAt >= 1000) { fps = frames * 1000.f / (now - fpsAt); frames = 0; fpsAt = now; }
  if (now - oledAt >= 150) { oledAt = now; if (cfg.oled) drawOled(now); }
}
