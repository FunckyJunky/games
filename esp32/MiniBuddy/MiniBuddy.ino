// BUDDY.EXE: a desk buddy for the Claude desktop app on the Waveshare ESP32-C6-Touch-LCD-1.47 (error.blue/mini).
// It speaks the Hardware Buddy protocol (github.com/anthropics/claude-desktop-buddy, REFERENCE.md): JSON lines over the
// Nordic UART service, paired with a 6-digit code. See esp32/MiniMouse/README.md.
#define BUDDY_VERSION "1.1"
#include <BLEDevice.h>
#include <BLESecurity.h>
#include <ArduinoJson.h>
#include <freertos/stream_buffer.h>
#include <MiniBoard.h>
#include <MiniBle.h>
#include "screen.h"

static BuddyState st;
static BLEServer* server = nullptr; static BLECharacteristic* tx = nullptr;
static volatile bool linked = false, secure = false, pinNew = false; static volatile uint16_t conn = 0; static volatile uint32_t pinNow = 0;
static StreamBufferHandle_t inBuf; static volatile bool lost = false;
static uint32_t heard = 0, askAt = 0; static uint32_t okN = 0, noN = 0; static char selfName[16];

struct Link : BLEServerCallbacks {
  void onConnect(BLEServer*, ble_gap_conn_desc* d) override { conn = d->conn_handle; linked = true; secure = false; }
  void onDisconnect(BLEServer*) override { linked = secure = false; pinNow = 0; pinNew = true; }
};
struct Safe : BLESecurityCallbacks {
  void onPassKeyNotify(uint32_t p) override { pinNow = p; pinNew = true; }
  void onAuthenticationComplete(ble_gap_conn_desc* d, int s) override { secure = s == 0 && d->sec_state.encrypted && d->sec_state.authenticated; pinNow = 0; pinNew = true; }
};
struct Rx : BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* c) override { String v = c->getValue(); if (xStreamBufferSend(inBuf, v.c_str(), v.length(), 0) != v.length()) lost = true; }
};
static void forget() { miniBleForget(); }                    // starts the board again

static void say(JsonDocument& d) {
  if (!linked || !secure) return;
  String s; serializeJson(d, s); s += '\n';
  int m = max(20, (int)server->getPeerMTU(conn) - 3);
  for (int i = 0; i < (int)s.length(); i += m) { tx->setValue(s.substring(i, i + m)); tx->notify(); delay(4); }
}
static void ack(const char* what, bool ok = true) { JsonDocument d; d["ack"] = what; d["ok"] = ok; d["n"] = 0; say(d); }
static void take(char* out, int n, const char* in) { miniLatin(in ? in : "", out, n); }

static void hear(char* line) {
  JsonDocument d;
  if (deserializeJson(d, line)) return;
  const char* cmd = d["cmd"];
  if (cmd) {
    if (!strcmp(cmd, "status")) {
      JsonDocument r; r["ack"] = "status"; r["ok"] = true; JsonObject o = r["data"].to<JsonObject>();
      o["name"] = selfName; o["sec"] = (bool)secure; o["sys"]["up"] = millis() / 1000; o["sys"]["heap"] = ESP.getFreeHeap(); o["stats"]["appr"] = okN; o["stats"]["deny"] = noN; say(r);
    } else if (!strcmp(cmd, "owner")) { take(st.name, sizeof st.name, d["name"]); ack(cmd); }
    else if (!strcmp(cmd, "unpair")) { ack(cmd); delay(100); forget(); }
    else if (!strcmp(cmd, "char_begin")) {}      // it takes no files: no answer, as the protocol says
    else ack(cmd, false);
    return;
  }
  if (d["total"].isNull()) return;               // (the time, finished turns: not used)
  heard = millis(); st.live = true;
  int run = d["running"] | 0;
  if (st.running && !run && !(d["waiting"] | 0)) { st.happyTill = millis() + 4000; miniWake(); }
  st.total = d["total"] | 0; st.running = run; st.waiting = d["waiting"] | 0; st.today = d["tokens_today"] | 0L;
  take(st.msg, sizeof st.msg, d["msg"]);
  for (int i = 0; i < 3; i++) take(st.entry[i], sizeof st.entry[i], d["entries"][i]);
  const char* id = d["prompt"]["id"];
  if (!id || strlen(id) >= sizeof st.ask) { st.ask[0] = 0; st.sent = 0; }
  else if (strcmp(id, st.ask)) {
    strcpy(st.ask, id); st.sent = 0; st.press = 0; askAt = millis(); miniWake();
    take(st.tool, sizeof st.tool, d["prompt"]["tool"]); take(st.hint, sizeof st.hint, d["prompt"]["hint"]);
  }
}
static void listen() {                            // whole lines out of what came in
  static char b[8192]; static int n = 0; static bool skip = false; char t[128];
  if (lost) { lost = false; skip = true; n = 0; }
  for (int r; (r = xStreamBufferReceive(inBuf, t, sizeof t, 0)) > 0;) for (int i = 0; i < r; i++) {
    if (t[i] == '\n') { if (!skip && n) { b[n] = 0; hear(b); } n = 0; skip = false; }
    else if (n < (int)sizeof b - 1) b[n++] = t[i]; else skip = true;
  }
}
static void answer(bool yes) {
  JsonDocument d; d["cmd"] = "permission"; d["id"] = st.ask; d["decision"] = yes ? "once" : "deny"; say(d);
  st.sent = yes ? 1 : 2; if (yes) okN++; else noN++;
}
static bool line(const char* s) {
  if (!strcmp(s, "PAIR NEW")) { Serial.println("OK PAIR NEW"); Serial.flush(); forget(); }
  else if (!strcmp(s, "STATE")) Serial.printf("STATE %s|%s|-|%d\n", st.live ? "CONNECTED" : linked ? "CONNECTING" : "WAITING", miniOnAir() ? "ON AIR" : "-", miniLight);
  else return false;
  miniWake(); return true;
}

