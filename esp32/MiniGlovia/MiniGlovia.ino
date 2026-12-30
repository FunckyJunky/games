// GLOVIA.EXE: Glovia in her hut on the Waveshare ESP32-C6-Touch-LCD-1.47 (error.blue/mini). See README.md.
// First: bash tools/mini/glovia/bake.sh (makes hut_data.h, 1.3 MB of room, not in the repository).
#define GLOVIA_VERSION "1.0"
#define MINI_NET 1
#include <ArduinoJson.h>
#include <time.h>
#include <MiniBoard.h>
#undef W
#include "hut.h"

static char code[25] = "";                       // his private Glovia code, only when he linked it on the flasher page
static char dayLog[3600] = ""; static char dayOf[11] = ""; static volatile bool logNew = false; static SemaphoreHandle_t logLock;
static volatile int netWx = WX_NONE, netT = 0; static volatile bool netW = false;

static void palette() {
  for (int i = 0; i < 8; i++) miniPal[i] = RGB(HUT_UI[i][0], HUT_UI[i][1], HUT_UI[i][2]);
  for (int i = 0; i < 248; i++) { const uint8_t* p = HUT_PAL[light_] + i * 3; miniPal[i + 8] = RGB(p[0], p[1], p[2]); }
}
static bool today(char* d, char* h) { time_t t = time(nullptr); if (t < 1700000000) return false; tm m; localtime_r(&t, &m); strftime(d, 11, "%Y-%m-%d", &m); strftime(h, 6, "%H:%M", &m); return true; }
// An answer for her journal. The site wants everything of a day in one file, so the whole day is kept and sent again.
static void keep(const char* q, const char* a) {
  char d[11], h[6]; if (!code[0] || !today(d, h)) return;
  xSemaphoreTake(logLock, portMAX_DELAY);
  if (strcmp(d, dayOf)) { strcpy(dayOf, d); dayLog[0] = 0; miniPrefs.putString("gday", d); }
  size_t n = strlen(dayLog); if (n < sizeof dayLog - 220) { snprintf(dayLog + n, sizeof dayLog - n, "%s %s\t%s\t%s\n", d, h, q, a); miniPrefs.putString("glog", dayLog); logNew = true; }
  xSemaphoreGive(logLock);
}
static bool netJob(WiFiClientSecure& tls) {
  static uint32_t weather = 0, sent = 0;
  if (!weather || millis() - weather > 1200000) {                    // the weather at the hut, by the sea near Den Helder
    HTTPClient h; h.setTimeout(8000); if (!h.begin(tls, "https://error.blue/api/news/weather?lat=52.96&lon=4.76")) return false;
    int c = h.GET(); String b = c == 200 ? h.getString() : String(); h.end(); if (c != 200) return false;
    JsonDocument want, d; want["now"] = true; if (deserializeJson(d, b, DeserializationOption::Filter(want))) return false;
    int w = d["now"]["c"] | 3, wind = d["now"]["w"] | 0; netT = (int)lroundf(d["now"]["t"] | 0.f);
    netWx = (w >= 71 && w <= 77) || w == 85 || w == 86 ? WX_SNOW : w >= 51 ? WX_RAIN : wind >= 38 ? WX_WIND : w <= 2 ? WX_SUN : WX_GREY; netW = true; weather = millis() | 1;
  }
  if (code[0] && logNew && (!sent || millis() - sent > 30000)) {
    sent = millis() | 1; JsonDocument d; time_t t = time(nullptr); tm m; localtime_r(&t, &m); char z[8]; strftime(z, sizeof z, "%z", &m); int o = atoi(z);
    d["ahead"] = (o / 100 * 60 + o % 100) * 60000L; JsonObject f = d["files"].add<JsonObject>(); f["app"] = "gloviamini"; f["name"] = "glovia.tsv"; f["at"] = (double)t * 1000;
    xSemaphoreTake(logLock, portMAX_DELAY); f["x"] = dayLog; String b; serializeJson(d, b); logNew = false; xSemaphoreGive(logLock);
    HTTPClient h; h.setTimeout(12000); if (!h.begin(tls, "https://error.blue/api/glo/funkey")) { logNew = true; return false; }
    h.addHeader("content-type", "application/json"); h.addHeader("x-glo-code", code); int c = h.POST(b); h.end();
    Serial.printf("JOURNAL %d\n", c); if (c <= 0 || c >= 500) logNew = true;
  }
  return true;
}
static bool line(const char* s) {
  if (!strncmp(s, "GLO ", 4)) {
    const char* k = s + 4; bool ok = strlen(k) == 24; for (const char* p = k; *p; p++) if (!isalnum(*p)) ok = false;
    if (!strcmp(k, "OFF")) { code[0] = 0; miniPrefs.remove("glo"); Serial.println("OK GLO OFF"); } else if (ok) { strcpy(code, k); miniPrefs.putString("glo", code); Serial.println("OK GLO"); } else Serial.println("ERR that is not a code");
  }
  else if (!strcmp(s, "STATE")) Serial.printf("STATE %s|%s|%d\n", code[0] ? "LINKED" : "ALONE", nowm < 0 ? "NO CLOCK" : "CLOCK", miniLight);
  else return false;
  miniWake(); return true;
}
static void clockTick() {
  time_t t = time(nullptr); if (t < 1700000000) return;
  tm m; localtime_r(&t, &m); bool first = nowm < 0; nowm = m.tm_hour * 60 + m.tm_min + m.tm_sec / 60.f; day_ = m.tm_mday; mon_ = m.tm_mon + 1; wday_ = m.tm_wday;
  if (first && !night()) hello(-1);
}

