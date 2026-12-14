// ir.h: an IR receiver for a remote control. A VS1838B / TSOP38238 (or a 3-pin receiver module) on GPIO 4, powered from
// 3V3 (never 5V: its output would be 5 V on the C3's pin). Reads NEC (the ELEGOO 21-key kit remote, most small remotes),
// Samsung and Sony, and tells any other remote's buttons apart by the shape of their signal.
// MODES: what a button does depends on what the panel shows. Every button on the list has a press, a hold and a double
// press for EVERY MODE, and may have its own in each mode: MUSIC, FIRE, CLOCK, DIM CLOCK, BADGE, STARS, GLOW, DARK, a
// NOTIFICATION showing, the ALARM (or sunrise, night light), STANDBY. Not set in a mode: as in every mode. The ELEGOO
// remote's 21 buttons start with a set (in the fire VOL+ blows and UP adds 10 minutes, in the music VOL+/- is the
// iPhone's volume, the alarm stops with any button, standby wakes with any...). The web app sets it all (Device > Remote).
// THE FEEL: how long a hold is, how quick a double press, how fast a held one repeats (or not), what shows a press (the
// blue LED, a dot on the panel in the mode's colour, the OLED), a level bar on the panel (brightness, the iPhone's volume,
// the fire's time, the sleep timer), the lock (the remote does nothing but unlock), the sleep timer (its step, the music
// paused, a fade in its last minute). TEACH ANOTHER REMOTE: each button can have a second code, of any remote (a TV's):
// that one's press does the same. HELP: the OLED lists what each button does in the mode showing. Saved in "c3matrix"
// ("irmap", "irlay", "irfeel").
//   /ir                  {on, pin, n, lock, now (the mode now), sleep (s left), learn (button, -1), lres, lname,
//                         last:{name, p, pi, k, i, act, trig, mode, wait, blk, a, c, rep, ago} | null}
//   /irmap               {map:[{p, k, n, a, h, d, tn (its taught code)}]}   every button and its three actions in every mode
//   /irlay?m=            {m, l:[[a, h, d] per button]} (255: as in every mode)    /irlay: {cnt:[own per mode], now}
//   /irset?on=0|1&pin=   the receiver on / off, its pin (0 1 2 4 7 10 20 21)
//          ?i=&a=|h=|d=  button i in every mode (&m=1..11: in that mode; 255 = as in every mode)    ?i=&n=   its name
//          ?add=1&p=&k=&n=&a=   a button of another remote (p, k from /ir's last)     ?del=i   off the list
//          ?reset=1      the ELEGOO remote's buttons and actions as at the start (all modes)
//          ?m=&clear=1   a mode: every button as in every mode        ?m=&first=1   a mode's own set as at the start
//          ?learn=i      the next press of a button not on the list: button i's second code (-1: stop)
//          ?i=&forget=1  its second code off      ?forgetall=1   all of them
//          ?hold= &dbl= &rdel= &rms= (ms) &fled= &fpan= &foled= &lock= &osd= &rep= &spause= &sfade= (0|1) &sstep= (min)
//                        the feel -> /irs
//   /irsleep?m=          the sleep timer: in m minutes (0: off)
//   /irs                 the feel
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
  A_LOCK,                                           // the remote locked / open
  A_WAKE, A_CALL_YES, A_CALL_NO, A_H24, A_TEMPO_X2, A_TEMPO_HALF, A_FIRE_LESS,
  A_BR10, A_BR25, A_BR50, A_BR75, A_BR100, A_BR_STEP,                         // brightness: a set one, the next of them
  A_SLEEP_ADD, A_SLEEP_30, A_SLEEP_60, A_SLEEP_OFF,                           // the sleep timer
  A_WOOD0,                                                                    // + a kind of wood (but WOOD_LOG: A_FIRE_LOG)
  A_COLOURS_PREV = A_WOOD0 + fs::WOOD_N, A_MAUTO, A_SONG_NAME, A_FADE, A_QUIET, A_HELP,
  A_N
};
#define IR_SAME 255                                 // in a mode: as in every mode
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
  "LOCK", "WAKE UP", "ANSWER", "DECLINE", "12 / 24 HOURS", "TEMPO x2", "TEMPO HALF", "FIRE -10 MIN",
  "BRIGHTNESS 10%", "BRIGHTNESS 25%", "BRIGHTNESS 50%", "BRIGHTNESS 75%", "BRIGHTNESS 100%", "BRIGHTNESS STEP",
  "SLEEP +", "SLEEP 30 MIN", "SLEEP 1 HOUR", "SLEEP OFF",
  "KINDLING", "A LOG", "A BIG LOG", "A PINE CONE", "BIRCH", "DRIFTWOOD", "PAPER", "A CHRISTMAS TREE",
  "PREVIOUS COLOURS", "RANDOMIZER", "THE SONG'S NAME", "FADE ON / OFF", "QUIET HOURS", "THESE BUTTONS",
};
static_assert(fs::WOOD_N == 8, "a name for each wood");
static_assert(sizeof(ACT_NAMES) / sizeof(ACT_NAMES[0]) == A_N, "one name per action");
static bool actRepeats(uint8_t a) {
  return a == A_BRIGHTER || a == A_DIMMER || a == A_LOUDER || a == A_SOFTER || a == A_FIRE_BLOW || a == A_FIRE_POKE;
}

// ---------------------------------------------------------------- the modes: what shows on the panel
enum { M_ALL, M_NOTE = LOOK_N, M_ALARM, M_STBY, M_N };       // 1 .. LOOK_N - 1: the looks (music .. dark)
const char *const MODE_NAMES[M_N] = { "REMOTE", "MUSIC", "FIRE", "CLOCK", "DIM CLOCK", "BADGE", "STARS", "GLOW", "DARK",
                                      "NOTIFICATION", "ALARM", "STANDBY" };
