// ir.h: an IR receiver for a remote control. A VS1838B / TSOP38238 (or a 3-pin receiver module) on GPIO 4, powered from
// 3V3 (never 5V: its output would be 5 V on the C3's pin). Reads NEC (the ELEGOO 21-key kit remote, most small remotes),
// Samsung and Sony, and tells any other remote's buttons apart by the shape of their signal.
// Every button on the list has three actions: a press, a hold and a double press (the web app: Device > Remote). The
// ELEGOO remote's 21 buttons are on the list from the start; buttons of any other remote are added with a name.
// MACROS: up to 12, each up to 8 steps: an action, "only if" (music plays, standby, night, every other press...), a wait
// after it. A macro runs from a button, from the web app, or by itself: at a time, when the music starts or stops, when
// the iPhone comes or goes, when a notification arrives, when the alarm rings, at power on. One runs at a time.
// THE FEEL: how long a hold is, how quick a double press, how fast a held one repeats, what shows a press (the blue
// LED, a dot on the panel, the OLED), the lock (the remote does nothing but unlock), the night hours for "only if".
// Saved in "c3matrix" ("irmap", "irmac", "irfeel").
//   /ir                  {on, pin, n, lock, last:{name, p, pi, k, i, act, trig, wait, a, c, rep, ago} | null, mac:{run, step, of, left}}
//   /irmap               {map:[{p, k, n, a, h, d}]}   every button on the list and its three actions
//   /irset?on=0|1&pin=   the receiver on / off, its pin (0 1 2 4 7 10 20 21)
//          ?i=&a=|h=|d=  button i: its press / hold / double press        ?i=&n=   its name
//          ?add=1&p=&k=&n=&a=   a button of another remote (p, k from /ir's last)     ?del=i   off the list
//          ?reset=1      the ELEGOO remote's buttons and actions as at the start
//          ?hold= &dbl= &rdel= &rms= (ms) &fled= &fpan= &foled= &lock= (0|1) &nf= &nt= (minutes)   the feel -> /irs
//   /irs                 the feel
//   /irmac               {mac:[{n, x, t, tv, days, rep, off, s:[[a, v, c, w]]}], max, steps}
//   /irmacset?i=(-1: new)&n=&x=&t=&tv=&days=&rep=&off=&s=a.v.c.w,...    ?del=i    ?run=i    ?stop=1    ?dup=i
#pragma once

#define IR_MAXD 140                                 // edges kept for one frame (Sony 20-bit: 42, NEC: 68)
const uint8_t IR_PINS[] = { 0, 1, 2, 4, 7, 10, 20, 21 };
uint8_t irPin = 4, irPinOn = 255;
bool irOn = true;

volatile uint16_t irDur[IR_MAXD], irDone[IR_MAXD];
volatile uint8_t irN = 0, irDoneN = 0;
volatile uint32_t irLastEdge = 0;

// every edge: the time since the one before (mark, space, mark...). A gap over 15 ms ends a frame: it goes to irDone
void IRAM_ATTR irIsr() {
  uint32_t t = micros(), d = t - irLastEdge;
  irLastEdge = t;
  if (d > 15000) {
    if (irN >= 2 && !irDoneN) { for (uint8_t i = 0; i < irN; i++) irDone[i] = irDur[i]; irDoneN = irN; }
    irN = 0;
    return;
  }
  if (irN < IR_MAXD) irDur[irN++] = d > 65535 ? 65535 : (uint16_t)d;
}

enum { IRP_NEC, IRP_SAMSUNG, IRP_SONY, IRP_OTHER };
const char *const IRP_NAMES[] = { "NEC", "SAMSUNG", "SONY", "OTHER" };
struct IrHit { uint8_t proto; uint16_t addr; uint16_t cmd; uint32_t code; bool repeat; };
struct IrName { uint8_t cmd; const char *name; };
// the ELEGOO 21-key remote (NEC, address 0x00), as laid out: three to a row
const IrName ELEGOO[] = {
  {0x45, "POWER"}, {0x46, "VOL+"}, {0x47, "FUNC/STOP"},
  {0x44, "PREV"}, {0x40, "PLAY/PAUSE"}, {0x43, "NEXT"},
  {0x07, "DOWN"}, {0x15, "VOL-"}, {0x09, "UP"},
  {0x16, "0"}, {0x19, "EQ"}, {0x0D, "ST/REPT"},
  {0x0C, "1"}, {0x18, "2"}, {0x5E, "3"}, {0x08, "4"}, {0x1C, "5"}, {0x5A, "6"}, {0x42, "7"}, {0x52, "8"}, {0x4A, "9"},
};
// ---------------------------------------------------------------- what a button (or a macro's step) can do
enum {
  A_NONE, A_LOOK_NEXT, A_LOOK_PREV, A_LOOK0,                                  // A_LOOK0 + LOOK_*: that look
  A_BRIGHTER = A_LOOK0 + LOOK_N, A_DIMMER, A_STANDBY, A_TURN,
  A_STOP, A_NIGHT, A_TEST_ALARM, A_TEST_SUN,
  A_NOTE_AGAIN, A_NOTE_TEST, A_MUTE,
  A_PLAY, A_SONG_NEXT, A_SONG_PREV, A_LOUDER, A_SOFTER,
  A_SCENE_NEXT, A_SCENE_PREV, A_SHAKE, A_UNDO, A_TAP, A_COLOURS,
  A_FIRE_LIGHT, A_FIRE_OUT, A_FIRE_ADD, A_FIRE_LOG, A_FIRE_POKE, A_FIRE_BLOW, A_FIRE_MM,
  A_TIME,
  A_LOCK, A_MAC_STOP,                              // the remote locked / open; the macro running stops
  A_BRIGHT_SET, A_MAC_END, A_SAY,                  // in macros: brightness to v %, stop here, show the macro's words
  A_N
};
#define A_MAC0 64                                   // A_MAC0 + i: run macro i
#define MAC_N 12
#define MAC_STEPS 8
// for the OLED (the web app has its own words)
const char *const ACT_NAMES[A_N] = {
  "NOTHING", "NEXT LOOK", "PREVIOUS LOOK", "LOOK AUTO", "LOOK MUSIC", "LOOK FIRE", "LOOK CLOCK", "LOOK DIM CLOCK",
  "LOOK BADGE", "LOOK STARS", "LOOK GLOW", "LOOK DARK",
  "BRIGHTER", "DIMMER", "STANDBY", "TURN 90", "STOP", "NIGHT LIGHT", "TEST ALARM", "TEST SUNRISE",
  "LAST ONE AGAIN", "TEST NOTIFICATION", "MUTE NOTIFICATIONS",
  "PLAY / PAUSE", "NEXT SONG", "PREVIOUS SONG", "LOUDER", "SOFTER",
  "NEXT SCENE", "PREVIOUS SCENE", "RANDOM LOOK", "LAST LOOK BACK", "TAP THE BEAT", "NEXT COLOURS",
  "LIGHT THE FIRE", "FIRE OUT", "FIRE +10 MIN", "THROW ON A LOG", "POKE THE FIRE", "BLOW", "MARSHMALLOW",
  "SHOW THE TIME",
  "LOCK", "STOP THE MACRO", "BRIGHTNESS", "STOP HERE", "SAY",
};
static_assert(sizeof(ACT_NAMES) / sizeof(ACT_NAMES[0]) == A_N, "one name per action");
static bool actRepeats(uint8_t a) { return a == A_BRIGHTER || a == A_DIMMER || a == A_LOUDER || a == A_SOFTER || a == A_FIRE_BLOW; }

