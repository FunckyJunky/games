// SERVO 1.0: a hobby servo on the ESP32-C3 0.42" OLED board, steered from the browser over the USB cable.
// Install it in Chrome at error.blue/c3/flash (the SERVO tile), plug the board into the computer and move the servo from
// the SERVO settings there (servo.html): drag the dial, type an angle, sweep it to and fro, keep up to 4 positions.
// Wiring (a small servo like the SG90 / MG90S): brown or black -> GND, red -> 5V, orange or yellow (signal) -> GPIO 4
// (the pin can be changed on the page). A big servo (MG996R and up) wants its own 5 V supply, its GND joined to the board's.
//  - The pulse: 50 times a second, 500-2500 us for 0-180 degrees (both ends and the range are settings: calibration)
//  - SPEED: how fast it turns to a new angle (0: at once). SWEEP: between two angles, with a pause at each end.
//  - LET GO: after a while without moving, the pulses stop and the servo goes limp (quiet, no jitter, less power).
//  - The OLED: the angle, a dial, the mode. The 16x16 panel (if there's one on GPIO 3): a dial, dimmed.
//  - BOOT: click = the next kept position, double-click = the middle, hold 2 s = sweep on / off.
// No WiFi, no Bluetooth. Libraries: FastLED, U8g2. Partition scheme: Minimal SPIFFS (as the installer).
#include <FastLED.h>
#include <U8g2lib.h>
#include <Preferences.h>

#define FW_VERSION "1.0"
#define LED_PIN    3
#define BTN        9
#define PW         16                // the panel
#define PH         16

CRGB leds[PW * PH];
U8G2_SSD1306_72X40_ER_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, /*SCL*/ 6, /*SDA*/ 5);

// pins a servo can use on this board: not 3 (the panel), 5 / 6 (the OLED), 8 (its LED, a boot pin), 9 (BOOT)
const uint8_t PINS[] = { 0, 1, 2, 4, 7, 10, 20, 21 };

struct SvSet {
  uint8_t pin;            // the signal pin
  uint16_t minUs, maxUs;  // the pulse at 0 and at the end of the range
  uint16_t range;         // degrees the servo turns over minUs..maxUs (180, or 270 for some)
  uint8_t inv;            // 1: turned the other way
  uint16_t speed;         // degrees a second, 0: at once
  uint8_t startMid;       // at power-on: 1 the middle, 0 where it was
  uint16_t letGo;         // seconds still before the pulses stop (0: never)
  uint16_t sa, sb;        // SWEEP from, to
  uint16_t dwell;         // SWEEP: ms to wait at each end
  int16_t keep[4];        // kept positions (-1: empty)
  uint8_t panel;          // the dial on the 16x16 panel
  uint8_t bright;         // its brightness
};
SvSet sv = { 4, 500, 2500, 180, 0, 90, 1, 0, 20, 160, 400, { 0, 90, 180, -1 }, 1, 40 };
struct DevSet { uint8_t rot, orient, oled, oledFlip; };
DevSet dev = { 0, 1, 1, 0 };

float cur = 90.f, target = 90.f;     // degrees
float lastSaved = -1.f;
bool sweep = false, attached = false, limp = false, sweepUp = true, restartSoon = false;
uint32_t movedAt = 0, dwellUntil = 0, restartAt = 0, savePosAt = 0;
int lastPin = -1;
uint16_t xyMap[PH][PW];

