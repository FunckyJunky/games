// LinkSlot.h: for an app of the LAUNCHER (esp32/C3Launcher) that has no WiFi in it, so no ErrorLink::begin().
// Include it in the .ino: after any restart the board is back in the launcher, which looks for new code and starts the
// app again. LinkSlot::home() goes to the launcher's menu. Installed over USB, without a launcher, it changes nothing.
#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "esp_ota_ops.h"
extern "C" bool verifyRollbackLater() { static const char* volatile mark = "C3SLOT/1"; return mark != nullptr; }
namespace LinkSlot {
inline bool hosted() {
  const esp_partition_t* run = esp_ota_get_running_partition();
  esp_ota_img_states_t st;
  return run && run->subtype == ESP_PARTITION_SUBTYPE_APP_OTA_1 && esp_ota_get_state_partition(run, &st) == ESP_OK &&
         st == ESP_OTA_IMG_PENDING_VERIFY;
}
inline void home() {
  if (hosted()) { Preferences p; if (p.begin("elink", false)) { p.putUChar("go", 3); p.end(); } }
  delay(50);
  ESP.restart();
}
}  // namespace LinkSlot
