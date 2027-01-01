// C3APP: PLAYER | Runs small scripts (Lua) sent from the chat: a new one is on the panel in seconds, no firmware.
// PLAYER, an app of the LAUNCHER. It asks error.blue/api/c3/script every 5 s for the script of its channel (src/c3.js; kept
// in the database, table c3_script), over HTTPS, keeps the last one on the board, and runs it: see core.h for what a script
// can do. A script with a mistake: a red ! on the panel and the error on the OLED for 4 s, and the last good script runs
// again. PROGRESS: while Claude builds something a bar fills on the bottom row, over whatever runs; done: a green flash;
// failed: red (table c3_progress; the same request, &p=). How the newest one went (OK, or the error) goes along with the next question (&st=): Claude reads it back.
// CLAUDE: its little face (face.h) comes over the picture when a chat starts, is done, or waits for the user (then again every minute,
// for an hour); from table c3_work, the same request, &n=. The script goes on underneath.
// INPUT: a script that calls input() (a game) stays on, and only the move comes: the answer of the site waits for it (&live=1, &i=).
//   BOOT: a tap = the launcher; while the face is there: the face away
#include <ErrorLink.h>
#include <C3Panel.h>
#include <CloudBoard.h>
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
#include "face.h"
SET_LOOP_TASK_STACK_SIZE(16 * 1024);

U8G2_SSD1306_72X40_ER_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, CB_SCL, CB_SDA);
static SemaphoreHandle_t mtx;
static String inName; static volatile bool fresh = false;   // from the network task to the loop; the script itself is in the file NEW
static volatile uint32_t rev = 0;
static String inp; static volatile uint32_t inpRev = 0, inpAt = 0; static volatile bool inpNew = false;   // the newest input (under mtx); none for 10 min: no open line
static char verdict[160] = ""; static volatile bool tell = false;    // how script `rev` went, and: say it now
static volatile uint32_t progRev = 0; static volatile int progPct = -1, progSt = 0; static volatile uint32_t progAt = 0;   // st: 0 none, 1 busy, 2 done, 3 failed, 4 thinking
static volatile uint32_t noteRev = 0; static volatile int noteKind = 0, noteWait = 0; static volatile bool noteNew = false;   // the newest news of the chats; how many wait
static int faceKind = 0; static uint32_t faceAt = 0, waitFrom = 0; static bool hushed = false;
static volatile int hungry = 0;                    // 1: no memory left for the connection, the script must make room; 2: it has; 0: go on
// A script never stands in memory: it goes from the connection into DL, then NEW (on trial), and after 2 s of running GOOD.
static const char* const DL = "/dl.lua", *const NEW = "/new.lua", *const GOOD = "/script.lua";   // first line: its name
class Sink : public Stream {                       // the answer: one line of json, then the script as it is
public:
  String head; File f; size_t n = 0; bool body = false, bad = false;
  size_t write(uint8_t c) override { return write(&c, 1); }
  size_t write(const uint8_t* b, size_t len) override {
    size_t i = 0;
    while (!body && i < len) { char c = b[i++]; if (c == '\n') { body = true; open(); } else if (head.length() < 1700) head += c; }
    if (i < len && f) { if (f.write(b + i, len - i) != len - i) bad = true; n += len - i; }
    return len;
  }
  void open();
  int available() override { return 0; } int read() override { return -1; } int peek() override { return -1; } void flush() override {}
};
static bool trial = false; static uint32_t failAt = 0;
static char name[33] = "";
static bool ok = false;
static uint32_t startAt = 0;

