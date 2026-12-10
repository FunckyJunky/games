#include "wifi.h"
#include <ESPmDNS.h>
#include <WiFi.h>

namespace wifi {

struct Cred { String ssid, pass, from; };
static Cred creds[4];
static int nCred = 0, credAt = 0, joinTries = 0;
static uint32_t joinAt = 0;
static volatile int reason = 0;
static bool wasOnline = false, mdnsUp = false;
static Preferences* P = nullptr;

static const char* reasonText(int r) {
  switch (r) {
    case 0: return "";
    case 2: case 15: case 202: case 204: return "WRONG PASSWORD?";
    case 201: return "NOT FOUND";
    case 210: case 211: return "SECURITY TYPE?";
    case 203: case 205: case 3: case 6: case 7: return "ROUTER SAID NO";
    case 4: case 200: return "SIGNAL LOST";
    default: return "RETRYING";
  }
}

static void onEvent(WiFiEvent_t e, WiFiEventInfo_t info) {
  if (e == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) reason = info.wifi_sta_disconnected.reason;
  else if (e == ARDUINO_EVENT_WIFI_STA_GOT_IP) reason = 0;
}

static void add(const String& s, const String& p, const char* from) {
  if (!s.length() || nCred >= 4) return;
  for (int i = 0; i < nCred; i++)
    if (creds[i].ssid == s && creds[i].pass == p) return;
  creds[nCred++] = {s, p, from};
}

static void load() {
  nCred = 0;
  credAt = 0;
  add(P->getString("ssid", ""), P->getString("pass", ""), "MUSIC");
  const char* others[] = {"radio", "voyage", "clock"};
  const char* names[] = {"RADIO", "VOYAGE", "CLOCK"};
  for (int k = 0; k < 3; k++) {
    Preferences p;
    if (!p.begin(others[k], true)) continue;
    String s = p.getString("ssid", ""), w = p.getString("pass", "");
    p.end();
    add(s, w, names[k]);
  }
}

static void join() {
  if (!nCred) {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    return;
  }
  const Cred& c = creds[credAt];
  // as VOYAGE.EXE and RADIO.EXE join this board: STA, no sleep, begin
  WiFi.disconnect(true);
  delay(100);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  reason = 0;
  joinTries++;
  joinAt = millis();
  WiFi.begin(c.ssid.c_str(), c.pass.c_str());
  Serial.printf("WLAN: joining %s (as %s.EXE has it, try %d)\n", c.ssid.c_str(), c.from.c_str(), joinTries);
}

void begin(Preferences& prefs) {
  P = &prefs;
  WiFi.onEvent(onEvent);
  load();
  if (nCred) join();
}

void loop() {
  bool on = WiFi.status() == WL_CONNECTED;
  if (on && !wasOnline) {
    Serial.printf("WLAN: connected to %s, http://%s/ (http://rlcd-music.local/), %d dBm\n", WiFi.SSID().c_str(),
                  WiFi.localIP().toString().c_str(), (int)WiFi.RSSI());
    joinTries = 0;
    if (!mdnsUp && MDNS.begin("rlcd-music")) { MDNS.addService("http", "tcp", 80); mdnsUp = true; }
  }
  if (!on && wasOnline) joinAt = millis();  // dropped: its own reconnect gets 20 s first
  wasOnline = on;
  if (!on && nCred && millis() - joinAt > 20000) {
    if (reason) Serial.printf("WLAN: %s didn't join: %s (reason %d)\n", creds[credAt].ssid.c_str(), reasonText(reason), (int)reason);
    credAt = (credAt + 1) % nCred;
    join();
  }
}

bool online() { return WiFi.status() == WL_CONNECTED; }
bool configured() { return nCred > 0; }
String ip() { return online() ? WiFi.localIP().toString() : String(); }
String ssid() { return nCred ? creds[credAt].ssid : String(); }
const char* why() { return reasonText(reason); }
int tries() { return joinTries; }

void set(const String& name, const String& pass) {
  P->putString("ssid", name);
  P->putString("pass", pass);
  load();  // (this one first)
  joinTries = 0;
  join();
}

void forget() {
  P->putString("ssid", "");
  P->putString("pass", "");
  load();
  joinTries = 0;
  join();
}

void scan() {
  if (WiFi.getMode() == WIFI_OFF) WiFi.mode(WIFI_STA);
  int n = WiFi.scanNetworks(false, false);
  if (n < 0) {
    WiFi.disconnect(false);
    delay(100);
    n = WiFi.scanNetworks(false, false);
    if (nCred) join();
  }
  if (n < 0) { Serial.println("END SCAN 0 FAILED"); return; }
  int order[64], m = 0;
  for (int i = 0; i < n && m < 64; i++) {
    String name = WiFi.SSID(i);
    if (!name.length()) continue;
    bool dup = false;
    for (int k = 0; k < m; k++)
      if (WiFi.SSID(order[k]) == name) { if (WiFi.RSSI(i) > WiFi.RSSI(order[k])) order[k] = i; dup = true; break; }
    if (!dup) order[m++] = i;
  }
  for (int a = 0; a < m; a++)
    for (int b = a + 1; b < m; b++)
      if (WiFi.RSSI(order[b]) > WiFi.RSSI(order[a])) { int t = order[a]; order[a] = order[b]; order[b] = t; }
  for (int k = 0; k < m; k++) {
    int i = order[k];
    Serial.printf("NET %d|%d|%d|%s\n", (int)WiFi.RSSI(i), (int)WiFi.channel(i), WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? 1 : 0,
                  WiFi.SSID(i).c_str());
  }
  WiFi.scanDelete();
  Serial.printf("END SCAN %d\n", m);
}

void info() {
  Serial.printf("WLAN: %s (as %s.EXE has it), %s, try %d%s%s (%d)\n", nCred ? creds[credAt].ssid.c_str() : "-",
                nCred ? creds[credAt].from.c_str() : "-", online() ? "connected" : "not connected", joinTries, reason ? ", last: " : "",
                reasonText(reason), (int)reason);
  for (int i = 0; i < nCred; i++) Serial.printf("SAVED %d %s|%s|%d\n", i + 1, creds[i].from.c_str(), creds[i].ssid.c_str(), (int)creds[i].pass.length());
  if (online()) Serial.printf("PLAYER http://%s/\n", WiFi.localIP().toString().c_str());
}

}  // namespace wifi
