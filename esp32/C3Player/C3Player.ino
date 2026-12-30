// C3APP: PLAYER | Runs small scripts (Lua) sent from the chat: a new one is on the panel in seconds, no firmware.
// PLAYER, an app of the LAUNCHER. It asks error.blue/api/c3/script every 5 s for the script of its channel (src/c3.js; kept
// in the database, table c3_script), over HTTPS, keeps the last one on the board, and runs it: see core.h for what a script
// can do. A script with a mistake: a red ! on the panel and the error on the OLED for 4 s, and the last good script runs
// again. How the newest one went (OK, or the error) goes along with the next question (&st=): Claude reads it back.
//   remote: VOL+/- brightness, POWER panel off / on, FUNC/STOP the launcher; the other buttons and BOOT are the script's
#include <ErrorLink.h>
#include <C3Panel.h>
#include <Lua54.h>
#include <LittleFS.h>
#include <U8g2lib.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <link_certs.h>                          // ErrorLink: the roots error.blue is checked against
#include <time.h>
#define CORE_IMPL
#include "core.h"
SET_LOOP_TASK_STACK_SIZE(16 * 1024);

U8G2_SSD1306_72X40_ER_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, 6, 5);
static SemaphoreHandle_t mtx;
static String inSrc, inName; static volatile bool fresh = false;   // from the network task to the loop
static volatile uint32_t rev = 0;
static char verdict[160] = ""; static volatile bool tell = false;    // how script `rev` went, and: say it now
static String cand;                                // the new script, until it has run 2 s: then it is the good one
static bool trial = false; static uint32_t failAt = 0;
static char name[33] = "";
static bool ok = false, dark = false;
static const char* pressed = nullptr;
static uint32_t startAt = 0, brightAt = 0;

static void fetchTask(void*) {
  WiFiClientSecure tls;
  tls.setCACert(LINK_ROOT_CAS);
  tls.setHandshakeTimeout(10);
  HTTPClient http;
  http.setReuse(true);
  for (;;) {
    for (int i = 0; i < (rev ? 50 : 15) && !tell; i++) vTaskDelay(pdMS_TO_TICKS(100));
    tell = false;
    if (WiFi.status() != WL_CONNECTED) continue;
    static char url[640];
    snprintf(url, sizeof url, "https://error.blue/api/c3/script?chan=%s&have=%lu", ErrorLink::channel(), (unsigned long)rev);
    if (verdict[0]) {
      size_t n = strlen(url); n += snprintf(url + n, sizeof url - n, "&st=");
      for (const char* c = verdict; *c && n < sizeof url - 4; c++) n += isalnum((uint8_t)*c) ? snprintf(url + n, sizeof url - n, "%c", *c) : snprintf(url + n, sizeof url - n, "%%%02X", (uint8_t)*c);
    }
    if (!http.begin(tls, url)) continue;
    http.setConnectTimeout(8000); http.setTimeout(8000);
    int code = http.GET();
    if (code == 200) {
      String body = http.getString();
      JsonDocument d;
      if (!deserializeJson(d, body)) {
        body = String();
        xSemaphoreTake(mtx, portMAX_DELAY);
        inSrc = d["src"] | ""; inName = d["name"] | "script"; rev = d["rev"] | 0u; verdict[0] = 0; fresh = true;
        xSemaphoreGive(mtx);
      }
    } else if (code < 0) tls.stop();
    http.end();
  }
}
static bool nowLocal(int* o) {
  time_t t = time(nullptr);
  if (t < 1700000000) return false;
  struct tm m; localtime_r(&t, &m);
  o[0] = m.tm_hour; o[1] = m.tm_min; o[2] = m.tm_sec; o[3] = m.tm_mday; o[4] = m.tm_mon + 1; o[5] = m.tm_year + 1900; o[6] = m.tm_wday + 1;
  return true;
}
static void saveNum(const char* k, float v) { Preferences p; if (p.begin("c3play", false)) { char b[16]; strlcpy(b, k, sizeof b); if (p.getFloat(b, NAN) != v) p.putFloat(b, v); p.end(); } }
static bool loadNum(const char* k, float* v) { Preferences p; if (!p.begin("c3play", true)) return false; char b[16]; strlcpy(b, k, sizeof b); bool h = p.isKey(b); if (h) *v = p.getFloat(b); p.end(); return h; }