// ---------------------------------------------------------------- the feel
struct IrFeel { uint16_t hold, dbl, rdel, rms; uint8_t led, panel, oled, lock; uint16_t nf, nt; };
const IrFeel FEEL_DEFAULT = { 600, 400, 400, 150, 1, 0, 1, 0, 22 * 60, 7 * 60 };
IrFeel feel = FEEL_DEFAULT;

// ---------------------------------------------------------------- the list of buttons
struct IrBind { uint8_t p, a, h, d; char n[12]; uint32_t k; };   // protocol; press, hold, double; name; key
struct IrBindV1 { uint8_t p, a; char n[12]; uint32_t k; };        // 1.4-1.6: one action
#define IR_BINDS 48
#define IR_MAP_VER 2
IrBind irMap[IR_BINDS];
uint8_t irMapN = 0;
// the ELEGOO remote, to begin with (each one can be changed)
const uint8_t ELEGOO_ACT[21] = {
  A_STANDBY, A_BRIGHTER, A_STOP,
  A_SONG_PREV, A_PLAY, A_SONG_NEXT,
  A_LOOK_PREV, A_DIMMER, A_LOOK_NEXT,
  A_LOOK0 + LOOK_AUTO, A_SHAKE, A_NOTE_AGAIN,
  A_LOOK0 + LOOK_MUSIC, A_LOOK0 + LOOK_FIRE, A_LOOK0 + LOOK_CLOCK, A_LOOK0 + LOOK_DIM, A_LOOK0 + LOOK_BADGE,
  A_LOOK0 + LOOK_STARS, A_LOOK0 + LOOK_GLOW, A_LOOK0 + LOOK_DARK, A_NIGHT,
};
IrHit irLast;
char irLastName[16] = "";
int irLastBind = -1;
uint8_t irLastAct = A_NONE, irLastTrig = 0;         // trig: 0 press, 1 hold, 2 double press
bool irWaiting = false, irBlocked = false;          // a press waiting (for a hold or a second press); locked out
uint32_t irLastAt = 0, irCount = 0, irNoteUntil = 0, irFlashUntil = 0;
bool irHave = false;

// ---------------------------------------------------------------- macros
enum { C_ALWAYS, C_PLAYING, C_NOT_PLAYING, C_ON, C_STBY, C_NIGHT, C_DAY, C_ODD, C_EVEN, C_PHONE, C_NO_PHONE,
       C_NOTE_WAITING, C_FIRE, C_NO_FIRE, C_N };
enum { T_NONE, T_TIME, T_PLAY, T_PAUSE, T_PHONE, T_NO_PHONE, T_NOTE, T_ALARM, T_START, T_N };
struct MacStep { uint8_t a, v, c, x; uint16_t w; };           // action, its value, only if, -, wait after (0.1 s)
struct Macro { char n[14]; char txt[24]; uint8_t t, days, rep, ns, off, x; uint16_t tv; MacStep s[MAC_STEPS]; };
#define MAC_VER 1
Macro macs[MAC_N];
uint8_t macN = 0;
int8_t macRun = -1;                                 // the one running
uint8_t macStepI = 0, macRound = 0;
bool macWaited = false;                             // this round had a wait (no pause needed before the next)
uint32_t macNext = 0, macNoteUntil = 0;
uint16_t macPress[MAC_N];                           // how often each was started: "every other press"

static bool actOk(int a, bool inMacro) {
  if (a >= 0 && a < A_N) return true;
  return !inMacro && a >= A_MAC0 && a < A_MAC0 + macN;
}
void actLabel(uint8_t a, char *o, size_t cap) {
  if (a >= A_MAC0 && a < A_MAC0 + macN) snprintf(o, cap, "M: %s", macs[a - A_MAC0].n);
  else strlcpy(o, a < A_N ? ACT_NAMES[a] : "?", cap);
}

