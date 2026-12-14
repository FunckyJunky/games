// ir.h: an IR receiver for a remote control. A VS1838B / TSOP38238 (or a 3-pin receiver module) on GPIO 20, powered from
// 3V3 (never 5V: its output would be 5 V on the C3's pin). Reads NEC (the ELEGOO 21-key kit remote, most small remotes),
// Samsung and Sony, and tells any other remote's buttons apart by the shape of their signal.
// The ELEGOO remote's buttons have names (POWER, VOL+, 0-9...): the OLED shows each press, the web app lights it up on a
// drawing of the remote. What each button does comes later: irPressed() below is the one place for it.
//   /ir                  {on, pin, n, last:{name, p, a, c, rep, ago} | null}
//   /irset?on=0|1&pin=   the receiver on / off, its pin (0 1 2 4 7 10 20 21)
#pragma once

#define IR_MAXD 140                                 // edges kept for one frame (Sony 20-bit: 42, NEC: 68)
const uint8_t IR_PINS[] = { 0, 1, 2, 4, 7, 10, 20, 21 };
uint8_t irPin = 20, irPinOn = 255;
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
IrHit irLast;
char irLastName[16] = "";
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

// ---------------------------------------------------------------- what a button does: the place for it (later)
// name: the ELEGOO button's name ("VOL+", "5"...) or the code ("NEC 04:1A", "#1A2B3C4D"); repeat: held down
void irPressed(const IrHit &h, const char *name, bool repeat) {
  (void)h; (void)name; (void)repeat;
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
  Preferences p;
  if (p.begin("c3matrix", true)) { irOn = p.getBool("iron", true); irPin = p.getUChar("irpin", 20); p.end(); }
  bool ok = false;
  for (uint8_t q : IR_PINS) ok |= q == irPin;
  if (!ok) irPin = 20;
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
  irNameOf(h, name, sizeof name);
  irLast = h; irHave = true; irLastAt = now;
  strlcpy(irLastName, name, sizeof irLastName);
  if (!rep) { irCount++; Serial.printf("[ir] %s (%s %04X:%02X)\n", name, IRP_NAMES[h.proto], h.addr, h.cmd); }
  irNoteUntil = now + 1200;
  irPressed(h, name, rep);
}

void webIr() {
  String o = "{\"on\":"; o += irOn ? 1 : 0;
  o += ",\"pin\":"; o += irPin;
  o += ",\"n\":"; o += irCount;
  o += ",\"last\":";
  if (irHave) {
    o += "{\"name\":"; jstr(o, irLastName);
    o += ",\"p\":\""; o += IRP_NAMES[irLast.proto];
    o += "\",\"a\":"; o += irLast.addr; o += ",\"c\":"; o += irLast.cmd;
    o += ",\"rep\":"; o += irLast.repeat ? 1 : 0;
    o += ",\"ago\":"; o += (millis() - irLastAt) / 100;  // tenths of a second
    o += '}';
  } else o += "null";
  o += '}';
  webJson(o);
}
void webIrSet() {
  if (reqHas("on")) irOn = argInt("on", 0, 1, 1);
  if (reqHas("pin")) { int p = argInt("pin", 0, 21, irPin); for (uint8_t q : IR_PINS) if (q == p) irPin = p; }
  irAttach();
  irSave();
  webIr();
}
