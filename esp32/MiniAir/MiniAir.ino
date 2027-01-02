// AIR.EXE: the Waveshare ESP32-C6-Touch-LCD-1.47 as an air mouse you point with (error.blue/mini). See ../MiniMouse/README.md.
#define AIR_VERSION "1.1"
#include <BLEDevice.h>
#include <BLEHIDDevice.h>
#include <BLESecurity.h>
#include <MiniBoard.h>
#include <MiniBle.h>
#include "aim.h"
#include "screen.h"

static Aim aim; static Key key; static Glass glass;
static AirView view = {};
static BLEServer* server = nullptr;
static BLECharacteristic *relIn = nullptr, *absIn = nullptr;
static BLEHIDDevice* hid = nullptr;
static volatile bool linked = false, secure = false;
static volatile uint16_t conn = 0;
static volatile uint32_t linkedAt = 0;
static bool asked = false;
static int offAfter = 20, speedSet = 3, battery = -1; static bool glide = false, dark = false;

// report 1: an ordinary mouse (moves, wheel). report 2: a mouse that says where it is on the picture, 0 to 32767
static const uint8_t MAP[] = {
  0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x85, 0x01, 0x09, 0x01, 0xA1, 0x00,
  0x05, 0x09, 0x19, 0x01, 0x29, 0x03, 0x15, 0x00, 0x25, 0x01, 0x95, 0x03, 0x75, 0x01, 0x81, 0x02, 0x95, 0x01, 0x75, 0x05, 0x81, 0x03,
  0x05, 0x01, 0x09, 0x30, 0x09, 0x31, 0x16, 0x01, 0x80, 0x26, 0xFF, 0x7F, 0x75, 0x10, 0x95, 0x02, 0x81, 0x06,
  0x09, 0x38, 0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x01, 0x81, 0x06,
  0x05, 0x0C, 0x0A, 0x38, 0x02, 0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x01, 0x81, 0x06,
  0xC0, 0xC0,
  0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x85, 0x02, 0x09, 0x01, 0xA1, 0x00,
  0x05, 0x09, 0x19, 0x01, 0x29, 0x03, 0x15, 0x00, 0x25, 0x01, 0x95, 0x03, 0x75, 0x01, 0x81, 0x02, 0x95, 0x01, 0x75, 0x05, 0x81, 0x03,
  0x05, 0x01, 0x09, 0x30, 0x09, 0x31, 0x15, 0x00, 0x26, 0xFF, 0x7F, 0x35, 0x00, 0x46, 0xFF, 0x7F, 0x75, 0x10, 0x95, 0x02, 0x81, 0x02,
  0xC0, 0xC0 };