// ---------------------------------------------------------------- reading the signal
static inline bool irNear(uint16_t v, uint16_t want, uint16_t tol) { return v + tol >= want && v <= want + tol; }
// pulse distance, 32 bits, LSB first (NEC, Samsung): the space after each mark is the bit
static bool irBits32(const uint16_t *d, int n, uint32_t &v) {
  if (n < 66) return false;
  v = 0;
  for (int i = 0; i < 32; i++) {
    uint16_t m = d[2 + 2 * i], s = d[3 + 2 * i];
    if (!irNear(m, 560, 300)) return false;
    if (s > 1100 && s < 2300) v |= 1UL << i;
    else if (s < 300 || s > 2300) return false;
  }
  return true;
}
bool irDecode(const uint16_t *d, int n, IrHit &h) {
  memset(&h, 0, sizeof h);
  uint32_t v;
  if (n >= 66 && irNear(d[0], 9000, 1800) && irNear(d[1], 4500, 900) && irBits32(d, n, v)) {
    h.proto = IRP_NEC; h.code = v;
    uint8_t a = v & 0xFF, na = (v >> 8) & 0xFF;
    h.addr = (uint8_t)(a ^ na) == 0xFF ? a : (uint16_t)(v & 0xFFFF);     // 8-bit, or extended 16-bit address
    h.cmd = (v >> 16) & 0xFF;
    return true;
  }
  if (n >= 2 && n <= 4 && irNear(d[0], 9000, 1800) && irNear(d[1], 2250, 600)) {   // NEC: still held
    h.proto = IRP_NEC; h.repeat = true;
    return true;
  }
  if (n >= 66 && irNear(d[0], 4500, 900) && irNear(d[1], 4500, 900) && irBits32(d, n, v)) {
    h.proto = IRP_SAMSUNG; h.code = v; h.addr = v & 0xFFFF; h.cmd = (v >> 16) & 0xFF;
    return true;
  }
  if (n >= 24 && irNear(d[0], 2400, 500)) {         // Sony: the marks' length is the bit (12, 15 or 20 of them)
    uint32_t b = 0;
    int bits = 0;
    for (int i = 2; i < n && bits < 20; i += 2, bits++) if (d[i] > 900) b |= 1UL << bits;
    h.proto = IRP_SONY; h.code = b | (uint32_t)bits << 24; h.cmd = b & 0x7F; h.addr = b >> 7;
    return true;
  }
  if (n >= 8) {                                     // anything else: a fingerprint of the signal's shape
    uint32_t x = 2166136261u;
    for (int i = 0; i + 2 < n; i++) {
      uint32_t a = d[i], c = d[i + 2];
      uint8_t k = c * 10 < a * 8 ? 0 : c * 8 > a * 10 ? 2 : 1;
      x = (x ^ k) * 16777619u;
    }
    h.proto = IRP_OTHER; h.code = x;
    return true;
  }
  return false;
}
void irNameOf(const IrHit &h, char *out, size_t cap) {
  if (h.proto == IRP_NEC && h.addr == 0x00)
    for (const IrName &e : ELEGOO) if (e.cmd == h.cmd) { strlcpy(out, e.name, cap); return; }
  if (h.proto == IRP_OTHER) snprintf(out, cap, "#%08lX", (unsigned long)h.code);
  else snprintf(out, cap, "%s %02X:%02X", h.proto == IRP_SAMSUNG ? "SAMS" : IRP_NAMES[h.proto], h.addr & 0xFF, h.cmd);
}

static uint32_t irKey(const IrHit &h) { return h.proto == IRP_NEC || h.proto == IRP_SAMSUNG ? (uint32_t)h.addr << 8 | h.cmd : h.code; }
int irFind(uint8_t p, uint32_t k) { for (int i = 0; i < irMapN; i++) if (irMap[i].p == p && irMap[i].k == k) return i; return -1; }
void irMapDefaults() {
  irMapN = 0;
  for (int i = 0; i < 21; i++) {
    IrBind &b = irMap[irMapN++];
    memset(&b, 0, sizeof b);
    b.p = IRP_NEC; b.k = ELEGOO[i].cmd; b.a = ELEGOO_ACT[i];
    strlcpy(b.n, ELEGOO[i].name, sizeof b.n);
  }
}
static void putList(Preferences &pr, const char *hk, const char *k, uint8_t ver, const void *p, uint8_t n, size_t one) {
  uint8_t head[2] = { ver, n };
  pr.putBytes(hk, head, 2);
  static const uint8_t none = 0;                    // an empty list is kept as one byte
  if (n) pr.putBytes(k, p, n * one); else pr.putBytes(k, &none, 1);
}
// a list saved by putList: its count (or -1); the bytes into buf (cap entries of size one)
static int getList(Preferences &pr, const char *hk, const char *k, uint8_t ver, void *buf, uint8_t cap, size_t one) {
  uint8_t head[2];
  if (pr.getBytes(hk, head, 2) != 2 || head[0] != ver || head[1] > cap) return -1;
  size_t want = head[1] ? head[1] * one : 1;
  if (pr.getBytesLength(k) != want || pr.getBytes(k, buf, want) != want) return -1;
  return head[1];
}
void irMapSave() {
  Preferences pr;
  if (!pr.begin("c3matrix", false)) return;
  putList(pr, "irmaph", "irmap", IR_MAP_VER, irMap, irMapN, sizeof(IrBind));
  pr.end();
}
void macSave() {
  Preferences pr;
  if (!pr.begin("c3matrix", false)) return;
  putList(pr, "irmach", "irmac", MAC_VER, macs, macN, sizeof(Macro));
  pr.end();
}
void irFeelSave() { Preferences pr; if (pr.begin("c3matrix", false)) { pr.putBytes("irfeel", &feel, sizeof feel); pr.end(); } }
static void feelClamp() {
  feel.hold = constrain(feel.hold, 250, 3000); feel.dbl = constrain(feel.dbl, 150, 1000);
  feel.rdel = constrain(feel.rdel, 100, 1500); feel.rms = constrain(feel.rms, 50, 800);
  feel.led = !!feel.led; feel.panel = !!feel.panel; feel.oled = !!feel.oled; feel.lock = !!feel.lock;
  feel.nf %= 1440; feel.nt %= 1440;
}
static void macClean(Macro &m) {
  m.n[sizeof m.n - 1] = 0; m.txt[sizeof m.txt - 1] = 0;
  if (m.ns > MAC_STEPS) m.ns = MAC_STEPS;
  if (m.t >= T_N) m.t = T_NONE;
  if (m.tv >= 1440) m.tv = 0;
  m.days &= 0x7F; m.off = !!m.off; if (m.rep > 99) m.rep = 1;
  for (int k = 0; k < m.ns; k++) { MacStep &s = m.s[k]; if (!actOk(s.a, true)) s.a = A_NONE; if (s.c >= C_N) s.c = C_ALWAYS; }
}
void irMapLoad() {
  irMapDefaults();
  Preferences pr;
  if (!pr.begin("c3matrix", true)) return;
  static union { IrBind now[IR_BINDS]; IrBindV1 old[IR_BINDS]; } tmp;
  int n = getList(pr, "irmach", "irmac", MAC_VER, macs, MAC_N, sizeof(Macro));   // the macros first: buttons run them
  macN = n > 0 ? n : 0;
  for (int i = 0; i < macN; i++) macClean(macs[i]);
  n = getList(pr, "irmaph", "irmap", IR_MAP_VER, tmp.now, IR_BINDS, sizeof(IrBind));
  if (n >= 0) { memcpy(irMap, tmp.now, n * sizeof(IrBind)); irMapN = n; }
  else if ((n = getList(pr, "irmaph", "irmap", 1, tmp.old, IR_BINDS, sizeof(IrBindV1))) >= 0) {   // from 1.4-1.6
    for (int i = 0; i < n; i++) {
      IrBind &b = irMap[i];
      memset(&b, 0, sizeof b);
      b.p = tmp.old[i].p; b.a = tmp.old[i].a; b.k = tmp.old[i].k; memcpy(b.n, tmp.old[i].n, sizeof b.n);
    }
    irMapN = n;
  }
  for (int i = 0; i < irMapN; i++) {
    IrBind &b = irMap[i];
    b.n[sizeof(b.n) - 1] = 0;
    if (!actOk(b.a, false)) b.a = A_NONE;
    if (!actOk(b.h, false)) b.h = A_NONE;
    if (!actOk(b.d, false)) b.d = A_NONE;
  }
  if (pr.getBytesLength("irfeel") == sizeof feel) pr.getBytes("irfeel", &feel, sizeof feel);
  feelClamp();
  pr.end();
}

