// FLIGHT MATRIX 1.0: a 3D flight sim on the 16x16 panel. ESP32-C3 0.42" OLED board + 16x16 WS2812B panel (DIN on GPIO3).
// Install it in Chrome at error.blue/c3/flash (INSTALL FLIGHT MATRIX). The controls are in the browser: plug the
// board into the computer and fly it from FLIGHT MATRIX CONTROLS on that page (an on-screen stick, the keyboard or
// a gamepad), over the USB cable (Web Serial). No WiFi, no Bluetooth.
//  - flight.h: the world, the flying, the picture (voxel landscape, sky, clouds, rings, chase plane, autopilot)
//  - The OLED: a little attitude indicator, speed, height, heading, rings
//  - BOOT: click = turn the picture 90 degrees, double-click = cockpit / chase view, triple-click = a new world,
//    hold 3 s = standby (LEDs off / on)
//  - Unplugged, or nobody flying for 5 s: the autopilot flies through the rings by itself (a moving picture)
// The board settings (rotation, wiring, brightness, power, OLED) are shared with MUSIC MATRIX ("mmatrix"), the
// flight's own ("fmatrix"): time of day, rings, clouds, view, the world, the best score.
// Libraries: FastLED, U8g2. Partition scheme: Minimal SPIFFS (as the installer).
#include <FastLED.h>
#include <U8g2lib.h>
#include <Preferences.h>
#include "kit.h"
#include "flight.h"

#define FW_VERSION "1.0"
#define LED_PIN    3
#define BTN        9
#define FRAME_MS   33

CRGB leds[W * H];
uint8_t gammaLut[1024];
U8G2_SSD1306_72X40_ER_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, /*SCL*/ 6, /*SDA*/ 5);

struct DevSet { uint8_t rot, orient, bright; uint16_t maxMa; uint8_t oled, oledFlip; };
DevSet dev = { 0, 1, 102, 500, 1, 0 };
uint16_t xyMap[H][W];
bool standby = false, restartSoon = false;
uint32_t restartAt = 0, cornersUntil = 0, bootMs = 0, rotNoteUntil = 0, drawUs = 0;
float fps = 0.f;

// ---------------------------------------------------------------- settings
void rebuildMap() {
  for (int y0 = 0; y0 < H; y0++)
    for (int x0 = 0; x0 < W; x0++) {
      int x = x0, y = y0;
      for (uint8_t r = 0; r < (dev.rot & 3); r++) { int t = x; x = W - 1 - y; y = t; }   // a quarter turn clockwise
      if (dev.orient & 4) { int s = x; x = y; y = s; }
      if (dev.orient & 1) x = W - 1 - x;
      if (dev.orient & 2) y = H - 1 - y;
      if (y & 1) x = W - 1 - x;                                                       // serpentine rows
      xyMap[y0][x0] = (uint16_t)(y * W + x);
    }
}
void devLoad() {
  Preferences p;
  if (p.begin("mmatrix", true)) {                   // the board's own settings, shared with MUSIC MATRIX
    dev.rot = p.getUChar("rot", dev.rot) & 3;
    dev.orient = p.getUChar("orient", dev.orient) & 7;
    dev.bright = constrain(p.getUChar("bright", dev.bright), 10, 255);
    dev.maxMa = constrain(p.getUShort("maxma", dev.maxMa), 300, 1500);
    dev.oled = p.getUChar("oled", dev.oled) ? 1 : 0;
    dev.oledFlip = p.getUChar("oflip", dev.oledFlip) ? 1 : 0;
    p.end();
  }
  if (p.begin("fmatrix", true)) {
    fs.tod = min<uint8_t>(p.getUChar("tod", fs.tod), 2);
    fs.rings = p.getUChar("rings", fs.rings) ? 1 : 0;
    fs.clouds = p.getUChar("clouds", fs.clouds) ? 1 : 0;
    fs.view = p.getUChar("view", fs.view) ? 1 : 0;
    fs.seed = p.getULong("seed", fs.seed);
    fst.best = p.getInt("best", 0);
    p.end();
  }
  rebuildMap();
}
void devSave() {
  Preferences p;
  p.begin("mmatrix", false);
  p.putUChar("rot", dev.rot); p.putUChar("orient", dev.orient); p.putUChar("bright", dev.bright);
  p.putUShort("maxma", dev.maxMa); p.putUChar("oled", dev.oled); p.putUChar("oflip", dev.oledFlip);
  p.end();
  p.begin("fmatrix", false);
  p.putUChar("tod", fs.tod); p.putUChar("rings", fs.rings); p.putUChar("clouds", fs.clouds);
  p.putUChar("view", fs.view); p.putULong("seed", fs.seed);
  p.end();
}
void saveBest() { Preferences p; p.begin("fmatrix", false); p.putInt("best", fst.best); p.end(); }
void devApply() {
  rebuildMap();
  FastLED.setMaxPowerInVoltsAndMilliamps(5, dev.maxMa);
  oled.setPowerSave(dev.oled ? 0 : 1);
  oled.setDisplayRotation(dev.oledFlip ? U8G2_R2 : U8G2_R0);
}

