// CAMPFIRE: the LED matrix's fireplace on the ESP32-C3 OLED board, on a 16x16 WS2812B panel (DIN on GPIO3).
//  - the fire itself: fire_sim.h (the matrix's fire.h simulation: wood, poke, blow, marshmallow, sparks...)
//  - its page, served by the board: http://<its IP>/ or http://campfire.local/ (fire_page.h, the matrix's page)
//    The same requests as the matrix (/fs /fw /fx /fset /mf /a /stop), so LOG-CUBE can feed it too (its IP).
//  - BOOT: click = a log on the fire (or light it), double-click = poke. Hold 3 s = WiFi setup (ErrorLink).
//  - the OLED: the fire in small, fuel, heat, wood, the page's address.
// Carries ErrorLink: new code comes from error.blue (esp32/C3Link/README.md). Libraries: FastLED, U8g2.
#include <ErrorLink.h>
#include <FastLED.h>
#include <U8g2lib.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include "fire_sim.h"
#include "fire_page.h"

#define LED_PIN     3          // the panel's DIN
#define BTN         9          // BOOT, pressed = LOW
#define BRIGHT      102        // FastLED brightness, as the matrix (128 x 80 %)
#define MAX_MA      1200       // power limit for the panel (mA at 5 V)
#define GAMMA       2.2f
#define FRAME_MS    33
const bool SERPENTINE = true;  // wired like the matrix's panels

CRGB leds[W * H];
uint8_t gammaLut[1024];
uint8_t shot[W * H * 3];       // the last picture, for the page (/mf)
uint8_t orient = 1;            // bits: 1 mirrored left-right (the matrix's panels), 2 upside down, 4 turned 90 degrees
bool lit = true;
float fps = 0.f;
uint32_t stepUs = 0;           // how long a frame's fire takes (us), for /fs and the serial log

U8G2_SSD1306_72X40_ER_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, /*SCL*/ 6, /*SDA*/ 5);
WebServer web(80);
Preferences prefs;

// ------------------------------------------------------------------ LEDs
uint16_t XY(int x, int y) {
  if (orient & 4) { int s = x; x = y; y = s; }
  if (orient & 1) x = W - 1 - x;
  if (orient & 2) y = H - 1 - y;
  if (SERPENTINE && (y & 1)) x = W - 1 - x;
  return y * W + x;
}
uint8_t toByte(float v) { return gammaLut[(int)(clamp01(v) * 1023.f)]; }
uint8_t toShot(float v) { return (uint8_t)(clamp01(v) * 255.f + 0.5f); }
void showFrame() {
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      Col c = outBuf[y][x];
      leds[XY(x, y)] = CRGB(toByte(c.r), toByte(c.g), toByte(c.b));
      uint8_t *s = shot + (y * W + x) * 3;
      s[0] = toShot(c.r); s[1] = toShot(c.g); s[2] = toShot(c.b);
    }
  FastLED.show();
}

// ------------------------------------------------------------------ settings
void loadCfg() {
  prefs.begin("campfire", true);
  cfg.flame = prefs.getUChar("flame", 6);
  cfg.embers = prefs.getUChar("embers", 5);
  cfg.wind = prefs.getUChar("wind", 0);
  cfg.flicker = prefs.getUChar("flicker", 5);
  cfg.glow = prefs.getUChar("glow", 4);
  cfg.fbright = prefs.getUChar("fbright", 5);
  cfg.burn = prefs.getUChar("burn", 5);
  cfg.fcolor = prefs.getUChar("fcolor", 0);
  cfg.logs = prefs.getBool("logs", true);
  cfg.keep = prefs.getBool("keep", true);
  orient = prefs.getUChar("orient", 1);
  prefs.end();
}
void saveCfg() {
  prefs.begin("campfire", false);
  prefs.putUChar("flame", cfg.flame); prefs.putUChar("embers", cfg.embers); prefs.putUChar("wind", cfg.wind);
  prefs.putUChar("flicker", cfg.flicker); prefs.putUChar("glow", cfg.glow); prefs.putUChar("fbright", cfg.fbright);
  prefs.putUChar("burn", cfg.burn); prefs.putUChar("fcolor", cfg.fcolor); prefs.putBool("logs", cfg.logs);
  prefs.putBool("keep", cfg.keep); prefs.putUChar("orient", orient);
  prefs.end();
}

