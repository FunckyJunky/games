# The mini board: Waveshare ESP32-C6-Touch-LCD-1.47 (error.blue/mini)

```
esp32/libraries/MiniBoard/   what every program shares: screen, touch, light, serial lines; MiniWifi.h = wifi sync
esp32/MiniMouse/             MOUSE.EXE: Bluetooth LE mouse. gestures.h = fingers to reports, screen.h = the picture
esp32/MiniAir/               AIR.EXE: the air mouse you point with. aim.h = sensor to pointer, button, glass; screen.h = the picture
esp32/MiniBuddy/             BUDDY.EXE: the Hardware Buddy protocol of the Claude desktop app (6-digit pairing code)
esp32/MiniGlovia/            GLOVIA.EXE: Glovia in her hut. hut.h = what she does; glovia_body.h, glovia_cosy.h, hut_data.h are made by
                             tools/mini/glovia/bake.sh out of tools/erroroffline (her own code and room, not redrawn: never change her look here)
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

**Bluetooth** (`MiniBle.h`): every program has an address of its own, and PAIR NEW takes a fresh one. Version 1.0 used one address for all,
and the Claude app on Windows then didn't find BUDDY (30 Dec 2026; the likely cause, not proven on the board).

**Board:** 8 MB flash, no PSRAM. LCD JD9853: SCK 1, MOSI 2, CS 14, DC 15, RST 22, light 23, columns start at 34. Touch
AXS5106L at 0x63: SDA 18, SCL 19, RST 20, INT 21; write WITH stop, then read; two fingers. BOOT = GPIO 9 (Waveshare's docs
say 8). QMI8658 at 0x6B (used by AIR.EXE), the battery on GPIO 0 (x3). No microphone, no speaker.

**AIR.EXE** (`tools/mini/air.test.cpp`, pictures `air.shots.cpp`): left and right = turning around gravity, so it doesn't matter how the sensor is
soldered on; the front is learnt once (point, tilt up) and snapped to the chip's nearest axis. Two HID reports: 2 = where on the picture (POINT,
Windows keeps that on the main screen), 1 = ordinary moves (GLIDE) and the wheel. Nothing is sent while nothing changes. Screen off = panel asleep; the glass and BOOT go on working. 1.0 on the real board (2 Jan 2027): paired and scrolled,
but after learning the front the connection was gone. Cause not proven; 1.1 dropped slave latency 20 and the 80 MHz, sends less, asks NimBLE for the real
state (bleTruth) and shows the reason (why()).

**Glovia:** `hut_data.h` (1.3 MB) is not in the repository. Make it first: `tools/erroroffline/pipe/regen.py` (needs squashfs-tools), then
`tools/mini/glovia/bake.sh`. Three lights (day, evening, lamps out), each with 24 moving pictures and an extra layer for 7 Dec to 6 Jan. Test:
`tools/mini/glovia/test.cpp`. One picture is about 3 million instructions, 20 to 40 ms on the C6 (no floating point unit); it draws 14 a second.
She has `MINI_NET`: both builds can join WiFi for clock and weather, only the wifi sync build can be flashed over it. Answers go to
`/api/glo/funkey` as app `gloviamini`, only after LINK TO MY GLOVIA (his private code, in the board's memory). The whole day is sent again each time.

Not tried on the real board yet (30 Dec 2026): compiled, and gestures, screens and page tested on a computer.
