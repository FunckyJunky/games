#include "ble.h"
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <NimBLEHIDDevice.h>
#include <esp_mac.h>
#include <string.h>
#include "ancsproto.h"
#include "inbox.h"

// Apple Notification Center Service (developer.apple.com: "Apple Notification Center Service (ANCS) Specification")
static const char* ANCS_SVC = "7905F431-B5CE-4E99-A40F-4B1E122D00D0";
static const char* ANCS_NS = "9FBF120D-6301-42D9-8C58-25E699A21DBD";  // Notification Source: 8-byte events
static const char* ANCS_CP = "69D1D8F3-45E1-49A8-9821-9BBDFDAAD9D9";  // Control Point: our requests
static const char* ANCS_DS = "22EAC6E9-24D6-4BB5-BE44-B36ACE7C7BFB";  // Data Source: the answers
enum { EV_ADDED = 0, EV_MODIFIED = 1, EV_REMOVED = 2 };
using ancsp::CMD_NOTE;
using ancsp::CMD_APP;
using ancsp::CMD_NONE;

namespace ancs {

static NimBLEServer* server = nullptr;
static bool shareAir = false;
static volatile uint16_t conn = BLE_HS_CONN_HANDLE_NONE;
static volatile bool needSecure = false, needDiscover = false, noAncs = false, ready = false, amsOk = false;
static volatile int amsTries = 0;
static volatile uint32_t amsAt = 0;
static volatile uint32_t connectedAt = 0, lookedAt = 0;
static volatile int looks = 0;
static NimBLERemoteCharacteristic *cpChr = nullptr, *nsChr = nullptr, *dsChr = nullptr;
static char phone[32] = "";
static volatile int phoneBat = -1;
static volatile uint32_t events = 0;

static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

// ---------------------------------------------------------------- queues (the Bluetooth task fills, the worker empties)

static uint32_t fetchQ[160];
static int fqN = 0;
struct Act { uint32_t uid; bool pos; };
static Act actQ[8];
static int aqN = 0;
static char appQ[6][64];
static int apN = 0;

static void fqRemove(uint32_t uid) {
  for (int i = 0; i < fqN; i++)
    if (fetchQ[i] == uid) { memmove(&fetchQ[i], &fetchQ[i + 1], (fqN - i - 1) * sizeof(uint32_t)); fqN--; i--; }
}
static void fqPush(uint32_t uid, bool front) {
  fqRemove(uid);
  if (fqN == (int)(sizeof fetchQ / sizeof fetchQ[0])) fqN--;  // full: the last (oldest pre-existing) goes
  if (front) { memmove(&fetchQ[1], &fetchQ[0], fqN * sizeof(uint32_t)); fetchQ[0] = uid; }
  else fetchQ[fqN] = uid;
  fqN++;
}
static void queuesClear() {
  portENTER_CRITICAL(&mux);
  fqN = aqN = apN = 0;
  portEXIT_CRITICAL(&mux);
}

// ---------------------------------------------------------------- the phone's clock and battery

static PhoneTime ptime;
static volatile bool ptimeNew = false;
static int tzQuarter = -128, dstCode = 255;

static void onTime(NimBLERemoteCharacteristic*, uint8_t* d, size_t n, bool) {
  if (n < 7) return;
  PhoneTime t;
  t.year = d[0] | (d[1] << 8);
  t.mon = d[2]; t.day = d[3]; t.hh = d[4]; t.mm = d[5]; t.ss = d[6];
  if (t.year < 2020 || t.mon < 1 || t.mon > 12 || t.day < 1 || t.day > 31 || t.hh > 23 || t.mm > 59 || t.ss > 59) return;
  t.hasOffset = tzQuarter != -128;
  int dst = dstCode == 2 ? 30 : dstCode == 4 ? 60 : dstCode == 8 ? 120 : 0;
  t.offsetMin = t.hasOffset ? tzQuarter * 15 + dst : 0;
  portENTER_CRITICAL(&mux);
  ptime = t;
  ptimeNew = true;
  portEXIT_CRITICAL(&mux);
}

static void onBattery(NimBLERemoteCharacteristic*, uint8_t* d, size_t n, bool) {
  if (n >= 1 && d[0] <= 100) phoneBat = d[0];
}

// ---------------------------------------------------------------- notification events

static void onSource(NimBLERemoteCharacteristic*, uint8_t* d, size_t n, bool) {
  ancsp::Event e;
  if (!ancsp::event(d, n, e)) return;
  events++;
  if (e.id == EV_REMOVED) {
    portENTER_CRITICAL(&mux);
    fqRemove(e.uid);
    portEXIT_CRITICAL(&mux);
    inbox::removed(e.uid);
    return;
  }
  inbox::added(e.uid, e.cat, e.flags);
  portENTER_CRITICAL(&mux);
  fqPush(e.uid, !(e.flags & NF_PREEXISTING));  // new ones jump the queue of the ones that were already there
  portEXIT_CRITICAL(&mux);
}

// ---------------------------------------------------------------- answers (Data Source), put together from pieces

static uint8_t ds[1400];
static volatile size_t dsLen = 0;
static volatile uint8_t pendCmd = CMD_NONE;
static volatile uint32_t pendUid = 0, pendAt = 0;
static char pendApp[64];

static void str(char* out, size_t cap, const uint8_t* v, size_t n) {
  if (n >= cap) {
    n = cap - 1;
    while (n > 0 && (v[n] & 0xC0) == 0x80) n--;
  }
  memcpy(out, v, n);
  out[n] = 0;
}

// a whole answer? (then it is used and true comes back)
static bool parse(bool lenient = false) {
  static ancsp::Answer a;
  int r = ancsp::parse(ds, dsLen, pendCmd, a, lenient);
  if (r < 0) { dsLen = 0; return false; }  // something we did not ask for
  if (r == 0) return false;
  if (a.cmd == CMD_NOTE && a.uid == pendUid) {
    using namespace ancsp;
    inbox::filled(a.uid, a.f[F_APP], a.f[F_TITLE], a.f[F_SUB], a.f[F_MSG], a.f[F_DATE], a.f[F_POS], a.f[F_NEG]);
    if (a.f[F_APP][0] && !inbox::knowsApp(a.f[F_APP])) {
      portENTER_CRITICAL(&mux);
      bool dup = false;
      for (int i = 0; i < apN; i++) dup |= !strcmp(appQ[i], a.f[F_APP]);
      if (!dup && apN < 6) strlcpy(appQ[apN++], a.f[F_APP], 64);
      portEXIT_CRITICAL(&mux);
    }
  } else if (a.cmd == CMD_APP) {
    inbox::appName(a.app, a.name);
  }
  return true;
}

static void onData(NimBLERemoteCharacteristic*, uint8_t* d, size_t n, bool) {
  if (pendCmd == CMD_NONE) return;
  size_t room = sizeof ds - dsLen;
  if (n > room) n = room;
  memcpy(ds + dsLen, d, n);
  dsLen += n;
  if (parse()) { dsLen = 0; pendCmd = CMD_NONE; }
}

// ---------------------------------------------------------------- the connection

static NimBLEHIDDevice* hid = nullptr;
static uint8_t REPORT_MAP[] = {  // a media remote (Consumer Control): what makes the iPhone list the board
  0x05, 0x0C, 0x09, 0x01, 0xA1, 0x01, 0x85, 0x01, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x08,
  0x09, 0xCD, 0x09, 0xB5, 0x09, 0xB6, 0x09, 0xE9, 0x09, 0xEA, 0x09, 0xE2, 0x09, 0xB7, 0x09, 0xB0,
  0x81, 0x02, 0xC0};

static void dropLink() {
  cpChr = nsChr = dsChr = nullptr;
  ready = false;
  pendCmd = CMD_NONE;
  dsLen = 0;
  queuesClear();
}

class ServerCb : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer* s, NimBLEConnInfo& ci) override {
    conn = ci.getConnHandle();
    connectedAt = millis();
    noAncs = false;
    looks = 0;
    needSecure = true;
    amsOk = false; amsTries = 0; amsAt = 0;
    musOnConnect(s->getClient(ci));
    // a slower beat for the link (45-75 ms, not the iPhone's 15-30): notifications and song names need little, and on
    // the C3 one radio does both Bluetooth and WiFi
    if (shareAir) s->updateConnParams(ci.getConnHandle(), 36, 60, 0, 500);
  }
  void onDisconnect(NimBLEServer*, NimBLEConnInfo&, int) override {
    conn = BLE_HS_CONN_HANDLE_NONE;
    amsOk = false;
    musOnDisconnect();
    needSecure = needDiscover = false;
    noAncs = false;
    phoneBat = -1;
    dropLink();
    NimBLEDevice::startAdvertising();
  }
  void onAuthenticationComplete(NimBLEConnInfo& ci) override {
    if (ci.isEncrypted()) needDiscover = true;
  }
};

