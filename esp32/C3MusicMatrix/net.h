// net.h: WiFi for the MUSIC MATRIX, on its own (no ERROR-LINK, no error.blue needed).
//  - the network saved on its WIFI page; the first time it also takes the one ERROR-LINK saved on this board
//  - no network (or it doesn't come within 45 s): a setup hotspot MUSIC-MATRIX-XXXX. Join it on the phone and the
//    WIFI page opens by itself (otherwise open 192.168.4.1): tap your network, type the password, SAVE
//  - hold BOOT 3 s: the setup hotspot again (a new network)
//  - on the network: http://music.local/ (or the IP on the OLED)
// WiFi only serves the pages and the tempo look-up: the song itself comes from the iPhone over Bluetooth.
#pragma once
#include <WiFi.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>

namespace Net {
char ssid[33] = "", pass[65] = "", apName[24] = "", ipStr[16] = "";
char diagLine[200] = "";
bool setupMode = false, mdnsOn = false;
uint32_t tryAt = 0, connectedAt = 0, setupAt = 0;
DNSServer dns;

void load() {
  Preferences p;
  if (p.begin("mmatrix", true)) { p.getString("ssid", ssid, sizeof(ssid)); p.getString("pass", pass, sizeof(pass)); p.end(); }
  if (!ssid[0] && p.begin("elink", true)) {       // ERROR-LINK's network on this board
    p.getString("ssid", ssid, sizeof(ssid)); p.getString("pass", pass, sizeof(pass)); p.end();
  }
}

void save(const char *s, const char *pw) {
  strlcpy(ssid, s, sizeof(ssid));
  strlcpy(pass, pw, sizeof(pass));
  Preferences p;
  p.begin("mmatrix", false); p.putString("ssid", ssid); p.putString("pass", pass); p.end();
}

void tryNow() {
  if (!ssid[0]) return;
  WiFi.disconnect(false, false);
  WiFi.begin(ssid, pass);
  tryAt = millis();
}

void startSetup() {
  if (setupMode) return;
  setupMode = true;
  setupAt = millis();
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(apName);                            // open: it's only there while you set it up
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  delay(100);
  dns.start(53, "*", WiFi.softAPIP());
  Serial.printf("[net] setup hotspot %s, page at 192.168.4.1\n", apName);
}

void stopSetup() {
  if (!setupMode) return;
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  setupMode = false;
  Serial.println("[net] setup hotspot off");
}

void begin() {
  uint64_t e = ESP.getEfuseMac();
  snprintf(apName, sizeof(apName), "MUSIC-MATRIX-%02X%02X", (unsigned)((e >> 32) & 0xFF), (unsigned)((e >> 40) & 0xFF));
  load();
  WiFi.persistent(false);
  WiFi.setHostname("music-matrix");
  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);             // the small C3 boards dip (and restart) on full-power bursts
  WiFi.setAutoReconnect(true);
  if (ssid[0]) tryNow(); else startSetup();
}

bool online() { return WiFi.status() == WL_CONNECTED; }
const char *ip() {
  IPAddress a = WiFi.localIP();
  snprintf(ipStr, sizeof(ipStr), "%u.%u.%u.%u", a[0], a[1], a[2], a[3]);
  return ipStr;
}
// a request that came in over the setup hotspot (not over the home network)
bool fromHotspot(WiFiClient c) { return setupMode && c.localIP() == WiFi.softAPIP(); }
void diag(const char *d) { strlcpy(diagLine, d, sizeof(diagLine)); }

void loop(uint32_t now) {
  if (setupMode) dns.processNextRequest();
  bool on = online();
  if (on) {
    if (!connectedAt) { connectedAt = now; Serial.printf("[net] on %s as %s\n", ssid, ip()); }
    if (!mdnsOn && MDNS.begin("music")) { MDNS.addService("http", "tcp", 80); mdnsOn = true; }
  } else connectedAt = 0;
  if (!ssid[0]) return;
  bool phoneOnHotspot = setupMode && WiFi.softAPgetStationNum() > 0;
  // not on the network: try again every 30 s (not while a phone uses the hotspot: it would hop channels)
  if (!on && !phoneOnHotspot && now - tryAt > 30000) tryNow();
  // the saved network doesn't come: the hotspot too, so it can be changed
  if (!on && !setupMode && now - tryAt > 25000 && now > 45000) startSetup();
  // set up: the hotspot goes a minute after it's on the network (time to read the new address on the phone)
  if (setupMode && on && now - connectedAt > 60000 && now - setupAt > 60000 && !phoneOnHotspot) stopSetup();
}

// what the OLED's bottom line says
const char *status() {
  if (setupMode && !online()) return apName;
  if (!ssid[0]) return "NO WIFI";
  return online() ? ip() : "WIFI ...";
}
}  // namespace Net
