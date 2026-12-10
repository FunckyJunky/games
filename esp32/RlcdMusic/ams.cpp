#include "ams.h"
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <NimBLEHIDDevice.h>
#include <string.h>

// Apple Media Service (developer.apple.com: "Apple Media Service Reference")
static const char* AMS_SVC = "89D3502B-0F36-433A-8EF4-C502AD55F8DC";
static const char* AMS_RC = "9B3C81D8-57B1-4A8A-B8DF-0E56F7CA51C2";  // Remote Command
static const char* AMS_EU = "2F7CABCE-808D-411F-9A0C-BB92BA96C102";  // Entity Update
static const char* AMS_EA = "C6B2F38C-23AB-46D8-A6AB-A3A870BBD5D7";  // Entity Attribute
enum { ENT_PLAYER = 0, ENT_QUEUE = 1, ENT_TRACK = 2 };
enum { PL_NAME = 0, PL_PLAYBACK = 1, PL_VOLUME = 2 };
enum { TR_ARTIST = 0, TR_ALBUM = 1, TR_TITLE = 2, TR_DURATION = 3 };

namespace ams {

static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static Track cur;
static float elapsedBase = 0, rate = 1;
static uint32_t elapsedAt = 0;

static NimBLEServer* server = nullptr;
static volatile uint16_t conn = BLE_HS_CONN_HANDLE_NONE;
static volatile bool needSecure = false, needDiscover = false, noAms = false;
static volatile uint32_t connectedAt = 0;
static NimBLERemoteCharacteristic *rcChr = nullptr, *euChr = nullptr, *eaChr = nullptr;
static volatile uint8_t fetchEnt = 255, fetchAtt = 255;  // a value that came cut short, to read in full

// The board is also a Bluetooth media remote (HID consumer control). That is what makes an iPhone list it in
// Settings > Bluetooth (it only shows accessories with a profile it knows), and it gives play/pause/next/back/volume
// keys even before the media service is found.
static NimBLEHIDDevice* hid = nullptr;
static NimBLECharacteristic* keys = nullptr;
static uint8_t REPORT_MAP[] = {
  0x05, 0x0C,  // Usage Page (Consumer)
  0x09, 0x01,  // Usage (Consumer Control)
  0xA1, 0x01,  // Collection (Application)
  0x85, 0x01,  //   Report ID (1)
  0x15, 0x00,  //   Logical Minimum (0)
  0x25, 0x01,  //   Logical Maximum (1)
  0x75, 0x01,  //   Report Size (1)
  0x95, 0x08,  //   Report Count (8)
  0x09, 0xCD,  //   bit 0 Play/Pause
  0x09, 0xB5,  //   bit 1 Scan Next Track
  0x09, 0xB6,  //   bit 2 Scan Previous Track
  0x09, 0xE9,  //   bit 3 Volume Increment
  0x09, 0xEA,  //   bit 4 Volume Decrement
  0x09, 0xE2,  //   bit 5 Mute
  0x09, 0xB7,  //   bit 6 Stop
  0x09, 0xB0,  //   bit 7 Play
  0x81, 0x02,  //   Input (Data, Variable, Absolute)
  0xC0         // End Collection
};

static void copyStr(char* dst, size_t cap, const char* v, size_t n) {
  if (n >= cap) n = cap - 1;
  memcpy(dst, v, n);
  dst[n] = 0;
}

static void apply(uint8_t ent, uint8_t att, const char* v, size_t n) {
  char tmp[48];
  copyStr(tmp, sizeof tmp, v, n);
  portENTER_CRITICAL(&mux);
  if (ent == ENT_PLAYER) {
    if (att == PL_NAME) copyStr(cur.app, sizeof cur.app, v, n);
    else if (att == PL_PLAYBACK) {  // "state,rate,elapsed": state 0 paused, 1 playing, 2 rewinding, 3 fast forward
      int state = atoi(tmp);
      const char* c1 = strchr(tmp, ',');
      const char* c2 = c1 ? strchr(c1 + 1, ',') : nullptr;
      rate = c1 ? atof(c1 + 1) : 1.0f;
      elapsedBase = c2 ? atof(c2 + 1) : 0;
      elapsedAt = millis();
      cur.playing = state == 1 || state == 3 || (state != 0 && rate > 0);
      if (!cur.playing) rate = 0;
    } else if (att == PL_VOLUME) cur.volume = atof(tmp);
  } else if (ent == ENT_TRACK) {
    if (att == TR_ARTIST) copyStr(cur.artist, sizeof cur.artist, v, n);
    else if (att == TR_ALBUM) copyStr(cur.album, sizeof cur.album, v, n);
    else if (att == TR_TITLE) {
      char t[sizeof cur.title];
      copyStr(t, sizeof t, v, n);
      if (strcmp(t, cur.title)) {
        strcpy(cur.title, t);
        cur.changes++;
        elapsedBase = 0;
        elapsedAt = millis();
      }
    } else if (att == TR_DURATION) cur.duration = atof(tmp);
  }
  portEXIT_CRITICAL(&mux);
}

static void onUpdate(NimBLERemoteCharacteristic*, uint8_t* d, size_t n, bool) {
  if (n < 3) return;
  if (d[2] & 1) { fetchEnt = d[0]; fetchAtt = d[1]; }  // truncated: read the whole thing later
  apply(d[0], d[1], (const char*)d + 3, n - 3);
}

class ServerCb : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer*, NimBLEConnInfo& ci) override {
    conn = ci.getConnHandle();
    connectedAt = millis();
    noAms = false;
    portENTER_CRITICAL(&mux);
    cur.link = 1;
    portEXIT_CRITICAL(&mux);
    needSecure = true;
  }
  void onDisconnect(NimBLEServer*, NimBLEConnInfo&, int) override {
    conn = BLE_HS_CONN_HANDLE_NONE;
    rcChr = euChr = eaChr = nullptr;
    needSecure = needDiscover = false;
    portENTER_CRITICAL(&mux);
    cur.link = 0;
    cur.playing = false;
    portEXIT_CRITICAL(&mux);
    NimBLEDevice::startAdvertising();
  }
  void onAuthenticationComplete(NimBLEConnInfo& ci) override {
    if (ci.isEncrypted()) needDiscover = true;
  }
};

