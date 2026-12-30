// What MiniMouse and MiniBuddy share about Bluetooth. Include after MiniBoard.h.
// Every program has a Bluetooth address of its own. With one address for all of them Windows goes on knowing the board as
// the program it paired with first (its name and its keys), and the next program is not found or can't connect.
// PAIR NEW takes a fresh address as well, so an old pairing on a computer is never in the way.
#pragma once
#include <BLEDevice.h>
#include <host/ble_store.h>
#include <host/ble_gap.h>
#include <esp_mac.h>
static void miniBleBegin(const char* name) {
  BLEDevice::init(name);
  if (miniPrefs.getString("bleapp", "") != miniApp) { ble_store_clear(); miniPrefs.putString("bleapp", miniApp); }   // the keys of another program are of no use here
  uint8_t a[6]; esp_read_mac(a, ESP_MAC_BT);
  uint32_t h = 2166136261u + miniPrefs.getUInt("blesalt", 0) * 7919u; for (const char* p = miniApp; *p; p++) h = (h ^ (uint8_t)*p) * 16777619u;
  for (int i = 0; i < 4; i++) a[i] ^= h >> (i * 8);
  a[5] |= 0xC0;                                                        // (what makes it a random static address)
  bool ok = BLEDevice::setOwnAddr(a) && BLEDevice::setOwnAddrType(BLE_OWN_ADDR_RANDOM);
  Serial.printf("BLE %s, address %02X:%02X:%02X:%02X:%02X:%02X %s\n", name, a[5], a[4], a[3], a[2], a[1], a[0], ok ? "ok" : "NOT SET");
}
static bool miniOnAir() { return ble_gap_adv_active(); }
static void miniBleForget() { ble_store_clear(); miniPrefs.putUInt("blesalt", miniPrefs.getUInt("blesalt", 0) + 1); delay(150); ESP.restart(); }
// twice a second: it has to be findable whenever nobody is connected, and a computer that connects but never finishes pairing is let go
static void miniBleWatch(BLEServer* server, bool linked, bool secure, uint16_t conn, uint32_t patience) {
  static uint32_t at = 0, since = 0; if (millis() - at < 500) return; at = millis();
  if (!linked) { since = 0; if (!miniOnAir()) { BLEDevice::startAdvertising(); Serial.printf("BLE ON AIR AGAIN %s\n", miniOnAir() ? "ok" : "FAILED"); } return; }
  if (secure) { since = 0; return; }
  if (!since) since = millis() | 1; else if (millis() - since > patience) { since = 0; Serial.println("BLE NOT PAIRED, let go"); ble_gap_terminate(conn, 0x13); }
}
