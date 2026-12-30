// MOUSE.EXE: the Waveshare ESP32-C6-Touch-LCD-1.47 as a Bluetooth LE touch mouse (error.blue/mini). See README.md.
#define MOUSE_VERSION "1.1"
#include <BLEDevice.h>
#include <BLEHIDDevice.h>
#include <BLESecurity.h>
#include <MiniBoard.h>
#include <MiniBle.h>
#include "gestures.h"
#include "screen.h"

static TouchMouse tm;
static MouseView view = {};
static BLEServer* server = nullptr;
static BLECharacteristic* input = nullptr;
static BLEHIDDevice* hid = nullptr;
static volatile bool linked = false, secure = false;
static volatile uint16_t conn = 0;
static volatile uint32_t linkedAt = 0;
static bool asked = false;

static const uint8_t MAP[] = {
  0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x85, 0x01, 0x09, 0x01, 0xA1, 0x00,
  0x05, 0x09, 0x19, 0x01, 0x29, 0x03, 0x15, 0x00, 0x25, 0x01, 0x95, 0x03, 0x75, 0x01, 0x81, 0x02,   // three buttons
  0x95, 0x01, 0x75, 0x05, 0x81, 0x03,
  0x05, 0x01, 0x09, 0x30, 0x09, 0x31, 0x16, 0x01, 0x80, 0x26, 0xFF, 0x7F, 0x75, 0x10, 0x95, 0x02, 0x81, 0x06,   // x, y
  0x09, 0x38, 0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x01, 0x81, 0x06,                            // wheel
  0x05, 0x0C, 0x0A, 0x38, 0x02, 0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x01, 0x81, 0x06,          // sideways
  0xC0, 0xC0 };

static void sendReport(uint8_t b, int x, int y, int w, int p) {
  if (!linked || !secure) return;
  x = constrain(x, -32767, 32767); y = constrain(y, -32767, 32767); w = constrain(w, -127, 127); p = constrain(p, -127, 127);
  uint8_t r[7] = {b, (uint8_t)x, (uint8_t)(x >> 8), (uint8_t)y, (uint8_t)(y >> 8), (uint8_t)w, (uint8_t)p};
  input->setValue(r, 7); input->notify();
}
struct Link : BLEServerCallbacks {
  void onConnect(BLEServer*, ble_gap_conn_desc* d) override { conn = d->conn_handle; linked = true; secure = false; linkedAt = millis(); }
  void onDisconnect(BLEServer*) override { linked = secure = false; }
};
struct Safe : BLESecurityCallbacks {
  void onAuthenticationComplete(ble_gap_conn_desc* d, int st) override { secure = st == 0 && d->sec_state.encrypted; Serial.printf("BLE %s\n", secure ? "READY" : "NOT SECURE"); }
};
static void forget() { miniBleForget(); }                    // starts the board again

static void bleStart() {
  miniBleBegin("ERROR MOUSE");
  BLEDevice::setSecurityCallbacks(new Safe);
  BLESecurity::setCapability(ESP_IO_CAP_NONE);
  BLESecurity::setAuthenticationMode(true, false, true);
  server = BLEDevice::createServer(); server->setCallbacks(new Link); server->advertiseOnDisconnect(true);
  hid = new BLEHIDDevice(server);
  input = hid->inputReport(1);
  hid->manufacturer(); hid->manufacturer("error.blue");
  hid->pnp(0x02, 0x3A30, 0x4715, 0x0100);            // (the library sends the high byte first: this is Espressif's 0x303A)
  hid->hidInfo(0x00, 0x02);
  hid->reportMap((uint8_t*)MAP, sizeof MAP);
  hid->setBatteryLevel(100);
  hid->startServices();
  BLEAdvertising* a = BLEDevice::getAdvertising();
  a->setAppearance(HID_MOUSE); a->addServiceUUID(hid->hidService()->getUUID()); a->setScanResponse(true);
  BLEDevice::startAdvertising();
}