static void discover(bool refresh) {
  uint16_t h = conn;
  if (h == BLE_HS_CONN_HANDLE_NONE || !server) return;
  NimBLEClient* c = server->getClient(h);
  if (!c) return;
  looks++;
  lookedAt = millis();
  if (refresh) c->discoverAttributes();
  NimBLERemoteService* svc = c->getService(ANCS_SVC);
  if (!svc) {
    noAncs = true;
    if (!amsOk) amsAt = millis() + 300;              // the music may still be there
    Serial.println("ANCS: not offered (yet): iPhone Settings > Bluetooth > (i) next to this board > Share System Notifications");
    return;
  }
  NimBLERemoteCharacteristic* ns = svc->getCharacteristic(ANCS_NS);
  NimBLERemoteCharacteristic* cp = svc->getCharacteristic(ANCS_CP);
  NimBLERemoteCharacteristic* dsc = svc->getCharacteristic(ANCS_DS);
  if (!ns || !cp || !dsc) { noAncs = true; return; }
  // the phone's name, clock and battery first (the notifications come in a rush after subscribing)
  if (NimBLERemoteService* ga = c->getService(NimBLEUUID((uint16_t)0x1800)))
    if (NimBLERemoteCharacteristic* dn = ga->getCharacteristic(NimBLEUUID((uint16_t)0x2A00))) {
      NimBLEAttValue v = dn->readValue();
      str(phone, sizeof phone, v.data(), v.size());
    }
  if (NimBLERemoteService* cts = c->getService(NimBLEUUID((uint16_t)0x1805))) {
    if (NimBLERemoteCharacteristic* lti = cts->getCharacteristic(NimBLEUUID((uint16_t)0x2A0F))) {
      NimBLEAttValue v = lti->readValue();
      if (v.size() >= 2) { tzQuarter = (int8_t)v.data()[0]; dstCode = v.data()[1]; }
    }
    if (NimBLERemoteCharacteristic* ct = cts->getCharacteristic(NimBLEUUID((uint16_t)0x2A2B))) {
      NimBLEAttValue v = ct->readValue();
      onTime(ct, (uint8_t*)v.data(), v.size(), false);
      if (ct->canNotify()) ct->subscribe(true, onTime, true);
    }
  }
  if (NimBLERemoteService* bs = c->getService(NimBLEUUID((uint16_t)0x180F)))
    if (NimBLERemoteCharacteristic* bl = bs->getCharacteristic(NimBLEUUID((uint16_t)0x2A19))) {
      NimBLEAttValue v = bl->readValue();
      if (v.size()) onBattery(bl, (uint8_t*)v.data(), v.size(), false);
      if (bl->canNotify()) bl->subscribe(true, onBattery, true);
    }
  // a new connection: the phone numbers its notifications afresh and sends them all again
  inbox::clear();
  queuesClear();
  dsLen = 0;
  pendCmd = CMD_NONE;
  cpChr = cp;
  dsChr = dsc;
  nsChr = ns;
  if (!dsc->subscribe(true, onData, true) || !ns->subscribe(true, onSource, true)) {
    Serial.println("ANCS: the phone said no (tap Allow when it asks, or turn on Share System Notifications)");
    noAncs = true;
    cpChr = dsChr = nsChr = nullptr;
    return;
  }
  noAncs = false;
  ready = true;
  Serial.printf("ANCS: ready (%s)\n", phone);
  amsAt = millis() + 300;                           // then the music service
}

