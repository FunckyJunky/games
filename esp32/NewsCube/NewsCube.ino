// NEWS-CUBE: the morning paper on the Waveshare ESP32-S3-Touch-AMOLED-2.16 (the ERROR-CUBE).
// Every morning at about 06:00 error.blue gets a new paper (made by a scheduled task: DAILY.md): the news as little
// games, the weather (live, all the way through), things to learn and a brand-new game. NEWS-CUBE starts in it.
//   start      no WiFi yet: the networks it finds; tap one, type the password on the cube. Then the paper opens.
//   the paper  the NEWS web app (public/cube/apps/news.js), downloaded from error.blue; a new paper is fetched by
//              itself after 06:00. BACK (hold -) on the cover: the ERROR-DOS menu, with everything ERROR-CUBE has.
// How it's built: all of ERROR-CUBE (src/* are symlinks to ../ErrorCube/src) plus src/news: news_config.h (name,
// version, update address) and news.cpp (the WiFi screen, then NEWS). Build + publish: tools/news-fwpub.sh.
// Install with USB: flash.bat (the zip at error.blue/news/flash), or from ERROR-CUBE: UPDATE > FW Other > NEWS-CUBE.
#include "src/core/sys.h"
#include "src/ui/ui.h"
#include "src/board/board.h"
#include "src/net/net.h"
#include <esp_heap_caps.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <Preferences.h>
#include <esp_task_wdt.h>

// new firmware has to prove it works: if it crashes before cloudMarkGood(), the cube goes back to the old one
bool verifyRollbackLater() { return true; }
void newsLoop();

// the interface runs in loop(): web apps (JavaScript) need room
SET_LOOP_TASK_STACK_SIZE(24 * 1024);

static void netTask(void*) {
  for (;;) {
    netStep();
    cloudStep();
    vTaskDelay(pdMS_TO_TICKS(4));
  }
}

// ERROR-BIOS (esp32/CubeBios), when it's on the cube (a "factory" part in the flash): hold + while switching on ->
// back to it (the firmware menu). And it's told who is in the slot (NVS "bios": cur, ver), for its list and updates.
// (- can't be used: it's the chip's BOOT pin, held at switch-on it starts the USB flasher.)
static void biosStart() {
  const esp_partition_t* fac = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, nullptr);
  if (!fac || esp_ota_get_running_partition() == fac) return;
  pinMode(PIN_KEY_PLUS, INPUT_PULLUP);
  delay(20);
  bool held = true;
  for (int i = 0; i < 15 && held; i++) { held = digitalRead(PIN_KEY_PLUS) == LOW; delay(20); }
  if (held) { esp_ota_set_boot_partition(fac); esp_restart(); }
  Preferences b; b.begin("bios", false);
  if (b.getString("cur", "") != "news") b.putString("cur", "news");
  if (b.getString("ver", "") != CUBE_VERSION) b.putString("ver", CUBE_VERSION);
  b.end();
}

void setup() {
  biosStart();
  // 1.5: allocations of 512 bytes and more go to the 8 MB PSRAM first (it was 4 KB): the interface's lists,
  // strings and screens stop eating the fast internal RAM that WiFi and TLS (the phone link) need
  heap_caps_malloc_extmem_enable(512);
  Serial.begin(115200);
  boardBegin();
  appsRegister();
  uiInit();
  uiOpen(newsStart());                           // only the paper: no ERROR-DOS boot, intro or menu (1.2)
  uiFrame();
  boardShow();
  sysBrightness(uiBrightNow());
  boardDrives();
  netBegin();
  if (S.portal) netPortal(false);                // no phone-setup hotspot: WiFi is picked on the cube itself
  cloudBegin();
  xTaskCreatePinnedToCore(netTask, "net", 16384, nullptr, 1, nullptr, 0);
  // 1.3.2: if the screen ever stops (loop() stuck for 30 s), the cube restarts by itself and the paper is back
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
  newsLoop();                                    // the morning paper onto the cube (src/news/news.cpp)
  if (crtWant < 0) { crtWant = 0; boardCrt(-1); }           // going to sleep: fold the picture away first
  int b = uiBrightNow();
  if (b != lastBright) { sysBrightness(b); lastBright = b; }
  if (uiFrame()) {
    if (crtWant > 0) { crtWant = 0; boardCrt(1); }
    boardShow();
  }
  // the new firmware ran for 30 s: keep it
  if (!good && millis() > 30000) { good = true; cloudMarkGood(); }
  // screen off (black or the low power clock) for a few seconds: low power (slower CPU, WiFi as set: cfg.aodWifi)
  bool low = !uiAwake() && millis() - asleepAt > 3000;
  if (uiAwake()) asleepAt = millis();
  static int lastSaver = -1;
  if (low != slow || (!low && lastSaver != cfg.saver)) { slow = low; lastSaver = cfg.saver; sysLowPower(low); }
  delay(uiAwake() ? 2 : 30);
}