// ------------------------------------------------------------------ the fire on / off
void lightFire() {
  if (lit) return;
  fireStart();
  lit = true;
  Serial.println("[fire] lit");
}
void putOut() {
  lit = false;
  cfg.sleepAt = 0; cfg.sleepMin = 0;
  fire.mm = 0;
  memset(outBuf, 0, sizeof(outBuf));
  memset(shot, 0, sizeof(shot));
  FastLED.clear(true);
  Serial.println("[fire] out");
}
void throwOn(uint8_t k) {                       // as webFireWood on the matrix: lights it, and a dying fire burns on
  lightFire();
  fireQueue(k);
  if (cfg.sleepAt && (int32_t)(millis() - cfg.sleepAt) >= 0) { cfg.sleepAt = 0; cfg.sleepMin = 0; }
}

// ------------------------------------------------------------------ the page's requests (as the matrix's)
int argInt(const char *k, int lo, int hi, int d) {
  if (!web.hasArg(k)) return d;
  int v = web.arg(k).toInt();
  return v < lo ? lo : (v > hi ? hi : v);
}
String fireJson() {
  uint32_t now = millis();
  long sleep = cfg.sleepAt ? (long)((int32_t)(cfg.sleepAt - now) / 1000) : -1;
  if (cfg.sleepAt && sleep < 0) sleep = 0;
  float burnMin = BURN_MIN[(cfg.burn < 1 ? 5 : cfg.burn > 10 ? 10 : cfg.burn) - 1];
  int left = cfg.keep && !fire.dying ? -1 : (int)(fmaxf(0.f, fire.fuel + fire.pend - 0.12f) * burnMin + 0.5f);
  unsigned heat = (unsigned)(fire.dying && fire.fuel < 0.05f ? 60 + fire.fuel * 2000.f : 180 + fminf(fire.fuel, 1.3f) * 480.f + fire.flare * 200.f);
  char b[600];
  snprintf(b, sizeof(b),
           "{\"app\":%u,\"fuel\":%u,\"heat\":%u,\"left\":%d,\"on\":%lu,\"sleep\":%ld,\"sleepMin\":%u,\"dying\":%s,\"flame\":%u,"
           "\"embers\":%u,\"wind\":%u,\"flicker\":%u,\"glow\":%u,\"fbright\":%u,\"burn\":%u,\"fcolor\":%u,\"logs\":%s,\"keep\":%s,"
           "\"wood\":%u,\"mm\":%u,\"toast\":%u,\"mmlast\":%u,\"mmn\":%u,\"perfect\":%u,\"orient\":%u,\"fps\":%.1f,\"us\":%lu}",
           lit ? 5u : 0u, lit ? (unsigned)(fire.fuel * 100.f + 0.5f) : 0u, lit ? heat : 0u, left,
           lit ? (unsigned long)((now - fire.litAt) / 1000) : 0ul, sleep, cfg.sleepMin, fire.dying ? "true" : "false",
           cfg.flame, cfg.embers, cfg.wind, cfg.flicker, cfg.glow, cfg.fbright, cfg.burn, cfg.fcolor,
           cfg.logs ? "true" : "false", cfg.keep ? "true" : "false", fire.woodTotal, fire.mm,
           (unsigned)(fminf(fire.toast, 1.5f) * 100.f), fire.mmLast, fire.mmCount, fire.mmPerfect, orient, fps, (unsigned long)stepUs);
  return String(b);
}
void sendJson(const String &s) {
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "application/json", s);
}
void webPage() { web.sendHeader("Cache-Control", "no-store"); web.send_P(200, "text/html; charset=utf-8", FIRE_PAGE); }
void webState() { sendJson(fireJson()); }
void webWood() {                                // /fw?w=0-7
  int k = argInt("w", 0, WOOD_N - 1, -1);
  if (k >= 0) throwOn((uint8_t)k);
  sendJson(fireJson());
}
void webAction() {                              // /fx?poke=1 | blow=1[&s=1-100&d=-100..100] | mm=1
  if (web.hasArg("poke")) cfg.pokes++;
  if (web.hasArg("blow")) {
    cfg.blowUntil = millis() + 450;
    cfg.blowStr = (uint8_t)argInt("s", 1, 100, 75);
    cfg.blowDir = (int8_t)argInt("d", -100, 100, 0);
  }
  if (web.hasArg("mm") && lit) cfg.mmRev++;
  sendJson(fireJson());
}
void webSet() {                                 // /fset?flame=&embers=&...&sleep=(minutes)&orient=0-7
  cfg.flame = (uint8_t)argInt("flame", 1, 10, cfg.flame);
  cfg.embers = (uint8_t)argInt("embers", 0, 10, cfg.embers);
  cfg.wind = (uint8_t)argInt("wind", 0, 10, cfg.wind);
  cfg.flicker = (uint8_t)argInt("flicker", 0, 10, cfg.flicker);
  cfg.glow = (uint8_t)argInt("glow", 0, 10, cfg.glow);
  cfg.fbright = (uint8_t)argInt("fbright", 1, 10, cfg.fbright);
  cfg.burn = (uint8_t)argInt("burn", 1, 10, cfg.burn);
  cfg.fcolor = (uint8_t)argInt("fcolor", 0, FIRE_COLS - 1, cfg.fcolor);
  cfg.logs = argInt("logs", 0, 1, cfg.logs ? 1 : 0) != 0;
  cfg.keep = argInt("keep", 0, 1, cfg.keep ? 1 : 0) != 0;
  orient = (uint8_t)argInt("orient", 0, 7, orient);
  if (web.hasArg("sleep")) {
    int m = argInt("sleep", 0, 240, 0);
    cfg.sleepMin = (uint8_t)m;
    cfg.sleepAt = m ? (millis() + (uint32_t)m * 60000u) | 1u : 0;
  }
  saveCfg();
  sendJson(fireJson());
}
void webFrame() {                               // /mf: the LEDs now, 6 hex digits each, as the matrix's
  static const char HX[] = "0123456789abcdef";
  String s;
  s.reserve(W * H * 6 + 40);
  s = lit ? "{\"on\":true,\"sc\":200,\"f\":\"" : "{\"on\":false,\"sc\":200,\"f\":\"";
  char buf[7];
  buf[6] = 0;
  for (int i = 0; i < W * H; i++) {
    for (int c = 0; c < 3; c++) { uint8_t v = shot[i * 3 + c]; buf[c * 2] = HX[v >> 4]; buf[c * 2 + 1] = HX[v & 15]; }
    s += buf;
  }
  s += "\"}";
  sendJson(s);
}
void webApp() {                                 // /a?app=5 lights it, app=0 puts it out
  if (argInt("app", 0, 99, 5) == 5) lightFire(); else putOut();
  sendJson(fireJson());
}
void webStop() { putOut(); sendJson(fireJson()); }
void webStart() {
  web.on("/", webPage);
  web.on("/fire", webPage);
  web.on("/fs", webState);
  web.on("/fw", webWood);
  web.on("/fx", webAction);
  web.on("/fset", webSet);
  web.on("/mf", webFrame);
  web.on("/a", webApp);
  web.on("/stop", webStop);
  web.onNotFound([] { web.send(404, "text/plain", "not here: try /"); });
  web.begin();
}