static bool line(const char* s) {
  int v;
  if (sscanf(s, "SPEED %d", &v) == 1) { tm.speed = constrain(v, 1, 5); miniPrefs.putUChar("speed", tm.speed); Serial.printf("OK SPEED %d\n", tm.speed); }
  else if (!strcmp(s, "SCROLL PHONE") || !strcmp(s, "SCROLL WHEEL")) { tm.natural = s[7] == 'P'; miniPrefs.putBool("natural", tm.natural); Serial.println("OK SCROLL"); }
  else if (!strcmp(s, "PAIR NEW")) { Serial.println("OK PAIR NEW"); Serial.flush(); forget(); }
  else if (!strcmp(s, "STATE")) Serial.printf("STATE %s|%d|%s|%d\n", linked ? secure ? "CONNECTED" : "CONNECTING" : "WAITING", tm.speed, tm.natural ? "PHONE" : "WHEEL", miniLight);
  else return false;
  miniWake(); return true;
}

void setup() {
  for (size_t i = 0; i < sizeof MOUSE_RGB / 3; i++) miniPal[i] = RGB(MOUSE_RGB[i][0], MOUSE_RGB[i][1], MOUSE_RGB[i][2]);
  miniBegin("mouse", MOUSE_VERSION);
  tm.report = sendReport; tm.speed = miniPrefs.getUChar("speed", 3); tm.natural = miniPrefs.getBool("natural", true);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  bleStart();
}

static void menuTouch(int n, const int* xs, const int* ys) {     // a row does its thing when the finger lets go of it
  static int row = -1; static uint32_t sureAt = 0;
  if (view.sure && millis() - sureAt > 4000) view.sure = false;
  if (n) { row = ys[0] < BAR_H ? 5 : (ys[0] - 32) / 47; return; }
  if (row < 0) return;
  int r = row; row = -1;
  if (r != 4) view.sure = false;
  if (r == 0) { tm.speed = tm.speed % 5 + 1; miniPrefs.putUChar("speed", tm.speed); }
  if (r == 1) { tm.natural = !tm.natural; miniPrefs.putBool("natural", tm.natural); }
  if (r == 2) miniNextLight();
  if (r == 3) miniTurn();
  if (r == 4) { if (view.sure) { forget(); view.sure = view.menu = false; } else { view.sure = true; sureAt = millis(); } }
  if (r >= 5) view.menu = false;
}

void loop() {
  static uint32_t drawn = 0, tuned = 0; static bool wait = false, was = false, boot = false;
  uint32_t t = millis();
  int xs[2], ys[2], n = touchRead(xs, ys);
  if (!miniAwake(n)) n = 0;
  bool b = digitalRead(PIN_BOOT) == LOW;                          // BOOT: the settings too
  if (b && !boot) { miniWake(); view.menu = !view.menu; view.sure = false; tm.reset(); sendReport(0, 0, 0, 0, 0); }
  boot = b;
  if (wait) { if (!n) wait = false; n = 0; }                      // (the finger that opened or closed the menu has to let go first)
  if (view.menu) { menuTouch(n, xs, ys); if (!view.menu) wait = n > 0; }
  else { static uint32_t st = 0; if (miniFresh || t - st >= 10) { st = t; tm.step(t, n, xs, ys); }   // (speed needs whole samples)
    if (tm.barTap) { tm.barTap = false; view.menu = true; view.sure = false; } }
  if (was && !linked) tm.reset();
  if (linked && !was) asked = false;
  was = linked;
  if (secure && !asked && t - linkedAt > 2000) { asked = true; server->requestConnParams(conn, 6, 12, 0, 300); }   // 7.5 to 15 ms: smooth
  miniBleWatch(server, linked, secure, conn, 60000);
  miniSerial(line);
  if (!miniDark && t - drawn >= (n || view.pct >= 0 ? 33 : 80)) {
    drawn = t; view.linked = linked && secure; view.light = miniLight; view.pct = -1; view.wifi = nullptr;
#ifdef MINI_WIFI
    view.pct = wPct; view.wifi = wOnline ? "ONLINE" : "";
    if (wPct >= 0) miniWake();
#endif
    drawMouse(cv, tm, view); lcdPush();
  }
  delay(n ? 1 : 4);
}