static_assert(LOOK_N == 9, "the modes follow the looks");
uint8_t irModeNow() {
  if (alarmActive()) return M_ALARM;                // the alarm, the sunrise, the night light
  if (standby) return M_STBY;
  if (na::active()) return M_NOTE;
  uint8_t L = lookNow();
  return L >= 1 && L < LOOK_N ? L : M_ALL;
}

// ---------------------------------------------------------------- the feel
struct IrFeel { uint16_t hold, dbl, rdel, rms; uint8_t led, panel, oled, lock, osd, rep, spause, sfade, sstep, x[3]; };
const IrFeel FEEL_DEFAULT = { 600, 400, 400, 150, 1, 0, 1, 0, 1, 1, 1, 1, 15, { 0, 0, 0 } };
IrFeel feel = FEEL_DEFAULT;

// ---------------------------------------------------------------- the list of buttons, and each mode's own
// protocol; press, hold, double (every mode); name; key; a second code (another remote's: p2 = 255 none)
struct IrBind { uint8_t p, a, h, d; char n[12]; uint32_t k; uint8_t p2, x[3]; uint32_t k2; };
struct IrBindV3 { uint8_t p, a, h, d; char n[12]; uint32_t k; };  // 1.7-1.8
struct IrBindV1 { uint8_t p, a; char n[12]; uint32_t k; };        // 1.4-1.6: one action
#define IR_BINDS 48
#define IR_MAP_VER 4                                // 3: 1.8; 2: 1.7 (macros on 43-46 and 64+); 1: 1.4-1.6
IrBind irMap[IR_BINDS];
uint8_t irMapN = 0;
uint8_t irLay[M_N - 1][IR_BINDS][3];                // mode 1.. : [button][press, hold, double], IR_SAME = as every mode
// the ELEGOO remote in every mode, to begin with (each one can be changed)
const uint8_t ELEGOO_ACT[21] = {
  A_STANDBY, A_BRIGHTER, A_STOP,
  A_SONG_PREV, A_PLAY, A_SONG_NEXT,
  A_LOOK_PREV, A_DIMMER, A_LOOK_NEXT,
  A_LOOK0 + LOOK_AUTO, A_TIME, A_NOTE_AGAIN,
  A_LOOK0 + LOOK_MUSIC, A_LOOK0 + LOOK_FIRE, A_LOOK0 + LOOK_CLOCK, A_LOOK0 + LOOK_DIM, A_LOOK0 + LOOK_BADGE,
  A_LOOK0 + LOOK_STARS, A_LOOK0 + LOOK_GLOW, A_LOOK0 + LOOK_DARK, A_NIGHT,
};
// and in each mode: { mode, button, press, hold }   (the rest: as in every mode; ALARM and STANDBY: see irLayFirst)
struct LayDef { uint8_t m; const char *b; uint8_t a, h; };
const LayDef LAY_FIRST[] = {
  { LOOK_MUSIC, "VOL+", A_LOUDER, IR_SAME }, { LOOK_MUSIC, "VOL-", A_SOFTER, IR_SAME },
  { LOOK_MUSIC, "UP", A_SCENE_NEXT, A_TEMPO_X2 }, { LOOK_MUSIC, "DOWN", A_SCENE_PREV, A_TEMPO_HALF },
  { LOOK_MUSIC, "EQ", A_SHAKE, A_TAP }, { LOOK_MUSIC, "ST/REPT", A_COLOURS, IR_SAME }, { LOOK_MUSIC, "FUNC/STOP", A_UNDO, IR_SAME },
  { LOOK_FIRE, "VOL+", A_FIRE_BLOW, IR_SAME }, { LOOK_FIRE, "VOL-", A_FIRE_POKE, IR_SAME },
  { LOOK_FIRE, "UP", A_FIRE_ADD, IR_SAME }, { LOOK_FIRE, "DOWN", A_FIRE_LESS, IR_SAME },
  { LOOK_FIRE, "EQ", A_FIRE_LOG, A_FIRE_LIGHT }, { LOOK_FIRE, "ST/REPT", A_FIRE_MM, IR_SAME }, { LOOK_FIRE, "FUNC/STOP", A_FIRE_OUT, IR_SAME },
  { LOOK_CLOCK, "EQ", A_TIME, IR_SAME }, { LOOK_CLOCK, "ST/REPT", A_H24, IR_SAME },
  { LOOK_DIM, "EQ", A_TIME, IR_SAME }, { LOOK_DIM, "ST/REPT", A_H24, IR_SAME },
  { LOOK_BADGE, "EQ", A_NOTE_AGAIN, IR_SAME }, { LOOK_BADGE, "ST/REPT", A_MUTE, IR_SAME },
  { LOOK_STARS, "EQ", A_TIME, IR_SAME }, { LOOK_GLOW, "EQ", A_TIME, IR_SAME },
  { M_NOTE, "PLAY/PAUSE", A_CALL_YES, IR_SAME }, { M_NOTE, "POWER", A_CALL_NO, IR_SAME }, { M_NOTE, "FUNC/STOP", A_STOP, IR_SAME },
  { M_NOTE, "EQ", A_MUTE, IR_SAME },
  { LOOK_FIRE, "1", IR_SAME, A_WOOD0 + fs::WOOD_KINDLING }, { LOOK_FIRE, "2", IR_SAME, A_FIRE_LOG }, { LOOK_FIRE, "3", IR_SAME, A_WOOD0 + fs::WOOD_BIG },
  { LOOK_FIRE, "4", IR_SAME, A_WOOD0 + fs::WOOD_CONE }, { LOOK_FIRE, "5", IR_SAME, A_WOOD0 + fs::WOOD_BIRCH },
  { LOOK_FIRE, "6", IR_SAME, A_WOOD0 + fs::WOOD_DRIFT }, { LOOK_FIRE, "7", IR_SAME, A_WOOD0 + fs::WOOD_PAPER },
  { LOOK_FIRE, "8", IR_SAME, A_WOOD0 + fs::WOOD_XMAS },
};
// in every mode, holds to begin with: 0 = these buttons on the OLED, 9 = the sleep timer
static uint8_t elegooHold(const char *n) { return !strcmp(n, "0") ? A_HELP : !strcmp(n, "9") ? A_SLEEP_ADD : A_NONE; }
IrHit irLast;
char irLastName[16] = "";
int irLastBind = -1;
uint8_t irLastAct = A_NONE, irLastTrig = 0, irLastMode = M_ALL;   // trig: 0 press, 1 hold, 2 double press
bool irWaiting = false, irBlocked = false;          // a press waiting (for a hold or a second press); locked out
uint32_t irLastAt = 0, irCount = 0, irNoteUntil = 0, irFlashUntil = 0;
bool irHave = false;
uint32_t sleepAt = 0, sleepLen = 0;                 // the sleep timer: standby at sleepAt (0: off)
uint8_t osdKind = 0;                                // the level bar: 1 brightness, 2 volume, 3 the fire, 4 sleep
uint32_t osdUntil = 0, helpUntil = 0, helpAt = 0;
uint8_t helpMode = M_ALL;
int learnI = -1;                                    // teaching: the button waiting for its second code
uint32_t learnUntil = 0;
uint8_t learnRes = 0;                               // 0 waiting, 1 taught, 2 that one is another button's, 3 too late
char learnName[16] = "";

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

