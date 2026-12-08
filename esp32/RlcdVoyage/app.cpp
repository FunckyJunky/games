// VOYAGE.EXE for the Waveshare ESP32-S3-RLCD-4.2: a screen for Leviathan Voyage's Real World. The game page streams
// the ship to it over error.blue: the map round her (satellite photos dithered to black and white), where she is,
// her state. The board shows a link code; type it in the game (SCREEN at the top of the page).
//
// Buttons: KEY click = zoom (4 steps: 1, 2.6, 6.6, 16 km across), KEY hold = dark / light,
//          BOOT click = info, BOOT hold 3 s = a new link code.
// USB (115200, a line each): HELLO, WIFI <name><TAB><password>, WIFI OFF, CODE, NEWCODE, ZOOM <0-3>, DARK <0|1>, INFO.
#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include "app.h"
#include "gfx.h"
#include "link.h"
#include "rlcd.h"
#include "ship.h"

static const int PIN_BOOT = 0, PIN_KEY = 18;
static const char* ABC = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";   // (as src/voyage_link.js LINK_ABC)

static Preferences prefs;
static bool dark = false, info = false;
static char toast[40] = "";
static uint32_t toastUntil = 0, infoAt = 0;

static void setToast(const char* s) { snprintf(toast, sizeof toast, "%s", s); toastUntil = millis() + 2500; L.dirty = true; }

static void newCode() {
  char c[7];
  for (int i = 0; i < 6; i++) c[i] = ABC[esp_random() % 32];
  c[6] = 0;
  if (L.lock) xSemaphoreTake(L.lock, portMAX_DELAY);
  snprintf(L.code, sizeof L.code, "%s", c);
  L.ship.have = false;                             // (the old link's ship and map go)
  if (L.map) L.map->have = false;
  L.trail.n = 0;
  L.dirty = true;
  if (L.lock) xSemaphoreGive(L.lock);
  prefs.putString("code", c);
  L.newCode = true;
}

static void setZoom(int z) {
  L.zoom = z & 3;
  prefs.putInt("zoom", L.zoom);
  L.sendZoom = true;
  char t[40];
  snprintf(t, sizeof t, " ZOOM %d: %.1f KM ACROSS ", L.zoom + 1, MAP_W * ZOOM_MPP[L.zoom] / 1000);
  setToast(t);
}

// ---------------------------------------------------------------- USB

static void handleLine(String s) {
  s.trim();
  if (!s.length()) return;
  int sp = s.indexOf(' ');
  String c = sp < 0 ? s : s.substring(0, sp), arg = sp < 0 ? String() : s.substring(sp + 1);
  c.toUpperCase();
  if (c == "HELLO" || c == "VER" || c == "?") Serial.printf("VOYAGE.EXE %s\n", VOYAGE_VERSION);
  else if (c == "WIFI") {
    if (!arg.length() || arg.equalsIgnoreCase("OFF")) {
      L.ssid[0] = L.pass[0] = 0;
      prefs.putString("ssid", ""); prefs.putString("pass", "");
      L.newWifi = true;
      Serial.println("WIFI: off");
    } else {
      int t = arg.indexOf('\t');
      String n = t < 0 ? arg : arg.substring(0, t), p = t < 0 ? String() : arg.substring(t + 1);
      if (!n.length() || n.length() > 32 || p.length() > 64) { Serial.println("WIFI: too long"); return; }
      snprintf(L.ssid, sizeof L.ssid, "%s", n.c_str());
      snprintf(L.pass, sizeof L.pass, "%s", p.c_str());
      prefs.putString("ssid", L.ssid); prefs.putString("pass", L.pass);
      L.newWifi = true;
      Serial.printf("WIFI: saved %s\n", L.ssid);
    }
  } else if (c == "CODE") Serial.printf("CODE: %s\n", L.code);
  else if (c == "NEWCODE") { newCode(); Serial.printf("CODE: %s\n", L.code); }
  else if (c == "ZOOM") { setZoom(arg.toInt()); Serial.printf("ZOOM: %d\n", (int)L.zoom); }
  else if (c == "DARK") { dark = arg.toInt() != 0; prefs.putBool("dark", dark); L.dirty = true; Serial.printf("DARK: %d\n", dark); }
  else if (c == "INFO") {
    static const char* LK[4] = {"nowifi", "wifi", "server", "up"};
    Serial.printf("INFO: VOYAGE.EXE %s code %s wifi %s ip %s rssi %d link %s game %d states %lu maps %lu zoom %d heap %luK\n", VOYAGE_VERSION, L.code,
                  L.ssid[0] ? L.ssid : "-", L.ip[0] ? L.ip : "-", (int)L.rssi, LK[L.link & 3], (int)L.game, (unsigned long)L.states,
                  (unsigned long)L.maps, (int)L.zoom, (unsigned long)(ESP.getFreeHeap() / 1024));
  } else Serial.println("ERR ?");
}