// ---------------------------------------------------------------- doing it
void nextLook();                                    // the .ino (further down)
void prevLook();
void route(char *p);
void runQuiet(const char *pathq) {                  // a request of the web app's, done here, its answer dropped
  char q[64];
  strlcpy(q, pathq, sizeof q);
  String sink;
  replyTo = &sink;
  route(q);
  replyTo = nullptr;
}
void macStart(int i);
void macStop() { macRun = -1; }
// a: the action; v: for the ones that switch, 0 = the other way, 1 = on, 2 = off; for A_BRIGHT_SET the per cent
void irDo(uint8_t a, uint8_t v = 0) {
  char q[48];
  auto sw = [v](bool cur) { return v == 1 ? true : v == 2 ? false : !cur; };
  if (a >= A_LOOK0 && a < A_LOOK0 + LOOK_N) { snprintf(q, sizeof q, "/dset?mode=%d", a - A_LOOK0); runQuiet(q); return; }
  if (a >= A_MAC0) { macStart(a - A_MAC0); return; }
  switch (a) {
    case A_LOOK_NEXT: nextLook(); break;
    case A_LOOK_PREV: prevLook(); break;
    case A_BRIGHTER: case A_DIMMER: {
      int b = dev.bright + (a == A_BRIGHTER ? 1 : -1) * max(4, dev.bright / 8);
      dev.bright = (uint8_t)constrain(b, 10, 255);
      devSaveSoon();
      break;
    }
    case A_BRIGHT_SET: if (v) { dev.bright = (uint8_t)constrain(v * 255 / 100, 10, 255); devSaveSoon(); } break;
    case A_STANDBY: standby = sw(standby); break;
    case A_TURN: runQuiet("/dcmd?c=rotate"); break;
    case A_STOP:
      if (alarmLit() || aState == S_NIGHT) alarmStop();
      else if (na::active()) { if (na::play.phase == na::PH_CALL && callUid) ancs::act(callUid, false); na::stop(); }
      break;
    case A_NIGHT: { bool on = sw(aState == S_NIGHT); if (on != (aState == S_NIGHT)) nightLight(on); break; }
    case A_TEST_ALARM: runQuiet("/acmd?c=test&v=10"); break;
    case A_TEST_SUN: runQuiet("/acmd?c=sunrise&v=30"); break;
    case A_NOTE_AGAIN: runQuiet("/ncmd?c=replay"); break;
    case A_NOTE_TEST: runQuiet("/ncmd?c=test&cat=4&app=Messages&who=MATRIX&t=Hello%20from%20the%20remote"); break;
    case A_MUTE: snprintf(q, sizeof q, "/nset?dnd=%d", sw(dnd) ? 1 : 0); runQuiet(q); break;
    case A_PLAY: runQuiet(v == 1 ? "/mc?c=0" : v == 2 ? "/mc?c=1" : "/mc?c=2"); break;
    case A_SONG_NEXT: runQuiet("/mc?c=3"); break;
    case A_SONG_PREV: runQuiet("/mc?c=4"); break;
    case A_LOUDER: runQuiet("/mc?c=5"); break;
    case A_SOFTER: runQuiet("/mc?c=6"); break;
    case A_SCENE_NEXT: case A_SCENE_PREV: case A_COLOURS: {
      netLockTake(); uint8_t sc = apps.scene, pal = apps.mpal; netLockGive();
      if (a == A_COLOURS) snprintf(q, sizeof q, "/mset?mpal=%d", (pal + 1) % 9);
      else snprintf(q, sizeof q, "/mset?scene=%d", (sc + (a == A_SCENE_NEXT ? 1 : SC_N - 1)) % SC_N);
      runQuiet(q);
      break;
    }
    case A_SHAKE: runQuiet("/mset?shake=1"); break;
    case A_UNDO: runQuiet("/mset?undo=1"); break;
    case A_TAP: runQuiet("/mt?tap=1"); break;
    case A_FIRE_LIGHT: fireDo("light", -1); break;
    case A_FIRE_OUT: fireDo("out", 0); break;
    case A_FIRE_ADD: fireDo("add", 10); break;
    case A_FIRE_LOG: fireDo("wood", fs::WOOD_LOG); break;
    case A_FIRE_POKE: fireDo("poke", 0); break;
    case A_FIRE_BLOW: fireDo("blow", 400); break;
    case A_FIRE_MM: fireDo("mm", 0); break;
    case A_TIME: {
      int32_t d, sec;
      if (!localNow(d, sec)) break;
      int hh = sec / 3600, mm = sec / 60 % 60;
      if (!dev.h24) hh = hh % 12 == 0 ? 12 : hh % 12;
      char t[8];
      snprintf(t, sizeof t, "%d:%02d", hh, mm);
      playTest(CAT_OTHER, "", "", t, "");
      haveLast = false;
      break;
    }
    case A_LOCK: feel.lock = sw(feel.lock); irFeelSave(); break;
    case A_MAC_STOP: macStop(); break;
    default: break;
  }
}