void setup() {
  palette(); logLock = xSemaphoreCreateMutex(); miniNetJob = netJob;
  miniDarkAfter = 0xFFFFFFFF; miniIdlePct = 60;                    // she is always there
  configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org", "time.google.com");
  miniBegin("glovia", GLOVIA_VERSION);
  strlcpy(code, miniPrefs.getString("glo", "").c_str(), sizeof code); strlcpy(dayOf, miniPrefs.getString("gday", "").c_str(), sizeof dayOf); strlcpy(dayLog, miniPrefs.getString("glog", "").c_str(), sizeof dayLog);
  miniPrefs.getBytes("gasked", qlast, sizeof qlast); qkeep = true; hutAnswer = keep; seed_ = esp_random();
  pinMode(PIN_BOOT, INPUT_PULLUP); hello(-1);
}
void loop() {
  static uint32_t last = millis(), shown = 0, away = 0; static int pal = 1, wasq = -1; static bool boot = false;
  uint32_t t = millis(); int xs[2] = {0}, ys[2] = {0}, n = touchRead(xs, ys);
  if (n) { if (t - away > 1200000 && away && q_ < 0 && !night()) hello((t - away) / 60000.f); away = t; }
  if (!miniAwake(n)) n = 0;
  miniIdlePct = night() ? 8 : 60;
  bool b = digitalRead(PIN_BOOT) == LOW; if (b && !boot) { miniWake(); miniTurn(); } boot = b;      // BOOT: the picture the other way up
  miniSerial(line);
  if (t - shown >= 70) {
    float dt = (t - last) / 1000.f; last = shown = t;
    clockTick(); wknown = netW; wx = netWx; wtemp = netT;
    hutTouch(n, xs[0], ys[0], dt); hutStep(dt);
    if (q_ != wasq) { wasq = q_; if (q_ >= 0) miniPrefs.putBytes("gasked", qlast, sizeof qlast); }
    if (pal != light_) { pal = light_; palette(); pushAll = true; }
#ifdef MINI_WIFI
    if (wPct >= 0) { char s[8]; cv.clear(BG); cv.mid(86, 110, "INSTALLEREN", HI); snprintf(s, sizeof s, "%d%%", (int)wPct); cv.mid(86, 136, s, INK, 2); cv.frame(16, 188, 140, 18, LINE); cv.rect(19, 191, 134 * wPct / 100, 12, INK); miniWake(); lcdPush(); return; }
#endif
    hutDraw(cv, !wSsid[0] ? "" : wOnline ? "" : "zoekt wifi..."); lcdPush();
  }
  delay(n ? 1 : 4);
}