// ---------------------------------------------------------------- the USB link (the controls page)
// One line in, "@@<id> /path?k=v&k=v"; one line back, "@@<id> {json}" (in one write: log lines can't split it).
#define REQ_MAX 20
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
  o.reserve(o.length() + s.length() + 2);
  o += s;
  o += '\n';
  Serial.write((const uint8_t *)o.c_str(), o.length());
}
bool usbLinked() { return reqAt && millis() - reqAt < 4000; }

void webHello() { reply("{\"fm\":1,\"fw\":\"" FW_VERSION "\"}"); }

String frameHex() {                                  // the picture as the panel shows it (before the rotation)
  static const char HX[] = "0123456789abcdef";
  String s;
  s.reserve(W * H * 6 + 2);
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      Col c = outBuf[y][x];
      uint8_t v[3] = { gammaLut[(int)(clamp01(c.r) * 1023.f)], gammaLut[(int)(clamp01(c.g) * 1023.f)], gammaLut[(int)(clamp01(c.b) * 1023.f)] };
      for (int i = 0; i < 3; i++) { s += HX[v[i] >> 4]; s += HX[v[i] & 15]; }
    }
  return s;
}

// /fly?p=-1000..1000&r=-1000..1000&t=0..1000&in=1&b=<buttons>&f=1: the controls in, how it flies out
void webFly() {
  if (reqHas("p")) fst.pin = argInt("p", -1000, 1000, 0) / 1000.f;
  if (reqHas("r")) fst.rin = argInt("r", -1000, 1000, 0) / 1000.f;
  if (reqHas("t")) fst.thrIn = argInt("t", 0, 1000, 550) / 1000.f;
  if (argInt("in", 0, 1, 0)) fst.inputAt = millis();
  int b = argInt("b", 0, 255, 0);
  if (b & 1) { fs.view ^= 1; devSave(); }
  if (b & 2) fst.paused = !fst.paused;
  if (b & 4) respawn();
  if (b & 8) { newWorld(); devSave(); }
  if (b & 16) fst.autoForced = !fst.autoForced;
  char j[260];
  snprintf(j, sizeof(j),
           "{\"spd\":%d,\"alt\":%d,\"agl\":%d,\"hdg\":%d,\"pit\":%d,\"rol\":%d,\"thr\":%d,\"sc\":%d,\"best\":%d,\"str\":%d,"
           "\"crash\":%d,\"auto\":%d,\"af\":%d,\"pause\":%d,\"view\":%d,\"tod\":%d,\"x\":%d,\"y\":%d",
           hudSpeed(), hudAlt(), hudAgl(), hudHdg(), (int)lroundf(pl.pitch * 57.3f), (int)lroundf(pl.roll * 57.3f),
           (int)lroundf(pl.thr * 100.f), fst.score, fst.best, fst.streak, fst.crash > 0.f ? 1 : 0, fst.autoOn ? 1 : 0,
           fst.autoForced ? 1 : 0, fst.paused ? 1 : 0, fs.view, fs.tod, (int)pl.x, (int)pl.y);
  String s = j;
  if (argInt("f", 0, 1, 0)) { s += ",\"f\":\""; s += frameHex(); s += "\""; }
  s += "}";
  reply(s);
}

// /fs: the settings and how the board is doing
void webState() {
  char j[400];
  snprintf(j, sizeof(j),
           "{\"tod\":%d,\"rings\":%d,\"clouds\":%d,\"view\":%d,\"seed\":%lu,\"rot\":%d,\"orient\":%d,\"bright\":%d,\"maxma\":%d,"
           "\"oled\":%d,\"oflip\":%d,\"standby\":%d,\"corners\":%d,\"fw\":\"" FW_VERSION "\",\"up\":%lu,\"heap\":%lu,"
           "\"fps\":%d,\"draw\":%lu,\"best\":%d,\"crashes\":%d}",
           fs.tod, fs.rings, fs.clouds, fs.view, (unsigned long)fs.seed, dev.rot, dev.orient, dev.bright, dev.maxMa,
           dev.oled, dev.oledFlip, standby ? 1 : 0, (int32_t)(cornersUntil - millis()) > 0 ? 1 : 0,
           (unsigned long)(millis() / 1000), (unsigned long)ESP.getFreeHeap(), (int)lroundf(fps),
           (unsigned long)(drawUs / 1000), fst.best, fst.crashes);
  reply(j);
}