static void pollSerial() {
  static String line;
  while (Serial.available()) {
    char ch = (char)Serial.read();
    if (ch == '\n') { handleLine(line); line = ""; }
    else if (ch != '\r' && line.length() < 200) line += ch;
  }
}

// ---------------------------------------------------------------- buttons: 1 click, 2 held (holdMs, once)

struct Button { int pin; uint32_t holdMs; bool down = false, held = false; uint32_t t0 = 0; };
static Button keyBtn{PIN_KEY, 700}, bootBtn{PIN_BOOT, 3000};

static int pollButton(Button& b) {
  bool d = digitalRead(b.pin) == LOW;
  uint32_t now = millis();
  if (d && !b.down) { b.down = true; b.held = false; b.t0 = now; return 0; }
  if (d && b.down && !b.held && now - b.t0 > b.holdMs) { b.held = true; return 2; }
  if (!d && b.down) { b.down = false; if (!b.held && now - b.t0 > 30) return 1; }
  return 0;
}

static void pollButtons() {
  switch (pollButton(keyBtn)) {
    case 1: setZoom(L.zoom + 1); break;
    case 2: dark = !dark; prefs.putBool("dark", dark); L.dirty = true; break;
  }
  switch (pollButton(bootBtn)) {
    case 1: info = !info; infoAt = millis(); L.dirty = true; break;
    case 2: newCode(); info = true; infoAt = millis(); setToast(" A NEW LINK CODE "); break;
  }
  if (bootBtn.down && !bootBtn.held && millis() - bootBtn.t0 > 1000) {     // (holding: how long still)
    static uint32_t shown = 0;
    if (millis() - shown > 400) { shown = millis(); char t[40]; snprintf(t, sizeof t, " NEW CODE IN %lu ", (unsigned long)((3000 - (millis() - bootBtn.t0)) / 1000 + 1)); setToast(t); }
  }
}

// ---------------------------------------------------------------- screen

static void render() {
  View v;
  v.code = L.code; v.wifi = L.ssid; v.ip = L.ip; v.ver = VOYAGE_VERSION; v.rssi = L.rssi;
  v.zoom = L.zoom; v.info = info; v.now = millis(); v.heapK = ESP.getFreeHeap() / 1024;
  v.toast = millis() < toastUntil ? toast : "";
  xSemaphoreTake(L.lock, portMAX_DELAY);
  v.link = L.link; v.game = L.game;
  v.s = &L.ship; v.m = L.map; v.tr = &L.trail;
  L.dirty = false;
  drawScreen(v);
  xSemaphoreGive(L.lock);
  rlcd::show(!dark);
}

static void bootScreen() {
  gfx::clear(false);
  gfx::bar(0, true);
  gfx::text(1, 0, "ERROR-BIOS 1.0  (C) error.blue", true);
  const char* lines[] = {"ESP32-S3 240 MHz ............ OK", "RLCD 400x300 ST7305 ......... OK", "", "C:\\>VOYAGE.EXE"};
  for (int i = 0; i < 4; i++) { gfx::text(1, 2 + i, lines[i]); rlcd::show(true); delay(120); }
  delay(400);
}

void appSetup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  pinMode(PIN_KEY, INPUT_PULLUP);
  prefs.begin("voyage", false);
  String c = prefs.getString("code", "");
  snprintf(L.ssid, sizeof L.ssid, "%s", prefs.getString("ssid", "").c_str());
  snprintf(L.pass, sizeof L.pass, "%s", prefs.getString("pass", "").c_str());
  L.zoom = prefs.getInt("zoom", 1) & 3;
  dark = prefs.getBool("dark", false);
  L.ver = VOYAGE_VERSION;
  bool okCode = c.length() == 6;
  for (int i = 0; okCode && i < 6; i++) okCode = strchr(ABC, c[i]) != nullptr;
  if (okCode) snprintf(L.code, sizeof L.code, "%s", c.c_str()); else newCode();
  rlcd::begin();
  bootScreen();
  linkBegin();
  Serial.printf("VOYAGE.EXE %s READY, CODE %s\n", VOYAGE_VERSION, L.code);
}

void appLoop() {
  static uint32_t lastDraw = 0;
  pollSerial();
  pollButtons();
  if (info && millis() - infoAt > 20000) { info = false; L.dirty = true; }
  uint32_t now = millis();
  if ((L.dirty && now - lastDraw > 120) || now - lastDraw > 500) { lastDraw = now; render(); }
  delay(10);
}