void Sink::open() {
  JsonDocument d;
  if (deserializeJson(d, head) || !d["len"].is<int>()) return;
  f = LittleFS.open(DL, "w");
  if (f) { f.print(d["name"] | "script"); f.print('\n'); } else bad = true;
}
static void fetchTask(void*) {
  WiFiClientSecure tls;
  tls.setCACert(LINK_ROOT_CAS);
  tls.setHandshakeTimeout(10);
  HTTPClient http;
  http.setReuse(true);
  int bad = 0; bool sour = false;
  for (;;) {
    bool live = core::wants && millis() - inpAt < 600000;
    for (int i = 0; i < (live ? bad || sour ? 10 : 1 : rev ? core::wants ? 20 : progSt == 1 || progSt == 4 ? 20 : 50 : 15) && !tell && !hungry; i++) vTaskDelay(pdMS_TO_TICKS(100));
    tell = false;
    if (WiFi.status() != WL_CONNECTED) continue;
    static char url[640];
    snprintf(url, sizeof url, "https://error.blue/api/c3/script?raw=1&chan=%s&have=%lu&p=%lu&n=%lu", ErrorLink::channel(), (unsigned long)rev, (unsigned long)progRev, (unsigned long)noteRev);
    if (verdict[0]) {
      size_t n = strlen(url); n += snprintf(url + n, sizeof url - n, "&st=");
      for (const char* c = verdict; *c && n < sizeof url - 4; c++) n += isalnum((uint8_t)*c) ? snprintf(url + n, sizeof url - n, "%c", *c) : snprintf(url + n, sizeof url - n, "%%%02X", (uint8_t)*c);
    }
    uint32_t iHad = inpRev;
    if (core::wants) { size_t n = strlen(url); snprintf(url + n, sizeof url - n, "&i=%lu%s", (unsigned long)iHad, live && !verdict[0] ? "&live=1" : ""); }
    if (bad >= 2 && ESP.getMaxAllocHeap() < 45000) {           // twice nothing, and little room: the script stops for a moment, its picture stays
      hungry = 1;
      for (int i = 0; i < 30 && hungry == 1; i++) vTaskDelay(pdMS_TO_TICKS(100));
    }
    if (verdict[0]) { struct timeval tv; gettimeofday(&tv, nullptr); size_t n = strlen(url); snprintf(url + n, sizeof url - n, "&clk=%lld", (long long)tv.tv_sec * 1000 + tv.tv_usec / 1000); }   // how right its clock is
    if (!http.begin(tls, url)) { hungry = 0; continue; }
    http.setConnectTimeout(8000); http.setTimeout(8000);
    int code = http.GET();
    if (code == 200) {
      Sink k;
      http.writeToStream(&k);
      JsonDocument d;
      if (!deserializeJson(d, k.head)) {
        if (d["prog"].is<JsonObject>()) { progPct = d["prog"]["pct"] | 0; progSt = d["prog"]["st"] | 0; progRev = d["prog"]["rev"] | 0u; progAt = millis(); }
        if (d["note"].is<JsonObject>()) { noteKind = d["note"]["kind"] | 0; noteWait = d["note"]["wait"] | 0; noteRev = d["note"]["rev"] | 0u; noteNew = true; }
        if (d["irev"].is<uint32_t>()) {
          xSemaphoreTake(mtx, portMAX_DELAY);
          if (inpRev == iHad) { inp = d["inp"] | ""; inpRev = d["irev"] | 0u; inpAt = millis(); inpNew = true; }   // (else the script began again meanwhile: asked again)
          xSemaphoreGive(mtx);
        }
        bool whole = k.f && !k.bad && k.n && k.n == (size_t)(d["len"] | 0);   // cut off on the way: asked again
        if (k.f) k.f.close();
        if (whole) {
          xSemaphoreTake(mtx, portMAX_DELAY);
          LittleFS.remove(NEW);
          if (LittleFS.rename(DL, NEW)) { inName = d["name"] | "script"; rev = d["rev"] | 0u; verdict[0] = 0; fresh = true; }
          xSemaphoreGive(mtx);
        }
      }
    } else if (code < 0) tls.stop();
    http.end();
    sour = code >= 400;                            // (the site is unwell: not ten questions a second)
    bad = code < 0 ? bad + 1 : 0;
    hungry = 0;                                    // (connected now, or not: the script goes on, and next time again)
  }
}
static bool nowLocal(int* o) {
  struct timeval tv; gettimeofday(&tv, nullptr);
  time_t t = tv.tv_sec;
  if (t < 1700000000) return false;
  struct tm m; localtime_r(&t, &m);
  o[0] = m.tm_hour; o[1] = m.tm_min; o[2] = m.tm_sec; o[3] = m.tm_mday; o[4] = m.tm_mon + 1; o[5] = m.tm_year + 1900; o[6] = m.tm_wday + 1; o[7] = tv.tv_usec / 1000;
  return true;
}
static void saveNum(const char* k, float v) { Preferences p; if (p.begin("c3play", false)) { char b[16]; strlcpy(b, k, sizeof b); if (p.getFloat(b, NAN) != v) p.putFloat(b, v); p.end(); } }
static bool loadNum(const char* k, float* v) { Preferences p; if (!p.begin("c3play", true)) return false; char b[16]; strlcpy(b, k, sizeof b); bool h = p.isKey(b); if (h) *v = p.getFloat(b); p.end(); return h; }