// ---------------------------------------------------------------- macros: running them
static bool nightNow() {
  int32_t s = nowSec();
  if (s < 0) return false;
  int m = s / 60;
  return feel.nf <= feel.nt ? m >= feel.nf && m < feel.nt : m >= feel.nf || m < feel.nt;
}
bool macCond(uint8_t c, int i) {
  switch (c) {
    case C_PLAYING: return musicPlaying();
    case C_NOT_PLAYING: return !musicPlaying();
    case C_ON: return !standby;
    case C_STBY: return standby;
    case C_NIGHT: return nowSec() >= 0 && nightNow();
    case C_DAY: return nowSec() >= 0 && !nightNow();
    case C_ODD: return macPress[i] & 1;
    case C_EVEN: return !(macPress[i] & 1);
    case C_PHONE: return ancs::link() == 3;
    case C_NO_PHONE: return ancs::link() != 3;
    case C_NOTE_WAITING: return inbox::freshCount() > 0;
    case C_FIRE: return fs::burning();
    case C_NO_FIRE: return !fs::burning();
    default: return true;
  }
}
void macStart(int i) {
  if (i < 0 || i >= macN || !macs[i].ns) return;
  macPress[i]++;
  macRun = i; macStepI = 0; macRound = 0; macWaited = false;
  macNext = millis();
  Serial.printf("[macro] %s (press %u)\n", macs[i].n, macPress[i]);
}
void macTick(uint32_t now) {
  if (macRun < 0 || (int32_t)(now - macNext) < 0) return;
  Macro &m = macs[macRun];
  while (macStepI < m.ns) {
    const MacStep &s = m.s[macStepI++];
    if (!macCond(s.c, macRun)) continue;          // not now: on to the next, no wait
    if (feel.oled) macNoteUntil = now + 2000;
    if (s.a == A_MAC_END) { macRun = -1; return; }
    if (s.a == A_SAY) { if (m.txt[0]) { playTest(CAT_OTHER, "", "", m.txt, ""); haveLast = false; } }
    else if (s.a < A_MAC0) irDo(s.a, s.v);         // a macro does not start macros
    if (macRun < 0) return;                         // it stopped itself
    if (s.w) { macNext = now + s.w * 100u; macWaited = true; return; }
  }
  if (m.rep == 0 || ++macRound < m.rep) {          // again (0: until stopped); no waits in it: a breath first
    macStepI = 0; macNext = macWaited ? now : now + 250; macWaited = false;
  }
  else macRun = -1;
}
void macEvent(uint8_t t) {                          // something happened: the first macro waiting for it runs
  for (int i = 0; i < macN; i++) if (macs[i].t == t && !macs[i].off) { macStart(i); return; }
}
void macOnNote() { macEvent(T_NOTE); }
void macAuto(uint32_t now) {
  static uint32_t at = 0, offAt = 0;
  static int8_t play = -1, phone = -1, ring = -1;
  static int lastMin = -1;
  static bool started = false;
  if (now - at < 250) return;
  at = now;
  bool p = musicPlaying();
  if (p) { if (play == 0) macEvent(T_PLAY); play = 1; offAt = 0; }
  else if (play == 1) { if (!offAt) offAt = now; else if (now - offAt > 3000) { play = 0; macEvent(T_PAUSE); } }   // stopped a while
  else play = 0;
  int8_t ph = ancs::link() == 3;
  if (phone >= 0 && ph != phone) macEvent(ph ? T_PHONE : T_NO_PHONE);
  phone = ph;
  int8_t r = aState == S_ALARM;
  if (ring == 0 && r) macEvent(T_ALARM);
  ring = r;
  if (!started && now > 4000) { started = true; macEvent(T_START); }
  int32_t d, s;
  if (localNow(d, s)) {
    int m = s / 60;
    if (lastMin >= 0 && m != lastMin) {
      int wd = am::weekdayOf(d);
      for (int i = 0; i < macN; i++) {
        const Macro &x = macs[i];
        if (x.t == T_TIME && !x.off && x.tv == m && (!x.days || (x.days >> wd & 1))) { macStart(i); break; }
      }
    }
    lastMin = m;
  }
}

// ---------------------------------------------------------------- a press, a hold, a double press
// A button with only a press acts at once (and again and again while held, for the ones that make sense so). With a
// hold or a double press set, it waits: up before the hold time = a press, unless a second one comes quickly.
struct { int b = -1; uint32_t downAt = 0, seen = 0, repAt = 0; bool fired = false; uint8_t holdA = A_NONE; } dn;
int pend = -1;                                      // released, waiting a moment for a second press
uint32_t pendBy = 0;