void setup() {
  for (size_t i = 0; i < sizeof BUDDY_RGB / 3; i++) miniPal[i] = RGB(BUDDY_RGB[i][0], BUDDY_RGB[i][1], BUDDY_RGB[i][2]);
  miniBegin("buddy", BUDDY_VERSION);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  snprintf(selfName, sizeof selfName, "Claude-%s", miniId); st.self = selfName;
  inBuf = xStreamBufferCreate(8192, 1);
  miniBleBegin(selfName); BLEDevice::setMTU(247);
  BLEDevice::setSecurityCallbacks(new Safe);
  BLESecurity::setCapability(ESP_IO_CAP_OUT); BLESecurity::setPassKey(false); BLESecurity::regenPassKeyOnConnect(true);
  BLESecurity::setAuthenticationMode(true, true, true);
  server = BLEDevice::createServer(); server->setCallbacks(new Link); server->advertiseOnDisconnect(true);
  const char* NUS = "6e400001-b5a3-f393-e0a9-e50e24dcca9e";
  BLEService* sv = server->createService(NUS);
  typedef BLECharacteristic C;
  tx = sv->createCharacteristic("6e400003-b5a3-f393-e0a9-e50e24dcca9e", C::PROPERTY_NOTIFY | C::PROPERTY_READ | C::PROPERTY_READ_ENC | C::PROPERTY_READ_AUTHEN | BLE_GATT_CHR_F_NOTIFY_INDICATE_ENC | BLE_GATT_CHR_F_NOTIFY_INDICATE_AUTHEN);
  C* rx = sv->createCharacteristic("6e400002-b5a3-f393-e0a9-e50e24dcca9e", C::PROPERTY_WRITE | C::PROPERTY_WRITE_NR | C::PROPERTY_WRITE_ENC | C::PROPERTY_WRITE_AUTHEN);
  rx->setCallbacks(new Rx); sv->start(); server->start();
  BLEAdvertising* a = BLEDevice::getAdvertising(); a->addServiceUUID(NUS); a->setScanResponse(true); BLEDevice::startAdvertising();
}

void loop() {
  static uint32_t drawn = 0, sureAt = 0; static bool wait = false, boot = false; static int lx = 0, ly = 0, sx = 0, sy = 0; static bool down = false;
  uint32_t t = millis(); int xs[2], ys[2], n = touchRead(xs, ys);
  listen();
  miniBleWatch(server, linked, secure, conn, 90000);
  st.radio = linked ? (secure ? "connected" : "computer found me") : miniOnAir() ? "bluetooth: on air" : "bluetooth: OFF";
  if (pinNew) { pinNew = false; st.pin = pinNow; st.showPin = pinNow != 0; miniWake(); }
  st.linked = linked && secure;
  if (!st.linked || t - heard > 30000) { st.live = false; st.ask[0] = 0; st.sent = 0; st.running = st.waiting = 0; }
  if (!miniAwake(n)) n = 0;
  bool b = digitalRead(PIN_BOOT) == LOW; if (b && !boot) { miniWake(); st.menu = !st.menu; st.sure = false; } boot = b;
  if (st.sure && t - sureAt > 4000) st.sure = false;
  bool asking = st.live && st.ask[0] && !st.sent && !st.menu;
  if (wait) { if (!n) wait = false; n = 0; }
  if (asking && t - askAt < 700 && n) { wait = true; n = 0; down = false; st.press = 0; }        // a question that pops up under a finger is not answered by it
  if (n) { if (!down) { down = true; sx = xs[0]; sy = ys[0]; } lx = xs[0]; ly = ys[0]; }
  auto side = [](int x, int y) { return y < ASK_Y - 6 ? 0 : x < 82 ? 1 : x > 90 ? 2 : 0; };
  st.press = asking && n && side(sx, sy) == side(lx, ly) ? side(lx, ly) : 0;
  if (!n && down) {                                                                              // the finger let go
    down = false;
    if (asking) { int a = side(sx, sy); if (a && a == side(lx, ly)) answer(a == 2); }
    else if (st.menu) {
      int r = ly < BAR_H ? 3 : ly < 40 ? -1 : (ly - 40) / 60;
      if (r != 2) st.sure = false;
      if (r == 0) miniNextLight(); if (r == 1) miniTurn(); if (r == 3) st.menu = false;
      if (r == 2) { if (st.sure) { forget(); st.menu = st.sure = false; } else { st.sure = true; sureAt = t; } }
    } else if (ly < BAR_H + 8 && sy < BAR_H + 8) st.menu = true;
  }
  miniSerial(line);
  if (!miniDark && t - drawn >= 66) {
    drawn = t; st.light = miniLight; st.pct = -1;
#ifdef MINI_WIFI
    st.pct = wPct; if (wPct >= 0) miniWake();
#endif
    drawBuddy(cv, st, t); lcdPush();
  }
  delay(5);
}