static void discover() {
  uint16_t h = conn;
  if (h == BLE_HS_CONN_HANDLE_NONE || !server) return;
  NimBLEClient* c = server->getClient(h);
  if (!c) return;
  NimBLERemoteService* svc = c->getService(AMS_SVC);
  if (!svc) { noAms = true; Serial.println("AMS: the phone has no Apple Media Service (iPhone only)"); return; }
  rcChr = svc->getCharacteristic(AMS_RC);
  euChr = svc->getCharacteristic(AMS_EU);
  eaChr = svc->getCharacteristic(AMS_EA);
  if (!euChr) return;
  if (!euChr->subscribe(true, onUpdate, true)) { Serial.println("AMS: subscribe failed"); return; }
  if (rcChr) rcChr->subscribe(true, nullptr, true);  // the phone wants this before it takes commands
  const uint8_t pl[] = {ENT_PLAYER, PL_NAME, PL_PLAYBACK, PL_VOLUME};
  const uint8_t tr[] = {ENT_TRACK, TR_ARTIST, TR_ALBUM, TR_TITLE, TR_DURATION};
  euChr->writeValue(pl, sizeof pl, true);
  euChr->writeValue(tr, sizeof tr, true);
  // the phone's name (Generic Access > Device Name)
  if (NimBLERemoteService* ga = c->getService(NimBLEUUID((uint16_t)0x1800)))
    if (NimBLERemoteCharacteristic* dn = ga->getCharacteristic(NimBLEUUID((uint16_t)0x2A00))) {
      std::string name = dn->readValue();
      portENTER_CRITICAL(&mux);
      copyStr(cur.phone, sizeof cur.phone, name.data(), name.size());
      portEXIT_CRITICAL(&mux);
    }
  portENTER_CRITICAL(&mux);
  cur.link = 2;
  portEXIT_CRITICAL(&mux);
  Serial.println("AMS: ready");
}

static void fetch() {
  uint8_t e = fetchEnt, a = fetchAtt;
  fetchEnt = fetchAtt = 255;
  if (!eaChr || conn == BLE_HS_CONN_HANDLE_NONE) return;
  const uint8_t q[] = {e, a};
  if (!eaChr->writeValue(q, sizeof q, true)) return;
  std::string v = eaChr->readValue();
  apply(e, a, v.data(), v.size());
}