static bool writeCp(const uint8_t* b, size_t n) {
  NimBLERemoteCharacteristic* cp = cpChr;
  return cp && conn != BLE_HS_CONN_HANDLE_NONE && cp->writeValue(b, n, true);
}

static void work() {
  if (!ready) return;
  if (pendCmd != CMD_NONE) {
    if (millis() - pendAt < 1500) return;
    // no (whole) answer: take what came, if anything
    bool used = pendCmd == CMD_NOTE && dsLen > 5 && parse(true);
    Serial.printf("ANCS: %s answer for %u\n", used ? "part of an" : "no", (unsigned)pendUid);
    pendCmd = CMD_NONE;
    dsLen = 0;
  }
  // 1. actions (answer, decline, clear)
  Act a;
  bool haveAct = false;
  portENTER_CRITICAL(&mux);
  if (aqN) { a = actQ[0]; memmove(&actQ[0], &actQ[1], (--aqN) * sizeof(Act)); haveAct = true; }
  portEXIT_CRITICAL(&mux);
  if (haveAct) {
    uint8_t b[8];
    bool ok = writeCp(b, ancsp::action(b, a.uid, a.pos));
    Serial.printf("ANCS: %s %u %s\n", a.pos ? "positive" : "negative", (unsigned)a.uid, ok ? "OK" : "refused");
    return;
  }
  // 2. an app's name
  bool haveApp = false;
  portENTER_CRITICAL(&mux);
  if (apN) { strlcpy(pendApp, appQ[0], sizeof pendApp); memmove(&appQ[0], &appQ[1], (--apN) * sizeof appQ[0]); haveApp = true; }
  portEXIT_CRITICAL(&mux);
  if (haveApp) {
    uint8_t b[80];
    size_t L = ancsp::askApp(b, sizeof b, pendApp);
    dsLen = 0;
    pendCmd = CMD_APP;
    pendAt = millis();
    if (!L || !writeCp(b, L)) pendCmd = CMD_NONE;
    return;
  }
  // 3. the next notification's text
  uint32_t uid = 0;
  portENTER_CRITICAL(&mux);
  if (fqN) { uid = fetchQ[0]; memmove(&fetchQ[0], &fetchQ[1], (--fqN) * sizeof(uint32_t)); }
  portEXIT_CRITICAL(&mux);
  if (!uid || !inbox::has(uid)) return;
  uint8_t b[32];
  size_t n = ancsp::askNote(b, uid);
  dsLen = 0;
  pendUid = uid;
  pendCmd = CMD_NOTE;
  pendAt = millis();
  if (!writeCp(b, n)) pendCmd = CMD_NONE;  // gone already
}