// Bluetooth has a small stock of packets. Leave some for the connection itself: a move that finds too few is skipped, the next one says the same
extern "C" int os_msys_num_free(void);
static bool room() { return os_msys_num_free() > 8; }
static void sendRel(uint8_t b, int x, int y, int w, int p) {
  if (!linked || !secure) return;
  w = constrain(w, -127, 127); p = constrain(p, -127, 127);
  uint8_t r[7] = {b, (uint8_t)x, (uint8_t)(x >> 8), (uint8_t)y, (uint8_t)(y >> 8), (uint8_t)w, (uint8_t)p};
  relIn->setValue(r, 7); relIn->notify();
}
static void sendAbs(uint8_t b, int x, int y) {
  if (!linked || !secure) return;
  uint8_t r[5] = {b, (uint8_t)x, (uint8_t)(x >> 8), (uint8_t)y, (uint8_t)(y >> 8)};
  absIn->setValue(r, 5); absIn->notify();
}
struct Link : BLEServerCallbacks {
  void onConnect(BLEServer*, ble_gap_conn_desc* d) override { conn = d->conn_handle; linked = true; secure = false; linkedAt = millis(); }
  void onDisconnect(BLEServer*) override { linked = secure = false; }
};
struct Safe : BLESecurityCallbacks {
  void onAuthenticationComplete(ble_gap_conn_desc* d, int st) override { secure = st == 0 && d->sec_state.encrypted; Serial.printf("BLE %s\n", secure ? "READY" : "NOT SECURE"); }
};
// What really happened to the connection, for the screen: why it was lost (a Bluetooth code), or why pairing failed
static volatile int lostWhy = 0, pairWhy = 0, lostN = 0;
static struct ble_gap_event_listener ear;
static int hear(struct ble_gap_event* e, void*) {
  if (e->type == BLE_GAP_EVENT_DISCONNECT) { lostWhy = e->disconnect.reason; lostN = lostN + 1; Serial.printf("BLE LOST %d\n", e->disconnect.reason); }
  if (e->type == BLE_GAP_EVENT_ENC_CHANGE) { pairWhy = e->enc_change.status; Serial.printf("BLE ENC %d\n", e->enc_change.status); }
  return 0;
}
// four times a second: ask Bluetooth itself instead of trusting that every message arrived. Connected but not locked after 3 s: ask the computer for it
static void bleTruth(uint32_t t) {
  static uint32_t at = 0; static bool nudged = false; if (t - at < 250) return; at = t;
  ble_gap_conn_desc d; bool found = false;
  for (uint16_t h = 0; h < 4 && !found; h++) if (ble_gap_conn_find(h, &d) == 0) found = true;
  if (!found) { linked = secure = false; nudged = false; return; }
  conn = d.conn_handle; if (!linked) { linkedAt = t; linked = true; }
  secure = d.sec_state.encrypted;
  if (secure) nudged = false; else if (!nudged && t - linkedAt > 3000) { nudged = true; ble_gap_security_initiate(conn); }
}
static void bleStart() {
  miniBleBegin("ERROR AIR");
  BLEDevice::setSecurityCallbacks(new Safe);
  BLESecurity::setCapability(ESP_IO_CAP_NONE);
  BLESecurity::setAuthenticationMode(true, false, true);
  server = BLEDevice::createServer(); server->setCallbacks(new Link); server->advertiseOnDisconnect(true);
  hid = new BLEHIDDevice(server);
  relIn = hid->inputReport(1); absIn = hid->inputReport(2);
  hid->manufacturer(); hid->manufacturer("error.blue");
  hid->pnp(0x02, 0x3A30, 0x4716, 0x0100);
  hid->hidInfo(0x00, 0x02);
  hid->reportMap((uint8_t*)MAP, sizeof MAP);
  hid->setBatteryLevel(battery < 0 ? 100 : battery);
  hid->startServices();
  BLEAdvertising* a = BLEDevice::getAdvertising();
  a->setAppearance(HID_MOUSE); a->addServiceUUID(hid->hidService()->getUUID()); a->setScanResponse(true);
  ble_gap_event_listener_register(&ear, hear, nullptr);
  BLEDevice::startAdvertising();
}