// /fset?tod=&rings=&clouds=&view=&rot=&orient=&bright=&maxma=&oled=&oflip=&standby=&corners=
void webSet() {
  if (reqHas("tod")) fs.tod = (uint8_t)argInt("tod", 0, 2, fs.tod);
  if (reqHas("rings")) fs.rings = argInt("rings", 0, 1, fs.rings);
  if (reqHas("clouds")) fs.clouds = argInt("clouds", 0, 1, fs.clouds);
  if (reqHas("view")) fs.view = argInt("view", 0, 1, fs.view);
  if (reqHas("rot")) dev.rot = (uint8_t)argInt("rot", 0, 3, dev.rot);
  if (reqHas("orient")) { dev.orient = (uint8_t)argInt("orient", 0, 7, dev.orient); cornersUntil = millis() + 20000; }
  if (reqHas("bright")) dev.bright = (uint8_t)argInt("bright", 10, 255, dev.bright);
  if (reqHas("maxma")) dev.maxMa = (uint16_t)argInt("maxma", 300, 1500, dev.maxMa);
  if (reqHas("oled")) dev.oled = argInt("oled", 0, 1, dev.oled);
  if (reqHas("oflip")) dev.oledFlip = argInt("oflip", 0, 1, dev.oledFlip);
  if (reqHas("standby")) standby = argInt("standby", 0, 1, 0);
  if (reqHas("corners")) cornersUntil = argInt("corners", 0, 1, 0) ? millis() + 20000 : 0;
  devApply();
  devSave();
  webState();
}

// /fcmd?c=restart|newworld|respawn|resetbest|rotate
void webCmd() {
  String c = reqArg("c");
  if (c == "restart") { restartSoon = true; restartAt = millis() + 800; }
  else if (c == "newworld") { newWorld(); devSave(); }
  else if (c == "respawn") respawn();
  else if (c == "resetbest") { fst.best = 0; fst.score = 0; saveBest(); }
  else if (c == "rotate") { dev.rot = (dev.rot + 1) & 3; rebuildMap(); devSave(); }
  webState();
}

struct Route { const char *path; void (*fn)(); };
const Route ROUTES[] = { {"/hi", webHello}, {"/fly", webFly}, {"/fs", webState}, {"/fset", webSet}, {"/fcmd", webCmd} };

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

// ---------------------------------------------------------------- BOOT and the OLED
// click = turn 90 degrees, double-click = cockpit / chase, triple-click = a new world, hold 3 s = standby
void button(uint32_t now) {
  static bool was = false, held = false;
  static uint32_t downAt = 0, upAt = 0;
  static uint8_t clicks = 0;
  bool down = digitalRead(BTN) == LOW;
  if (down && !was) { downAt = now; held = false; }
  if (down && !held && now - downAt > 3000) { held = true; clicks = 0; standby = !standby; }
  if (!down && was && !held && now - downAt > 30 && now - downAt < 700) { clicks++; upAt = now; }
  was = down;
  if (clicks && !down && now - upAt > 320) {
    if (clicks == 1) { dev.rot = (dev.rot + 1) & 3; rebuildMap(); devSave(); rotNoteUntil = now + 1500; }
    else if (clicks == 2) { fs.view ^= 1; devSave(); }
    else { newWorld(); devSave(); }
    clicks = 0;
  }
}