// ---------------------------------------------------------------- settings
void rebuildMap() {
  for (int y0 = 0; y0 < PH; y0++)
    for (int x0 = 0; x0 < PW; x0++) {
      int x = x0, y = y0;
      for (uint8_t r = 0; r < (dev.rot & 3); r++) { int t = x; x = PW - 1 - y; y = t; }
      if (dev.orient & 4) { int s = x; x = y; y = s; }
      if (dev.orient & 1) x = PW - 1 - x;
      if (dev.orient & 2) y = PH - 1 - y;
      if (y & 1) x = PW - 1 - x;
      xyMap[y0][x0] = (uint16_t)(y * PW + x);
    }
}
bool pinOk(int p) { for (uint8_t q : PINS) if (q == p) return true; return false; }
void load() {
  Preferences p;
  if (p.begin("mmatrix", true)) {           // the board's own settings, shared with the MATRIX apps
    dev.rot = p.getUChar("rot", dev.rot) & 3;
    dev.orient = p.getUChar("orient", dev.orient) & 7;
    dev.oled = p.getUChar("oled", dev.oled) ? 1 : 0;
    dev.oledFlip = p.getUChar("oflip", dev.oledFlip) ? 1 : 0;
    p.end();
  }
  if (p.begin("servo", true)) {
    if (p.getBytesLength("set") == sizeof(SvSet)) p.getBytes("set", &sv, sizeof(SvSet));
    cur = p.getFloat("pos", 90.f);
    p.end();
  }
  if (!pinOk(sv.pin)) sv.pin = 4;
  sv.minUs = constrain(sv.minUs, 300, 1500);
  sv.maxUs = constrain(sv.maxUs, 1500, 2800);
  sv.range = constrain(sv.range, 90, 360);
  if (sv.startMid) cur = sv.range / 2.f;
  cur = constrain(cur, 0.f, (float)sv.range);
  target = cur;
  lastSaved = cur;
  rebuildMap();
}
void saveSet() { Preferences p; p.begin("servo", false); p.putBytes("set", &sv, sizeof(SvSet)); p.end(); }
void saveDev() {
  Preferences p;
  p.begin("mmatrix", false);
  p.putUChar("rot", dev.rot); p.putUChar("orient", dev.orient); p.putUChar("oled", dev.oled); p.putUChar("oflip", dev.oledFlip);
  p.end();
}

// ---------------------------------------------------------------- the servo
uint16_t pulseUs(float a) {
  float f = constrain(a, 0.f, (float)sv.range) / sv.range;
  if (sv.inv) f = 1.f - f;
  return (uint16_t)(sv.minUs + (sv.maxUs - sv.minUs) * f + 0.5f);
}
void servoAttach() {
  if (attached && lastPin == sv.pin) return;
  if (attached && lastPin >= 0) { ledcDetach(lastPin); pinMode(lastPin, INPUT); }
  ledcAttach(sv.pin, 50, 14);                    // 50 pulses a second, 14 bits: about 1.2 us a step
  lastPin = sv.pin;
  attached = true;
}
void servoRelease() {                             // no more pulses: it goes limp
  if (!attached) return;
  ledcWrite(lastPin, 0);
  ledcDetach(lastPin);
  pinMode(lastPin, INPUT);
  attached = false;
}
void servoOut() {
  servoAttach();
  ledcWrite(sv.pin, (uint32_t)(pulseUs(cur) * 16383UL / 20000UL));
}
void goTo(float a) {
  target = constrain(a, 0.f, (float)sv.range);
  sweep = false;
  limp = false;
  movedAt = millis();
  if (sv.speed == 0) cur = target;
  servoOut();
}

void servoStep(float dt, uint32_t now) {
  if (sweep) {
    float lo = min(sv.sa, sv.sb), hi = max(sv.sa, sv.sb);
    if ((int32_t)(dwellUntil - now) <= 0) {
      target = sweepUp ? hi : lo;
      if (fabsf(cur - target) < 0.05f) { sweepUp = !sweepUp; dwellUntil = now + sv.dwell; }
    }
    movedAt = now;
  }
  if (fabsf(cur - target) > 0.001f) {
    float sp = sv.speed ? sv.speed : (sweep ? 120.f : 1e6f);   // a sweep with SPEED 0 still sweeps
    float step = sp * dt;
    cur = fabsf(target - cur) <= step ? target : cur + (target > cur ? step : -step);
    movedAt = now;
    servoOut();
  } else if (sv.letGo && attached && now - movedAt > sv.letGo * 1000UL) servoRelease();
  else if (!attached && !sv.letGo && !limp) servoOut();   // NEVER let go: keep holding (unless LET GO was pressed)
  if (!sweep && fabsf(cur - lastSaved) > 0.5f && now - movedAt > 2000) {   // where it stands, for START WHERE IT WAS
    Preferences p; p.begin("servo", false); p.putFloat("pos", cur); p.end();
    lastSaved = cur;
  }
}