static bool actOk(int a) { return a >= 0 && a < A_N; }
static uint32_t irKey(const IrHit &h) { return h.proto == IRP_NEC || h.proto == IRP_SAMSUNG ? (uint32_t)h.addr << 8 | h.cmd : h.code; }
int irFind(uint8_t p, uint32_t k) {               // its first code, or its second
  for (int i = 0; i < irMapN; i++) if (irMap[i].p == p && irMap[i].k == k) return i;
  for (int i = 0; i < irMapN; i++) if (irMap[i].p2 == p && irMap[i].k2 == k) return i;
  return -1;
}
static bool irPrimary(int i, uint8_t p, uint32_t k) { return irMap[i].p == p && irMap[i].k == k; }
static int elegooOf(const IrBind &b) {              // which ELEGOO button (0-20), or -1
  if (b.p != IRP_NEC) return -1;
  for (int e = 0; e < 21; e++) if (ELEGOO[e].cmd == b.k) return e;
  return -1;
}
// what button b does now: its own in the mode, else as in every mode
uint8_t irAct(int b, uint8_t trig, uint8_t mode) {
  if (b < 0 || b >= irMapN) return A_NONE;
  if (mode > M_ALL && mode < M_N) { uint8_t v = irLay[mode - 1][b][trig]; if (v != IR_SAME) return v; }
  const IrBind &m = irMap[b];
  return trig == 1 ? m.h : trig == 2 ? m.d : m.a;
}
// a mode's own set as at the start (only the ELEGOO remote's buttons have one); m = 0: all the modes
void irLayFirst(uint8_t m) {
  for (uint8_t md = 1; md < M_N; md++) {
    if (m && md != m) continue;
    memset(irLay[md - 1], IR_SAME, sizeof irLay[0]);
    for (int i = 0; i < irMapN; i++) {
      int e = elegooOf(irMap[i]);
      if (e < 0) continue;
      if (md == M_ALARM) irLay[md - 1][i][0] = A_STOP;          // the alarm: any button stops it
      if (md == M_STBY) irLay[md - 1][i][0] = A_WAKE;           // standby: any button wakes it up
      for (const LayDef &d : LAY_FIRST)
        if (d.m == md && !strcmp(d.b, ELEGOO[e].name)) { if (d.a != IR_SAME) irLay[md - 1][i][0] = d.a; irLay[md - 1][i][1] = d.h; }
    }
  }
}
void irMapDefaults() {
  irMapN = 0;
  for (int i = 0; i < 21; i++) {
    IrBind &b = irMap[irMapN++];
    memset(&b, 0, sizeof b);
    b.p = IRP_NEC; b.k = ELEGOO[i].cmd; b.a = ELEGOO_ACT[i]; b.h = elegooHold(ELEGOO[i].name); b.p2 = 255;
    strlcpy(b.n, ELEGOO[i].name, sizeof b.n);
  }
  irLayFirst(0);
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
  pr.putBytes("irlay", irLay, sizeof irLay);
  if (pr.isKey("irmac")) { pr.remove("irmac"); pr.remove("irmach"); }   // 1.7's macros
  pr.end();
}
void irFeelSave() { Preferences pr; if (pr.begin("c3matrix", false)) { pr.putBytes("irfeel", &feel, sizeof feel); pr.end(); } }
static void feelClamp() {
  feel.hold = constrain(feel.hold, 250, 3000); feel.dbl = constrain(feel.dbl, 150, 1000);
  feel.rdel = constrain(feel.rdel, 100, 1500); feel.rms = constrain(feel.rms, 50, 800);
  feel.led = !!feel.led; feel.panel = !!feel.panel; feel.oled = !!feel.oled; feel.lock = !!feel.lock;
  feel.osd = !!feel.osd; feel.rep = !!feel.rep; feel.spause = !!feel.spause; feel.sfade = !!feel.sfade;
  feel.sstep = constrain(feel.sstep, 5, 60);
}
void irMapLoad() {
  irMapDefaults();
  Preferences pr;
  if (!pr.begin("c3matrix", true)) return;
  static union { IrBind now[IR_BINDS]; IrBindV3 v3[IR_BINDS]; IrBindV1 old[IR_BINDS]; } tmp;
  int n = getList(pr, "irmaph", "irmap", IR_MAP_VER, tmp.now, IR_BINDS, sizeof(IrBind));
  bool fresh = false, add19 = false;                // before 1.8: each mode's own set as at the start; 1.8: 1.9's added
  if (n >= 0) { memcpy(irMap, tmp.now, n * sizeof(IrBind)); irMapN = n; }
  else {
    int ver = 3;
    n = getList(pr, "irmaph", "irmap", 3, tmp.v3, IR_BINDS, sizeof(IrBindV3));
    if (n < 0) { ver = 2; n = getList(pr, "irmaph", "irmap", 2, tmp.v3, IR_BINDS, sizeof(IrBindV3)); }
    if (n >= 0) {                                   // 1.7 / 1.8: the same, without a second code
      for (int i = 0; i < n; i++) {
        IrBind &b = irMap[i];
        memset(&b, 0, sizeof b);
        b.p = tmp.v3[i].p; b.a = tmp.v3[i].a; b.h = tmp.v3[i].h; b.d = tmp.v3[i].d; b.k = tmp.v3[i].k; b.p2 = 255;
        memcpy(b.n, tmp.v3[i].n, sizeof b.n);
        if (ver == 2) for (uint8_t *a : { &b.a, &b.h, &b.d }) if (*a > A_LOCK) *a = A_NONE;   // 1.7's macros
      }
      irMapN = n; fresh = ver == 2; add19 = true;
    } else if ((n = getList(pr, "irmaph", "irmap", 1, tmp.old, IR_BINDS, sizeof(IrBindV1))) >= 0) {   // from 1.4-1.6
      for (int i = 0; i < n; i++) {
        IrBind &b = irMap[i];
        memset(&b, 0, sizeof b);
        b.p = tmp.old[i].p; b.a = tmp.old[i].a; b.k = tmp.old[i].k; b.p2 = 255; memcpy(b.n, tmp.old[i].n, sizeof b.n);
      }
      irMapN = n; fresh = true;
    } else fresh = !pr.isKey("irlay");
  }
  for (int i = 0; i < irMapN; i++) {
    IrBind &b = irMap[i];
    b.n[sizeof(b.n) - 1] = 0;
    if (b.p2 > IRP_OTHER) b.p2 = 255;
    if (!actOk(b.a)) b.a = A_NONE;
    if (!actOk(b.h)) b.h = A_NONE;
    if (!actOk(b.d)) b.d = A_NONE;
  }
  if (fresh || pr.getBytesLength("irlay") != sizeof irLay || pr.getBytes("irlay", irLay, sizeof irLay) != sizeof irLay) irLayFirst(0);
  for (auto &md : irLay) for (auto &b : md) for (uint8_t &a : b) if (a != IR_SAME && !actOk(a)) a = IR_SAME;
  if (add19)                                        // from 1.8: 1.9's new holds, where nothing was set
    for (int i = 0; i < irMapN; i++) {
      int e = elegooOf(irMap[i]);
      if (e < 0) continue;
      if (!irMap[i].h) irMap[i].h = elegooHold(ELEGOO[e].name);
      for (const LayDef &d : LAY_FIRST)
        if (d.a == IR_SAME && !strcmp(d.b, ELEGOO[e].name) && irLay[d.m - 1][i][1] == IR_SAME) irLay[d.m - 1][i][1] = d.h;
    }
  uint8_t f[sizeof feel];                          // 1.7 and 1.8 kept the first 12 bytes (1.7: 4 more)
  size_t fl = pr.getBytesLength("irfeel");
  if ((fl == sizeof feel || fl == 12 || fl == 16) && fl <= sizeof f && pr.getBytes("irfeel", f, fl) == fl) memcpy(&feel, f, fl == sizeof feel ? fl : 12);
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
static void noteStop(bool decline) {               // the notification showing goes; a call: declined on the iPhone
  if (na::play.phase == na::PH_CALL && callUid && decline) ancs::act(callUid, false);
  na::stop();
}
void sleepSet(uint32_t ms) {                        // the sleep timer: standby in ms (0: off)
  sleepAt = ms ? millis() + ms : 0; sleepLen = ms;
  if (ms && !sleepAt) sleepAt = 1;
  if (ms && feel.osd) { osdKind = 4; osdUntil = millis() + 1500; }
}
static void osd(uint8_t k) { if (feel.osd) { osdKind = k; osdUntil = millis() + 1500; } }
void irDo(uint8_t a) {
  char q[48];
  if (a >= A_WOOD0 && a < A_WOOD0 + fs::WOOD_N) { fireDo("wood", a - A_WOOD0); osd(3); return; }
  if (a >= A_BR10 && a <= A_BR100) {
    static const uint8_t P[] = { 10, 25, 50, 75, 100 };
    dev.bright = (uint8_t)constrain(P[a - A_BR10] * 255 / 100, 10, 255); devSaveSoon(); osd(1); return;
  }
  if (a >= A_LOOK0 && a < A_LOOK0 + LOOK_N) { snprintf(q, sizeof q, "/dset?mode=%d", a - A_LOOK0); runQuiet(q); return; }
  switch (a) {
    case A_LOOK_NEXT: nextLook(); break;
    case A_LOOK_PREV: prevLook(); break;
    case A_BRIGHTER: case A_DIMMER: {
      int b = dev.bright + (a == A_BRIGHTER ? 1 : -1) * max(4, dev.bright / 8);
      dev.bright = (uint8_t)constrain(b, 10, 255);
      devSaveSoon();
      osd(1);
      break;
    }
    case A_BR_STEP: {                               // 10 25 50 75 100 %, then 10 again
      static const uint8_t P[] = { 26, 64, 128, 191, 255 };
      int k = 0;
      while (k < 5 && P[k] <= dev.bright + 2) k++;
      dev.bright = P[k % 5]; devSaveSoon(); osd(1);
      break;
    }
    case A_STANDBY: standby = !standby; sleepAt = 0; break;
    case A_WAKE: standby = false; sleepAt = 0; break;
    case A_SLEEP_ADD: {
      uint32_t left = sleepAt && (int32_t)(sleepAt - millis()) > 0 ? sleepAt - millis() : 0;
      sleepSet(min<uint32_t>(left + feel.sstep * 60000u, 3 * 3600000u));
      break;
    }
    case A_SLEEP_30: sleepSet(30 * 60000u); break;
    case A_SLEEP_60: sleepSet(60 * 60000u); break;
    case A_SLEEP_OFF: sleepSet(0); break;
    case A_TURN: runQuiet("/dcmd?c=rotate"); break;
    case A_STOP:
      if (alarmLit() || aState == S_NIGHT) alarmStop();
      else if (na::active()) noteStop(true);
      break;
    case A_CALL_YES: if (na::active() && na::play.phase == na::PH_CALL && callUid) { ancs::act(callUid, true); na::stop(); } break;
    case A_CALL_NO: if (na::active()) noteStop(true); break;
    case A_NIGHT: nightLight(aState != S_NIGHT); break;
    case A_TEST_ALARM: runQuiet("/acmd?c=test&v=10"); break;
    case A_TEST_SUN: runQuiet("/acmd?c=sunrise&v=30"); break;
    case A_NOTE_AGAIN: runQuiet("/ncmd?c=replay"); break;
    case A_NOTE_TEST: runQuiet("/ncmd?c=test&cat=4&app=Messages&who=MATRIX&t=Hello%20from%20the%20remote"); break;
    case A_MUTE: snprintf(q, sizeof q, "/nset?dnd=%d", dnd ? 0 : 1); runQuiet(q); break;
    case A_PLAY: runQuiet("/mc?c=2"); break;
    case A_SONG_NEXT: runQuiet("/mc?c=3"); break;
    case A_SONG_PREV: runQuiet("/mc?c=4"); break;
    case A_LOUDER: runQuiet("/mc?c=5"); osd(2); break;
    case A_SOFTER: runQuiet("/mc?c=6"); osd(2); break;
    case A_MAUTO: { netLockTake(); bool m = apps.mauto; netLockGive(); runQuiet(m ? "/mset?mauto=0" : "/mset?mauto=1"); break; }
    case A_SONG_NAME: if (!note.on) mv.noteDue = millis(); break;
    case A_TEMPO_X2: runQuiet("/mt?x=2"); break;
    case A_TEMPO_HALF: runQuiet("/mt?x=h"); break;
    case A_SCENE_NEXT: case A_SCENE_PREV: case A_COLOURS: case A_COLOURS_PREV: {
      netLockTake(); uint8_t sc = apps.scene, pal = apps.mpal; netLockGive();
      if (a == A_COLOURS) snprintf(q, sizeof q, "/mset?mpal=%d", (pal + 1) % 9);
      else if (a == A_COLOURS_PREV) snprintf(q, sizeof q, "/mset?mpal=%d", (pal + 8) % 9);
      else snprintf(q, sizeof q, "/mset?scene=%d", (sc + (a == A_SCENE_NEXT ? 1 : SC_N - 1)) % SC_N);
      runQuiet(q);
      break;
    }
    case A_SHAKE: runQuiet("/mset?shake=1"); break;
    case A_UNDO: runQuiet("/mset?undo=1"); break;
    case A_TAP: runQuiet("/mt?tap=1"); break;
    case A_FIRE_LIGHT: fireDo("light", -1); break;
    case A_FIRE_OUT: fireDo("out", 0); break;
    case A_FIRE_ADD: fireDo("add", 10); osd(3); break;
    case A_FIRE_LESS: fireDo("add", -10); osd(3); break;
    case A_FIRE_LOG: fireDo("wood", fs::WOOD_LOG); osd(3); break;
    case A_FIRE_POKE: fireDo("poke", 0); break;
    case A_FIRE_BLOW: fireDo("blow", 400); break;
    case A_FIRE_MM: fireDo("mm", 0); break;
    case A_H24: dev.h24 = !dev.h24; devSaveSoon(); break;
    case A_FADE: dev.fade = !dev.fade; devSaveSoon(); break;
    case A_QUIET: snprintf(q, sizeof q, "/nset?quiet=%d", na::cfg.quiet ? 0 : 1); runQuiet(q); break;
    case A_HELP: helpMode = irModeNow(); helpAt = millis(); helpUntil = helpAt + 15000; irNoteUntil = 0; break;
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
    case A_LOCK: feel.lock = !feel.lock; irFeelSave(); break;
    default: break;
  }
}

// ---------------------------------------------------------------- a press, a hold, a double press
// What a button does is taken in the mode at the moment it is pressed. With only a press there, it acts at once (and
// again and again while held, for the ones that make sense so). With a hold or a double press there, it waits: up
// before the hold time = a press, unless a second one comes quickly.
struct { int b = -1; uint32_t downAt = 0, seen = 0, repAt = 0; bool fired = false; uint8_t holdA = A_NONE, mode = M_ALL; } dn;
int pend = -1;                                      // released, waiting a moment for a second press
uint32_t pendBy = 0;
uint8_t pendMode = M_ALL;

bool keyFire(int b, uint8_t trig, uint8_t mode, uint32_t now) {   // returns whether it acted
  uint8_t a = irAct(b, trig, mode);
  irLastBind = b; irLastAct = a; irLastTrig = trig; irLastMode = mode; irWaiting = false;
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
  if (irAct(b, 2, dn.mode) != A_NONE) { pend = b; pendBy = dn.seen + feel.dbl; pendMode = dn.mode; } else keyFire(b, 0, dn.mode, now);
}
void keyPress(int b, uint32_t now) {
  bool again = b >= 0 && ((pend == b && (int32_t)(now - pendBy) <= 0 && irAct(b, 2, pendMode) != A_NONE) ||
                          (dn.b == b && !dn.fired && irAct(b, 2, dn.mode) != A_NONE));
  if (again) {                                      // the second press: the double press (in the first one's mode)
    uint8_t md = pend == b ? pendMode : dn.mode;
    pend = -1;
    dn.b = b; dn.downAt = dn.seen = now; dn.fired = true; dn.holdA = A_NONE; dn.mode = md;
    keyFire(b, 2, md, now);
    return;
  }
  if (dn.b >= 0) keyUp(now);
  if (pend >= 0) { int p = pend; pend = -1; keyFire(p, 0, pendMode, now); }
  uint8_t md = irModeNow();
  dn.b = b; dn.downAt = dn.seen = now; dn.fired = false; dn.holdA = A_NONE; dn.mode = md;
  irLastBind = b; irLastMode = md; irBlocked = false;
  if (b < 0) { irWaiting = false; return; }
  if (irAct(b, 1, md) == A_NONE && irAct(b, 2, md) == A_NONE) {
    dn.fired = true;
    uint8_t a = irAct(b, 0, md);
    if (keyFire(b, 0, md, now) && feel.rep && actRepeats(a)) { dn.holdA = a; dn.repAt = now + feel.rdel; }
  } else irWaiting = true;
}
void keyHeld(int b, uint32_t now) {
  if (dn.b < 0 || dn.b != b) return;
  dn.seen = now;
  if (!dn.fired) {
    if (now - dn.downAt >= feel.hold) {
      bool h = irAct(b, 1, dn.mode) != A_NONE;
      uint8_t a = irAct(b, h ? 1 : 0, dn.mode);
      dn.fired = true;
      if (keyFire(b, h ? 1 : 0, dn.mode, now) && feel.rep && actRepeats(a)) { dn.holdA = a; dn.repAt = now + feel.rms; }
    }
  } else if (dn.holdA != A_NONE && (int32_t)(now - dn.repAt) >= 0) {
    irDo(dn.holdA);
    dn.repAt = now + feel.rms;
  }
}
void keyTick(uint32_t now) {
  if (dn.b >= 0 && now - dn.seen > 220) keyUp(now);   // no frame for a while: it was let go
  if (pend >= 0 && (int32_t)(now - pendBy) > 0) { int p = pend; pend = -1; keyFire(p, 0, pendMode, now); }
}
// the sleep timer running out: standby (the music paused); in its last minute the panel fades (sfade)
void sleepTick(uint32_t now) {
  if (!sleepAt || (int32_t)(now - sleepAt) < 0) return;
  sleepAt = 0;
  if (feel.spause && musicPlaying()) runQuiet("/mc?c=1");
  standby = true;
  Serial.println("[ir] the sleep timer: standby");
}
uint32_t sleepLeft(uint32_t now) { return sleepAt && (int32_t)(sleepAt - now) > 0 ? sleepAt - now : 0; }
float sleepDim(uint32_t now) {                      // the panel's brightness in the sleep timer's last minute
  uint32_t l = sleepLeft(now);
  return feel.sfade && sleepAt && l < 60000 ? 0.08f + 0.92f * l / 60000.f : 1.f;
}
// the level bar on the panel's bottom row: how full (0-1) and its colour; false: none now
bool osdBar(uint32_t now, float &f, float &r, float &g, float &b) {
  if (!osdKind || (int32_t)(osdUntil - now) <= 0) return false;
  switch (osdKind) {
    case 1: f = dev.bright / 255.f; r = 1.f; g = 0.85f; b = 0.6f; return true;
    case 2: { musLockTake(); float v = mus.volume; musLockGive(); if (v < 0.f) return false; f = v; r = 0.85f; g = 0.5f; b = 1.f; return true; }
    case 3: if (!fs::burning() || !fs::burn.lenMs) return false;
      f = fminf(1.f, fs::leftMs(now) / (float)fs::burn.lenMs); r = 1.f; g = 0.45f; b = 0.1f; return true;
    case 4: if (!sleepAt || !sleepLen) return false;
      f = sleepLeft(now) / (float)sleepLen; r = 0.45f; g = 0.6f; b = 1.f; return true;
  }
  return false;
}
// the OLED's help: what each button does (its press, else its hold) in a mode, one line each
int irHelp(uint8_t mode, char (*out)[20], int max) {
  int n = 0;
  for (int i = 0; i < irMapN && n < max; i++) {
    uint8_t a = irAct(i, 0, mode), h = irAct(i, 1, mode);
    if (!a && !h) continue;
    const char *nm = a ? ACT_NAMES[a] : ACT_NAMES[h];
    snprintf(out[n++], 20, "%s%s %s", irMap[i].n, a ? "" : "*", nm);
  }
  return n;
}
// the OLED's lines for a press: the mode, the button, what it did
const char *irNoteHead() { static char h[24]; snprintf(h, sizeof h, "%s%s", MODE_NAMES[irLastMode < M_N ? irLastMode : 0], irLast.repeat ? " (HELD)" : ""); return h; }
void irNoteLine(char *o, size_t cap) {
  if (irLastBind < 0) { strlcpy(o, "NOT ON THE LIST", cap); return; }
  if (irWaiting) { strlcpy(o, "...", cap); return; }
  if (irBlocked) { strlcpy(o, "LOCKED", cap); return; }
  snprintf(o, cap, "%s%s", irLastTrig == 1 ? "HOLD: " : irLastTrig == 2 ? "2x: " : "", irLastAct < A_N ? ACT_NAMES[irLastAct] : "?");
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
  keyTick(now);
  sleepTick(now);
  if (learnI >= 0 && (int32_t)(now - learnUntil) > 0) { learnI = -1; learnRes = 3; }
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
  if (rep) { if (learnI < 0) keyHeld(bind, now); return; }
  irCount++;
  if (learnI >= 0) {                                // teaching: this press is button learnI's second code
    if ((int32_t)(now - learnUntil) > 0) { learnI = -1; learnRes = 3; }
    else {
      uint32_t k = irKey(h);
      strlcpy(learnName, name, sizeof learnName);
      if (bind >= 0 && bind != learnI && irPrimary(bind, h.proto, k)) learnRes = 2;   // another button's own: not that
      else {
        if (bind >= 0 && bind != learnI) irMap[bind].p2 = 255;                      // was another's second code
        if (!irPrimary(learnI, h.proto, k)) { irMap[learnI].p2 = h.proto; irMap[learnI].k2 = k; }
        Serial.printf("[ir] taught: %s = %s\n", irMap[learnI].n, name);
        learnI = -1; learnRes = 1;
        irMapSave();
      }
      if (feel.led) ledUntil = now + 299;
      irLastBind = -1; irWaiting = irBlocked = false;
      return;
    }
  }
  Serial.printf("[ir] %s (%s %04X:%02X) in %s\n", name, IRP_NAMES[h.proto], h.addr, h.cmd, MODE_NAMES[irModeNow()]);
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
  o += ",\"now\":"; o += irModeNow();
  o += ",\"sleep\":"; o += sleepLeft(now) / 1000;
  o += ",\"learn\":"; o += learnI; o += ",\"lres\":"; o += learnRes; o += ",\"lname\":"; jstr(o, learnName);
  o += ",\"last\":";
  if (irHave) {
    o += "{\"name\":"; jstr(o, irLastName);
    o += ",\"pi\":"; o += irLast.proto; o += ",\"k\":"; o += irKey(irLast);
    o += ",\"i\":"; o += irLastBind; o += ",\"act\":"; o += irLastAct; o += ",\"trig\":"; o += irLastTrig;
    o += ",\"mode\":"; o += irLastMode;
    o += ",\"wait\":"; o += irWaiting ? 1 : 0; o += ",\"blk\":"; o += irBlocked ? 1 : 0;
    o += ",\"p\":\""; o += IRP_NAMES[irLast.proto];
    o += "\",\"a\":"; o += irLast.addr; o += ",\"c\":"; o += irLast.cmd;
    o += ",\"rep\":"; o += irLast.repeat ? 1 : 0;
    o += ",\"ago\":"; o += (now - irLastAt) / 100;  // tenths of a second
    o += '}';
  } else o += "null";
  o += '}';
  webJson(o);
}
String irMapJson() {
  String o = "{\"map\":[";
  for (int i = 0; i < irMapN; i++) {
    if (i) o += ',';
    const IrBind &b = irMap[i];
    o += "{\"p\":"; o += b.p; o += ",\"k\":"; o += b.k;
    o += ",\"n\":"; jstr(o, b.n);
    o += ",\"a\":"; o += b.a; o += ",\"h\":"; o += b.h; o += ",\"d\":"; o += b.d;
    if (b.p2 <= IRP_OTHER) {
      IrHit t;
      memset(&t, 0, sizeof t);
      t.proto = b.p2; t.code = b.k2;
      if (b.p2 == IRP_NEC || b.p2 == IRP_SAMSUNG) { t.addr = b.k2 >> 8; t.cmd = b.k2 & 0xFF; }
      else if (b.p2 == IRP_SONY) { t.cmd = b.k2 & 0x7F; t.addr = (b.k2 & 0xFFFFFF) >> 7; }
      char tn[16];
      irNameOf(t, tn, sizeof tn);
      o += ",\"tn\":"; jstr(o, tn);
    }
    o += '}';
  }
  o += "],\"max\":"; o += IR_BINDS; o += '}';
  return o;
}
void webIrMap() { webJson(irMapJson()); }
// one mode's own: [press, hold, double] for each button (255: as in every mode); no m: how many own in each mode
void webIrLay(int m) {
  String o = "{";
  if (m > M_ALL && m < M_N) {
    o += "\"m\":"; o += m; o += ",\"l\":[";
    for (int i = 0; i < irMapN; i++) {
      const uint8_t *x = irLay[m - 1][i];
      if (i) o += ',';
      o += '['; o += x[0]; o += ','; o += x[1]; o += ','; o += x[2]; o += ']';
    }
    o += ']';
  } else {
    o += "\"cnt\":[0";
    for (int md = 1; md < M_N; md++) {
      int c = 0;
      for (int i = 0; i < irMapN; i++) for (int t = 0; t < 3; t++) c += irLay[md - 1][i][t] != IR_SAME;
      o += ','; o += c;
    }
    o += ']';
  }
  o += ",\"now\":"; o += irModeNow(); o += '}';
  webJson(o);
}
void webIrLayRoute() { webIrLay(argInt("m", 0, M_N - 1, 0)); }
void webIrFeel() {
  String o = "{\"hold\":"; o += feel.hold; o += ",\"dbl\":"; o += feel.dbl; o += ",\"rdel\":"; o += feel.rdel;
  o += ",\"rms\":"; o += feel.rms; o += ",\"fled\":"; o += feel.led; o += ",\"fpan\":"; o += feel.panel;
  o += ",\"foled\":"; o += feel.oled; o += ",\"lock\":"; o += feel.lock; o += ",\"osd\":"; o += feel.osd;
  o += ",\"rep\":"; o += feel.rep; o += ",\"spause\":"; o += feel.spause; o += ",\"sfade\":"; o += feel.sfade;
  o += ",\"sstep\":"; o += feel.sstep; o += '}';
  webJson(o);
}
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
  const char *const FK[] = { "hold", "dbl", "rdel", "rms", "fled", "fpan", "foled", "lock", "osd", "rep", "spause", "sfade", "sstep" };
  bool fl = false;
  for (const char *k : FK) if (reqHas(k)) fl = true;
  if (fl) {
    feel.hold = argInt("hold", 0, 9999, feel.hold); feel.dbl = argInt("dbl", 0, 9999, feel.dbl);
    feel.rdel = argInt("rdel", 0, 9999, feel.rdel); feel.rms = argInt("rms", 0, 9999, feel.rms);
    feel.led = argInt("fled", 0, 1, feel.led); feel.panel = argInt("fpan", 0, 1, feel.panel);
    feel.oled = argInt("foled", 0, 1, feel.oled); feel.lock = argInt("lock", 0, 1, feel.lock);
    feel.osd = argInt("osd", 0, 1, feel.osd); feel.rep = argInt("rep", 0, 1, feel.rep);
    feel.spause = argInt("spause", 0, 1, feel.spause); feel.sfade = argInt("sfade", 0, 1, feel.sfade);
    feel.sstep = argInt("sstep", 5, 60, feel.sstep);
    feelClamp();
    irFeelSave();
    webIrFeel();
    return;
  }
  if (reqHas("learn")) {                            // teaching: the next press of a button not on the list
    int i = argInt("learn", -1, IR_BINDS - 1, -1);
    learnI = i >= 0 && i < irMapN ? i : -1;
    learnUntil = millis() + 30000; learnRes = 0; learnName[0] = 0;
    webIr();
    return;
  }
  if (reqHas("forgetall")) { for (int i = 0; i < irMapN; i++) irMap[i].p2 = 255; irMapSave(); webIrMap(); return; }
  int m = argInt("m", 0, M_N - 1, 0);
  if (m) {                                          // a mode's own
    if (reqHas("clear")) memset(irLay[m - 1], IR_SAME, sizeof irLay[0]);
    else if (reqHas("first")) irLayFirst(m);
    else {
      int i = argInt("i", 0, IR_BINDS - 1, -1);
      if (i >= 0 && i < irMapN) {
        const char *const T[] = { "a", "h", "d" };
        for (int t = 0; t < 3; t++) if (reqHas(T[t])) { int a = argInt(T[t], 0, 255, IR_SAME); irLay[m - 1][i][t] = actOk(a) ? a : IR_SAME; }
      }
    }
    irMapSave();
    webIrLay(m);
    return;
  }
  auto act = [](const char *k, uint8_t cur) { int a = argInt(k, 0, 255, cur); return actOk(a) ? (uint8_t)a : cur; };
  if (reqHas("reset")) { irMapDefaults(); map = true; }
  else if (reqHas("add")) {                         // a button of another remote
    int p = argInt("p", 0, IRP_OTHER, -1);
    uint32_t k = strtoul(reqArg("k").c_str(), nullptr, 10);
    if (p >= 0 && irFind(p, k) < 0 && irMapN < IR_BINDS) {
      IrBind &b = irMap[irMapN];
      memset(&b, 0, sizeof b);
      b.p = p; b.k = k; b.a = act("a", A_NONE); b.p2 = 255;
      for (auto &md : irLay) memset(md[irMapN], IR_SAME, 3);
      irMapN++;
      cleanName(reqArg("n"), b.n, sizeof b.n);
      if (!b.n[0]) snprintf(b.n, sizeof b.n, "BUTTON %d", irMapN);
    }
    map = true;
  } else if (reqHas("del")) {
    int i = argInt("del", 0, IR_BINDS - 1, -1);
    if (i >= 0 && i < irMapN) {
      memmove(&irMap[i], &irMap[i + 1], (irMapN - i - 1) * sizeof(IrBind));
      for (auto &md : irLay) memmove(md[i], md[i + 1], (irMapN - i - 1) * 3);
      irMapN--; dn.b = -1; pend = -1;
    }
    map = true;
  } else if (reqHas("i")) {
    int i = argInt("i", 0, IR_BINDS - 1, -1);
    if (i >= 0 && i < irMapN) {
      IrBind &b = irMap[i];
      b.a = act("a", b.a); b.h = act("h", b.h); b.d = act("d", b.d);
      if (reqHas("forget")) b.p2 = 255;
      if (reqHas("n")) { char n[12]; cleanName(reqArg("n"), n, sizeof n); if (n[0]) strlcpy(b.n, n, sizeof b.n); }
    }
    map = true;
  }
  if (map) { irMapSave(); webIrMap(); } else webIr();
}

void webSleep() {                                   // /irsleep?m=: the sleep timer in m minutes (0: off)
  if (reqHas("m")) sleepSet((uint32_t)argInt("m", 0, 180, 0) * 60000u);
  webIr();
}
