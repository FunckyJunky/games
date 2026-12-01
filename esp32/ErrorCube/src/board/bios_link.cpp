// bios_link.cpp: living with ERROR-BIOS (esp32/CubeBios), the cube's base system. When it's on the cube, the flash
// has a "factory" app (ERROR-BIOS) and one slot (app0), the one this firmware runs in. Every cube firmware
// (ERROR-CUBE, NEWS-CUBE, PICO-CUBE, EAR-CUBE, DREAM-CUBE) builds this file; without ERROR-BIOS it does nothing.
//   biosStart()    first thing in setup(): + held at switch-on -> the ERROR-BIOS menu; and tell ERROR-BIOS who is
//                  in the slot (NVS "bios": cur = FW_ID, the id in public/cube/bios/catalog.json; ver)
//   biosUpdate()   this firmware's own update: it can't write the slot it runs in, so ERROR-BIOS does it
//                  (NVS "bios"/"do" = "update", restart into it: it downloads, loads and starts the new one)
//   biosMenu()     another firmware: restart into the ERROR-BIOS menu, where it's picked
#include <Arduino.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <Preferences.h>
#include "../core/sys.h"

static const esp_partition_t* biosPart() {
  const esp_partition_t* fac = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, nullptr);
  return fac && esp_ota_get_running_partition() != fac ? fac : nullptr;
}
bool biosOn() { return biosPart() != nullptr; }

void biosStart() {
  const esp_partition_t* fac = biosPart();
  if (!fac) return;
  pinMode(PIN_KEY_PLUS, INPUT_PULLUP);           // (-: GPIO0, the chip's BOOT pin: held at switch-on it's the USB flasher)
  delay(20);
  bool held = true;
  for (int i = 0; i < 15 && held; i++) { held = digitalRead(PIN_KEY_PLUS) == LOW; delay(20); }
  if (held) { esp_ota_set_boot_partition(fac); esp_restart(); }
  Preferences b; b.begin("bios", false);
  if (b.getString("cur", "") != FW_ID) b.putString("cur", FW_ID);
  if (b.getString("ver", "") != CUBE_VERSION) b.putString("ver", CUBE_VERSION);
  b.end();
}

static void toBios(const char* msg) {
  S.upd = UPD_LOADING; S.updPct = 0; snprintf(S.updMsg, sizeof(S.updMsg), "%s", msg);
  cfgFlushNow();
  delay(400);
  esp_ota_set_boot_partition(biosPart());
  esp_restart();
}

bool biosUpdate() {
  if (!biosOn()) return false;
  Preferences b; b.begin("bios", false); b.putString("do", "update"); b.end();
  toBios("ERROR-BIOS LOADS IT");
  return true;
}

bool biosMenu() {
  if (!biosOn()) return false;
  toBios("PICK IT IN ERROR-BIOS");
  return true;
}
