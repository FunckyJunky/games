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
  void diag(const char *line);       // a line about how the app is doing: sent to error.blue/api/c3/status every 30 s
}