// ---------------------------------------------------------------- the USB link (servo.html on error.blue/c3/flash)
// One line in, "@@<id> /path?k=v&k=v"; one line back, "@@<id> {json}".
#define REQ_MAX 24
struct ReqArgs { uint8_t n; String k[REQ_MAX], v[REQ_MAX]; } req;
uint32_t reqId = 0, reqAt = 0;
bool reqHas(const char *k) { for (int i = 0; i < req.n; i++) if (req.k[i] == k) return true; return false; }
String reqArg(const char *k) { for (int i = 0; i < req.n; i++) if (req.k[i] == k) return req.v[i]; return String(); }
int argInt(const char *k, int lo, int hi, int d) {
  if (!reqHas(k)) return d;
  int v = reqArg(k).toInt();
  return v < lo ? lo : v > hi ? hi : v;
}
void reply(const String &s) {
  String o = "@@" + String(reqId) + " ";
  o += s;
  o += '\n';
  Serial.write((const uint8_t *)o.c_str(), o.length());
}
bool usbLinked() { return reqAt && millis() - reqAt < 4000; }

void webHello() { reply("{\"sv\":1,\"fw\":\"" FW_VERSION "\"}"); }

// /s: everything
void webState() {
  char j[560];
  snprintf(j, sizeof(j),
           "{\"a\":%.1f,\"t\":%.1f,\"us\":%u,\"att\":%d,\"sweep\":%d,\"pin\":%u,\"min\":%u,\"max\":%u,\"range\":%u,\"inv\":%u,"
           "\"spd\":%u,\"mid\":%u,\"letgo\":%u,\"sa\":%u,\"sb\":%u,\"dwell\":%u,\"keep\":[%d,%d,%d,%d],\"panel\":%u,\"bright\":%u,"
           "\"rot\":%u,\"orient\":%u,\"oled\":%u,\"oflip\":%u,\"fw\":\"" FW_VERSION "\",\"up\":%lu,\"heap\":%lu}",
           cur, target, pulseUs(cur), attached ? 1 : 0, sweep ? 1 : 0, sv.pin, sv.minUs, sv.maxUs, sv.range, sv.inv,
           sv.speed, sv.startMid, sv.letGo, sv.sa, sv.sb, sv.dwell, sv.keep[0], sv.keep[1], sv.keep[2], sv.keep[3],
           sv.panel, sv.bright, dev.rot, dev.orient, dev.oled, dev.oledFlip, (unsigned long)(millis() / 1000),
           (unsigned long)ESP.getFreeHeap());
  reply(j);
}

// /go?a=<tenths of a degree>: move there (stops a sweep)
void webGo() {
  if (reqHas("a")) goTo(argInt("a", 0, sv.range * 10, (int)(target * 10)) / 10.f);
  webState();
}

