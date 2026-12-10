// RLCD-RADIO (RADIO.EXE): an airband receiver for the Waveshare ESP32-S3-RLCD-4.2. Live air traffic control from
// LiveATC.net over WiFi, through the board's speaker, on an old-school receiver screen.
// Flash it with Chrome at error.blue/rlcd (that page also sends the WiFi and picks / looks up the stations).
//
// Buttons: BOOT (left) click = volume down, KEY (right) click = volume up;
//          hold BOOT = the previous station, hold KEY = the next one.
// Stations: LiveATC has no German feeds (rebroadcasting German ATC isn't allowed), so it starts with the nearest ones to
//          Berlin (Praha, Copenhagen, Warsaw, Amsterdam) and looks them up on liveatc.net the first time it is online.
// USB:     115200 baud, one command per line: HELLO, SCAN (the WiFi networks it can see), WIFI <name><TAB><password> /
//          WIFI OFF, LIST, STATION <n>, NEXT,
//          PREV, AUTO 0|1 (the scanner), VOL <0-100>, LOOKUP <ICAO>[,<ICAO>...], ADD <icao>|<city>|<name>|<MHz>|<mount or http URL>, DEL <n>,
//          RESET, PAPER 0|1, SWAP 0|1, INFO.
//
// Board: ESP32S3 Dev Module, USB CDC On Boot: Enabled, Flash Size: 16MB, PSRAM: OPI,
//        Partition Scheme: 16M Flash (3MB APP/9.9MB FATFS). Library: arduino-libhelix (pschatzmann, MP3 decoder).
#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <time.h>
#include "gfx.h"
#include "rlcd.h"
#include "radio.h"
#include "screen.h"
#include "battery.h"
#include "stations.h"

#define RADIO_VERSION "1.6"

static const int PIN_BOOT = 0, PIN_KEY = 18;
static const char* HOME_AIRPORTS = "LKPR,EKCH,EPWA,EHAM,EIDW";  // the nearest to Berlin + Dublin (London / Scottish control)

static Preferences prefs;
static Station st[MAX_STATIONS];
static int nst = 0, cur = 0;
static bool paper = false, swapped = false, scanner = true;
static uint32_t lastTalk = 0;
static String ssid, pass;
static uint32_t tunedAt = 0, offlineSince = 0, volAt = 0;
static TxEntry logv[3];
static int nlog = 0;
static uint32_t heardTotal = 0;
static char lookingUp[96] = "";

// ---------------------------------------------------------------- stations

static void saveStations() {
  static char text[MAX_STATIONS * 200];
  stationsToText(st, nst, text, sizeof text);
  prefs.putString("st", text);
  prefs.putInt("cur", cur);
}

static void tuneTo(int i) {
  if (!nst) { radio::tune(""); return; }
  cur = ((i % nst) + nst) % nst;
  prefs.putInt("cur", cur);
  char url[192];
  stationUrl(st[cur], url, sizeof url);
  radio::tune(url);
  tunedAt = millis();
  lastTalk = millis();
  offlineSince = 0;
  nlog = 0;
  Serial.printf("TUNE %d %s %s %s %s\n", cur + 1, st[cur].icao, st[cur].city, st[cur].name, url);
}

// ---------------------------------------------------------------- WiFi

// the networks it may join: the one sent to RADIO.EXE first, then the ones VOYAGE.EXE / CLOCK.EXE saved on the board;
// one that doesn't connect in 20 s makes way for the next (or is tried again), and the screen says why it failed
struct Cred { String ssid, pass, from; };
static Cred creds[3];
static int nCred = 0, credAt = 0, joinTries = 0;
static uint32_t joinAt = 0;
static volatile int wifiReason = 0;
static bool wasOnline = false;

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

static void wifiEvent(WiFiEvent_t e, WiFiEventInfo_t info) {
  if (e == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) wifiReason = info.wifi_sta_disconnected.reason;
  else if (e == ARDUINO_EVENT_WIFI_STA_GOT_IP) wifiReason = 0;
}

