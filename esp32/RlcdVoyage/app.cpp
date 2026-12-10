// VOYAGE.EXE for the Waveshare ESP32-S3-RLCD-4.2: a screen for Leviathan Voyage's Real World. The game page streams
// the ship to it over error.blue: the map round her (satellite photos dithered to black and white), where she is,
// her state. The board shows a link code; type it in the game (SCREEN at the top of the page).
//
// Buttons: RIGHT (KEY; BOOT if swapped) click = on MAP the zoom (AUTO, 1 ... 60 m a pixel), elsewhere the next screen
//          (MAP, SHIP, VOYAGE, NEAR, RADIO, SYSTEM); hold = from MAP the next screen, elsewhere back to the map.
//          LEFT (BOOT; KEY if swapped) click = zoom (MAP) / volume (RADIO), hold 1 s = dark / light, hold 3 s = a new
//          link code. Both held 2 s: swap them (which is right depends on how the board stands).
// The speaker: what ground control and GLOVIA say in the game (the game's SCREEN panel says which), audio.cpp.
// USB (115200, a line each): HELLO, WIFI <name><TAB><password>, WIFI OFF, CODE, NEWCODE, ZOOM <AUTO|10-15>, DARK <0|1>,
//      SCREEN <0-5>, VOL <0-100>, SWAP <0|1>, INFO.
#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include "app.h"
#include "battery.h"
#include "gfx.h"
#include "link.h"
#include "rlcd.h"
#include "ship.h"
#include "audio.h"

static const int PIN_BOOT = 0, PIN_KEY = 18;
static const char* ABC = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";   // (as src/voyage_link.js LINK_ABC)

static Preferences prefs;
static bool dark = false, info = false, swapped = false;
static int scr = SCR_MAP;
static const char* SCR_NAME[SCR_N] = {" MAP ", " SHIP ", " VOYAGE ", " NEAR ", " RADIO ", " SYSTEM "};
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

// the zoom: AUTO (by her height), then by hand 1, 2, 4, 10, 25, 60 m a pixel, then AUTO again
static void setZoom(int z) {
  L.zoom = z == ZOOM_AUTO || (z >= 10 && z <= 15) ? z : ZOOM_AUTO;
  prefs.putInt("zoom2", L.zoom);
  L.sendZoom = true;
  char t[40];
  if (L.ship.aw) snprintf(t, sizeof t, " ZOOM: WHEN THE GAME IS ON ");    // (closed: nobody draws a new map)
  else if (L.zoom == ZOOM_AUTO) snprintf(t, sizeof t, " ZOOM AUTO: BY HER HEIGHT ");
  else { float km = MAP_W * zoomMpp(L.zoom) / 1000; snprintf(t, sizeof t, km < 1 ? " ZOOM: %.0f M ACROSS " : " ZOOM: %.1f KM ACROSS ", km < 1 ? km * 1000 : km); }
  setToast(t);
}
static int nextZoom(int z) { return z == ZOOM_AUTO ? 10 : z >= 10 && z < 15 ? z + 1 : ZOOM_AUTO; }

