// ir.h: an IR receiver for a remote control. A VS1838B / TSOP38238 (or a 3-pin receiver module) on GPIO 4, powered from
// 3V3 (never 5V: its output would be 5 V on the C3's pin). Reads NEC (the ELEGOO 21-key kit remote, most small remotes),
// Samsung and Sony, and tells any other remote's buttons apart by the shape of their signal.
// Every button does what it is set to do (the web app: Device > Remote): one of the IR_ACT actions below. The ELEGOO
// remote's 21 buttons are on the list from the start (with a set of actions to begin with); buttons of any other remote
// are added from the web app, with a name. Saved in "c3matrix" ("irmap"). The OLED shows each press and what it did.
//   /ir                  {on, pin, n, last:{name, p, pi, k, i, act, a, c, rep, ago} | null}     (polled: light)
//   /irmap               {map:[{p, k, n, a}]}   every button on the list and its action
//   /irset?on=0|1&pin=   the receiver on / off, its pin (0 1 2 4 7 10 20 21)
//          ?i=&a=        button i does action a        ?i=&n=   its name
//          ?add=1&p=&k=&n=&a=   a button of another remote (p, k from /ir's last)     ?del=i   off the list
//          ?reset=1      the ELEGOO remote's buttons and actions as at the start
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
// ---------------------------------------------------------------- what a button can do
enum {
  A_NONE, A_LOOK_NEXT, A_LOOK_PREV, A_LOOK0,                                  // A_LOOK0 + LOOK_*: that look
  A_BRIGHTER = A_LOOK0 + LOOK_N, A_DIMMER, A_STANDBY, A_TURN,
  A_STOP, A_NIGHT, A_TEST_ALARM, A_TEST_SUN,
  A_NOTE_AGAIN, A_NOTE_TEST, A_MUTE,
  A_PLAY, A_SONG_NEXT, A_SONG_PREV, A_LOUDER, A_SOFTER,
  A_SCENE_NEXT, A_SCENE_PREV, A_SHAKE, A_UNDO, A_TAP, A_COLOURS,
  A_FIRE_LIGHT, A_FIRE_OUT, A_FIRE_ADD, A_FIRE_LOG, A_FIRE_POKE, A_FIRE_BLOW, A_FIRE_MM,
  A_TIME,
  A_N
};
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
};
static_assert(sizeof(ACT_NAMES) / sizeof(ACT_NAMES[0]) == A_N, "one name per action");
static bool actRepeats(uint8_t a) { return a == A_BRIGHTER || a == A_DIMMER || a == A_LOUDER || a == A_SOFTER || a == A_FIRE_BLOW; }

struct IrBind { uint8_t p, a; char n[12]; uint32_t k; };   // protocol, action, name, key (addr << 8 | cmd, or the code)
#define IR_BINDS 48
#define IR_MAP_VER 1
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
uint8_t irLastAct = A_NONE;
uint32_t irLastAt = 0, irCount = 0, irNoteUntil = 0;
bool irHave = false;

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

// ---------------------------------------------------------------- the list of buttons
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
void irMapSave() {
  Preferences pr;
  if (!pr.begin("c3matrix", false)) return;
  uint8_t head[2] = { IR_MAP_VER, irMapN };
  pr.putBytes("irmaph", head, 2);
  static const uint8_t none = 0;                   // an empty list is kept as one byte
  if (irMapN) pr.putBytes("irmap", irMap, irMapN * sizeof(IrBind)); else pr.putBytes("irmap", &none, 1);
  pr.end();
}
void irMapLoad() {
  irMapDefaults();
  Preferences pr;
  if (!pr.begin("c3matrix", true)) return;
  uint8_t head[2];
  if (pr.getBytes("irmaph", head, 2) == 2 && head[0] == IR_MAP_VER && head[1] <= IR_BINDS) {
    static IrBind tmp[IR_BINDS];
    size_t want = head[1] ? head[1] * sizeof(IrBind) : 1;
    if (pr.getBytesLength("irmap") == want && pr.getBytes("irmap", tmp, want) == want) {
      memcpy(irMap, tmp, head[1] * sizeof(IrBind));
      irMapN = head[1];
      for (int i = 0; i < irMapN; i++) { irMap[i].n[sizeof(irMap[i].n) - 1] = 0; if (irMap[i].a >= A_N) irMap[i].a = A_NONE; }
    }
  }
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
void irDo(uint8_t a) {
  char q[48];
  if (a >= A_LOOK0 && a < A_LOOK0 + LOOK_N) { snprintf(q, sizeof q, "/dset?mode=%d", a - A_LOOK0); runQuiet(q); return; }
  switch (a) {
    case A_LOOK_NEXT: nextLook(); break;
    case A_LOOK_PREV: prevLook(); break;
    case A_BRIGHTER: case A_DIMMER: {
      int b = dev.bright + (a == A_BRIGHTER ? 1 : -1) * max(4, dev.bright / 8);
      dev.bright = (uint8_t)constrain(b, 10, 255);
      devSaveSoon();
      break;
    }
    case A_STANDBY: standby = !standby; break;
    case A_TURN: runQuiet("/dcmd?c=rotate"); break;
    case A_STOP:
      if (alarmLit() || aState == S_NIGHT) alarmStop();
      else if (na::active()) { if (na::play.phase == na::PH_CALL && callUid) ancs::act(callUid, false); na::stop(); }
      break;
    case A_NIGHT: nightLight(aState != S_NIGHT); break;
    case A_TEST_ALARM: runQuiet("/acmd?c=test&v=10"); break;
    case A_TEST_SUN: runQuiet("/acmd?c=sunrise&v=30"); break;
    case A_NOTE_AGAIN: runQuiet("/ncmd?c=replay"); break;
    case A_NOTE_TEST: runQuiet("/ncmd?c=test&cat=4&app=Messages&who=MATRIX&t=Hello%20from%20the%20remote"); break;
    case A_MUTE: snprintf(q, sizeof q, "/nset?dnd=%d", dnd ? 0 : 1); runQuiet(q); break;
    case A_PLAY: runQuiet("/mc?c=2"); break;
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
    default: break;
  }
}
// a press: what its button on the list does (held: only the ones that make sense again and again, every 150 ms)
void irPressed(const IrHit &h, int bind, bool repeat, uint32_t now) {
  static uint32_t downAt = 0, lastRep = 0;
  (void)h;
  irLastBind = bind;
  irLastAct = bind >= 0 ? irMap[bind].a : A_NONE;
  if (!repeat) downAt = now;
  if (bind < 0 || irLastAct == A_NONE) return;
  if (repeat) {
    if (!actRepeats(irLastAct) || now - downAt < 400 || now - lastRep < 150) return;
    lastRep = now;
  }
  irDo(irLastAct);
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
  } else if (irHave && h.proto == irLast.proto && h.code == irLast.code && now - irLastAt < 200) {
    rep = h.repeat = true;                          // Sony and Samsung send the whole frame again while held
  }
  char name[16];
  int bind = irFind(h.proto, irKey(h));
  if (bind >= 0) strlcpy(name, irMap[bind].n, sizeof name); else irNameOf(h, name, sizeof name);
  irLast = h; irHave = true; irLastAt = now;
  strlcpy(irLastName, name, sizeof irLastName);
  if (!rep) { irCount++; Serial.printf("[ir] %s (%s %04X:%02X)\n", name, IRP_NAMES[h.proto], h.addr, h.cmd); }
  irNoteUntil = now + 1200;
  irPressed(h, bind, rep, now);
}