// ------------------------------------------------------------------ BOOT: click = a log (or light it), double-click = poke
void button(uint32_t now) {
  static bool was = false;
  static uint32_t downAt = 0, upAt = 0;
  static uint8_t clicks = 0;
  bool down = digitalRead(BTN) == LOW;
  if (down && !was) downAt = now;
  if (!down && was && now - downAt > 30 && now - downAt < 700) { clicks++; upAt = now; }
  was = down;
  if (clicks && !down && now - upAt > 320) {
    if (clicks == 1) { if (!lit) lightFire(); else throwOn(WOOD_LOG); }
    else { lightFire(); cfg.pokes++; }
    clicks = 0;
  }
}

// ------------------------------------------------------------------ the OLED: the fire in small + how it is
void drawOled() {
  oled.clearBuffer();
  oled.setFont(u8g2_font_4x6_tf);
  char l[24];
  if (lit) {
    // the fire, 2x2 dots per LED (0-4 lit by brightness): 32x32 on the left
    static const uint8_t ORD[4][2] = { { 0, 0 }, { 1, 1 }, { 1, 0 }, { 0, 1 } };
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) {
        Col c = outBuf[y][x];
        int n = (int)(clamp01((0.3f * c.r + 0.59f * c.g + 0.11f * c.b) * 1.8f) * 4.f + 0.35f);
        for (int i = 0; i < n; i++) oled.drawPixel(x * 2 + ORD[i][0], y * 2 + ORD[i][1]);
      }
    oled.drawBox(35, 0, 37, 7);
    oled.setDrawColor(0);
    oled.drawStr(37, 6, fire.dying ? "DYING" : "FIRE");
    oled.setDrawColor(1);
    snprintf(l, sizeof(l), "FUEL%3u%%", (unsigned)(fire.fuel * 100.f + 0.5f));
    oled.drawStr(35, 14, l);
    unsigned heat = (unsigned)(180 + fminf(fire.fuel, 1.3f) * 480.f + fire.flare * 200.f);
    snprintf(l, sizeof(l), "%u\xb0", heat);
    oled.drawStr(35, 21, l);
    snprintf(l, sizeof(l), "WOOD %u", fire.woodTotal);
    oled.drawStr(35, 28, l);
    if (fire.mm) oled.drawStr(35, 35, fire.mm == 2 ? "MM FIRE!" : "MM...");
  } else {
    oled.drawStr(0, 8, "THE FIRE IS OUT");
    oled.drawStr(0, 18, "CLICK BOOT");
    oled.drawStr(0, 25, "TO LIGHT IT");
  }
  oled.drawStr(0, 40, ErrorLink::online() ? ErrorLink::ip() : ErrorLink::status());
  oled.sendBuffer();
}