// ---------- the motion sensor (QMI8658), on the wires of the touch chip ----------
static uint8_t imuAt = 0;
static bool qw(uint8_t r, uint8_t v) { Wire.beginTransmission(imuAt); Wire.write(r); Wire.write(v); return Wire.endTransmission() == 0; }
static bool qr(uint8_t r, uint8_t* d, int n) { Wire.beginTransmission(imuAt); Wire.write(r); if (Wire.endTransmission(false) != 0) return false; if (Wire.requestFrom((int)imuAt, n) != n) return false; for (int i = 0; i < n; i++) d[i] = Wire.read(); return true; }
static bool imuBegin() {
  for (uint8_t a : {0x6B, 0x6A}) { imuAt = a; uint8_t w = 0; if (qr(0x00, &w, 1) && w == 0x05) break; imuAt = 0; }
  if (!imuAt) { Serial.println("MOTION NOT FOUND"); return false; }
  qw(0x60, 0xB0); delay(30);
  qw(0x02, 0x40);          // addresses count up, low byte first
  qw(0x03, 0x15);          // accelerometer 4 g, 224 a second
  qw(0x04, 0x55);          // gyroscope 512 degrees a second, 224 a second
  qw(0x06, 0x77);          // both through their low pass filter, at 30 Hz
  qw(0x08, 0x03); delay(60);
  Serial.printf("MOTION OK at %02X\n", imuAt); return true;
}
static bool imuRead(V& g, V& a) {
  uint8_t s = 0, b[12]; if (!qr(0x2E, &s, 1) || !(s & 2) || !qr(0x35, b, 12)) return false;
  float v[6]; for (int i = 0; i < 6; i++) v[i] = (int16_t)(b[i * 2] | b[i * 2 + 1] << 8);
  a = {v[0] / 8192, v[1] / 8192, v[2] / 8192}; g = {v[3] / 64, v[4] / 64, v[5] / 64}; return true;
}

// ---------- settings ----------
static void setSpeed(int s) { static const float SPAN[6] = {0, 48, 40, 32, 25, 19}; speedSet = constrain(s, 1, 5); aim.span = SPAN[speedSet]; }
static void saveFront() { miniPrefs.putFloat("afx", aim.front.x); miniPrefs.putFloat("afy", aim.front.y); miniPrefs.putFloat("afz", aim.front.z); miniPrefs.putBool("afok2", true); }
static void saveBias() { miniPrefs.putFloat("abx", aim.bias.x); miniPrefs.putFloat("aby", aim.bias.y); miniPrefs.putFloat("abz", aim.bias.z); }
static void screenOff() { miniLast = millis() - miniDarkAfter - 1; }
static void setOff(int s) { offAfter = s; miniDarkAfter = s ? s * 1000UL : 0x3FFFFFFF; }
// dark = the panel itself sleeps too, and the chip runs at half speed
static void panel() {
  if (miniDark == dark) return;
  dark = miniDark;
  if (dark) { lcdCmd(0x28); lcdCmd(0x10); }
  else { lcdCmd(0x11); delay(120); lcdCmd(0x29); pushAll = true; }
}
static void readBattery() {          // GPIO 0 sees a third of it
  static uint32_t at = 0; static float mv = 0; if (at && millis() - at < 5000) return; at = millis() | 1;
  float v = analogReadMilliVolts(PIN_BAT) * 3; mv = mv ? mv + (v - mv) * .2f : v;
  int p = mv < 2800 ? -1 : constrain((int)((mv - 3350) / 8), 0, 100);     // 3.35 V empty, 4.15 V full
  if (p != battery) { battery = p; if (hid && p >= 0) hid->setBatteryLevel(p); }
}
static bool line(const char* s) {
  int v;
  if (sscanf(s, "SPEED %d", &v) == 1) { setSpeed(v); miniPrefs.putUChar("aspeed", speedSet); Serial.printf("OK SPEED %d\n", speedSet); }
  else if (!strcmp(s, "SCROLL PHONE") || !strcmp(s, "SCROLL WHEEL")) { glass.natural = s[7] == 'P'; miniPrefs.putBool("natural", glass.natural); Serial.println("OK SCROLL"); }
  else if (!strcmp(s, "POINT") || !strcmp(s, "GLIDE")) { glide = s[0] == 'G'; miniPrefs.putBool("aglide", glide); Serial.println("OK POINTER"); }
  else if (!strcmp(s, "LEARN")) { aim.learnStart(); Serial.println("OK LEARN"); }
  else if (!strcmp(s, "PAIR NEW")) { Serial.println("OK PAIR NEW"); Serial.flush(); miniBleForget(); }
  else if (!strcmp(s, "STATE")) Serial.printf("STATE %s|%d|%s|%d\n", linked ? secure ? "CONNECTED" : "CONNECTING" : "WAITING", speedSet, glass.natural ? "PHONE" : "WHEEL", miniLight);
  else if (!strcmp(s, "AIM")) Serial.printf("FREE %d ", os_msys_num_free()), Serial.printf("AIM x %.2f y %.2f yaw %.1f up %.1f speed %.1f battery %d%% front %.2f %.2f %.2f\n", aim.x, aim.y, aim.yaw, aim.elev, aim.speed, battery, aim.front.x, aim.front.y, aim.front.z);
  else return false;
  miniWake(); return true;
}
static void menuTouch(int n, const int* ys) {
  static int row = -1; static uint32_t sureAt = 0;
  if (view.sure && millis() - sureAt > 4000) view.sure = false;
  if (n) { row = ys[0] < BAR_H ? 6 : (ys[0] - 30) / (ROW_H + 1); return; }
  if (row < 0) return;
  int r = row; row = -1;
  if (r != 5) view.sure = false;
  if (r == 0) { setSpeed(speedSet % 5 + 1); miniPrefs.putUChar("aspeed", speedSet); }
  if (r == 1) { glide = !glide; miniPrefs.putBool("aglide", glide); }
  if (r == 2) { glass.natural = !glass.natural; miniPrefs.putBool("natural", glass.natural); }
  if (r == 3) { setOff(offAfter == 10 ? 20 : offAfter == 20 ? 60 : offAfter == 60 ? 0 : 10); miniPrefs.putInt("aoff", offAfter); }
  if (r == 4) { aim.learnStart(); view.menu = false; }
  if (r == 5) { if (view.sure) miniBleForget(); view.sure = true; sureAt = millis(); }
  if (r >= 6) view.menu = false;
}