void webIr() {
  String o = "{\"on\":"; o += irOn ? 1 : 0;
  o += ",\"pin\":"; o += irPin;
  o += ",\"n\":"; o += irCount;
  o += ",\"last\":";
  if (irHave) {
    o += "{\"name\":"; jstr(o, irLastName);
    o += ",\"pi\":"; o += irLast.proto; o += ",\"k\":"; o += irKey(irLast);
    o += ",\"i\":"; o += irLastBind; o += ",\"act\":"; o += irLastAct;
    o += ",\"p\":\""; o += IRP_NAMES[irLast.proto];
    o += "\",\"a\":"; o += irLast.addr; o += ",\"c\":"; o += irLast.cmd;
    o += ",\"rep\":"; o += irLast.repeat ? 1 : 0;
    o += ",\"ago\":"; o += (millis() - irLastAt) / 100;  // tenths of a second
    o += '}';
  } else o += "null";
  o += '}';
  webJson(o);
}
String irMapJson() {
  String o = "{\"map\":[";
  for (int i = 0; i < irMapN; i++) {
    if (i) o += ',';
    o += "{\"p\":"; o += irMap[i].p; o += ",\"k\":"; o += irMap[i].k;
    o += ",\"n\":"; jstr(o, irMap[i].n); o += ",\"a\":"; o += irMap[i].a; o += '}';
  }
  o += "],\"max\":"; o += IR_BINDS; o += '}';
  return o;
}
void webIrMap() { webJson(irMapJson()); }
static void cleanName(String n, char *out, size_t cap) {
  n.trim();
  for (unsigned i = 0; i < n.length(); i++) if ((uint8_t)n[i] < 0x20 || n[i] == '"' || n[i] == '\\') n[i] = ' ';
  strlcpy(out, n.c_str(), cap);
}
void webIrSet() {
  bool map = false;
  if (reqHas("on") || reqHas("pin")) {
    if (reqHas("on")) irOn = argInt("on", 0, 1, 1);
    if (reqHas("pin")) { int p = argInt("pin", 0, 21, irPin); for (uint8_t q : IR_PINS) if (q == p) irPin = p; }
    irAttach();
    irSave();
  }
  if (reqHas("reset")) { irMapDefaults(); map = true; }
  else if (reqHas("add")) {                         // a button of another remote
    int p = argInt("p", 0, IRP_OTHER, -1);
    uint32_t k = strtoul(reqArg("k").c_str(), nullptr, 10);
    if (p >= 0 && irFind(p, k) < 0 && irMapN < IR_BINDS) {
      IrBind &b = irMap[irMapN++];
      memset(&b, 0, sizeof b);
      b.p = p; b.k = k; b.a = argInt("a", 0, A_N - 1, A_NONE);
      cleanName(reqArg("n"), b.n, sizeof b.n);
      if (!b.n[0]) snprintf(b.n, sizeof b.n, "BUTTON %d", irMapN);
    }
    map = true;
  } else if (reqHas("del")) {
    int i = argInt("del", 0, IR_BINDS - 1, -1);
    if (i >= 0 && i < irMapN) { memmove(&irMap[i], &irMap[i + 1], (irMapN - i - 1) * sizeof(IrBind)); irMapN--; }
    map = true;
  } else if (reqHas("i")) {
    int i = argInt("i", 0, IR_BINDS - 1, -1);
    if (i >= 0 && i < irMapN) {
      if (reqHas("a")) irMap[i].a = argInt("a", 0, A_N - 1, irMap[i].a);
      if (reqHas("n")) { char n[12]; cleanName(reqArg("n"), n, sizeof n); if (n[0]) strlcpy(irMap[i].n, n, sizeof irMap[i].n); }
    }
    map = true;
  }
  if (map) { irMapSave(); webIrMap(); } else webIr();
}