// ------------------------------------------------------------------ setup / loop
void setup() {
  ErrorLink::begin("CAMPFIRE");                 // first: WiFi + updates from error.blue
  pinMode(BTN, INPUT_PULLUP);
  for (int i = 0; i < 1024; i++) gammaLut[i] = (uint8_t)(powf(i / 1023.f, GAMMA) * 255.f + 0.5f);
  heatLutInit();
  rngState ^= esp_random();
  loadCfg();
  FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, W * H);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, MAX_MA);
  FastLED.setBrightness(BRIGHT);
  FastLED.clear(true);
  oled.begin();
  oled.setBusClock(400000);
  fireStart();
  webStart();
  Serial.println("[fire] CAMPFIRE: panel on GPIO3, page at http://<IP>/");
}

void loop() {
  static uint32_t last = millis(), oledAt = 0, logAt = 0, frames = 0, fpsAt = 0;
  static bool mdnsOn = false;
  uint32_t now = millis();
  web.handleClient();
  button(now);
  if (!mdnsOn && ErrorLink::online() && MDNS.begin("campfire")) { MDNS.addService("http", "tcp", 80); mdnsOn = true; }
  if (now - last < FRAME_MS) { delay(1); return; }
  float dt = (now - last) / 1000.f;
  if (dt > 0.1f) dt = 0.1f;
  last = now;
  if (lit) {
    uint32_t t0 = micros();
    fireDraw(now / 1000.f, dt, now);
    stepUs = (stepUs * 7 + (micros() - t0)) / 8;
    if (fire.gone) putOut();
    else showFrame();
  }
  frames++;
  if (now - fpsAt >= 1000) { fps = frames * 1000.f / (now - fpsAt); frames = 0; fpsAt = now; }
  if (now - oledAt >= 100) { oledAt = now; drawOled(); }
  if (now - logAt >= 10000) {
    logAt = now;
    Serial.printf("[fire] %s  %.1f fps  fire %lu us/frame  fuel %u%%  heap %u\n", lit ? "lit" : "out", fps,
                  (unsigned long)stepUs, (unsigned)(fire.fuel * 100.f), (unsigned)ESP.getFreeHeap());
  }
}