bool keyFire(int b, uint8_t trig, uint32_t now) {   // returns whether it acted
  const IrBind &m = irMap[b];
  uint8_t a = trig == 1 ? m.h : trig == 2 ? m.d : m.a;
  irLastBind = b; irLastAct = a; irLastTrig = trig; irWaiting = false;
  irBlocked = feel.lock && a != A_LOCK;
  if (feel.oled) irNoteUntil = now + 1400;
  if (a == A_NONE || irBlocked) return false;
  irDo(a);
  return true;
}
void keyUp(uint32_t now) {
  int b = dn.b;
  dn.b = -1;
  if (b < 0 || dn.fired) return;
  if (irMap[b].d != A_NONE) { pend = b; pendBy = dn.seen + feel.dbl; } else keyFire(b, 0, now);
}
void keyPress(int b, uint32_t now) {
  if (b >= 0 && irMap[b].d != A_NONE && ((pend == b && (int32_t)(now - pendBy) <= 0) || (dn.b == b && !dn.fired))) {
    pend = -1;
    dn.b = b; dn.downAt = dn.seen = now; dn.fired = true; dn.holdA = A_NONE;
    keyFire(b, 2, now);
    return;
  }
  if (dn.b >= 0) keyUp(now);
  if (pend >= 0) { int p = pend; pend = -1; keyFire(p, 0, now); }
  dn.b = b; dn.downAt = dn.seen = now; dn.fired = false; dn.holdA = A_NONE;
  irLastBind = b; irBlocked = false;
  if (b < 0) { irWaiting = false; return; }
  const IrBind &m = irMap[b];
  if (m.h == A_NONE && m.d == A_NONE) {
    dn.fired = true;
    if (keyFire(b, 0, now) && actRepeats(m.a)) { dn.holdA = m.a; dn.repAt = now + feel.rdel; }
  } else irWaiting = true;
}
void keyHeld(int b, uint32_t now) {
  if (dn.b < 0 || dn.b != b) return;
  dn.seen = now;
  const IrBind &m = irMap[b];
  if (!dn.fired) {
    if (now - dn.downAt >= feel.hold) {
      bool h = m.h != A_NONE;
      uint8_t a = h ? m.h : m.a;
      dn.fired = true;
      if (keyFire(b, h ? 1 : 0, now) && actRepeats(a)) { dn.holdA = a; dn.repAt = now + feel.rms; }
    }
  } else if (dn.holdA != A_NONE && (int32_t)(now - dn.repAt) >= 0) {
    irDo(dn.holdA);
    dn.repAt = now + feel.rms;
  }
}
void keyTick(uint32_t now) {
  if (dn.b >= 0 && now - dn.seen > 220) keyUp(now);   // no frame for a while: it was let go
  if (pend >= 0 && (int32_t)(now - pendBy) > 0) { int p = pend; pend = -1; keyFire(p, 0, now); }
}
// the OLED's last line for a press
void irNoteLine(char *o, size_t cap) {
  if (irLastBind < 0) { strlcpy(o, "NOT ON THE LIST", cap); return; }
  if (irWaiting) { strlcpy(o, "...", cap); return; }
  if (irBlocked) { strlcpy(o, "LOCKED", cap); return; }
  char nm[24];
  actLabel(irLastAct, nm, sizeof nm);
  snprintf(o, cap, "%s%s", irLastTrig == 1 ? "HOLD: " : irLastTrig == 2 ? "2x: " : "", nm);
}

void irAttach() {
  if (irPinOn != 255) { detachInterrupt(digitalPinToInterrupt(irPinOn)); irPinOn = 255; }
  if (!irOn) return;
  pinMode(irPin, INPUT_PULLUP);                     // the receiver's output idles high, pulls low on light
  irN = 0; irDoneN = 0;
  attachInterrupt(digitalPinToInterrupt(irPin), irIsr, CHANGE);
  irPinOn = irPin;
}
void irLoad() {
  irMapLoad();
  Preferences p;
  if (p.begin("c3matrix", true)) { irOn = p.getBool("iron", true); irPin = p.getUChar("irpin", 4); p.end(); }
  bool ok = false;
  for (uint8_t q : IR_PINS) ok |= q == irPin;
  if (!ok) irPin = 4;
  irAttach();
}
void irSave() { Preferences p; if (p.begin("c3matrix", false)) { p.putBool("iron", irOn); p.putUChar("irpin", irPin); p.end(); } }

void irStep(uint32_t now) {
  macAuto(now);
  macTick(now);
  keyTick(now);
  if (!irOn) return;
  uint16_t d[IR_MAXD];
  int n = 0;
  noInterrupts();
  if (!irDoneN && irN >= 2 && micros() - irLastEdge > 20000) {   // the last frame: no edge after it yet
    for (uint8_t i = 0; i < irN; i++) irDone[i] = irDur[i];
    irDoneN = irN; irN = 0;
  }
  if (irDoneN) { n = irDoneN; for (int i = 0; i < n; i++) d[i] = irDone[i]; irDoneN = 0; }
  interrupts();
  if (!n) return;
  IrHit h;
  if (!irDecode(d, n, h)) return;
  bool rep = h.repeat;
  if (rep) {                                        // NEC's "still held": the last button, if it was just now
    if (!irHave || irLast.proto != IRP_NEC || now - irLastAt > 250) return;
    h = irLast; h.repeat = true;
  } else if (irHave && h.proto == irLast.proto && h.code == irLast.code &&
             now - irLastAt < (h.proto == IRP_OTHER ? 200u : h.proto == IRP_SONY ? 120u : 160u)) {
    rep = h.repeat = true;                          // the whole frame again while held (Sony, Samsung, some NEC)
  }
  char name[16];
  int bind = irFind(h.proto, irKey(h));
  if (bind >= 0) strlcpy(name, irMap[bind].n, sizeof name); else irNameOf(h, name, sizeof name);
  irLast = h; irHave = true; irLastAt = now;
  strlcpy(irLastName, name, sizeof irLastName);
  if (feel.oled) irNoteUntil = now + 1400;
  if (rep) { keyHeld(bind, now); return; }
  irCount++;
  Serial.printf("[ir] %s (%s %04X:%02X)\n", name, IRP_NAMES[h.proto], h.addr, h.cmd);
  if (feel.led) ledUntil = now + 299;               // one short blink
  if (feel.panel) irFlashUntil = now + 180;
  keyPress(bind, now);
}