// /sset?pin=&min=&max=&range=&inv=&spd=&mid=&letgo=&sa=&sb=&dwell=&panel=&bright=&rot=&orient=&oled=&oflip=
void webSet() {
  if (reqHas("pin")) { int p = argInt("pin", 0, 21, sv.pin); if (pinOk(p)) { servoRelease(); sv.pin = (uint8_t)p; } }
  if (reqHas("min")) sv.minUs = (uint16_t)argInt("min", 300, 1500, sv.minUs);
  if (reqHas("max")) sv.maxUs = (uint16_t)argInt("max", 1500, 2800, sv.maxUs);
  if (reqHas("range")) { sv.range = (uint16_t)argInt("range", 90, 360, sv.range); sv.sa = min(sv.sa, sv.range); sv.sb = min(sv.sb, sv.range); }
  if (reqHas("inv")) sv.inv = argInt("inv", 0, 1, sv.inv);
  if (reqHas("spd")) sv.speed = (uint16_t)argInt("spd", 0, 600, sv.speed);
  if (reqHas("mid")) sv.startMid = argInt("mid", 0, 1, sv.startMid);
  if (reqHas("letgo")) sv.letGo = (uint16_t)argInt("letgo", 0, 600, sv.letGo);
  if (reqHas("sa")) sv.sa = (uint16_t)argInt("sa", 0, sv.range, sv.sa);
  if (reqHas("sb")) sv.sb = (uint16_t)argInt("sb", 0, sv.range, sv.sb);
  if (reqHas("dwell")) sv.dwell = (uint16_t)argInt("dwell", 0, 5000, sv.dwell);
  if (reqHas("panel")) sv.panel = argInt("panel", 0, 1, sv.panel);
  if (reqHas("bright")) sv.bright = (uint8_t)argInt("bright", 5, 255, sv.bright);
  if (reqHas("rot")) dev.rot = (uint8_t)argInt("rot", 0, 3, dev.rot);
  if (reqHas("orient")) dev.orient = (uint8_t)argInt("orient", 0, 7, dev.orient);
  if (reqHas("oled")) dev.oled = argInt("oled", 0, 1, dev.oled);
  if (reqHas("oflip")) dev.oledFlip = argInt("oflip", 0, 1, dev.oledFlip);
  target = constrain(target, 0.f, (float)sv.range);
  cur = constrain(cur, 0.f, (float)sv.range);
  rebuildMap();
  oled.setPowerSave(dev.oled ? 0 : 1);
  oled.setDisplayRotation(dev.oledFlip ? U8G2_R2 : U8G2_R0);
  if (!sv.panel) FastLED.clear(true);
  saveSet();
  saveDev();
  movedAt = millis();
  if (attached || (!sv.letGo && !limp)) servoOut();   // a new pin or new pulse ends take effect now
  webState();
}

// /scmd?c=sweep|stop|mid|release|keep&i=0..3|goto&i=0..3|clear&i=|restart
void webCmd() {
  String c = reqArg("c");
  int i = argInt("i", 0, 3, 0);
  if (c == "sweep") { sweep = true; limp = false; sweepUp = cur < (sv.sa + sv.sb) / 2.f; dwellUntil = 0; servoOut(); }
  else if (c == "stop") { sweep = false; target = cur; }
  else if (c == "mid") goTo(sv.range / 2.f);
  else if (c == "release") { sweep = false; target = cur; servoRelease(); limp = true; movedAt = millis(); }
  else if (c == "keep") { sv.keep[i] = (int16_t)lroundf(cur); saveSet(); }
  else if (c == "goto") { if (sv.keep[i] >= 0) goTo(sv.keep[i]); }
  else if (c == "clear") { sv.keep[i] = -1; saveSet(); }
  else if (c == "restart") { restartSoon = true; restartAt = millis() + 600; }
  webState();
}

struct Route { const char *path; void (*fn)(); };
const Route ROUTES[] = { {"/hi", webHello}, {"/s", webState}, {"/go", webGo}, {"/sset", webSet}, {"/scmd", webCmd} };

