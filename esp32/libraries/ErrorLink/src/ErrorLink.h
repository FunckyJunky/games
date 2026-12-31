// ErrorLink: the part every ESP32-C3 sketch from error.blue carries, so new code can always reach the board.
//
//   #include <ErrorLink.h>
//   void setup() { ErrorLink::begin("MY APP"); ... }      // FIRST line of setup()
//
// What it does:
//  - WiFi the usual way: no WiFi saved yet → PHONE SETUP: the board makes the WiFi "ERROR-LINK-xxxx",
//    join it on your phone, the page at 192.168.4.1 opens, pick your WiFi. Hold BOOT 3 s later to do it again.
//  - Updates: every 20 s it reads https://error.blue/c3/ch/<channel>/firmware.json. When that names a
//    different build, the board restarts, installs it (progress on the OLED) and starts it.
//  - Safety: a new build that crashes, or can't reach error.blue, before a restart is rolled back
//    to the one before (and not installed again). An app that crashes 3 times in a row starts in
//    SAFE MODE (only WiFi + updates) until a fixed build arrives or the power is cut.
//
// Rules for sketches: leave the WiFi connection to ErrorLink (no WiFi.mode/disconnect/softAP; ESP-NOW is fine),
// don't use the Partition Scheme other than "Minimal SPIFFS (1.9MB APP with OTA)", and build with
// tools/c3-fwpub.sh, which refuses builds without ErrorLink.
#pragma once
#include <Arduino.h>

namespace ErrorLink {
  void begin(const char* appName);   // first line of setup(); may run PHONE SETUP / an update / SAFE MODE first
  bool online();                     // on WiFi
  const char* ip();                  // "" when offline
  const char* boardName();           // ERROR-LINK-xxxx, or the name set on the setup page
  const char* channel();             // update channel, "main" by default
  const char* appName();             // the name given to begin()
  const char* buildId();             // first 8 hex chars of this build's ELF SHA-256
  const char* status();              // short status line for your own screen: "WIFI ...", "ONLINE", ...
  void holdUpdates(bool hold);       // true: don't restart for an update right now (e.g. mid-move); false: go on
  void keepConnection(bool keep);    // false: close the link's HTTPS connection (~50 KB) between checks when memory
                                     // is short, for an app that opens its own (CAMPFIRE's relay). Default true.
  // On a LAUNCHER board (esp32/C3Launcher: it stays on the board and runs one app at a time, any app with ErrorLink):
  // begin() returns at once, holding BOOT 1 s goes to the launcher, a new app sent from error.blue restarts into it.
  bool hosted();                     // the launcher started this app
  void home();                       // restart into the launcher's menu
  void diag(const char *line);       // a line about how the app is doing: sent to error.blue/api/c3/status every 30 s

  // ---- for the launcher itself (esp32/C3Launcher), not for apps
  enum { L_START, L_CHECK, L_UPDATE, L_MENU, L_CRASHED };    // what this start is for
  struct LaunchApp { char id[25], name[33], build[9], icon[257]; };
  int launcherBegin(void (*paint)(const char* what, const char* name, int pct));   // first line of its setup()
  int launcherCheck(uint32_t waitMs);              // anything sent? 1 installed, 0 nothing new, -1 no WiFi / failed
  int launcherApps(LaunchApp* out, int max);       // the list on error.blue, -1 no answer
  bool launcherInstall(const LaunchApp& a);        // one of them into the slot
  void launcherStart();                            // run the app in the slot (returns only when there is none)
  void launcherSetup();                            // PHONE SETUP: the WiFi and its password
  void launcherUsb();                              // the page on the computer may set the WiFis: look at the cable
  void launcherForgive();                          // forget the crashes
  const char* launcherAppId();                     // "" = the slot is empty
  const char* launcherAppName();
  const char* launcherAppBuild();
  const char* launcherAppIcon();                   // 256 letters 0-f, "" = none known
  const char* lastFail();                          // the last install that failed, and why
  void screen(const char* title, const char* l1, const char* l2 = "", const char* l3 = "", const char* l4 = "", int pct = -1);
}