// ---------------------------------------------------------------- the web app
void webIr() {
  uint32_t now = millis();
  String o = "{\"on\":"; o += irOn ? 1 : 0;
  o += ",\"pin\":"; o += irPin;
  o += ",\"n\":"; o += irCount;
  o += ",\"lock\":"; o += feel.lock;
  o += ",\"last\":";
  if (irHave) {
    o += "{\"name\":"; jstr(o, irLastName);
    o += ",\"pi\":"; o += irLast.proto; o += ",\"k\":"; o += irKey(irLast);
    o += ",\"i\":"; o += irLastBind; o += ",\"act\":"; o += irLastAct; o += ",\"trig\":"; o += irLastTrig;
    o += ",\"wait\":"; o += irWaiting ? 1 : 0; o += ",\"blk\":"; o += irBlocked ? 1 : 0;
    o += ",\"p\":\""; o += IRP_NAMES[irLast.proto];
    o += "\",\"a\":"; o += irLast.addr; o += ",\"c\":"; o += irLast.cmd;
    o += ",\"rep\":"; o += irLast.repeat ? 1 : 0;
    o += ",\"ago\":"; o += (now - irLastAt) / 100;  // tenths of a second
    o += '}';
  } else o += "null";
  o += ",\"mac\":{\"run\":"; o += macRun;
  if (macRun >= 0) {
    o += ",\"step\":"; o += macStepI; o += ",\"of\":"; o += macs[macRun].ns; o += ",\"round\":"; o += macRound;
    o += ",\"left\":"; o += (int32_t)(macNext - now) > 0 ? (macNext - now) / 100 : 0;
  }
  o += "}}";
  webJson(o);
}
String irMapJson() {
  String o = "{\"map\":[";
  for (int i = 0; i < irMapN; i++) {
    if (i) o += ',';
    const IrBind &b = irMap[i];
    o += "{\"p\":"; o += b.p; o += ",\"k\":"; o += b.k;
    o += ",\"n\":"; jstr(o, b.n);
    o += ",\"a\":"; o += b.a; o += ",\"h\":"; o += b.h; o += ",\"d\":"; o += b.d; o += '}';
  }
  o += "],\"max\":"; o += IR_BINDS; o += '}';
  return o;
}
void webIrMap() { webJson(irMapJson()); }
void webIrFeel() {
  String o = "{\"hold\":"; o += feel.hold; o += ",\"dbl\":"; o += feel.dbl; o += ",\"rdel\":"; o += feel.rdel;
  o += ",\"rms\":"; o += feel.rms; o += ",\"fled\":"; o += feel.led; o += ",\"fpan\":"; o += feel.panel;
  o += ",\"foled\":"; o += feel.oled; o += ",\"lock\":"; o += feel.lock; o += ",\"nf\":"; o += feel.nf;
  o += ",\"nt\":"; o += feel.nt; o += '}';
  webJson(o);
}
static void cleanName(String n, char *out, size_t cap) {
  n.trim();
  for (unsigned i = 0; i < n.length(); i++) if ((uint8_t)n[i] < 0x20 || n[i] == '"' || n[i] == '\\') n[i] = ' ';
  strlcpy(out, n.c_str(), cap);
}
void webIrSet() {
  bool map = false, fl = false;
  if (reqHas("on") || reqHas("pin")) {
    if (reqHas("on")) irOn = argInt("on", 0, 1, 1);
    if (reqHas("pin")) { int p = argInt("pin", 0, 21, irPin); for (uint8_t q : IR_PINS) if (q == p) irPin = p; }
    irAttach();
    irSave();
  }
  const char *const FK[] = { "hold", "dbl", "rdel", "rms", "fled", "fpan", "foled", "lock", "nf", "nt" };
  for (const char *k : FK) if (reqHas(k)) fl = true;
  if (fl) {
    feel.hold = argInt("hold", 0, 9999, feel.hold); feel.dbl = argInt("dbl", 0, 9999, feel.dbl);
    feel.rdel = argInt("rdel", 0, 9999, feel.rdel); feel.rms = argInt("rms", 0, 9999, feel.rms);
    feel.led = argInt("fled", 0, 1, feel.led); feel.panel = argInt("fpan", 0, 1, feel.panel);
    feel.oled = argInt("foled", 0, 1, feel.oled); feel.lock = argInt("lock", 0, 1, feel.lock);
    feel.nf = argInt("nf", 0, 1439, feel.nf); feel.nt = argInt("nt", 0, 1439, feel.nt);
    feelClamp();
    irFeelSave();
    webIrFeel();
    return;
  }
  auto act = [](const char *k, uint8_t cur) { int a = argInt(k, 0, 255, cur); return actOk(a, false) ? (uint8_t)a : cur; };
  if (reqHas("reset")) { irMapDefaults(); map = true; }
  else if (reqHas("add")) {                         // a button of another remote
    int p = argInt("p", 0, IRP_OTHER, -1);
    uint32_t k = strtoul(reqArg("k").c_str(), nullptr, 10);
    if (p >= 0 && irFind(p, k) < 0 && irMapN < IR_BINDS) {
      IrBind &b = irMap[irMapN++];
      memset(&b, 0, sizeof b);
      b.p = p; b.k = k; b.a = act("a", A_NONE);
      cleanName(reqArg("n"), b.n, sizeof b.n);
      if (!b.n[0]) snprintf(b.n, sizeof b.n, "BUTTON %d", irMapN);
    }
    map = true;
  } else if (reqHas("del")) {
    int i = argInt("del", 0, IR_BINDS - 1, -1);
    if (i >= 0 && i < irMapN) { memmove(&irMap[i], &irMap[i + 1], (irMapN - i - 1) * sizeof(IrBind)); irMapN--; dn.b = -1; pend = -1; }
    map = true;
  } else if (reqHas("i")) {
    int i = argInt("i", 0, IR_BINDS - 1, -1);
    if (i >= 0 && i < irMapN) {
      IrBind &b = irMap[i];
      b.a = act("a", b.a); b.h = act("h", b.h); b.d = act("d", b.d);
      if (reqHas("n")) { char n[12]; cleanName(reqArg("n"), n, sizeof n); if (n[0]) strlcpy(b.n, n, sizeof b.n); }
    }
    map = true;
  }
  if (map) { irMapSave(); webIrMap(); } else webIr();
}

