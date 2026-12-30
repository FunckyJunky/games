// Programs over WiFi for the mini board, only in the builds with MINI_WIFI. The board has a long random key of its own;
// the flasher page reads it once over the USB cable. Whoever has the key can send a program: the page posts it to
// /api/mini/send, the board asks /api/mini/next every 10 s (not while you touch it) and installs what it is told, only
// ever from error.blue/mini/programs/, over checked HTTPS, with the MD5 of the file. A new program has to run and reach
// error.blue (or run 90 s); if it restarts before that, the old one comes back.
#pragma once
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Update.h>
#include <esp_ota_ops.h>
#include "MiniCerts.h"
extern "C" bool verifyRollbackLater() { return true; }
static const char *miniApp_(), *miniVer_();
static char wKey[33] = "", wSsid[33] = "", wErr[40] = "";
static volatile int wPct = -1;          // installing: 0..100
static volatile bool wOnline = false, wJoin = false, wScan = false, wBadPass = false;
static bool wKept = false;

static void wKeep() { if (!wKept) { wKept = true; esp_ota_mark_app_valid_cancel_rollback(); } }
static bool wJson(const String& s, const char* k, char* out, int n) {   // "k":"text" or "k":number, from our own server
  String q = String("\"") + k + "\":"; int i = s.indexOf(q); if (i < 0) return false; i += q.length();
  bool t = s[i] == '"'; if (t) i++;
  int o = 0; while (i < (int)s.length() && o < n - 1 && (t ? s[i] != '"' : isdigit(s[i]))) out[o++] = s[i++];
  out[o] = 0; return o > 0;
}
static bool wInstall(const char* path, uint32_t size, const char* md5) {
  if (strncmp(path, "/mini/programs/", 15) || strstr(path, "..") || strlen(md5) != 32) { strcpy(wErr, "bad address"); return false; }
  WiFiClientSecure tls; tls.setCACert(LINK_ROOT_CAS);
  HTTPClient h; h.setTimeout(15000);
  if (!h.begin(tls, String("https://error.blue") + path + "?v=" + md5)) { strcpy(wErr, "no connection"); return false; }
  int code = h.GET();
  if (code != 200 || h.getSize() != (int)size) { snprintf(wErr, sizeof wErr, "download %d", code); h.end(); return false; }
  if (!Update.begin(size, U_FLASH)) { snprintf(wErr, sizeof wErr, "%s", Update.errorString()); h.end(); return false; }
  Update.setMD5(md5);
  static uint8_t buf[2048]; NetworkClient* s = h.getStreamPtr(); uint32_t got = 0, last = millis(); wPct = 0;
  while (got < size) {
    int n = s->available();
    if (n > 0) {
      n = s->read(buf, min<int>(min<int>(n, sizeof buf), size - got));
      if (n > 0) { if (Update.write(buf, n) != (size_t)n) { snprintf(wErr, sizeof wErr, "%s", Update.errorString()); Update.abort(); h.end(); return false; } got += n; last = millis(); wPct = (uint64_t)got * 100 / size; }
    } else if (!s->connected() || millis() - last > 15000) { strcpy(wErr, "cut off"); Update.abort(); h.end(); return false; }
    delay(2);
  }
  h.end();
  if (!Update.end()) { snprintf(wErr, sizeof wErr, "%s", Update.errorString()); return false; }
  return true;
}
static void wTask(void*) {
  WiFiClientSecure* tls = nullptr; HTTPClient h; uint32_t next = 0, tried = 0; int fails = 0;
  for (;;) {
    delay(100);
    if (!wKept && millis() > 90000) wKeep();
    if (wScan) {
      int n = WiFi.scanNetworks();
      for (int i = 0; i < n; i++) if (WiFi.SSID(i).length()) Serial.printf("NET %d|%d|%d|%s\n", (int)WiFi.RSSI(i), (int)WiFi.channel(i), WiFi.encryptionType(i) == WIFI_AUTH_OPEN, WiFi.SSID(i).c_str());
      WiFi.scanDelete(); wScan = false; Serial.println("END SCAN");
    }
    if (!wSsid[0]) { if (wOnline) wOnline = false; continue; }
    if (wJoin || (WiFi.status() != WL_CONNECTED && millis() - tried > 20000)) {
      wJoin = false; tried = millis(); wOnline = false;
      WiFi.disconnect(); WiFi.begin(wSsid, miniPrefs.getString("pass", "").c_str());
      Serial.printf("LINK JOINING|%s\n", wSsid);
    }
    if (WiFi.status() != WL_CONNECTED) { wOnline = false; continue; }
    if ((int32_t)(millis() - next) < 0 || millis() - miniLast < 3000) continue;
    next = millis() + 10000;
    if (!tls) { tls = new WiFiClientSecure; tls->setCACert(LINK_ROOT_CAS); h.setReuse(true); h.setTimeout(8000); }
    uint32_t done = miniPrefs.getUInt("done", 0);
    String u = String("https://error.blue/api/mini/next?app=") + miniApp_() + "&v=" + miniVer_() + "&id=" + miniId + "&rssi=" + WiFi.RSSI() + "&done=" + done;
    if (wErr[0]) { u += "&err="; for (char* p = wErr; *p; p++) u += isalnum(*p) ? *p : '+'; }
    if (!h.begin(*tls, u)) continue;
    h.addHeader("x-mini-key", wKey);
    int code = h.GET(); String b = code == 200 ? h.getString() : String(); h.end();
    if (code != 200) { if (++fails > 2) { wOnline = false; delete tls; tls = nullptr; } Serial.printf("LINK NO SITE|%d\n", code); continue; }
    fails = 0; if (!wOnline) Serial.println("LINK ONLINE|"); wOnline = true; wKeep();
    char num[12], path[80], size[12], md5[40];
    if (!wJson(b, "n", num, 12) || strtoul(num, 0, 10) <= done || !wJson(b, "path", path, 80) || !wJson(b, "size", size, 12) || !wJson(b, "md5", md5, 40)) continue;
    delete tls; tls = nullptr;                               // (its memory is needed for the download)
    wErr[0] = 0; miniLast = millis(); Serial.printf("INSTALL %s\n", path);
    bool ok = wInstall(path, strtoul(size, 0, 10), md5);
    miniPrefs.putUInt("done", strtoul(num, 0, 10));          // once: a send that fails is not tried forever
    if (ok) { Serial.println("INSTALLED"); Serial.flush(); delay(600); ESP.restart(); }
    Serial.printf("INSTALL FAILED %s\n", wErr); wPct = -1; next = 0;
  }
}
static void wifiBegin() {
  String k = miniPrefs.getString("key", "");
  WiFi.persistent(false); WiFi.mode(WIFI_STA); WiFi.setSleep(true);      // (sleep: Bluetooth shares the radio)
  if (k.length() != 32) { char t[33]; for (int i = 0; i < 4; i++) snprintf(t + i * 8, 9, "%08lx", (unsigned long)esp_random()); miniPrefs.putString("key", t); k = t; }
  strcpy(wKey, k.c_str());
  strlcpy(wSsid, miniPrefs.getString("ssid", "").c_str(), sizeof wSsid);
  esp_ota_img_states_t st; wKept = !(esp_ota_get_state_partition(esp_ota_get_running_partition(), &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY);
  WiFi.onEvent([](arduino_event_id_t, arduino_event_info_t i) {
    int r = i.wifi_sta_disconnected.reason;
    Serial.printf("LINK LOST|%d\n", r);
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  wJoin = wSsid[0] != 0;
  xTaskCreate(wTask, "mini-wifi", 9000, nullptr, 1, nullptr);
}
static bool wifiLine(char* b) {
  if (!strcmp(b, "KEY")) Serial.printf("KEY %s\n", wKey);
  else if (!strcmp(b, "SCAN")) wScan = true;
  else if (!strcmp(b, "WIFI OFF")) { miniPrefs.remove("ssid"); miniPrefs.remove("pass"); wSsid[0] = 0; WiFi.disconnect(); Serial.println("OK WIFI OFF"); }
  else if (!strncmp(b, "WIFI ", 5)) {
    char* p = strchr(b, '\t'); if (p) *p++ = 0;
    miniPrefs.putString("ssid", b + 5); miniPrefs.putString("pass", p ? p : ""); strlcpy(wSsid, b + 5, sizeof wSsid); wJoin = true; Serial.println("OK WIFI");
  }
  else if (!strcmp(b, "LINK")) Serial.printf("LINK %s|%s\n", !wSsid[0] ? "NO WIFI" : wOnline ? "ONLINE" : WiFi.status() == WL_CONNECTED ? "NO SITE YET" : "JOINING", wSsid);
  else return false;
  return true;
}