static void setVol(int v, bool step) {
  static const int STEPS[6] = {0, 20, 40, 60, 80, 100};
  if (step) { int i = 0; while (i < 6 && STEPS[i] <= audio::vol()) i++; v = i < 6 ? STEPS[i] : 0; }   // (off 20 40 .. 100 off)
  v = v < 0 ? 0 : v > 100 ? 100 : v;
  audio::setVol(v);
  prefs.putInt("vol2", v);
  L.sendSpk = true;                                // (the game sends no sound to a screen that has it off)
  char t[40];
  if (!audio::ok()) snprintf(t, sizeof t, " SPEAKER: %.20s ", audio::status());
  else if (!v) snprintf(t, sizeof t, " SPEAKER OFF ");
  else { snprintf(t, sizeof t, " VOLUME %d ", v); audio::beep(880, 120); }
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
  else if (c == "ZOOM") { setZoom(arg == "AUTO" ? ZOOM_AUTO : arg.toInt()); Serial.printf("ZOOM: %d\n", (int)L.zoom); }
  else if (c == "DARK") { dark = arg.toInt() != 0; prefs.putBool("dark", dark); L.dirty = true; Serial.printf("DARK: %d\n", dark); }
  else if (c == "SCREEN") { scr = ((arg.toInt() % SCR_N) + SCR_N) % SCR_N; L.dirty = true; Serial.printf("SCREEN: %d\n", scr); }
  else if (c == "BEEP") { audio::chime(); Serial.printf("BEEP: speaker %s, volume %d\n", audio::status(), audio::vol()); }
  else if (c == "VOL") { setVol(arg.toInt(), false); Serial.printf("VOL: %d%s\n", audio::vol(), audio::ok() ? "" : " (no speaker)"); }
  else if (c == "SWAP") { swapped = arg.toInt() != 0; prefs.putBool("swap", swapped); L.dirty = true; Serial.printf("SWAP: %d\n", swapped); }
  else if (c == "INFO") {
    static const char* LK[4] = {"nowifi", "wifi", "server", "up"};
    Serial.printf("INFO: VOYAGE.EXE %s code %s wifi %s ip %s rssi %d link %s game %d states %lu maps %lu sounds %lu zoom %d screen %d "
                  "speaker %d (%s) vol %d voices %lu swap %d heap %luK\n", VOYAGE_VERSION, L.code,
                  L.ssid[0] ? L.ssid : "-", L.ip[0] ? L.ip : "-", (int)L.rssi, LK[L.link & 3], (int)L.game, (unsigned long)L.states,
                  (unsigned long)L.maps, (unsigned long)L.sounds, (int)L.zoom, scr, audio::ok() ? 1 : 0, audio::status(), audio::vol(), (unsigned long)audio::heard(), swapped ? 1 : 0,
                  (unsigned long)(ESP.getFreeHeap() / 1024));
    char bb[64];
    battery::describe(bb, sizeof bb);
    Serial.printf("BATTERY %s\n", bb);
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

// RIGHT and LEFT: KEY is RIGHT unless swapped. A click is let go within 0.6 s; LEFT let go between 0.6 and 2.5 s is
// dark / light, held 3 s a new code; RIGHT held 0.7 s: from the map the next screen, else the map; both held 2 s swaps them.
struct Button { int pin; bool down = false, used = false; uint32_t t0 = 0; };
static Button keyBtn{PIN_KEY}, bootBtn{PIN_BOOT};

static void readBtn(Button& b, bool& pressed, bool& released, uint32_t& heldMs) {
  bool d = digitalRead(b.pin) == LOW;
  uint32_t now = millis();
  pressed = released = false;
  if (d && !b.down) { b.down = true; b.used = false; b.t0 = now; pressed = true; }
  else if (!d && b.down) { b.down = false; released = now - b.t0 > 30; }
  heldMs = now - b.t0;
}

static void nextScreen(int to) {
  scr = to < 0 ? (scr + 1) % SCR_N : to;
  setToast(SCR_NAME[scr]);
}

static void pollButtons() {
  Button& R = swapped ? bootBtn : keyBtn;
  Button& Lb = swapped ? keyBtn : bootBtn;
  bool rp, rr, lp, lr;
  uint32_t rh, lh;
  readBtn(R, rp, rr, rh);
  readBtn(Lb, lp, lr, lh);
  uint32_t now = millis();
  if (R.down && Lb.down && !R.used && now - R.t0 > 2000 && now - Lb.t0 > 2000) {   // both: swap
    R.used = Lb.used = true;
    swapped = !swapped;
    prefs.putBool("swap", swapped);
    setToast(swapped ? " SWAPPED: BOOT = NEXT SCREEN " : " KEY = NEXT SCREEN ");
    return;
  }
  // RIGHT
  if (R.down && !R.used && !Lb.down && rh > 700) { R.used = true; nextScreen(scr == SCR_MAP ? -1 : SCR_MAP); }
  if (rr && !R.used) { if (rh < 600) { if (scr == SCR_MAP) setZoom(nextZoom(L.zoom)); else nextScreen(-1); } }
  if (rr) R.used = false;
  // LEFT
  if (Lb.down && !Lb.used && !R.down && lh > 3000) { Lb.used = true; newCode(); scr = SCR_SYSTEM; setToast(" A NEW LINK CODE "); }
  else if (Lb.down && !Lb.used && !R.down && lh > 1000) {                    // (holding: how long still)
    static uint32_t shown = 0;
    if (now - shown > 400) { shown = now; char t[40]; snprintf(t, sizeof t, lh < 2500 ? " LET GO: DARK/LIGHT " : " NEW CODE IN %lu ", (unsigned long)((3000 - lh) / 1000 + 1)); setToast(t); }
  }
  if (lr && !Lb.used) {
    if (lh < 600) {
      if (scr == SCR_RADIO) setVol(0, true);
      else if (scr == SCR_MAP) setZoom(nextZoom(L.zoom));
      else nextScreen(SCR_MAP);
    } else if (lh < 2600) { dark = !dark; prefs.putBool("dark", dark); toastUntil = 0; L.dirty = true; }
  }
  if (lr) Lb.used = false;
}

// ---------------------------------------------------------------- screen

static void render() {
  View v;
  v.code = L.code; v.wifi = L.ssid; v.ip = L.ip; v.ver = VOYAGE_VERSION; v.rssi = L.rssi;
  v.zoom = L.zoom; v.info = info; v.now = millis(); v.heapK = ESP.getFreeHeap() / 1024;
  v.scr = scr; v.spk = audio::ok(); v.vol = audio::vol(); v.talking = audio::playing(); v.swap = swapped; v.spkst = audio::status();
  v.toast = millis() < toastUntil ? toast : "";
  xSemaphoreTake(L.lock, portMAX_DELAY);
  v.link = L.link; v.game = L.game;
  v.s = &L.ship; v.m = L.map; v.tr = &L.trail;
  v.said = L.said; v.nsaid = L.nsaid; v.states = L.states; v.maps = L.maps; v.words = L.words; v.voices = audio::heard();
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
  L.zoom = prefs.getInt("zoom2", ZOOM_AUTO);
  if (L.zoom != ZOOM_AUTO && (L.zoom < 10 || L.zoom > 15)) L.zoom = ZOOM_AUTO;
  dark = prefs.getBool("dark", false);
  swapped = prefs.getBool("swap", false);
  L.ver = VOYAGE_VERSION;
  bool okCode = c.length() == 6;
  for (int i = 0; okCode && i < 6; i++) okCode = strchr(ABC, c[i]) != nullptr;
  if (okCode) snprintf(L.code, sizeof L.code, "%s", c.c_str()); else newCode();
  rlcd::begin();
  battery::begin(4);
  bootScreen();
  if (audio::begin(prefs.getInt("vol2", 100)) && audio::vol()) audio::chime();   // (1.4: full by default; two notes: it works)
  linkBegin();
  Serial.printf("VOYAGE.EXE %s READY, CODE %s\n", VOYAGE_VERSION, L.code);
}

void appLoop() {
  static uint32_t lastDraw = 0;
  pollSerial();
  pollButtons();
  battery::update();
  static uint32_t batStamp = 0;
  if (battery::stamp() != batStamp) { batStamp = battery::stamp(); L.dirty = true; }
  static bool wasTalking = false;
  if (audio::playing() != wasTalking) { wasTalking = !wasTalking; L.dirty = true; }
  uint32_t now = millis();
  if ((L.dirty && now - lastDraw > 120) || now - lastDraw > 500) { lastDraw = now; render(); }
  delay(10);
}