static void worker(void*) {
  for (;;) {
    if (needSecure) {
      needSecure = false;
      vTaskDelay(pdMS_TO_TICKS(1500));
      uint16_t h = conn;
      if (h != BLE_HS_CONN_HANDLE_NONE && server && !server->getPeerInfoByHandle(h).isEncrypted()) NimBLEDevice::startSecurity(h);
    }
    if (needDiscover) {
      needDiscover = false;
      vTaskDelay(pdMS_TO_TICKS(400));
      discover(false);
    }
    // encrypted without telling us, or notifications turned on later: look again now and then
    if (conn != BLE_HS_CONN_HANDLE_NONE && !ready && connectedAt && millis() - connectedAt > 12000 &&
        millis() - lookedAt > (looks < 3 ? 8000u : 20000u)) {
      bool enc = server && server->getPeerInfoByHandle(conn).isEncrypted();
      if (enc) { discover(looks > 0); if (!amsOk && !amsAt && amsTries < 8) amsAt = millis() + 500; }
      else { lookedAt = millis(); NimBLEDevice::startSecurity(conn); }
    }
    // the music service (AMS): once ANCS is set up (or known missing), a few tries
    if (conn != BLE_HS_CONN_HANDLE_NONE && !amsOk && amsAt && (int32_t)(millis() - amsAt) >= 0 && pendCmd == CMD_NONE) {
      amsAt = 0;
      bool enc = server && server->getPeerInfoByHandle(conn).isEncrypted();
      if (enc && musSubscribe()) { amsOk = true; Serial.println("AMS: the music is linked"); }
      else if (++amsTries < 8) amsAt = millis() + 4000;
    }
    if (amsOk && pendCmd == CMD_NONE) musBleWork();
    work();
    vTaskDelay(pdMS_TO_TICKS(pendCmd == CMD_NONE ? 15 : 5));
  }
}

static char addrText[20] = "";

