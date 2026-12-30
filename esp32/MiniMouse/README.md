# The mini board: Waveshare ESP32-C6-Touch-LCD-1.47 (error.blue/mini)

```
esp32/libraries/MiniBoard/   what every program shares: screen, touch, light, serial lines; MiniWifi.h = wifi sync
esp32/MiniMouse/             MOUSE.EXE: Bluetooth LE mouse. gestures.h = fingers to reports, screen.h = the picture
esp32/MiniBuddy/             BUDDY.EXE: the Hardware Buddy protocol of the Claude desktop app (6-digit pairing code)
tools/mini/build.sh          both builds of a program + publish.py (public/mini/programs/, programs.json)
tools/mini/test.cpp          gestures and screens on a computer; tools/mini/page.test.js: page + server, pretend board
src/mini.js                  /api/mini/*: programs over WiFi
```

**Two builds of every program.** Without `MINI_WIFI` there is no WiFi update code in it. With it the board asks
error.blue every 10 s for a program sent from the page and installs it (HTTPS with pinned roots, MD5, rollback when the
new one doesn't start). The page's WIFI SYNC switch picks the build. A program with no `wifi` in programs.json gets a
greyed-out switch with its `nowifi` text (FACTORY.BIN). `publish.py` refuses mixed-up builds.

**A new program:** `#include <MiniBoard.h>`, `miniBegin("id", VERSION)`, `miniSerial(line)`, `miniAwake(fingers)` and
`lcdPush()` in the loop, a `program.json`, `public/mini/programs/<id>/screen.png` (172x320), then `tools/mini/build.sh`.
Declare functions before use (the workspace has no real Arduino ctags).

**Board:** 8 MB flash, no PSRAM. LCD JD9853: SCK 1, MOSI 2, CS 14, DC 15, RST 22, light 23, columns start at 34. Touch
AXS5106L at 0x63: SDA 18, SCL 19, RST 20, INT 21; write WITH stop, then read; two fingers. BOOT = GPIO 9 (Waveshare's docs
say 8). QMI8658 at 0x6B and the battery on GPIO 0 (x3) aren't used yet. No microphone, no speaker.

Not tried on the real board yet (30 Dec 2026): compiled, gestures and screens tested on a computer.