String macJson() {
  String o = "{\"mac\":[";
  for (int i = 0; i < macN; i++) {
    const Macro &m = macs[i];
    if (i) o += ',';
    o += "{\"n\":"; jstr(o, m.n); o += ",\"x\":"; jstr(o, m.txt);
    o += ",\"t\":"; o += m.t; o += ",\"tv\":"; o += m.tv; o += ",\"days\":"; o += m.days;
    o += ",\"rep\":"; o += m.rep; o += ",\"off\":"; o += m.off; o += ",\"s\":[";
    for (int k = 0; k < m.ns; k++) {
      const MacStep &s = m.s[k];
      if (k) o += ',';
      o += '['; o += s.a; o += ','; o += s.v; o += ','; o += s.c; o += ','; o += s.w; o += ']';
    }
    o += "]}";
  }
  o += "],\"max\":"; o += MAC_N; o += ",\"steps\":"; o += MAC_STEPS; o += ",\"run\":"; o += macRun; o += '}';
  return o;
}
void webMac() { webJson(macJson()); }
// a macro gone: the buttons and the one running that point at the ones after it move up
static void macGone(int i) {
  auto fix = [i](uint8_t &a) {
    if (a < A_MAC0) return;
    int k = a - A_MAC0;
    a = k == i ? A_NONE : k > i ? a - 1 : a;
  };
  for (int b = 0; b < irMapN; b++) { fix(irMap[b].a); fix(irMap[b].h); fix(irMap[b].d); }
  if (macRun == i) macRun = -1; else if (macRun > i) macRun--;
  memmove(&macPress[i], &macPress[i + 1], (MAC_N - i - 1) * sizeof macPress[0]);
  macPress[MAC_N - 1] = 0;
}
void webMacSet() {
  bool save = false;
  if (reqHas("run")) { macStart(argInt("run", 0, MAC_N - 1, -1)); webMac(); return; }
  if (reqHas("stop")) { macStop(); webMac(); return; }
  if (reqHas("del")) {
    int i = argInt("del", 0, MAC_N - 1, -1);
    if (i >= 0 && i < macN) {
      memmove(&macs[i], &macs[i + 1], (macN - i - 1) * sizeof(Macro));
      macN--;
      macGone(i);
      irMapSave();
      save = true;
    }
  } else if (reqHas("dup")) {
    int i = argInt("dup", 0, MAC_N - 1, -1);
    if (i >= 0 && i < macN && macN < MAC_N) {
      macs[macN] = macs[i];
      Macro &m = macs[macN];
      char n[sizeof m.n];
      snprintf(n, sizeof n, "%.10s 2", macs[i].n);
      strlcpy(m.n, n, sizeof m.n);
      if (m.t) m.off = 1;                           // a copy waits until it is switched on
      macPress[macN] = 0;
      macN++;
      save = true;
    }
  } else if (reqHas("n") || reqHas("s") || reqHas("i")) {
    int i = argInt("i", -1, MAC_N - 1, -1);
    bool fresh = i < 0 || i >= macN;
    if (fresh && macN >= MAC_N) { webJson("{\"err\":\"full\"}"); return; }
    static Macro m;
    if (fresh) { memset(&m, 0, sizeof m); m.rep = 1; m.days = 0x7F; } else m = macs[i];
    if (reqHas("n")) cleanName(reqArg("n"), m.n, sizeof m.n);
    if (!m.n[0]) snprintf(m.n, sizeof m.n, "MACRO %d", fresh ? macN + 1 : i + 1);
    if (reqHas("x")) cleanName(reqArg("x"), m.txt, sizeof m.txt);
    m.t = argInt("t", 0, T_N - 1, m.t);
    m.tv = argInt("tv", 0, 1439, m.tv);
    m.days = argInt("days", 0, 127, m.days);
    m.rep = argInt("rep", 0, 99, m.rep);
    m.off = argInt("off", 0, 1, m.off);
    if (reqHas("s")) {                              // "a.v.c.w,a.v.c.w": every step, in order
      String s = reqArg("s");
      m.ns = 0;
      const char *p = s.c_str();
      while (*p && m.ns < MAC_STEPS) {
        long f[4] = { 0, 0, 0, 0 };
        for (int k = 0; k < 4; k++) {
          char *e;
          f[k] = strtol(p, &e, 10);
          p = e;
          if (*p == '.') p++; else break;
        }
        while (*p && *p != ',') p++;
        if (*p == ',') p++;
        if (!actOk(f[0], true)) continue;
        MacStep &st = m.s[m.ns++];
        st.a = f[0]; st.v = constrain(f[1], 0, 255); st.c = f[2] >= 0 && f[2] < C_N ? f[2] : C_ALWAYS;
        st.x = 0; st.w = constrain(f[3], 0, 36000);
      }
    }
    if (fresh) { i = macN++; macPress[i] = 0; }
    if (macRun == i) macRun = -1;                   // changed while running: it stops
    macs[i] = m;
    save = true;
  }
  if (save) macSave();
  webMac();
}