void drawOled(uint32_t now) {
  char l[24];
  oled.clearBuffer();
  oled.setFont(u8g2_font_4x6_tf);
  oled.drawBox(0, 0, 72, 7);
  oled.setDrawColor(0);
  oled.drawStr(1, 6, "FLIGHT");
  const char *st = standby ? "STANDBY" : fst.crash > 0.f ? "CRASH!" : fst.paused ? "PAUSED" : fst.autoOn ? "AUTO" : usbLinked() ? "YOU" : "";
  oled.drawStr(72 - oled.getStrWidth(st) - 1, 6, st);
  oled.setDrawColor(1);
  if ((int32_t)(rotNoteUntil - now) > 0) {
    oled.setFont(u8g2_font_7x13B_tf);
    snprintf(l, sizeof(l), "TURN %d", dev.rot * 90);
    oled.drawStr(0, 26, l);
    oled.sendBuffer();
    return;
  }
  // the attitude indicator: the horizon turns with the bank and moves with the climb
  const int cx = 15, cy = 23, r = 15;
  oled.drawCircle(cx, cy, r);
  float ca = cosf(-pl.roll), sa = sinf(-pl.roll), off = clampf(pl.pitch * 14.f, -12.f, 12.f);
  for (int y = cy - r + 1; y < cy + r; y++)                 // the ground half, dotted
    for (int x = cx - r + 1; x < cx + r; x++) {
      float u = x - cx, v = y - cy;
      if (u * u + v * v >= (r - 1) * (r - 1)) continue;
      float vy = -u * sa + v * ca;                          // the point in the plane's frame
      if (vy > -off && ((x + y) & 1)) oled.drawPixel(x, y);
    }
  oled.drawHLine(cx - 6, cy, 4); oled.drawHLine(cx + 3, cy, 4); oled.drawPixel(cx, cy);   // the little plane
  snprintf(l, sizeof(l), "%dKM/H", hudSpeed()); oled.drawStr(34, 14, l);
  snprintf(l, sizeof(l), "%dM", hudAlt()); oled.drawStr(34, 21, l);
  snprintf(l, sizeof(l), "HDG %03d", hudHdg()); oled.drawStr(34, 28, l);
  snprintf(l, sizeof(l), "%d/%d", fst.score, fst.best); oled.drawStr(34, 35, l);
  oled.drawFrame(34, 37, 37, 3);                            // the throttle
  oled.drawHLine(35, 38, (int)(35.f * pl.thr));
  oled.sendBuffer();
}

void drawCorners() {
  FastLED.clear();
  auto px = [](int x, int y, CRGB c) { leds[xyMap[y][x]] = c; };
  for (int d = 0; d < 4; d++) {
    int dx = d & 1, dy = d >> 1;
    px(dx, dy, CRGB(255, 0, 0)); px(W - 1 - dx, dy, CRGB(0, 255, 0));
    px(dx, H - 1 - dy, CRGB(0, 0, 255)); px(W - 1 - dx, H - 1 - dy, CRGB(255, 255, 255));
  }
  const CRGB Y(255, 190, 0);
  for (int y = 4; y <= 12; y++) { px(7, y, Y); px(8, y, Y); }
  for (int r = 0; r < 4; r++) for (int x = 7 - r; x <= 8 + r; x++) px(x, 3 + r, Y);
}

// ----------------------------------------------------------------
void setup() {
  Serial.setTxBufferSize(4096);
  Serial.setRxBufferSize(1024);
  Serial.begin(115200);
  pinMode(BTN, INPUT_PULLUP);
  rngState ^= esp_random();
  for (int i = 0; i < 1024; i++) gammaLut[i] = (uint8_t)(powf(i / 1023.f, 2.2f) * 255.f + 0.5f);
  devLoad();
  FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, W * H);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, dev.maxMa);
  FastLED.setBrightness(0);
  FastLED.clear(true);
  oled.setBusClock(400000);
  oled.begin();
  oled.setPowerSave(dev.oled ? 0 : 1);
  oled.setDisplayRotation(dev.oledFlip ? U8G2_R2 : U8G2_R0);
  flightInit();
  bootMs = millis();
  Serial.printf("[flight] FLIGHT MATRIX %s: panel on GPIO3, controls at error.blue/c3/flash\n", FW_VERSION);
}

void loop() {
  static uint32_t last = millis(), oledAt = 0, frames = 0, fpsAt = 0;
  uint32_t now = millis();
  usbPoll();
  button(now);
  if (restartSoon && (int32_t)(now - restartAt) >= 0) ESP.restart();
  if (now - last < FRAME_MS) { delay(1); return; }
  float dt = (now - last) / 1000.f;
  if (dt > 0.1f) dt = 0.1f;
  last = now;
  flightStep(dt, now);
  if (fst.bestChanged) { fst.bestChanged = false; saveBest(); }
  uint32_t t0 = micros();
  flightDraw();
  drawUs = (drawUs * 7 + (micros() - t0)) / 8;
  if ((int32_t)(cornersUntil - now) > 0) drawCorners();
  else
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) {
        Col c = outBuf[y][x];
        leds[xyMap[y][x]] = CRGB(gammaLut[(int)(clamp01(c.r) * 1023.f)], gammaLut[(int)(clamp01(c.g) * 1023.f)], gammaLut[(int)(clamp01(c.b) * 1023.f)]);
      }
  float fade = now - bootMs >= 1000 ? 1.f : (now - bootMs) / 1000.f;   // fade in after a start: no surge
  FastLED.setBrightness(standby ? 0 : (uint8_t)(dev.bright * fade));
  FastLED.show();
  frames++;
  if (now - fpsAt >= 1000) { fps = frames * 1000.f / (now - fpsAt); frames = 0; fpsAt = now; }
  if (now - oledAt >= 100) { oledAt = now; if (dev.oled) drawOled(now); }
  vTaskDelay(1);                                  // the idle task gets its turn
}
