# LAUNCHER (ESP32-C3 OLED board + 16x16 LED panel)

Goes on the board once, over USB (error.blue/c3/flash, LAUNCHER), and stays. It runs one app at a time, a whole firmware
of its own; a new app takes the place of the one before. Apps come over WiFi from error.blue.

## How it works

- Partitions: Minimal SPIFFS (two slots of 1.9 MB). The launcher is in slot 0, the app in slot 1.
- The launcher starts the app "on trial" (the bootloader's rollback) and no app ever ends its trial, so after **any** restart
  (power, RST, a crash, `ESP.restart()`) the bootloader goes back to the launcher by itself. It then looks at error.blue and
  starts the app again. An app that crashes 3 times in a row: the menu, and another try after a minute.
- What is sent: `/c3/ch/launch/firmware.json` (src/c3.js; a pick on error.blue/c3 or `tools/c3-launch.sh --send`,
  whichever is newer). An app picked in the board's own menu stays until something new is sent (`sel`).
- An app with ErrorLink looks every 20 s itself (over plain HTTP: HTTPS needs memory that Bluetooth + WiFi leave no room for) and
  restarts into the launcher when something was sent; the launcher reads it again over HTTPS and installs only from there. An app without WiFi
  (MATRIX) can't: the board sees it at the next start, or in the menu.
- The launcher itself can't be replaced over WiFi (it runs from its own slot): a new one goes on over USB.
- WiFi: PHONE SETUP by itself when none is saved; the saved one not there at a start: it asks, one tap is yes; or WIFI in the menu.
- One button, no holding: a tap is the next one, and 3 s later the one shown opens. No remote control.

## CLOUD MATRIX 1, 2, 3: more than one panel

- Number 3 (channel `launch3`) is the 01Space ESP32-S3-0.42OLED: other pins (ErrorLink's `CloudBoard.h`; the panel on 35), other binaries. Build with `CHIP=s3`:
  `CHIP=s3 tools/c3-launch.sh --launcher 3`, `CHIP=s3 tools/c3-launch.sh --send esp32/C3Player`. Its apps: `public/c3/launch-s3`. Only the PLAYER so far.

- Each panel has its own USB installer (`tools/c3-launch.sh --launcher 1`, `... 2`; one source, `-DLAUNCH_BOARD`). The first start after an install makes the
  board that one: channel `launch`, `launch2`, ..., name CLOUD MATRIX 1, 2, .... Everything on the site goes by the channel (c3_script, c3_progress, /c3/ch/<channel>).
- The WiFis: NVS `nets`, up to 8, the last one used first. The saved one not there within 6 s: the launcher looks round and takes the strongest it knows.
  Apps need to know nothing of it: every start goes through the launcher, `ssid`/`pass` stay the one in use.
- An app goes round by itself too (`roam()` in ErrorLink.cpp, since 1 January 2027): WiFi gone for 12 s, under -76 dBm for 30 s, or error.blue out of reach for 90 s: the strongest one it knows.
  The launcher starts with the strongest when it knows more than one (boards flashed since then).
- They are set on error.blue/c3/flash over the cable (lines `@CM?`, `@WIFI {..}`, `@FORGET {..}`, `@GO`; ErrorLink.cpp `usbLine`), or by PHONE SETUP. The
  launcher listens for some seconds after an install or a restart from the computer, and in its menu. A password never comes out of the board.

## Make an app

1. A sketch `esp32/C3Name/` with `// C3APP: NAME | what it is`, `icon.txt` (16 rows of 16 letters 0-f, colours: `PAL` in
   launch_fx.h) and either `ErrorLink::begin("NAME")` as the first line of setup(), or, without WiFi, `#include <LinkSlot.h>`.
   The panel and its saved wiring: `C3Panel.h`. To the launcher: `ErrorLink::home()` / `LinkSlot::home()`.
2. `tools/c3-launch.sh --send esp32/C3Name`, commit, push to main.

`tools/c3-launch.sh --launcher` builds the launcher's USB installer.

## Tests

- `sim/sheet.cpp`: the panel's pictures on the PC. `../C3Pet/sim/petsheet.cpp`: the pet's.
- `sim/qemu.sh <qemu-system-riscv32>`: the launcher, an app that crashes, and the way back, in Espressif's emulator (no radio).
  WiFi, Bluetooth, the panel and the remote can only be tried on the board.