static bool runSaved() {                           // the last good one
  File f = LittleFS.open("/script.lua", "r");
  if (!f || !f.size()) return false;
  strlcpy(name, f.readStringUntil('\n').c_str(), sizeof name);
  String s = f.readString(); f.close();
  ok = core::start(s.c_str(), s.length(), name);
  startAt = millis();
  return ok;
}
static void failed(uint32_t now) {
  failAt = now | 1;
  if (trial) { trial = false; cand = String(); strlcpy(verdict, core::err, sizeof verdict); tell = true; }
}
static void run(const String& src) {
  ok = core::start(src.c_str(), src.length(), name);
  startAt = millis();
  Serial.printf("[player] %s: %s\n", name, ok ? "runs" : core::err);
}
static void remote(uint32_t now) {
  static const struct { uint8_t c; const char* n; } K[] = { { IrRemote::K0, "0" }, { IrRemote::K1, "1" }, { IrRemote::K2, "2" }, { IrRemote::K3, "3" }, { IrRemote::K4, "4" },
    { IrRemote::K5, "5" }, { IrRemote::K6, "6" }, { IrRemote::K7, "7" }, { IrRemote::K8, "8" }, { IrRemote::K9, "9" }, { IrRemote::PLAY, "PLAY" }, { IrRemote::NEXT, "NEXT" },
    { IrRemote::PREV, "PREV" }, { IrRemote::UP, "UP" }, { IrRemote::DOWN, "DOWN" }, { IrRemote::EQ, "EQ" }, { IrRemote::REPT, "REPT" } };
  bool held; int c = IrRemote::poll(&held);
  if (c == IrRemote::VOLUP || c == IrRemote::VOLDN) { Panel::bright = constrain(Panel::bright + (c == IrRemote::VOLUP ? 12 : -12), 10, 255); brightAt = now | 1; }
  else if (c == IrRemote::POWER && !held) dark = !dark;
  else if (c == IrRemote::FUNC && !held) ErrorLink::home();
  else for (auto& k : K) if (c == k.c) pressed = k.n;
  static bool was = false; static uint32_t at = 0;
  bool down = digitalRead(9) == LOW;
  if (down && !was) at = now;
  if (!down && was && now - at > 30 && now - at < 800) pressed = "BOOT";
  was = down;
  if (brightAt && now - brightAt > 2000) { brightAt = 0; Panel::saveBright(); }
}
static void screen() {
  oled.clearBuffer(); oled.setFont(u8g2_font_4x6_tf);
  oled.drawBox(0, 0, 72, 7); oled.setDrawColor(0); oled.drawStr(1, 6, ok ? name : name[0] ? "SCRIPT ERROR" : "PLAYER"); oled.setDrawColor(1);
  if (ok) for (int i = 0; i < 3; i++) oled.drawStr(0, 15 + i * 8, core::oledL[i]);
  else if (name[0]) { char l[19]; for (int i = 0; i < 4 && (int)strlen(core::err) > i * 18; i++) { strlcpy(l, core::err + i * 18, sizeof l); oled.drawStr(0, 14 + i * 7, l); } }
  else { oled.drawStr(0, 15, "WAITING FOR A"); oled.drawStr(0, 23, "SCRIPT"); }
  if (ok) oled.drawStr(0, 39, ErrorLink::online() ? ErrorLink::ip() : "NO WIFI");
  oled.sendBuffer();
}
void setup() {
  ErrorLink::begin("PLAYER");
  Panel::begin();
  uint8_t pin = 4; { Preferences p; if (p.begin("c3matrix", true)) { pin = p.getUChar("irpin", 4); p.end(); } }
  IrRemote::begin(pin);
  pinMode(9, INPUT_PULLUP);
  oled.begin(); oled.setBusClock(400000); oled.setDisplayRotation(Panel::oledFlip ? U8G2_R2 : U8G2_R0);
  configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org", "time.cloudflare.com");
  core::ms = [] { return (uint32_t)millis(); }; core::now = nowLocal; core::save = saveNum; core::load = loadNum;
  core::key = [] { const char* k = pressed; pressed = nullptr; return k; };
  mtx = xSemaphoreCreateMutex();
  if (LittleFS.begin(true, "/littlefs", 3, "spiffs")) runSaved();   // for a start without internet
  xTaskCreate(fetchTask, "script", 10240, nullptr, 1, nullptr);
}
void loop() {
  static uint32_t last = 0, oledAt = 0, diagAt = 0;
  uint32_t now = millis();
  remote(now);
  if (fresh) {
    String s;
    xSemaphoreTake(mtx, portMAX_DELAY); s = inSrc; inSrc = String(); strlcpy(name, inName.c_str(), sizeof name); fresh = false; xSemaphoreGive(mtx);
    failAt = 0; trial = true; cand = s;
    run(s); diagAt = 0;
    if (!ok) failed(now);
  }
  if (trial && ok && (int32_t)(now - startAt) > 2000) {       // it runs: kept, and said
    trial = false;
    File f = LittleFS.open("/script.lua", "w");
    if (f) { f.print(name); f.print('\n'); f.print(cand); f.close(); }
    cand = String();
    strcpy(verdict, "OK"); tell = true;
  }
  if (failAt && (int32_t)(now - failAt) > 4000) {             // back to the good one; one that keeps failing: the ! stays, a try a minute
    static uint32_t backAt = 0;
    if (!backAt || now - backAt > 60000) { backAt = now; failAt = 0; if (!runSaved()) failAt = now | 1; }
  }
  if (now - last >= 33) {
    last = now;
    if (ok && !(ok = core::frame((now - startAt) / 1000.f))) failed(now);
    if (!ok) {
      memset(core::img, 0, sizeof core::img);
      if (name[0]) for (int y : { 3, 4, 5, 6, 7, 8, 11, 12 }) for (int x : { 7, 8 }) core::img[y][x][0] = 1.f;   // a red !
      else core::img[8][4 + now / 300 % 3 * 4][2] = 1.f;                                                          // waiting
    }
    static float none[16][16][3];
    Panel::show(dark ? none : core::img);
  }
  if (now - oledAt >= 300) { oledAt = now; screen(); }
  if (!diagAt || now - diagAt > 10000) { diagAt = now | 1; char d[190]; snprintf(d, sizeof d, "%s rev %lu %s, lua %u, free %u block %u", name, (unsigned long)rev, ok ? "OK" : core::err, (unsigned)core::memory(), (unsigned)ESP.getMinFreeHeap(), (unsigned)ESP.getMaxAllocHeap()); ErrorLink::diag(d); }
  delay(1);
}