static void addCred(const String& s, const String& p, const char* from) {
  if (!s.length() || nCred >= 3) return;
  for (int i = 0; i < nCred; i++)
    if (creds[i].ssid == s && creds[i].pass == p) return;
  creds[nCred++] = {s, p, from};
}

static void loadWifi() {
  nCred = 0;
  credAt = 0;
  addCred(prefs.getString("ssid", ""), prefs.getString("pass", ""), "RADIO");
  const char* others[] = {"voyage", "clock"};
  for (const char* ns : others) {
    Preferences p;
    if (!p.begin(ns, true)) continue;
    String s2 = p.getString("ssid", ""), w = p.getString("pass", "");
    p.end();
    addCred(s2, w, !strcmp(ns, "voyage") ? "VOYAGE" : "CLOCK");
  }
  ssid = nCred ? creds[0].ssid : "";
  pass = nCred ? creds[0].pass : "";
}

static void joinNow() {
  if (!nCred) {
    ssid = ""; pass = "";
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    return;
  }
  const Cred& c = creds[credAt];
  ssid = c.ssid;
  pass = c.pass;
  // the same way VOYAGE.EXE (and RADIO.EXE 1.1) joined this board to the network: STA, no sleep, begin
  WiFi.disconnect(true);
  delay(100);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);  // (steadier for a stream)
  WiFi.setAutoReconnect(true);
  wifiReason = 0;
  joinTries++;
  joinAt = millis();
  WiFi.begin(ssid.c_str(), pass.c_str());
  Serial.printf("WLAN: joining %s (as %s.EXE has it, try %d)\n", ssid.c_str(), c.from.c_str(), joinTries);
}

static void wifiWatch() {
  bool on = WiFi.status() == WL_CONNECTED;
  if (on && !wasOnline) {
    Serial.printf("WLAN: connected to %s, %s, %d dBm\n", ssid.c_str(), WiFi.localIP().toString().c_str(), (int)WiFi.RSSI());
    joinTries = 0;
  }
  if (!on && wasOnline) joinAt = millis();  // dropped: its own reconnect gets 20 s first
  wasOnline = on;
  if (!on && nCred && millis() - joinAt > 20000) {
    if (wifiReason) Serial.printf("WLAN: %s didn't join: %s (reason %d)\n", ssid.c_str(), reasonText(wifiReason), (int)wifiReason);
    credAt = (credAt + 1) % nCred;
    joinNow();
  }
}

// ---------------------------------------------------------------- USB commands

static void listStations() {
  for (int i = 0; i < nst; i++)
    Serial.printf("ST %d %s|%s|%s|%s|%s|%d\n", i + 1, st[i].icao, st[i].city, st[i].name, st[i].freq, st[i].mount, st[i].down ? 1 : 0);
  Serial.printf("END LIST %d %d\n", nst, cur + 1);
}

static void setVol(int v) {
  radio::setVol(v);
  prefs.putInt("vol", radio::vol());
  volAt = millis();
}

