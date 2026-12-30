#include "petlink.h"
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "ble.h"
#include "inbox.h"

// ---------------------------------------------------------------- the notifications: inbox.h's side, but nothing kept
static volatile bool gotAlarm = false, gotNote = false;
static uint32_t freshUid[8]; static uint8_t freshAt = 0;
namespace inbox {
void clear() { memset(freshUid, 0, sizeof freshUid); }
void added(uint32_t uid, uint8_t, uint8_t flags) {
  if (flags & NF_PREEXISTING) return;
  for (uint32_t u : freshUid) if (u == uid) return;
  freshUid[freshAt++ & 7] = uid;
}
void removed(uint32_t uid) { for (uint32_t& u : freshUid) if (u == uid) u = 0; }
bool has(uint32_t uid) { for (uint32_t u : freshUid) if (u == uid) return true; return false; }   // only these are asked for
bool filled(uint32_t uid, const char* app, const char* title, const char* sub, const char* msg, const char*, const char*, const char*) {
  removed(uid);
  if (!strcmp(app, "com.apple.mobiletimer")) {     // the Clock app: an alarm, or a timer
    if (strcasestr(title, "timer") || strcasestr(sub, "timer") || strcasestr(msg, "timer")) gotNote = true; else gotAlarm = true;
  } else gotNote = true;
  return true;
}
void appName(const char*, const char*) {}
bool knowsApp(const char*) { return true; }        // no names wanted
}

// ---------------------------------------------------------------- the music: Apple Media Service, ble.cpp's hooks
static SemaphoreHandle_t mtx;
struct Take { Take() { xSemaphoreTake(mtx, portMAX_DELAY); } ~Take() { xSemaphoreGive(mtx); } };
static char sTitle[100] = "", sArtist[64] = "";
static uint8_t state = 0; static float rate = 0.f, elapsed = 0.f, tempo = 0.f;
static uint32_t at = 0, changedAt = 0, rev = 0;
static volatile int8_t cmd = -1;
static NimBLEClient* cli = nullptr;
static NimBLERemoteCharacteristic* rcChr = nullptr;
static NimBLEUUID AMS_SVC("89D3502B-0F36-433A-8EF4-C502AD55F8DC"), AMS_RC("9B3C81D8-57B1-4A8A-B8DF-0E56F7CA51C2"),
                  AMS_EU("2F7CABCE-808D-411F-9A0C-BB92BA96C102");

static void onUpdate(NimBLERemoteCharacteristic*, uint8_t* d, size_t n, bool) {
  if (n < 3) return;
  char v[132]; size_t k = n - 3; if (k > sizeof v - 1) k = sizeof v - 1;
  memcpy(v, d + 3, k); v[k] = 0;
  Take l;
  if (d[0] == 2 && (d[1] == 0 || d[1] == 2)) {
    char* to = d[1] == 2 ? sTitle : sArtist; size_t cap = d[1] == 2 ? sizeof sTitle : sizeof sArtist;
    if (strncmp(to, v, cap - 1)) { strlcpy(to, v, cap); rev++; changedAt = millis(); tempo = 0.f; }
  } else if (d[0] == 0 && d[1] == 1) {             // "state,rate,elapsed"
    char* e = v; state = (uint8_t)strtol(v, &e, 10);
    rate = elapsed = 0.f;
    if (*e == ',') { rate = strtof(e + 1, &e); if (*e == ',') elapsed = strtof(e + 1, nullptr); }
    at = millis();
  }
}
void musOnConnect(NimBLEClient* c) { cli = c; rcChr = nullptr; }
void musOnDisconnect() { cli = nullptr; rcChr = nullptr; Take l; state = 0; }
bool musSubscribe() {
  NimBLEClient* c = cli;
  NimBLERemoteService* s = c ? c->getService(AMS_SVC) : nullptr;
  if (!s) return false;
  NimBLERemoteCharacteristic *eu = s->getCharacteristic(AMS_EU), *rc = s->getCharacteristic(AMS_RC);
  if (!eu || !eu->subscribe(true, onUpdate, true)) return false;
  if (rc) rc->subscribe(true, [](NimBLERemoteCharacteristic*, uint8_t*, size_t, bool) {}, true);
  const uint8_t trk[3] = { 2, 0, 2 }, ply[2] = { 0, 1 };
  if (!eu->writeValue(trk, 3, true) || !eu->writeValue(ply, 2, true)) return false;
  rcChr = rc;
  return true;
}
void musBleWork() {
  int8_t c = cmd; cmd = -1;
  if (c >= 0 && rcChr && cli) { uint8_t b = (uint8_t)c; rcChr->writeValue(&b, 1, true); }
}

// ---------------------------------------------------------------- the tempo
static String enc(const char* s) {
  String o; char b[4];
  for (; *s; s++) { uint8_t c = *s; if (isalnum(c) || c == '-' || c == '_' || c == '.') o += (char)c; else { snprintf(b, sizeof b, "%%%02X", c); o += b; } }
  return o;
}
static bool get(const String& where, JsonDocument& d, JsonDocument& filter) {
  WiFiClient c; HTTPClient h;
  h.setConnectTimeout(4000); h.setTimeout(5000); h.useHTTP10(true);
  if (!h.begin(c, "http://api.deezer.com/" + where)) return false;
  int code = h.GET();
  bool ok = code == 200 && !deserializeJson(d, h.getStream(), DeserializationOption::Filter(filter));
  h.end();
  return ok;
}
static void clean(char* s) {                       // "Song (feat. X) - Live": only "Song"
  for (const char* cut : { " (", " [", " - ", " feat", ", ", " & " }) if (char* p = strstr(s, cut)) if (p != s) *p = 0;
}
static void tempoTask(void*) {
  uint32_t done = 0;
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(400));
    char t[100], a[64]; uint32_t r;
    { Take l; r = rev; if (r == done || !sTitle[0] || millis() - changedAt < 1500) continue; strcpy(t, sTitle); strcpy(a, sArtist); }
    if (WiFi.status() != WL_CONNECTED || ESP.getMaxAllocHeap() < 16000) continue;
    done = r;
    clean(t); clean(a);
    JsonDocument f, d; f["data"][0]["id"] = true;
    if (!get("search?limit=1&q=" + enc((String("artist:\"") + a + "\" track:\"" + t + "\"").c_str()), d, f)) continue;
    uint32_t id = d["data"][0]["id"] | 0u;
    if (!id) continue;
    JsonDocument f2, d2; f2["bpm"] = true;
    if (!get("track/" + String(id), d2, f2)) continue;
    float b = d2["bpm"] | 0.f;
    if (b > 180.f) b *= 0.5f;                      // it dances at a pace it can keep up
    if (b > 40.f) { Take l; if (rev == r) tempo = b; }
    Serial.printf("[pet] tempo %.0f\n", b);
  }
}

namespace petlink {
void begin() { mtx = xSemaphoreCreateMutex(); xTaskCreate(tempoTask, "tempo", 5120, nullptr, 1, nullptr); }
bool playing() { return state == 1; }
float bpm() { return tempo > 0.f ? tempo : 120.f; }
float beat(uint32_t now) { Take l; return (elapsed + (state == 1 ? (now - at) / 1000.f * (rate > 0.f ? rate : 1.f) : 0.f)) * bpm() / 60.f; }
void title(char* out, int cap) { Take l; strlcpy(out, sTitle, cap); }
void command(int c) { cmd = (int8_t)c; }
bool takeAlarm() { bool g = gotAlarm; gotAlarm = false; return g; }
bool takeNote() { bool g = gotNote; gotNote = false; return g; }
}
