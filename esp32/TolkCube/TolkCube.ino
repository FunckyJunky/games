// TOLK-CUBE: a Dutch <-> Ukrainian dictionary for the Waveshare ESP32-S3-Touch-AMOLED-2.16 (the ERROR-CUBE), for
// interpreters: words, translations, stress, pronunciation, forms, examples, synonyms, a military glossary and a
// phrasebook, all from the SD card (A:\TOLK, downloaded once from error.blue/tolk/data). src/tolk/tolk.cpp.
// - / +: previous / next (held: back / open), PWR: screen off / on (twice: settings).
// How it's built: all of ERROR-CUBE (src/* are symlinks to ../ErrorCube/src) plus src/tolk. Build + publish:
// tools/tolk-fwpub.sh. Install: ERROR-BIOS (hold + at switch-on) lists it (it needs ERROR-BIOS's 4 MB slot).
#include "src/core/sys.h"
#include "src/ui/ui.h"
#include "src/board/board.h"
#include "src/net/net.h"
#include "src/tolk/tolk.h"
#include <esp_heap_caps.h>
#include <esp_task_wdt.h>

// new firmware has to prove it works: if it crashes before cloudMarkGood(), the cube goes back to the old one
bool verifyRollbackLater() { return true; }

// the interface runs in loop(): web apps (JavaScript) need room
SET_LOOP_TASK_STACK_SIZE(24 * 1024);

static void netTask(void*) {
  for (;;) {
    netStep();
    cloudStep();
    vTaskDelay(pdMS_TO_TICKS(4));
  }
}

void setup() {
  biosStart();                                   // ERROR-BIOS on the cube: + held -> its menu (board/bios_link.cpp)
  heap_caps_malloc_extmem_enable(512);           // big allocations to PSRAM: internal RAM for WiFi and TLS
  Serial.begin(115200);
  boardBegin();
  appsRegister();
  uiInit();
  uiOpen(tolkStart());                           // only the dictionary: no ERROR-DOS boot, intro or menu
  uiFrame();
  boardShow();
  sysBrightness(uiBrightNow());
  boardDrives();
  netBegin();
  if (S.portal) netPortal(false);                // no phone-setup hotspot: WiFi is picked on the cube itself
  cloudBegin();
  xTaskCreatePinnedToCore(netTask, "net", 16384, nullptr, 1, nullptr, 0);
  // if the screen ever stops (loop() stuck for 30 s), the cube restarts by itself
  esp_task_wdt_config_t wd = {};
  wd.timeout_ms = 30000; wd.idle_core_mask = 1; wd.trigger_panic = true;
  esp_task_wdt_reconfigure(&wd);
  enableLoopWDT();
}

void loop() {
  static int lastBright = -1;
  static bool good = false, slow = false;
  static uint32_t asleepAt = 0;
  boardPoll();
  uiLoop();
  tolkLoop();                                    // buttons, the dictionary download (src/tolk/tolk.cpp)
  if (crtWant < 0) { crtWant = 0; boardCrt(-1); }
  int b = uiBrightNow();
  if (b != lastBright) { sysBrightness(b); lastBright = b; }
  if (uiFrame()) {
    if (crtWant > 0) { crtWant = 0; boardCrt(1); }
    boardShow();
  }
  // the new firmware ran for 30 s: keep it
  if (!good && millis() > 30000) { good = true; cloudMarkGood(); }
  // screen off for a few seconds: low power (slower CPU, WiFi as set) - not while the dictionary downloads
  bool low = !uiAwake() && millis() - asleepAt > 3000 && ds.st != DS_LOADING;
  if (uiAwake()) asleepAt = millis();
  if (low != slow) { slow = low; sysLowPower(low); }
  delay(uiAwake() ? 2 : 30);
}