// the WiFi networks the board can see (2.4 GHz: all it can use), strongest first, each name once:
// NET <dBm>|<channel>|<1 = open>|<name> ... END SCAN <n>
static void scanWifi() {
  gfx::fill(100, 130, 200, 40, false);
  gfx::rect(100, 130, 200, 40, true);
  gfx::rect(102, 132, 196, 36, true);
  gfx::textPx(116, 142, "SCANNING WIFI...");
  rlcd::show(paper);
  if (WiFi.getMode() == WIFI_OFF) WiFi.mode(WIFI_STA);
  int n = WiFi.scanNetworks(false, false);
  if (n < 0) {  // (busy joining: stop trying for a moment, scan, then go on)
    WiFi.disconnect(false);
    delay(100);
    n = WiFi.scanNetworks(false, false);
    if (nCred) joinNow();
  }
  if (n < 0) { Serial.println("END SCAN 0 FAILED"); return; }
  int order[64], m = 0;
  for (int i = 0; i < n && m < 64; i++) {
    String name = WiFi.SSID(i);
    if (!name.length()) continue;  // hidden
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

static void handleLine(String s) {
  String raw = s;  // (WIFI keeps its password exactly as sent)
  while (raw.length() && raw[0] == ' ') raw.remove(0, 1);
  s.trim();
  if (!s.length()) return;
  int sp = s.indexOf(' ');
  String c = sp < 0 ? s : s.substring(0, sp);
  String arg = sp < 0 ? String() : s.substring(sp + 1);
  c.toUpperCase();
  if (c == "HELLO" || c == "VER" || c == "?") {
    Serial.println("RLCD-RADIO " RADIO_VERSION);
  } else if (c == "WIFI") {  // WIFI <name><TAB><password>  /  WIFI OFF
    if (arg == "OFF" || arg == "FORGET") {  // forget RADIO.EXE's own; what VOYAGE.EXE / CLOCK.EXE saved still counts
      prefs.putString("ssid", ""); prefs.putString("pass", "");
      loadWifi();
      Serial.printf("WIFI: off (forgotten; %d other saved on the board)\n", nCred);
      joinTries = 0;
      joinNow();
      return;
    }
    String a2 = raw.substring(raw.indexOf(' ') + 1);
    int tab = a2.indexOf('\t');
    String n = tab < 0 ? a2 : a2.substring(0, tab), p = tab < 0 ? String() : a2.substring(tab + 1);
    n.trim();
    if (!n.length()) { Serial.println("WIFI: ERR no name"); return; }
    prefs.putString("ssid", n); prefs.putString("pass", p);
    Serial.printf("WIFI: saved, joining %s\n", n.c_str());
    loadWifi();  // (this one first, the others after it)
    joinTries = 0;
    joinNow();
  } else if (c == "SCAN") {
    scanWifi();
  } else if (c == "LIST") {
    listStations();
  } else if (c == "STATION") {
    int n = arg.toInt();
    if (n < 1 || n > nst) { Serial.println("ERR STATION"); return; }
    tuneTo(n - 1);
    Serial.printf("OK STATION %d %s %s %s\n", cur + 1, st[cur].icao, st[cur].city, st[cur].name);
  } else if (c == "NEXT" || c == "PREV") {
    tuneTo(cur + (c == "NEXT" ? 1 : -1));
    Serial.printf("OK STATION %d %s %s %s\n", cur + 1, st[cur].icao, st[cur].city, st[cur].name);
  } else if (c == "VOL") {
    setVol(arg.toInt());
    Serial.printf("OK VOL %d\n", radio::vol());
  } else if (c == "LOOKUP") {
    arg.toUpperCase();
    if (arg.length() < 4) { Serial.println("ERR LOOKUP needs ICAO codes, e.g. LOOKUP EPWA,EHAM"); return; }
    if (WiFi.status() != WL_CONNECTED) { Serial.println("ERR NO WIFI"); return; }
    snprintf(lookingUp, sizeof lookingUp, "%s", arg.c_str());
    radio::lookup(arg.c_str());
    Serial.println("OK LOOKUP (the answer comes as LOOKUP: ...)");
  } else if (c == "ADD") {
    if (nst >= MAX_STATIONS) { Serial.println("ERR FULL"); return; }
    Station t[1];
    String line = arg + "|0";
    if (stationsFromText(line.c_str(), t, 1) != 1) { Serial.println("ERR ADD icao|city|name|MHz|mount-or-URL"); return; }
    st[nst++] = t[0];
    saveStations();
    tuneTo(nst - 1);
    Serial.printf("OK ADD %d\n", nst);
  } else if (c == "DEL") {
    int n = arg.toInt();
    if (n < 1 || n > nst) { Serial.println("ERR DEL"); return; }
    for (int i = n - 1; i < nst - 1; i++) st[i] = st[i + 1];
    nst--;
    if (cur >= nst) cur = nst ? nst - 1 : 0;
    saveStations();
    tuneTo(cur);
    Serial.printf("OK DEL %d\n", n);
  } else if (c == "RESET") {
    nst = stationDefaults(st, MAX_STATIONS);
    cur = 0;
    saveStations();
    tuneTo(0);
    Serial.println("OK RESET");
  } else if (c == "AUTO") {  // the scanner: hop on until a station is busy, stay while they talk
    scanner = arg.toInt() != 0;
    prefs.putBool("scan", scanner);
    lastTalk = millis();
    Serial.printf("OK AUTO %d\n", scanner ? 1 : 0);
  } else if (c == "PAPER") {
    paper = arg.toInt() != 0;
    prefs.putBool("paper", paper);
    Serial.println("OK PAPER");
  } else if (c == "SWAP") {
    swapped = arg.toInt() != 0;
    prefs.putBool("swap", swapped);
    Serial.println("OK SWAP");
  } else if (c == "INFO") {
    {
      char b[64];
      battery::describe(b, sizeof b);
      Serial.printf("BATTERY %s\n", b);
    }
    const char* sts[] = {"NO-STATION", "JOINING", "TUNING", "PLAYING", "OFFLINE", "LOOKUP", "NO-SPEAKER"};
    Serial.printf("WLAN: %s (as %s.EXE has it), %s, try %d%s%s (%d)\n", ssid.length() ? ssid.c_str() : "-", nCred ? creds[credAt].from.c_str() : "-",
                  WiFi.status() == WL_CONNECTED ? "connected" : "not connected", joinTries, wifiReason ? ", last: " : "", reasonText(wifiReason), (int)wifiReason);
    for (int i = 0; i < nCred; i++)
      Serial.printf("SAVED %d %s|%s|%d\n", i + 1, creds[i].from.c_str(), creds[i].ssid.c_str(), (int)creds[i].pass.length());
    Serial.printf("INFO v=%s wifi=%s status=%s ip=%s rssi=%d state=%s problem=%s station=%d/%d speaker=%s vol=%d rate=%d bytes=%lu heard=%lu\n",
                  RADIO_VERSION, ssid.length() ? ssid.c_str() : "-", WiFi.status() == WL_CONNECTED ? "UP" : "DOWN",
                  WiFi.localIP().toString().c_str(), WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0, sts[radio::state()],
                  radio::problem()[0] ? radio::problem() : "-", nst ? cur + 1 : 0, nst, radio::speaker(), radio::vol(),
                  radio::sampleRate(), (unsigned long)radio::bytesIn(), (unsigned long)heardTotal);
    {
      char dg[40];
      radio::diag(dg, sizeof dg);
      Serial.printf("STREAMINFO %s | %s | frames=%lu | scanner=%d\n", dg, radio::contentType(), (unsigned long)radio::framesIn(), scanner ? 1 : 0);
    }
    if (nst) Serial.printf("TUNED %s|%s|%s|%s|%s\n", st[cur].icao, st[cur].city, st[cur].name, st[cur].freq, st[cur].mount);
  } else {
    Serial.println("ERR ?");
  }
}

static void pollSerial() {
  static String line;
  while (Serial.available()) {
    char ch = (char)Serial.read();
    if (ch == '\n') { handleLine(line); line = ""; }
    else if (ch != '\r' && line.length() < 400) line += ch;
  }
}

// ---------------------------------------------------------------- buttons

struct Button {
  int pin;
  bool down = false, held = false;
  uint32_t t0 = 0;
};
static Button bootBtn{PIN_BOOT}, keyBtn{PIN_KEY};

static int pollButton(Button& b) {  // 1 = click, 2 = held 0.7 s
  bool d = digitalRead(b.pin) == LOW;
  uint32_t now = millis();
  if (d && !b.down) { b.down = true; b.held = false; b.t0 = now; return 0; }
  if (d && b.down && !b.held && now - b.t0 > 700) { b.held = true; return 2; }
  if (!d && b.down) { b.down = false; if (!b.held && now - b.t0 > 30) return 1; }
  return 0;
}

static void pollButtons() {
  int l = pollButton(swapped ? keyBtn : bootBtn), r = pollButton(swapped ? bootBtn : keyBtn);
  if (l == 1) setVol(radio::vol() - 10);
  if (r == 1) setVol(radio::vol() + 10);
  if (l == 2) tuneTo(cur - 1);
  if (r == 2) tuneTo(cur + 1);
}

// ---------------------------------------------------------------- start and run

static void bootScreen(const char* spk) {
  char l[4][44];
  snprintf(l[0], 44, "RLCD 400x300 ST7305 ........ OK");
  snprintf(l[1], 44, "SPEAKER ES8311 ............. %s", !strcmp(spk, "READY") ? "OK" : "--");
  snprintf(l[2], 44, "MP3 DECODER (HELIX) ........ OK");
  snprintf(l[3], 44, "STATIONS ................... %d", nst);
  const char* lines[] = {"ERROR-BIOS 1.0  (C) error.blue", "", l[0], l[1], l[2], l[3], "", "C:\\>RADIO.EXE"};
  const int n = sizeof lines / sizeof lines[0];
  for (int i = 1; i <= n; i++) {
    gfx::clear(false);
    for (int k = 0; k < i; k++) gfx::text(0, k, lines[k]);
    gfx::cursor((int)strlen(lines[i - 1]), i - 1);
    rlcd::show(paper);
    delay(i == n ? 400 : 70);
  }
}

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  pinMode(PIN_KEY, INPUT_PULLUP);
  prefs.begin("radio", false);
  paper = prefs.getBool("paper", false);
  swapped = prefs.getBool("swap", false);
  scanner = prefs.getBool("scan", true);
  String text = prefs.getString("st", "");
  nst = text.length() ? stationsFromText(text.c_str(), st, MAX_STATIONS) : 0;
  if (!nst) nst = stationDefaults(st, MAX_STATIONS);
  cur = prefs.getInt("cur", 0);
  if (cur >= nst) cur = 0;

  rlcd::begin(20000000);
  battery::begin(4);
  radio::begin(prefs.getInt("vol", 70));
  bootScreen(radio::speaker());
  WiFi.onEvent(wifiEvent);
  configTime(0, 0, "pool.ntp.org", "time.google.com");  // UTC: aviation runs on Zulu time
  loadWifi();
  joinNow();
  tuneTo(cur);
  Serial.println("RLCD-RADIO " RADIO_VERSION " READY");
}

void loop() {
  static uint32_t lastUs = micros();
  static float t = 0;
  static bool lookedThisRun = false;
  static AudioFrame a;
  pollSerial();
  pollButtons();
  battery::update();
  wifiWatch();
  uint32_t nowUs = micros();
  float dt = (nowUs - lastUs) / 1e6f;
  lastUs = nowUs;
  t += dt;

  const bool online = WiFi.status() == WL_CONNECTED;
  // the first time it is online: fresh feed names, mounts and frequencies from liveatc.net
  if (online && !lookedThisRun && !prefs.getBool("looked15", false) && !radio::lookupBusy()) {
    lookedThisRun = true;
    snprintf(lookingUp, sizeof lookingUp, "%s", HOME_AIRPORTS);
    radio::lookup(HOME_AIRPORTS);
  }
  {
    static Station got[MAX_STATIONS];
    int n = 0;
    char why[64];
    if (radio::lookupDone(got, MAX_STATIONS, n, why, sizeof why)) {
      if (n > 0) {
        prefs.putBool("looked15", true);
        for (int i = 0; i < n; i++) st[i] = got[i];
        nst = n;
        cur = 0;
        saveStations();
        Serial.printf("LOOKUP: found %d feeds\n", n);
        listStations();
      } else {
        Serial.printf("LOOKUP: failed %s (the list stays as it was)\n", why);
      }
      tuneTo(cur);
    }
  }
  // a transmission that just ended goes in the log
  uint32_t s0;
  float len;
  while (radio::heard(s0, len)) {
    heardTotal++;
    for (int i = 2; i > 0; i--) logv[i] = logv[i - 1];
    if (s0) { time_t tt = s0; struct tm tmv; gmtime_r(&tt, &tmv); strftime(logv[0].when, sizeof logv[0].when, "%H:%M:%S", &tmv); }
    else logv[0].when[0] = 0;
    logv[0].len = len;
    if (nlog < 3) nlog++;
  }
  // the scanner: a feed that doesn't play moves on quickly; a quiet one after 75 s; a busy one keeps it
  int rs = radio::state();
  if (rs == RS_OFFLINE) {
    if (!offlineSince) offlineSince = millis();
  } else {
    offlineSince = 0;
  }
  if (online && nst > 1 && !radio::lookupBusy()) {
    uint32_t now = millis();
    if (rs == RS_OFFLINE && now - offlineSince > (scanner ? 8000u : 25000u)) tuneTo(cur + 1);
    else if (scanner && rs == RS_TUNING && now - tunedAt > 25000) tuneTo(cur + 1);       // never got going
    else if (scanner && rs == RS_PLAYING && now - lastTalk > 75000) tuneTo(cur + 1);     // nobody talking
  }

  RadioView v;
  if (!ssid.length()) v.state = RS_NOWIFI;
  else if (!online) v.state = RS_JOINING;
  else v.state = rs == RS_NOWIFI ? RS_TUNING : rs;
  if (v.state == RS_PLAYING && strcmp(radio::speaker(), "READY")) v.state = RS_NOSPEAKER;
  v.line = v.state == RS_JOINING ? ssid.c_str() : (v.state == RS_NOSPEAKER ? radio::speaker() : radio::problem());
  char why[48] = "";
  if (v.state == RS_JOINING) {
    const char* r = reasonText(wifiReason);
    const char* from = nCred ? creds[credAt].from.c_str() : "";
    if (*r) snprintf(why, sizeof why, "%s %d - %s - TRY %d", r, (int)wifiReason, from, joinTries);
    else snprintf(why, sizeof why, "SAVED BY %s - TRY %d", from, joinTries);
  }
  v.line2 = why;
  v.st = nst ? &st[cur] : nullptr;
  v.index = cur;
  v.count = nst;
  char utc[12] = "";
  time_t now = time(nullptr);
  if (now > 1700000000) { struct tm tmv; gmtime_r(&now, &tmv); strftime(utc, sizeof utc, "%H:%M:%SZ", &tmv); }
  v.utc = utc;
  radio::snapshot(a, v.rx, v.level);
  if (v.rx) lastTalk = millis();
  v.scan = scanner;
  char dg[40];
  radio::diag(dg, sizeof dg);
  v.diag = dg;
  v.a = &a;
  v.vol = radio::vol();
  v.volAge = volAt ? (millis() - volAt) / 1000.0f : 99;
  v.rssi = online ? WiFi.RSSI() : 0;
  v.nlog = nlog;
  for (int i = 0; i < nlog; i++) v.log[i] = logv[i];
  v.tuneAge = (millis() - tunedAt) / 1000.0f;
  v.buffer = radio::buffer();
  v.lookup = lookingUp;
  radioDraw(v, t, dt);
  rlcd::show(paper);

  uint32_t spent = (micros() - nowUs) / 1000;  // about 30 frames a second
  if (spent < 33) delay(33 - spent);
}
