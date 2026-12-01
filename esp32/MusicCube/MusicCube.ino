// MUSIC-CUBE: an MP3 player for the Waveshare ESP32-S3-Touch-AMOLED-2.16 (the ERROR-CUBE): the songs on the SD card
// (A:\MUSIC; MP3s at the top of the card move in there by themselves), 12 visualizers, 5 screensavers, volume by
// tilting the cube. - / +: previous / next (held: volume), PWR: play / pause (twice: settings). src/music/music.cpp.
// How it's built: all of ERROR-CUBE (src/* are symlinks to ../ErrorCube/src) plus src/music. Build + publish:
// tools/music-fwpub.sh. Install: ERROR-BIOS (hold + at switch-on) lists it (it needs ERROR-BIOS's 4 MB slot).
#include "src/core/sys.h"
#include "src/ui/ui.h"
#include "src/board/board.h"
#include "src/net/net.h"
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
  // 1.5: allocations of 512 bytes and more go to the 8 MB PSRAM first (it was 4 KB): the interface's lists,
  // strings and screens stop eating the fast internal RAM that WiFi and TLS (the phone link) need
  heap_caps_malloc_extmem_enable(512);
  Serial.begin(115200);
  boardBegin();
  appsRegister();
  uiInit();
  uiOpen(musicStart());                          // only the player: no ERROR-DOS boot, intro or menu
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
  musicLoop();                                   // buttons, tilt, the next song (src/music/music.cpp)
  if (crtWant < 0) { crtWant = 0; boardCrt(-1); }           // going to sleep: fold the picture away first
  int b = uiBrightNow();
  if (b != lastBright) { sysBrightness(b); lastBright = b; }
  if (uiFrame()) {
    if (crtWant > 0) { crtWant = 0; boardCrt(1); }
    boardShow();
  }
  // the new firmware ran for 30 s: keep it
  if (!good && millis() > 30000) { good = true; cloudMarkGood(); }
  // screen off for a few seconds and no music playing: low power (slower CPU, WiFi as set: cfg.aodWifi)
  bool low = !uiAwake() && millis() - asleepAt > 3000 && musState() != MED_PLAY;   // music: full speed (the decoder)
  if (uiAwake()) asleepAt = millis();
  static int lastSaver = -1;
  if (low != slow || (!low && lastSaver != cfg.saver)) { slow = low; lastSaver = cfg.saver; sysLowPower(low); }
  delay(uiAwake() ? 2 : 30);
}
