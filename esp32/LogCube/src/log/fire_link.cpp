// fire_link.cpp: LOG-CUBE talks to the LED matrix's fireplace (esp32 HomeFront sketch, its fire.h) on the same WiFi:
//   GET http://<matrix>/fw?w=K     a piece of wood (K = 0..7) falls into the fire (lights it if it was out)
//   GET http://<matrix>/fx?poke=1  POKE: sparks
//   GET http://<matrix>/fx?blow=1  blowing on it (each one: 0.45 s of higher flames)
//   GET http://<matrix>/fs         how it is: {app, fuel, heat, left, on, dying, wood, ...}
// The matrix is found by its name (matrix3d.local, mDNS) or an IP typed in SETTINGS. Once it answered, its address is
// kept: when mDNS can't find it for a while (that happens, e.g. on a phone's hotspot or after the matrix restarts),
// the cube keeps sending there and looks again every 10 s. A request that fails is tried once more. Requests go
// through a queue to a task of their own, so the screen and the senses never wait for the network.
#include "log.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

FireNow fn;
static bool watching = false;
static uint32_t lookAt = 0, pollAt = 0;
void fireWatch(bool on) { watching = on; }
__attribute__((unused)) static uint32_t pollEvery() { return watching ? 2000 : 10000; }   // the screen off (crackling all the time): now and then

#ifdef LOG_SIM
// the simulator: no network; the matrix is "found" and answers at once (sim: "fire lit|out")
#include <string>
#include <vector>
std::vector<std::string> simSent;
bool simFireLit = true;
void fireBegin() { fn.link = FL_OK; strcpy(fn.ip, "10.184.116.119"); }
void fireRelookup() { fn.link = FL_OK; }
void fireSend(const char* path) {
  simSent.push_back(path); fn.sent++;
  if (!strncmp(path, "/fw", 3)) { simFireLit = true; fn.wood++; fn.fuel += 30; }
}
void fireSimTick() {
  fn.lit = simFireLit; fn.fuel = simFireLit ? (fn.fuel ? fn.fuel : 96) : 0; fn.heat = simFireLit ? 180 + fn.fuel * 4 : 0;
  fn.left = simFireLit ? 23 : -1; fn.on = 754; fn.at = msNow() | 1;
}
#else
#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

static QueueHandle_t q = nullptr;
struct Req { char path[40]; };
static IPAddress ip;
static volatile bool relook = true, known = false;          // known: fn.ip answered before (or was typed in)
void fireRelookup() { relook = true; known = false; fn.link = FL_LOOKING; }

static bool lookup() {
  const char* h = lc.host;
  IPAddress a;
  if (a.fromString(h)) { ip = a; }
  else {
    char name[40];
    snprintf(name, sizeof(name), "%s", h);
    char* dot = strstr(name, ".local");
    if (dot) *dot = 0;
    a = MDNS.queryHost(name, 2500);
    if (a == IPAddress((uint32_t)0)) {                       // not by mDNS: maybe a normal name
      if (!WiFi.hostByName(h, a) || a == IPAddress((uint32_t)0)) {
        snprintf(fn.err, sizeof(fn.err), "can't find %s", h);
        fn.link = FL_FAIL;
        return false;
      }
    }
    ip = a;
  }
  snprintf(fn.ip, sizeof(fn.ip), "%s", ip.toString().c_str());
  fn.link = FL_OK;
  fn.err[0] = 0;
  return true;
}
// one GET; the answer (for /fs) into body
static int get(const char* path, String* body) {
  WiFiClient c;
  HTTPClient h;
  h.setConnectTimeout(1500);
  h.setTimeout(2000);
  char url[64];
  snprintf(url, sizeof(url), "http://%s%s", fn.ip, path);
  if (!h.begin(c, url)) return -1;
  int code = h.GET();
  if (code == 200 && body) *body = h.getString();
  h.end();
  return code;
}
static void readState(const String& b) {
  JsonDocument d;
  if (deserializeJson(d, b)) return;
  fn.lit = (d["app"] | 0) == 5;
  fn.fuel = d["fuel"] | 0;
  fn.heat = d["heat"] | 0;
  fn.left = d["left"] | -1;
  fn.on = d["on"] | 0;
  fn.dying = d["dying"] | false;
  fn.wood = d["wood"] | 0;
  fn.at = millis() | 1;
}
static void answered(bool ok, int code) {
  if (ok) { fn.link = FL_OK; fn.err[0] = 0; known = true; return; }
  snprintf(fn.err, sizeof(fn.err), "the matrix didn't answer (%d)", code);
  fn.link = FL_FAIL;                                         // the loop looks for it again within 10 s (a new address?)
}
static void task(void*) {
  for (;;) {
    Req r;
    bool have = xQueueReceive(q, &r, pdMS_TO_TICKS(100)) == pdTRUE;
    uint32_t now = millis();
    if (WiFi.status() != WL_CONNECTED) { if (fn.link == FL_OK) fn.link = FL_LOOKING; continue; }
    // find it: at the start, when asked, and every 10 s while it doesn't answer. Not found (mDNS can miss it):
    // the address that answered before is kept
    if (relook || (fn.link != FL_OK && (now - lookAt > 10000 || (have && !known)))) {
      relook = false; lookAt = now;
      IPAddress before = ip;
      if (!known) fn.link = FL_LOOKING;
      if (lookup()) known = true;
      else if (known) { ip = before; snprintf(fn.ip, sizeof(fn.ip), "%s", ip.toString().c_str()); }
    }
    if (!known && fn.link != FL_OK) continue;
    if (have) {
      int code = get(r.path, nullptr);
      if (code != 200 && code != 204) { vTaskDelay(pdMS_TO_TICKS(200)); code = get(r.path, nullptr); }   // once more
      fn.sent++;
      bool ok = code == 200 || code == 204;
      if (!ok) fn.failed++;
      answered(ok, code);
      if (ok) pollAt = 0;                                    // ask how it is now (the next round)
    } else if ((watching || lc.fireSnd == 3) && now - pollAt > pollEvery()) {
      pollAt = now;
      String b;
      int code = get("/fs", &b);
      if (code == 200) readState(b);
      answered(code == 200, code);
    }
  }
}
void fireBegin() {
  q = xQueueCreate(12, sizeof(Req));
  fn.link = FL_LOOKING;
  xTaskCreatePinnedToCore(task, "fire", 6144, nullptr, 1, nullptr, 0);
}
void fireSend(const char* path) {
  if (!q) return;
  // a breath is only worth sending now: when the matrix is slow and requests wait, skip it (the next one comes in 0.25 s)
  if (!strncmp(path, "/fx?blow", 8) && uxQueueMessagesWaiting(q) >= 2) return;
  Req r;
  snprintf(r.path, sizeof(r.path), "%s", path);
  xQueueSend(q, &r, 0);
}
#endif