static int hexv(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
static String urlDec(const char *s, size_t n) {
  String o;
  for (size_t i = 0; i < n; i++) {
    if (s[i] == '+') o += ' ';
    else if (s[i] == '%' && i + 2 < n && hexv(s[i + 1]) >= 0 && hexv(s[i + 2]) >= 0) { o += (char)(hexv(s[i + 1]) * 16 + hexv(s[i + 2])); i += 2; }
    else o += s[i];
  }
  return o;
}
void usbLine(char *line) {
  if (line[0] != '@' || line[1] != '@') return;
  char *p = line + 2;
  reqId = strtoul(p, &p, 10);
  while (*p == ' ') p++;
  char *q = strchr(p, '?');
  if (q) *q++ = 0;
  req.n = 0;
  while (q && *q && req.n < REQ_MAX) {
    char *amp = strchr(q, '&');
    size_t len = amp ? (size_t)(amp - q) : strlen(q);
    char *eq = (char *)memchr(q, '=', len);
    req.k[req.n] = eq ? urlDec(q, eq - q) : urlDec(q, len);
    req.v[req.n] = eq ? urlDec(eq + 1, len - (eq + 1 - q)) : String();
    req.n++;
    q = amp ? amp + 1 : nullptr;
  }
  reqAt = millis();
  for (const Route &r : ROUTES)
    if (!strcmp(p, r.path)) { r.fn(); return; }
  reply("{\"err\":\"unknown\"}");
}
void usbPoll() {
  static char buf[256];
  static size_t len = 0;
  int budget = 1024;
  while (Serial.available() > 0 && budget-- > 0) {
    int c = Serial.read();
    if (c == '\n') { buf[len] = 0; usbLine(buf); len = 0; }
    else if (c != '\r' && len < sizeof(buf) - 1) buf[len++] = (char)c;
  }
}

// ---------------------------------------------------------------- BOOT, the OLED, the panel
// click = the next kept position, double-click = the middle, hold 2 s = sweep on / off
void button(uint32_t now) {
  static bool was = false, held = false;
  static uint32_t downAt = 0, upAt = 0;
  static uint8_t clicks = 0, nextKeep = 0;
  bool down = digitalRead(BTN) == LOW;
  if (down && !was) { downAt = now; held = false; }
  if (down && !held && now - downAt > 2000) {
    held = true; clicks = 0;
    if (sweep) { sweep = false; target = cur; } else { sweep = true; limp = false; sweepUp = cur < (sv.sa + sv.sb) / 2.f; dwellUntil = 0; }
  }
  if (!down && was && !held && now - downAt > 30 && now - downAt < 700) { clicks++; upAt = now; }
  was = down;
  if (clicks && !down && now - upAt > 320) {
    if (clicks == 1) {
      for (int k = 0; k < 4; k++) {               // the next kept position that isn't empty
        int i = (nextKeep + k) & 3;
        if (sv.keep[i] >= 0) { goTo(sv.keep[i]); nextKeep = (i + 1) & 3; break; }
      }
    } else goTo(sv.range / 2.f);
    clicks = 0;
  }
}

// angle a on a dial: 0 on the left, the whole range round to the right (a half circle for 180)
static void dialPt(float a, float r, float cx, float cy, float &x, float &y) {
  float t = 3.14159265f * (1.f - constrain(a, 0.f, (float)sv.range) / sv.range);
  x = cx + cosf(t) * r;
  y = cy - sinf(t) * r;
}

void drawOled() {
  char l[24];
  oled.clearBuffer();
  oled.setFont(u8g2_font_4x6_tf);
  oled.drawBox(0, 0, 72, 7);
  oled.setDrawColor(0);
  oled.drawStr(1, 6, "SERVO");
  snprintf(l, sizeof(l), "%s G%u", sweep ? "SWEEP" : attached ? "HOLD" : "LIMP", sv.pin);
  oled.drawStr(71 - oled.getStrWidth(l), 6, l);
  oled.setDrawColor(1);
  for (int k = 0; k <= 12; k++) {                  // the dial
    float x, y;
    dialPt(sv.range * k / 12.f, 17.f, 18.f, 38.f, x, y);
    oled.drawPixel((int)x, (int)y);
  }
  float x, y;
  dialPt(cur, 15.f, 18.f, 38.f, x, y);
  oled.drawLine(18, 38, (int)x, (int)y);
  dialPt(target, 18.f, 18.f, 38.f, x, y);
  oled.drawDisc((int)x, (int)y, 1);
  oled.setFont(u8g2_font_7x13B_tf);
  snprintf(l, sizeof(l), "%d", (int)lroundf(cur));
  oled.drawStr(40, 25, l);
  int w = oled.getStrWidth(l);
  oled.setFont(u8g2_font_4x6_tf);
  oled.drawStr(41 + w, 17, "o");                   // degrees
  snprintf(l, sizeof(l), "%uus", pulseUs(cur));
  oled.drawStr(40, 33, l);
  if (usbLinked()) oled.drawStr(40, 40, "USB");
  oled.sendBuffer();
}

void drawPanel(uint32_t now) {
  if (!sv.panel || sv.pin == LED_PIN) return;
  static uint8_t buf[PH][PW][3];
  memset(buf, 0, sizeof(buf));
  auto put = [&](float fx, float fy, uint8_t r, uint8_t g, uint8_t b) {
    int x = (int)lroundf(fx), y = (int)lroundf(fy);
    if (x < 0 || y < 0 || x >= PW || y >= PH) return;
    buf[y][x][0] = max(buf[y][x][0], r); buf[y][x][1] = max(buf[y][x][1], g); buf[y][x][2] = max(buf[y][x][2], b);
  };
  for (int k = 0; k <= 24; k++) { float x, y; dialPt(sv.range * k / 24.f, 7.f, 7.5f, 11.5f, x, y); put(x, y, 20, 40, 90); }   // the dial
  for (int k = 0; k <= 4; k++) { float x, y; dialPt(sv.range * k / 4.f, 7.f, 7.5f, 11.5f, x, y); put(x, y, 90, 140, 255); }  // its marks
  for (int k = 0; k < 4; k++) if (sv.keep[k] >= 0) { float x, y; dialPt(sv.keep[k], 7.f, 7.5f, 11.5f, x, y); put(x, y, 40, 255, 120); }
  for (float r = 0.f; r <= 6.5f; r += 0.35f) {    // the needle, hotter towards its tip
    float x, y;
    dialPt(cur, r, 7.5f, 11.5f, x, y);
    uint8_t v = (uint8_t)(80 + 175 * r / 6.5f);
    put(x, y, v, (uint8_t)(v * 0.55f), 0);
  }
  { float x, y; dialPt(target, 7.f, 7.5f, 11.5f, x, y); put(x, y, 255, 255, 255); }
  put(7.5f, 11.5f, 255, 140, 0);
  for (int y = 0; y < PH; y++)
    for (int x = 0; x < PW; x++) leds[xyMap[y][x]] = CRGB(buf[y][x][0], buf[y][x][1], buf[y][x][2]);
  FastLED.setBrightness(sv.bright);
  FastLED.show();
}

// ----------------------------------------------------------------
void setup() {
  Serial.setTxBufferSize(2048);
  Serial.setRxBufferSize(1024);
  Serial.begin(115200);
  pinMode(BTN, INPUT_PULLUP);
  load();
  if (sv.pin != LED_PIN) {                         // the panel: clear what the last app left on it
    FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, PW * PH);
    FastLED.setMaxPowerInVoltsAndMilliamps(5, 300);
    FastLED.clear(true);
  }
  oled.setBusClock(400000);
  oled.begin();
  oled.setPowerSave(dev.oled ? 0 : 1);
  oled.setDisplayRotation(dev.oledFlip ? U8G2_R2 : U8G2_R0);
  movedAt = millis();
  servoOut();                                      // holds its place (or the middle) from the start
  Serial.printf("[servo] SERVO %s: signal on GPIO %u, controls at error.blue/c3/flash\n", FW_VERSION, sv.pin);
}

void loop() {
  static uint32_t last = millis(), oledAt = 0, panelAt = 0;
  uint32_t now = millis();
  usbPoll();
  button(now);
  if (restartSoon && (int32_t)(now - restartAt) >= 0) ESP.restart();
  float dt = (now - last) / 1000.f;
  if (dt >= 0.01f) {
    if (dt > 0.1f) dt = 0.1f;
    last = now;
    servoStep(dt, now);
  }
  if (now - oledAt >= 80) { oledAt = now; if (dev.oled) drawOled(); }
  if (now - panelAt >= 50) { panelAt = now; drawPanel(now); }
  delay(1);
}