static bool takeInput(char* b, size_t n) {         // (from the script, in the loop)
  if (!inpNew || xSemaphoreTake(mtx, 0) != pdTRUE) return false;
  strlcpy(b, inp.c_str(), n); inpNew = false; xSemaphoreGive(mtx);
  return true;
}
static bool pausedByHunger = false;
struct Rd { File f; char b[256]; };
static const char* fileRead(lua_State*, void* u, size_t* n) { Rd* r = (Rd*)u; *n = r->f.read((uint8_t*)r->b, sizeof r->b); return *n ? r->b : nullptr; }
static bool runFile(const char* path) {
  Rd r; r.f = LittleFS.open(path, "r");
  if (!r.f || !r.f.size()) { ok = false; return false; }
  inpRev = 0; inpNew = false; inpAt = millis();    // a script that begins again wants the newest input again
  strlcpy(name, r.f.readStringUntil('\n').c_str(), sizeof name);
  ok = core::start(fileRead, &r, name);
  r.f.close();
  startAt = millis();
  Serial.printf("[player] %s: %s\n", name, ok ? "runs" : core::err);
  return ok;
}
static bool runSaved() { return runFile(GOOD); }   // the last good one
static void failed(uint32_t now) {
  failAt = now | 1;
  if (trial) { trial = false; strlcpy(verdict, core::err, sizeof verdict); tell = true; }
}
// the bar on the bottom row, drawn on a copy: the script's own picture stays as it is
static void progress(float (*m)[16][3], uint32_t now) {
  static float shown = 0.f;
  static int was = 0;
  int st = progSt; uint32_t ago = now - progAt;
  if ((int32_t)ago < 0) ago = 0;
  if (st == 0 || (st == 1 && ago > 900000) || (st == 2 && ago > 2600) || (st == 3 && ago > 6000)) { was = 0; return; }   // over (or forgotten)
  if (st == 4) {                                   // thinking: one purple dot breathing in the corner, bottom left as this panel is seen
    float k = 0.12f + 0.88f * powf(0.5f + 0.5f * sinf(now / 1000.f * 2.6f), 2.f);
    if (ago > 600000) { was = 0; return; }
    int x = Panel::zigzag ? 0 : 15;
    m[15][x][0] = 0.85f * k; m[15][x][1] = 0.1f * k; m[15][x][2] = 1.f * k;
    was = 0; return;
  }
  if (!was) shown = 0.f;
  was = st;
  float want = st == 2 ? 100.f : progPct;
  shown += (want - shown) * 0.06f;
  float t = now / 1000.f, lit = shown * 0.16f;
  if (st == 2 && ago > 1200) {                     // done: the whole panel, green, once, softly
    float k = sinf((ago - 1200) / 1400.f * 3.1416f) * 0.75f;
    for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) { m[y][x][0] *= 1 - k; m[y][x][1] += (0.9f - m[y][x][1]) * k; m[y][x][2] += (0.15f - m[y][x][2]) * k; }
    return;
  }
  for (int i = 0; i < 16; i++) {
    int x = Panel::zigzag ? i : 15 - i;            // (the panel with straight rows is seen mirrored)
    float k = lit - i; k = k < 0 ? 0 : k > 1 ? 1 : k;
    float glow = st == 1 && i == (int)lit ? 0.35f + 0.25f * sinf(t * 5.f) : 0.f;   // the next dot breathes: it is alive
    if (glow > k) k = glow;
    float blink = st == 3 ? 0.55f + 0.45f * sinf(t * 7.f) : 1.f;
    float r = st == 3 ? 1.f : st == 2 ? 0.1f : 1.f, g = st == 3 ? 0.03f : st == 2 ? 1.f : 0.72f, b = 0.05f;
    if (st == 3) k = 1.f;
    m[14][x][0] *= 0.25f; m[14][x][1] *= 0.25f; m[14][x][2] *= 0.25f;              // a dark line above it, so it stands out
    m[15][x][0] = r * k * blink; m[15][x][1] = g * k * blink; m[15][x][2] = b * k * blink;
  }
}
static bool faceOn(uint32_t now) { return faceKind && now - faceAt < FACE_MS[faceKind]; }
static void faceStep(uint32_t now) {
  if (noteNew) {
    noteNew = false;
    int k = noteKind;
    if (k == 2 || !noteWait) hushed = false;       // a new question: the tap on the last one no longer counts
    if (k == 2) waitFrom = now;
    if (k >= 1 && k <= 3) { faceKind = k; faceAt = now; }
    else if (noteWait && !waitFrom) { waitFrom = now; faceKind = 2; faceAt = now; }              // (the board just started)
    if (!noteWait) waitFrom = 0;
  }
  if (noteWait && !hushed && waitFrom && now - waitFrom < 3600000 && !faceOn(now) && now - faceAt > 60000) { faceKind = 2; faceAt = now; }
}
static void button(uint32_t now) {
  static bool was = false; static uint32_t at = 0;
  bool down = digitalRead(CB_BOOT) == LOW;
  if (down && !was) at = now;
  if (!down && was && now - at > 30 && now - at < 900) { if (faceOn(now)) { faceKind = 0; hushed = true; } else ErrorLink::home(); }   // a tap
  was = down;
}
static void screen() {
  if (faceOn(millis())) {                          // big words
    static const char* const A[4] = { "", "CLAUDE", "CLAUDE", "CLAUDE" }, *const B[4] = { "", "WORKS", "WAITS", "IS DONE" };
    oled.clearBuffer(); oled.setFont(u8g2_font_7x13B_tf);
    oled.drawStr((72 - oled.getStrWidth(A[faceKind])) / 2, 17, A[faceKind]); oled.drawStr((72 - oled.getStrWidth(B[faceKind])) / 2, 34, B[faceKind]);
    oled.sendBuffer(); return;
  }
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
  pinMode(CB_BOOT, INPUT_PULLUP);
  cbOled(oled); oled.begin(); oled.setBusClock(400000); oled.setDisplayRotation(Panel::oledFlip ? U8G2_R2 : U8G2_R0);
  configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org", "time.cloudflare.com");
  core::ms = [] { return (uint32_t)millis(); }; core::now = nowLocal; core::save = saveNum; core::load = loadNum;
  core::bright = [](int v) { Panel::bright = constrain(v, 5, 255); };
  core::wiring = [](int z) { Panel::wiring(z); };
  mtx = xSemaphoreCreateMutex(); core::input = takeInput;
  if (LittleFS.begin(true, "/littlefs", 3, "spiffs")) runSaved();   // for a start without internet
  xTaskCreate(fetchTask, "script", 10240, nullptr, 1, nullptr);
}
void loop() {
  static uint32_t last = 0, oledAt = 0, diagAt = 0;
  uint32_t now = millis();
  button(now);
  if (fresh) {
    xSemaphoreTake(mtx, portMAX_DELAY); strlcpy(name, inName.c_str(), sizeof name); fresh = false; failAt = 0; trial = true; runFile(NEW); xSemaphoreGive(mtx);
    now = millis();                                // (after startAt: else the first frame's time wraps round to weeks)
    diagAt = 0;
    if (!ok) failed(now);
  }
  if (trial && ok && (int32_t)(now - startAt) > 2000) {       // it runs: kept, and said
    trial = false;
    xSemaphoreTake(mtx, portMAX_DELAY); if (!fresh) { LittleFS.remove(GOOD); LittleFS.rename(NEW, GOOD); } xSemaphoreGive(mtx);
    strcpy(verdict, "OK"); tell = true;
  }
  if (failAt && (int32_t)(now - failAt) > 4000) {             // back to the good one; one that keeps failing: the ! stays, a try a minute
    static uint32_t backAt = 0;
    if (!backAt || now - backAt > 60000) { backAt = now; failAt = 0; if (!runSaved()) failAt = now | 1; }
  }
  if (hungry == 1) { core::stop(); pausedByHunger = true; hungry = 2; }
  if (pausedByHunger && !hungry) {                 // room was made and used: the script again, or the new one that came
    pausedByHunger = false;
    if (!fresh) { if (trial) runFile(NEW); else runSaved(); if (!ok) failed(now); }
  }
  if (now - last >= 33) {
    last = now;
    if (ok && !pausedByHunger && !(ok = core::frame((int32_t)(now - startAt) < 0 ? 0.f : (now - startAt) / 1000.f))) failed(now);
    if (!ok) {
      memset(core::img, 0, sizeof core::img);
      if (name[0]) for (int y : { 3, 4, 5, 6, 7, 8, 11, 12 }) for (int x : { 7, 8 }) core::img[y][x][0] = 1.f;   // a red !
      else core::img[8][4 + now / 300 % 3 * 4][2] = 1.f;                                                          // waiting
    }
    static float out[16][16][3];
    memcpy(out, core::img, sizeof out);
    faceStep(now);
    if (faceOn(now)) faceDraw(out, faceKind, now - faceAt);
    progress(out, now);
    Panel::show(out);
  }
  if (now - oledAt >= 300) { oledAt = now; screen(); }
  if (!diagAt || now - diagAt > 10000) { diagAt = now | 1; char d[190]; snprintf(d, sizeof d, "%s rev %lu %s, lua %u, free %u block %u", name, (unsigned long)rev, ok ? "OK" : core::err, (unsigned)core::memory(), (unsigned)ESP.getMinFreeHeap(), (unsigned)ESP.getMaxAllocHeap()); ErrorLink::diag(d); }
  delay(1);
}
