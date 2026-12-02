# ERROR-LINK (ESP32-C3 OLED boards)

The base for the small ESP32-C3 boards with the built-in 0.42" OLED (72x40, SDA 5 / SCL 6, BOOT = GPIO9,
blue LED = GPIO8, lit when LOW). Once it's on a board, new code goes onto that board from a chat with Claude:
Claude builds it, publishes it on error.blue, and the board installs it by itself.

```
esp32/libraries/ErrorLink/   the part every C3 sketch carries: phone WiFi setup, updates, rollback, SAFE MODE
esp32/C3Link/                the base app: shows the board name, IP, channel, build and READY FOR CODE
tools/c3-fwpub.sh            build a sketch as an app (public/c3/apps/<id>/), put an app on a channel
public/c3/apps.json          the apps (error.blue/c3 lists them and can send one to a board)
public/c3/flash/             the USB installer (error.blue/c3/flash), only needed once per board
public/c3/ch/<channel>/      which app boards on that channel run (firmware.json, "app" + "sel" time)
src/c3.js                    /api/c3/status (what the boards say), /api/c3/select (send an app from the page),
                             /c3/ch/<channel>/firmware.json (the page's pick or the repo's, whichever is newer)
```

## The first time (USB, once per board)

1. Open **error.blue/c3/flash** in Chrome or Edge on a computer, plug the board in, press INSTALL, choose to erase.
2. The screen shows **PHONE SETUP**. On your phone, join the WiFi **ERROR-LINK-XXXX**. The page opens by itself
   (otherwise open 192.168.4.1). Tap your WiFi, type the password, SAVE.
3. The screen shows **WIFI OK**, then **READY FOR CODE**.

Hold **BOOT for 3 seconds** any time to get back to PHONE SETUP (new WiFi, name, channel). A short press of BOOT
during PHONE SETUP skips it (the app runs without WiFi).

## New code from the chat

- Every 20 s the board reads `https://error.blue/c3/ch/<channel>/firmware.json`. Each board has its own channel,
  set the first time it starts and kept: **BOARD 1 = `main`**, **BOARD 2 = `board2`** (INSTALL AS BOARD 2 on the USB
  page, built with `tools/c3-fwpub.sh --board 2`). The setup page shows the channel and can change it.
- A different build there: the board restarts, shows UPDATING with a progress bar, checks the MD5 and starts it.
- A new build is on trial: it's kept once it has reached error.blue and run 10 s (or run 10 minutes without WiFi).
  A restart before that (a crash, a hang the watchdog catches, a power cut) puts the old build back, which remembers
  the bad build and doesn't install it again. The screen says ROLLED BACK.
- 3 crashes in a row of a build that was already kept: SAFE MODE (WiFi + updates only) until a fix is published
  or the power is cut.

## Sending an app from the page

error.blue/c3 lists the apps and the boards (live, from /api/c3/status). **SEND TO BOARD 1 / 2** under an app puts
it on that board: the board picks it up at its next check (20 s) and the page follows the install (the board posts
INSTALLING x% while it downloads, why an install failed, a build that was rolled back). A lock code guards it: the
first send chooses it, kept as a salted hash in D1 (c3_lock); 8 wrong codes per 15 min per address. To reset a
forgotten code: raise `LOCK_EPOCH` in src/c3.js, then the next send chooses a new one. The repo's pick
(`c3-fwpub.sh --select`, stamped "sel") wins over the page's when it is newer, and the other way round.

## Writing a sketch for it (notes for Claude)

```cpp
#include <ErrorLink.h>
void setup() {
  ErrorLink::begin("MY APP");   // FIRST line: it may run PHONE SETUP / an install / SAFE MODE before your code
  ...
}
```

- Leave the WiFi connection to ErrorLink: no `WiFi.mode()`, `WiFi.disconnect()`, `WiFi.softAP()`. HTTP(S), WebSockets
  and ESP-NOW on top of it are fine. `ErrorLink::online()`, `ip()`, `status()`, `boardName()`, `channel()`, `buildId()`
  are there for your own screen. `ErrorLink::holdUpdates(true)` delays an update restart (e.g. mid-move).
- The board's OLED: `U8G2_SSD1306_72X40_ER_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, 6, 5);`
- GPIO9 is the BOOT button and a boot pin. If a sketch drives it as an output, the 3 s hold doesn't work (on purpose).
- Partition Scheme stays **Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)**: OTA can't change partitions.
  Apps can be up to 1.9 MB (the base is 1.2 MB, NimBLE adds ~0.4 MB).
- Libraries: U8g2, ArduinoJson 7 (and anything else in `esp32/libraries` or `~/Arduino/libraries`).
- The cloud workspace has no real Arduino ctags, so `c3-fwpub.sh` may run with a stand-in: declare functions
  before you use them.

```
tools/c3-fwpub.sh path/to/Sketch [channel] "what's new"      # channel main = board 1, board2 = board 2
tools/c3-fwpub.sh --select <app id> <channel>                 # an app that's built already onto a board
git add public/c3 path/to/Sketch && git commit && git push      # Cloudflare deploys, boards install within ~20 s
```

`c3-fwpub.sh` refuses a build without ErrorLink (a board that gets one can only be fixed over USB again).
It keeps each build's ELF in `/tmp/c3elf/<build>.elf` to decode crash dumps with addr2line.
