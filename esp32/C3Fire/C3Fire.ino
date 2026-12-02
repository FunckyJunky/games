// C3APP: CAMPFIRE | The LED matrix's fireplace on a 16x16 panel (GPIO3): 10 campfire types, 14 flame types, wood, poke, blow into the phone's microphone; board 2's signal drives it.
// C3PAGE: http://campfire.local/
// CAMPFIRE: the LED matrix's fireplace on the ESP32-C3 OLED board, on a 16x16 WS2812B panel (DIN on GPIO3).
//  - the fire itself: fire_sim.h (the matrix's fire.h simulation: wood, poke, blow, marshmallow, sparks...)
//  - its page, served by the board: http://<its IP>/ or http://campfire.local/ (fire_page.h, the matrix's page)
//    The same requests as the matrix (/fs /fw /fx /fset /mf /a /stop), so LOG-CUBE can feed it too (its IP).
//  - BOOT: click = a log on the fire (or light it), double-click = poke. Hold 3 s = WiFi setup (ErrorLink).
//  - the OLED: the fire in small, fuel, heat, wood, the page's address.
//  - the same page at https://error.blue/c3/fire/ (USE THE MICROPHONE on the board's page goes there): blow on the
//    phone's microphone. Its requests reach the board through error.blue's Home Front relay (relay.h).
//  - BOARD 2 (esp32/C3Signal) talks to this board by radio (ESP-NOW, C3Sig.h): how strong its signal arrives here
//    sets how hard the fire burns (close: roaring, far: embers); it sees the signal on its screen, its BOOT button
//    throws a log on (click) or pokes (double-click). SIGNAL DRIVES THE FIRE on the page turns that off.
//  - campfire types (SC_...: campfire, teepee, log cabin, stone ring, fire bowl, hearth, bonfire, candle, torch,
//    gas stove) and 14 flame types (fire_sim.h).
// Carries ErrorLink: new code comes from error.blue (esp32/C3Link/README.md). Libraries: FastLED, U8g2.
#include <ErrorLink.h>
#include <FastLED.h>
#include <U8g2lib.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WiFi.h>                // these before fire_sim.h: its W / H would clash with their templates
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include "esp_mac.h"
#include <C3Sig.h>
#include "fire_sim.h"
#include "fire_page.h"
#include "relay.h"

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
char homeCode[13] = "";        // the relay's home code (made up once, kept): only who knows it reaches this fire
bool sigEnabled = true;        // SIGNAL DRIVES THE FIRE (the page)
float sigRssi = -100.f;        // board 2's signal here, dBm (smoothed); -100 = never heard
float sigNear = -60.f;         // the strongest it has been lately (dBm): that is a full fire, 28 dB less is embers
uint32_t sigLastMs = 0;        // when board 2 was last heard
volatile uint32_t sigN = 0;    // pings heard from board 2 (radio callback)
bool sigRadioOn = false;       // ESP-NOW is on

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
  cfg.scene = prefs.getUChar("scene", 0);
  sigEnabled = prefs.getBool("sig", true);
  if (cfg.scene >= SC_N) cfg.scene = 0;
  if (cfg.fcolor >= FIRE_COLS) cfg.fcolor = 0;
  if (!prefs.getString("home", homeCode, sizeof(homeCode))) homeCode[0] = 0;
  prefs.end();
  if (strlen(homeCode) < 6) {                     // the first start: a home code of its own
    static const char A[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    for (int i = 0; i < 8; i++) homeCode[i] = A[esp_random() % (sizeof(A) - 1)];
    homeCode[8] = 0;
    prefs.begin("campfire", false); prefs.putString("home", homeCode); prefs.end();
  }
}
void saveCfg() {
  prefs.begin("campfire", false);
  prefs.putUChar("flame", cfg.flame); prefs.putUChar("embers", cfg.embers); prefs.putUChar("wind", cfg.wind);
  prefs.putUChar("flicker", cfg.flicker); prefs.putUChar("glow", cfg.glow); prefs.putUChar("fbright", cfg.fbright);
  prefs.putUChar("burn", cfg.burn); prefs.putUChar("fcolor", cfg.fcolor); prefs.putBool("logs", cfg.logs);
  prefs.putBool("keep", cfg.keep); prefs.putUChar("orient", orient); prefs.putUChar("scene", cfg.scene); prefs.putBool("sig", sigEnabled);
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
// One dispatcher for both ways in: the board's web server and error.blue's relay. q is the query ("a=1&b=2").
struct Q {
  String q;
  bool has(const char *k) const { return find(k) >= 0; }
  int find(const char *k) const {
    int kl = strlen(k), at = 0;
    while (at <= (int)q.length()) {
      int amp = q.indexOf('&', at);
      if (amp < 0) amp = q.length();
      if (amp - at >= kl && q.substring(at, at + kl) == k && (amp - at == kl || q[at + kl] == '=')) return at + kl + 1;
      at = amp + 1;
    }
    return -1;
  }
  int i(const char *k, int lo, int hi, int d) const {
    int at = find(k);
    if (at < 0 || at > (int)q.length()) return d;
    int v = q.substring(at).toInt();
    return v < lo ? lo : (v > hi ? hi : v);
  }
};
String fireJson() {
  uint32_t now = millis();
  long sleep = cfg.sleepAt ? (long)((int32_t)(cfg.sleepAt - now) / 1000) : -1;
  if (cfg.sleepAt && sleep < 0) sleep = 0;
  float burnMin = BURN_MIN[(cfg.burn < 1 ? 5 : cfg.burn > 10 ? 10 : cfg.burn) - 1];
  int left = cfg.keep && !fire.dying ? -1 : (int)(fmaxf(0.f, fire.fuel + fire.pend - 0.12f) * burnMin + 0.5f);
  unsigned heat = (unsigned)(fire.dying && fire.fuel < 0.05f ? 60 + fire.fuel * 2000.f : 180 + fminf(fire.fuel, 1.3f) * 480.f + fire.flare * 200.f);
  char b[700];
  snprintf(b, sizeof(b),
           "{\"app\":%u,\"fuel\":%u,\"heat\":%u,\"left\":%d,\"on\":%lu,\"sleep\":%ld,\"sleepMin\":%u,\"dying\":%s,\"flame\":%u,"
           "\"embers\":%u,\"wind\":%u,\"flicker\":%u,\"glow\":%u,\"fbright\":%u,\"burn\":%u,\"fcolor\":%u,\"logs\":%s,\"keep\":%s,"
           "\"wood\":%u,\"mm\":%u,\"toast\":%u,\"mmlast\":%u,\"mmn\":%u,\"perfect\":%u,\"orient\":%u,\"scene\":%u,"
           "\"rid\":\"%s\",\"home\":\"%s\",\"relay\":%s,\"fps\":%.1f,\"us\":%lu,"
           "\"sigEn\":%s,\"sigOn\":%s,\"sigHere\":%s,\"rssi\":%d,\"sigp\":%u,\"sigN\":%lu,\"wch\":%u}",
           lit ? 5u : 0u, lit ? (unsigned)(fire.fuel * 100.f + 0.5f) : 0u, lit ? heat : 0u, left,
           lit ? (unsigned long)((now - fire.litAt) / 1000) : 0ul, sleep, cfg.sleepMin, fire.dying ? "true" : "false",
           cfg.flame, cfg.embers, cfg.wind, cfg.flicker, cfg.glow, cfg.fbright, cfg.burn, cfg.fcolor,
           cfg.logs ? "true" : "false", cfg.keep ? "true" : "false", fire.woodTotal, fire.mm,
           (unsigned)(fminf(fire.toast, 1.5f) * 100.f), fire.mmLast, fire.mmCount, fire.mmPerfect, orient, cfg.scene,
           relayId, homeCode, relayUp ? "true" : "false", fps, (unsigned long)stepUs,
           sigEnabled ? "true" : "false", cfg.sigOn ? "true" : "false", (sigLastMs && now - sigLastMs < 2000) ? "true" : "false",
           (int)lroundf(sigRssi), (unsigned)(cfg.sig * 100.f + 0.5f), (unsigned long)sigN, sigChannel());
  return String(b);
}
String frameJson() {                            // /mf: the LEDs now, 6 hex digits each, as the matrix's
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
  return s;
}
// path "/fx?poke=1": the answer's JSON, status 200 (or 404 and "")
String handleReq(const String &path, int &status) {
  int qm = path.indexOf('?');
  String p = qm < 0 ? path : path.substring(0, qm);
  Q q{qm < 0 ? String("") : path.substring(qm + 1)};
  status = 200;
  if (p == "/fs") return fireJson();
  if (p == "/mf") return frameJson();
  if (p == "/fw") {                             // /fw?w=0-7: throw a piece of wood on
    int k = q.i("w", 0, WOOD_N - 1, -1);
    if (k >= 0) throwOn((uint8_t)k);
    return fireJson();
  }
  if (p == "/fx") {                             // /fx?poke=1 | blow=1[&s=1-100 hard &d=-100..100 side &f=0-100 pitch &h=ms &p=1 new breath] | mm=1
    if (q.has("poke")) { lightFire(); cfg.pokes++; }
    if (q.has("blow")) {
      cfg.blowUntil = millis() + (uint32_t)q.i("h", 100, 1000, 450);
      cfg.blowStr = (uint8_t)q.i("s", 1, 100, 75);
      cfg.blowDir = (int8_t)q.i("d", -100, 100, 0);
      cfg.blowHiss = (uint8_t)q.i("f", 0, 100, 50);
      if (q.i("p", 0, 1, 0)) cfg.puffs++;
    }
    if (q.has("mm") && lit) cfg.mmRev++;
    return fireJson();
  }
  if (p == "/fset") {                           // /fset?flame=&embers=&...&scene=0-9&orient=0-7&sleep=(minutes)
    cfg.flame = (uint8_t)q.i("flame", 1, 10, cfg.flame);
    cfg.embers = (uint8_t)q.i("embers", 0, 10, cfg.embers);
    cfg.wind = (uint8_t)q.i("wind", 0, 10, cfg.wind);
    cfg.flicker = (uint8_t)q.i("flicker", 0, 10, cfg.flicker);
    cfg.glow = (uint8_t)q.i("glow", 0, 10, cfg.glow);
    cfg.fbright = (uint8_t)q.i("fbright", 1, 10, cfg.fbright);
    cfg.burn = (uint8_t)q.i("burn", 1, 10, cfg.burn);
    cfg.fcolor = (uint8_t)q.i("fcolor", 0, FIRE_COLS - 1, cfg.fcolor);
    cfg.logs = q.i("logs", 0, 1, cfg.logs ? 1 : 0) != 0;
    cfg.keep = q.i("keep", 0, 1, cfg.keep ? 1 : 0) != 0;
    cfg.scene = (uint8_t)q.i("scene", 0, SC_N - 1, cfg.scene);
    orient = (uint8_t)q.i("orient", 0, 7, orient);
    sigEnabled = q.i("sig", 0, 1, sigEnabled ? 1 : 0) != 0;
    if (q.has("sleep")) {
      int m = q.i("sleep", 0, 240, 0);
      cfg.sleepMin = (uint8_t)m;
      cfg.sleepAt = m ? (millis() + (uint32_t)m * 60000u) | 1u : 0;
    }
    saveCfg();
    return fireJson();
  }
  if (p == "/a") { if (q.i("app", 0, 99, 5) == 5) lightFire(); else putOut(); return fireJson(); }
  if (p == "/stop") { putOut(); return fireJson(); }
  status = 404;
  return "";
}
void webAny() {
  String u = web.uri();
  if (u == "/" || u == "/fire") { web.sendHeader("Cache-Control", "no-store"); web.send_P(200, "text/html; charset=utf-8", FIRE_PAGE); return; }
  String path = u;
  for (int i = 0; i < web.args(); i++) {
    if (web.argName(i) == "plain") continue;
    path += (path.indexOf('?') < 0 ? '?' : '&');
    path += web.argName(i) + "=" + web.arg(i);
  }
  int st;
  String j = handleReq(path, st);
  web.sendHeader("Cache-Control", "no-store");
  if (st == 200) web.send(200, "application/json", j);
  else web.send(404, "text/plain", "not here: try /");
}
void webStart() {
  web.onNotFound(webAny);
  web.begin();
}
// requests that came through error.blue (relay task -> here -> back)
void relayServe() {
  RelayReq q;
  for (int n = 0; n < 4 && relayIn && xQueueReceive(relayIn, &q, 0) == pdTRUE; n++) {
    int st;
    String j = handleReq(String(q.p), st);
    RelayRes r = { q.r, (uint16_t)st, nullptr };
    if (st == 200) { r.j = (char *)malloc(j.length() + 1); if (r.j) memcpy(r.j, j.c_str(), j.length() + 1); }
    if (xQueueSend(relayOut, &r, 0) != pdTRUE) free(r.j);
  }
}

// ------------------------------------------------------------------ BOARD 2: its signal strength drives the fire (C3Sig)
// The radio callback (WiFi task) only notes the ping; sigStep() in loop() does the rest.
volatile int8_t sigRaw = 0;
volatile uint32_t sigAtMs = 0;
volatile uint16_t sigSeq = 0;
volatile uint8_t sigCmdSeq = 0, sigCmd = 0;
void onSigRecv(const esp_now_recv_info_t *info, const uint8_t *d, int n) {
  if (n < (int)sizeof(SigPing)) return;
  SigPing p;
  memcpy(&p, d, sizeof(p));
  if (p.magic != SIG_PING_MAGIC) return;
  sigRaw = info->rx_ctrl->rssi;
  sigSeq = p.seq; sigCmdSeq = p.cmdSeq; sigCmd = p.cmd;
  sigAtMs = millis();
  sigN++;
}
void sigStep(uint32_t now) {
  static bool cmdKnown = false;
  bool &radio = sigRadioOn;
  static uint32_t tryAt = 0, seen = 0, pongAt = 0;
  static uint8_t cmdDone = 0;
  if (!radio) {
    if (now < tryAt) return;
    tryAt = now + 5000;
    radio = sigRadioBegin(onSigRecv);
    Serial.println(radio ? "[sig] radio on: listening for board 2" : "[sig] radio not ready yet");
    if (!radio) return;
  }
  static uint32_t awakeAt = 0;
  if (now - awakeAt > 3000) { awakeAt = now; sigAwake(); }   // the core may have put power save back
  if (sigN != seen) {                             // a ping from board 2
    seen = sigN;
    sigLastMs = sigAtMs;
    sigRssi = sigRssi < -99.f ? (float)sigRaw : sigRssi + ((float)sigRaw - sigRssi) * 0.12f;
    // the range calibrates itself: as close as board 2 has come = everything; that relaxes back towards -60 dBm
    // over a few minutes, so a board that stays far away is never taken for close
    if (sigRssi > sigNear) sigNear = sigRssi; else sigNear += (-60.f - sigNear) * 0.0003f;
    if (!cmdKnown) { cmdDone = sigCmdSeq; cmdKnown = true; }
    else if (sigCmdSeq != cmdDone) {              // its BOOT button
      cmdDone = sigCmdSeq;
      if (sigCmd == SIG_CMD_LOG) throwOn(WOOD_LOG);
      else if (sigCmd == SIG_CMD_POKE) { lightFire(); cfg.pokes++; }
    }
  }
  bool here = sigLastMs && now - sigLastMs < 2000;
  bool recent = sigLastMs && now - sigLastMs < 60000;   // gone out of reach: only embers (switched off a minute: as before)
  if (!recent) cmdKnown = false;
  cfg.sigOn = sigEnabled && recent && lit;
  cfg.sig = here ? clamp01((sigRssi - (sigNear - 28.f)) / 28.f) : 0.f;
  if (here && now - pongAt >= 100) {
    pongAt = now;
    SigPong q = { SIG_PONG_MAGIC, sigSeq, (int8_t)lroundf(sigRssi), (uint8_t)(cfg.sig * 100.f + 0.5f),
                  (uint8_t)fminf(255.f, fire.fuel * 100.f), (uint8_t)(lit ? 1 : 0), cfg.scene };
    sigSend(&q, sizeof(q));
  }
}

// ------------------------------------------------------------------ BOOT: click = a log (or light it), double-click = poke,
// triple-click = the next flame type, hold 1-2.5 s = the next campfire type (3 s = WiFi setup, ErrorLink)
void button(uint32_t now) {
  static bool was = false;
  static uint32_t downAt = 0, upAt = 0;
  static uint8_t clicks = 0;
  bool down = digitalRead(BTN) == LOW;
  if (down && !was) downAt = now;
  if (!down && was && now - downAt > 30 && now - downAt < 700) { clicks++; upAt = now; }
  if (!down && was && now - downAt >= 1000 && now - downAt < 2500) {   // held: the next campfire type
    cfg.scene = (cfg.scene + 1) % SC_N; lightFire(); saveCfg();
  }
  was = down;
  if (clicks && !down && now - upAt > 320) {
    if (clicks == 1) { if (!lit) lightFire(); else throwOn(WOOD_LOG); }
    else if (clicks == 2) { lightFire(); cfg.pokes++; }
    else { cfg.fcolor = (cfg.fcolor + 1) % FIRE_COLS; saveCfg(); }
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
    oled.drawStr(37, 6, fire.dying ? "DYING" : SCENE_SHORT[cfg.scene < SC_N ? cfg.scene : 0]);
    oled.setDrawColor(1);
    snprintf(l, sizeof(l), "FUEL%3u%%", (unsigned)(fire.fuel * 100.f + 0.5f));
    oled.drawStr(35, 14, l);
    unsigned heat = (unsigned)(180 + fminf(fire.fuel, 1.3f) * 480.f + fire.flare * 200.f);
    snprintf(l, sizeof(l), "%u\xb0", heat);
    oled.drawStr(35, 21, l);
    if (cfg.sigOn) snprintf(l, sizeof(l), "SIG%4d", (int)lroundf(sigRssi));
    else snprintf(l, sizeof(l), "WOOD %u", fire.woodTotal);
    oled.drawStr(35, 28, l);
    if (fire.mm) oled.drawStr(35, 35, fire.mm == 2 ? "MM FIRE!" : "MM...");
    else if (relayUp) oled.drawStr(35, 35, (cfg.blowUntil && (int32_t)(cfg.blowUntil - millis()) > 0) ? "BLOW!" : "MIC OK");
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
  ErrorLink::keepConnection(false);             // its relay needs the memory back between checks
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
  uint8_t mac[6];
  esp_efuse_mac_get_default(mac);
  char rid[16];
  snprintf(rid, sizeof(rid), "HF-C3%02X%02X", mac[4], mac[5]);
  relayBegin(rid, homeCode);
  Serial.println("[fire] CAMPFIRE: panel on GPIO3, page at http://<IP>/");
}

void loop() {
  static uint32_t last = millis(), oledAt = 0, logAt = 0, frames = 0, fpsAt = 0;
  static bool mdnsOn = false;
  uint32_t now = millis();
  web.handleClient();
  relayServe();
  sigStep(now);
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
  static uint32_t diagAt = 0;
  if (now - diagAt >= 2000) {                     // for error.blue/api/c3/status
    diagAt = now;
    char d[200];
    snprintf(d, sizeof(d), "radio %s, wifi ch %u, pings heard %lu (last %lds ago), board2 at %d dBm (near %d), fire power %d%%, sigOn %d, relay %s, %.1f fps, fire %lu us",
             sigRadioOn ? "on" : "OFF", sigChannel(), (unsigned long)sigN, sigLastMs ? (long)((now - sigLastMs) / 1000) : -1L,
             (int)lroundf(sigRssi), (int)lroundf(sigNear), (int)(cfg.sig * 100.f), cfg.sigOn ? 1 : 0, relayUp ? "up" : "down", fps, (unsigned long)stepUs);
    ErrorLink::diag(d);
  }
  if (now - logAt >= 10000) {
    logAt = now;
    Serial.printf("[fire] %s  %.1f fps  fire %lu us/frame  fuel %u%%  heap %u\n", lit ? "lit" : "out", fps,
                  (unsigned long)stepUs, (unsigned)(fire.fuel * 100.f), (unsigned)ESP.getFreeHeap());
  }
}