void begin(const char* name, bool air) {
  shareAir = air;
  NimBLEDevice::init(name);
  // MATRIX's own Bluetooth address (a "static random" one, made from the chip's MAC), not NOTIFY, ALARM or MUSIC
  // MATRIX's or the chip's usual one: an iPhone that paired with this board under another program would otherwise see
  // its old device again (under My Devices, with the old name) and MATRIX would never show up as a new device.
  uint8_t mac[6], a[6];
  esp_read_mac(mac, ESP_MAC_BT);
  for (int i = 0; i < 5; i++) a[i] = mac[5 - i] ^ (uint8_t)(0x58 + 0x2B * i);  // (little-endian, as NimBLE wants it)
  a[5] = (mac[0] ^ 0x58) | 0xC0;                                                  // the top two bits: static random
  if (NimBLEDevice::setOwnAddr(a) && NimBLEDevice::setOwnAddrType(BLE_OWN_ADDR_RANDOM))
    snprintf(addrText, sizeof addrText, "%02X:%02X:%02X:%02X:%02X:%02X", a[5], a[4], a[3], a[2], a[1], a[0]);
  else
    snprintf(addrText, sizeof addrText, "%s", NimBLEDevice::getAddress().toString().c_str());
  NimBLEDevice::setPower(3);  // +3 dBm: the phone is near, and the small C3 boards dip (and restart) on full-power bursts
  NimBLEDevice::setMTU(247);
  NimBLEDevice::setSecurityAuth(true, false, true);  // bond, no PIN, secure connections
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);
  server = NimBLEDevice::createServer();
  server->setCallbacks(new ServerCb());
  server->advertiseOnDisconnect(true);

  hid = new NimBLEHIDDevice(server);
  hid->setManufacturer("error.blue");
  hid->setPnp(0x02, 0x303A, 0x4D58, 0x0100);
  hid->setHidInfo(0x00, 0x01);
  hid->setReportMap(REPORT_MAP, sizeof REPORT_MAP);
  hid->getInputReport(1);
  hid->setBatteryLevel(100);
  server->start();

  NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
  NimBLEAdvertisementData ad, sr;
  ad.setFlags(BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP);
  ad.setAppearance(0x03C0);
  ad.addServiceUUID(NimBLEUUID((uint16_t)0x1812));  // HID: listed in the iPhone's Settings > Bluetooth
  // "please give me ANCS" (128-bit service solicitation, AD type 0x15): 29 of the 31 bytes, so the name goes in the
  // scan response (room for 29 letters there)
  uint8_t sol[18] = {17, 0x15};
  NimBLEUUID u(ANCS_SVC);
  memcpy(sol + 2, u.getValue(), 16);
  ad.addData(sol, sizeof sol);
  sr.setName(name);
  // and the music service, in the scan response when the name leaves room (2 + name + 18 of its 31 bytes)
  if (strlen(name) <= 11) {
    uint8_t solA[18] = {17, 0x15, 0xDC, 0xF8, 0x55, 0xAD, 0x02, 0xC5, 0xF4, 0x8E, 0x3A, 0x43, 0x36, 0x0F, 0x2B, 0x50, 0xD3, 0x89};
    sr.addData(solA, sizeof solA);
  }
  adv->enableScanResponse(true);
  if (shareAir) { adv->setMinInterval(244); adv->setMaxInterval(338); }   // 152-211 ms (Apple's advice): room for the WiFi
  else { adv->setMinInterval(48); adv->setMaxInterval(96); }              // 30-60 ms: found right away
  adv->setAdvertisementData(ad);
  adv->setScanResponseData(sr);
  bool on = adv->start();
  Serial.printf("BT: \"%s\" %s, address %s\n", name, on ? "advertising" : "NOT ADVERTISING", addrText);
  xTaskCreatePinnedToCore(worker, "ancs", 8192, nullptr, 2, nullptr, 0);
}

int link() {
  if (conn == BLE_HS_CONN_HANDLE_NONE) return 0;
  if (ready) return 3;
  return noAncs ? 2 : 1;
}

const char* status() {
  static const char* const W[] = {"WAIT", "PAIRING", "NO-ANCS", "READY"};
  return W[link()];
}

const char* phoneName() { return phone; }
int phoneBattery() { return conn == BLE_HS_CONN_HANDLE_NONE ? -1 : phoneBat; }
bool bonded() { return NimBLEDevice::getNumBonds() > 0; }

bool act(uint32_t uid, bool positive) {
  if (!ready) return false;
  portENTER_CRITICAL(&mux);
  bool ok = aqN < 8;
  if (ok) actQ[aqN++] = {uid, positive};
  portEXIT_CRITICAL(&mux);
  return ok;
}

void forget() {
  if (conn != BLE_HS_CONN_HANDLE_NONE && server) server->disconnect(conn);
  NimBLEDevice::deleteAllBonds();
  phone[0] = 0;
  inbox::clear();
}

void setBattery(uint8_t pct) {
  if (hid) hid->setBatteryLevel(pct > 100 ? 100 : pct, true);
}

bool takeTime(PhoneTime& t) {
  bool got = false;
  portENTER_CRITICAL(&mux);
  if (ptimeNew) { t = ptime; ptimeNew = false; got = true; }
  portEXIT_CRITICAL(&mux);
  return got;
}

uint32_t received() { return events; }
const char* address() { return addrText; }
bool musicLinked() { return amsOk; }
bool advertising() { return NimBLEDevice::getAdvertising()->isAdvertising(); }

}  // namespace ancs