void setup() {
  for (size_t i = 0; i < sizeof AIR_RGB / 3; i++) miniPal[i] = RGB(AIR_RGB[i][0], AIR_RGB[i][1], AIR_RGB[i][2]);
  miniBegin("air", AIR_VERSION);
  setSpeed(miniPrefs.getUChar("aspeed", 3)); glass.natural = miniPrefs.getBool("natural", true); glide = miniPrefs.getBool("aglide", false); setOff(miniPrefs.getInt("aoff", 20));
  aim.bias = {miniPrefs.getFloat("abx", 0), miniPrefs.getFloat("aby", 0), miniPrefs.getFloat("abz", 0)};
  aim.known = miniPrefs.getBool("afok2", false); if (aim.known) aim.front = {miniPrefs.getFloat("afx", 0), miniPrefs.getFloat("afy", 1), miniPrefs.getFloat("afz", 0)}; else aim.learnStart();
  pinMode(PIN_BOOT, INPUT_PULLUP); analogSetPinAttenuation(PIN_BAT, ADC_11db);
  view.imu = imuBegin(); readBattery();
  bleStart();
}

static const char* why() {
  static char b[24]; static const int rr = esp_reset_reason();
  if (rr == ESP_RST_BROWNOUT) return "power dipped"; if (rr == ESP_RST_PANIC || rr == ESP_RST_INT_WDT || rr == ESP_RST_TASK_WDT || rr == ESP_RST_WDT) return "it crashed: tell Claude";
  if (pairWhy) { snprintf(b, sizeof b, "pairing: code %d", (int)pairWhy); return b; }
  if (lostN) { snprintf(b, sizeof b, "lost %dx: code %d", (int)lostN, (int)lostWhy); return b; }
  return "";
}
void loop() {
  static uint32_t drawn = 0, lastUs = 0, sent = 0, kt = 0, biasAt = 0; static bool was = false, kd = false, kr = false, wait = false; static uint8_t btn = 0; static int ax = -1, ay = -1; static float rx = 0, ry = 0, ly = 0, le = 0;
  uint32_t t = millis();
  // the glass works in the dark as well: a touch doesn't light the screen, two fingers do
  int xs[2], ys[2], n = touchRead(xs, ys);
  miniAwake(view.menu ? n : 0);
  // the button, without its bouncing
  bool r = digitalRead(PIN_BOOT) == LOW; if (r != kr) { kr = r; kt = t; } if (t - kt > 12) kd = kr;
  // motion
  V g, a;
  if (view.imu && imuRead(g, a)) {
    uint32_t us = micros(); float dt = lastUs ? (us - lastUs) / 1e6f : .0045f; lastUs = us; if (dt > .05f) dt = .05f;
    if (!aim.known && secure) { aim.learnStep(dt, g); miniWake(); if (aim.known) { saveFront(); Serial.println("FRONT LEARNT"); } }
    aim.step(dt, g, a);
    if (aim.biasNew) { aim.biasNew = false; if (t - biasAt > 600000 || !biasAt) { biasAt = t | 1; saveBias(); } }
  }
  if (wait) { if (!n) wait = false; n = 0; }
  if (view.menu) { menuTouch(n, ys); if (!view.menu) wait = n > 0; }
  else {
    static uint32_t st = 0; if (miniFresh || t - st >= 10) { st = t; glass.step(t, n, xs, ys, aim); if (glass.wheel || glass.pan) sendRel(glide ? btn : 0, 0, 0, glass.wheel, glass.pan); }
    if (glass.middle) { glass.middle = false; aim.center(); aim.freeze(); }
    if (glass.toggle) { glass.toggle = false; if (miniDark) miniWake(); else screenOff(); }
    if (glass.menu) { glass.menu = false; miniWake(); view.menu = true; view.sure = false; wait = true; glass.reset(aim); }
  }
  uint8_t now = key.step(t, kd, aim) | glass.out;
  if (was && !linked) { key.reset(aim); glass.reset(aim); }
  if (linked && !was) asked = false;
  was = linked;
  // tell the computer: at most 66 times a second, at once for a button, and nothing at all when nothing changes (your other mouse keeps working)
  if (aim.known || !view.imu) {
    if (glide || !view.imu) {
      float k = 1920 / aim.span; if (!aim.frozen && view.imu) { rx += (aim.yaw - ly) * k; ry -= (aim.elev - le) * k; } ly = aim.yaw; le = aim.elev;
      if (now != btn || (t - sent >= 15 && room() && (fabsf(rx) >= 1 || fabsf(ry) >= 1))) { int x = constrain((int)rx, -3000, 3000), y = constrain((int)ry, -3000, 3000); rx -= x; ry -= y; btn = now; sent = t; sendRel(btn, x, y, 0, 0); }
    } else {
      int x = (int)(aim.x * 32767), y = (int)(aim.y * 32767);
      if (now != btn || (t - sent >= 15 && room() && (abs(x - ax) > 16 || abs(y - ay) > 28))) { ax = x; ay = y; btn = now; sent = t; sendAbs(btn, x, y); }
    }
  }
  if (secure && !asked && t - linkedAt > 2000) { asked = true; server->requestConnParams(conn, 6, 12, 0, 300); }   // as MOUSE.EXE
  bleTruth(t); miniBleWatch(server, linked, secure, conn, 30000);
  miniSerial(line); readBattery();
#ifdef MINI_WIFI
  if (wPct >= 0) miniWake();
#endif
  if (!linked && t < 120000) miniWake();                          // leave the pairing text on
  if (miniDark) view.menu = false;
  panel();
  if (!miniDark && t - drawn >= 45) {
    drawn = t; view.linked = linked && secure; view.half = linked && !secure; view.why = why(); view.glide = glide; view.speed = speedSet; view.offAfter = offAfter; view.bat = battery; view.pct = -1; view.wifi = nullptr;
#ifdef MINI_WIFI
    view.pct = wPct; view.wifi = wOnline ? "ONLINE" : "";
#endif
    drawAir(cv, aim, glass, btn, view); lcdPush();
  }
  delay(miniDark ? 2 : 1);
}