static void worker(void*) {
  for (;;) {
    if (needSecure) {
      needSecure = false;
      // pairing from the iPhone's settings starts it from the phone; anything else (a BLE app) we start ourselves
      vTaskDelay(pdMS_TO_TICKS(1500));
      uint16_t h = conn;
      if (h != BLE_HS_CONN_HANDLE_NONE && server && !server->getPeerInfoByHandle(h).isEncrypted()) NimBLEDevice::startSecurity(h);
    }
    if (needDiscover) {
      needDiscover = false;
      vTaskDelay(pdMS_TO_TICKS(300));
      discover();
    }
    // some phones encrypt without telling us again: look for the service anyway after a while
    if (conn != BLE_HS_CONN_HANDLE_NONE && !euChr && !noAms && connectedAt && millis() - connectedAt > 12000) {
      connectedAt = millis();
      discover();
    }
    if (fetchEnt != 255) fetch();
    vTaskDelay(pdMS_TO_TICKS(40));
  }
}

void begin(const char* name) {
  NimBLEDevice::init(name);
  NimBLEDevice::setPower(9);
  NimBLEDevice::setSecurityAuth(true, false, true);  // bond, no PIN, secure connections
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);
  server = NimBLEDevice::createServer();
  server->setCallbacks(new ServerCb());
  server->advertiseOnDisconnect(true);

  hid = new NimBLEHIDDevice(server);
  hid->setManufacturer("error.blue");
  hid->setPnp(0x02, 0x303A, 0x4D55, 0x0100);  // USB vendor id source; Espressif's vendor id
  hid->setHidInfo(0x00, 0x01);
  hid->setReportMap(REPORT_MAP, sizeof REPORT_MAP);
  keys = hid->getInputReport(1);
  hid->setBatteryLevel(100);
  server->start();

  NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
  NimBLEAdvertisementData ad, sr;
  ad.setFlags(BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP);
  ad.setAppearance(0x03C0);                       // HID device
  ad.addServiceUUID(NimBLEUUID((uint16_t)0x1812));  // HID: the iPhone lists it in Settings > Bluetooth
  ad.setName(name);
  // scan response: the name again and "please give me Apple Media Service" (128-bit solicitation, AD type 0x15)
  uint8_t sol[18] = {17, 0x15};
  NimBLEUUID u(AMS_SVC);
  memcpy(sol + 2, u.getValue(), 16);
  sr.setName(name);
  sr.addData(sol, sizeof sol);
  adv->enableScanResponse(true);
  adv->setAdvertisementData(ad);
  adv->setScanResponseData(sr);
  adv->start();
  xTaskCreatePinnedToCore(worker, "ams", 6144, nullptr, 1, nullptr, 0);
}

void snapshot(Track& out) {
  portENTER_CRITICAL(&mux);
  out = cur;
  float e = elapsedBase + (cur.playing ? rate * (millis() - elapsedAt) / 1000.0f : 0);
  portEXIT_CRITICAL(&mux);
  if (out.duration > 0 && e > out.duration) e = out.duration;
  out.elapsed = e;
}

// a media key through the HID side: press, then let go
static bool mediaKey(Cmd c) {
  static const uint8_t BIT[] = {0x80, 0x01, 0x01, 0x02, 0x04, 0x08, 0x10};  // PLAY, PAUSE(=play/pause), TOGGLE, NEXT, PREV, VOL+, VOL-
  if (!keys || conn == BLE_HS_CONN_HANDLE_NONE || (uint8_t)c >= sizeof BIT) return false;
  uint8_t down = BIT[c], up = 0;
  keys->setValue(&down, 1);
  keys->notify();
  delay(40);
  keys->setValue(&up, 1);
  keys->notify();
  return true;
}

bool command(Cmd c) {
  if (conn == BLE_HS_CONN_HANDLE_NONE) return false;
  if (rcChr) {
    uint8_t b = (uint8_t)c;
    if (rcChr->writeValue(&b, 1, true)) return true;
  }
  return mediaKey(c);
}

void forget() {
  if (conn != BLE_HS_CONN_HANDLE_NONE && server) server->disconnect(conn);
  NimBLEDevice::deleteAllBonds();
  portENTER_CRITICAL(&mux);
  Track blank;
  cur = blank;
  portEXIT_CRITICAL(&mux);
}

const char* status() {
  if (conn == BLE_HS_CONN_HANDLE_NONE) return "WAIT";
  if (noAms) return "NO-AMS";
  return euChr ? "READY" : "PAIRING";
}

void setBattery(uint8_t pct) {
  if (hid) hid->setBatteryLevel(pct > 100 ? 100 : pct, true);
}

}  // namespace ams
