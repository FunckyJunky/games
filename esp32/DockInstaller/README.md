# FUNKEY DOCK INSTALLER (FunKey dock, step 1)

An ESP32-S3 as the FunKey S's USB host: it copies one game, built into the firmware, onto a FunKey in MOUNT USB.
The first step of the error.sync dock (an ESP32 that syncs the FunKey from error.blue). It now carries **BRICKS**,
which is only on this firmware (not on error.blue/funkey), so the test shows that the ESP32 put it there.

- Board: the user's **Seeed XIAO ESP32S3** (`idf.py -DDOCK_BOARD=XIAO build`); an ESP32-S3-DevKitC-1 also works
  (the default build). The ESP32-C3 can't do this: it has no USB host.
- Flash it with Chrome or Edge at **error.blue/dock/flash** (FLASH.EXE: FUNKEY DOCK). After the first flash the
  firmware holds the USB-C as host, so to flash again: hold B while plugging it in. The page has the wiring drawing.
- XIAO wiring (the user's way round): the USB-C only brings power, from a charger through a power-only cable. A cut
  micro-USB cable to the FunKey is soldered on: red → 5V pin, black → GND pin (front), green → D+ test pad, white →
  D− test pad (underneath; the same nets as the USB-C's data lines, GPIO20/19, the only place the S3's USB comes out).
  The 5V pin is the USB-C's VBUS, so the FunKey gets the charger's 5 V. A data cable to a computer, or a charger that
  joins D+ and D−, on the USB-C would spoil the link. On battery the 5V pin is dead, so the battery pads stay empty.
  (Also works: the FunKey into the USB-C with a USB-C to micro-USB cable, 5 V into the 5V pin through a Schottky diode.)
- XIAO USER LED (GPIO21, on when low): short blink every 2 s = waiting, fast blinking = copying, on = done (EJECT USB
  on the FunKey), 3 quick blinks + pause = error. The log goes to UART0 (D6/D7), 115200.
- DevKitC-1 wiring, a cut micro-USB cable: red → 5V (J1 pin 21), black → G (J1 pin 22), green (D+) → 20 (J3 pin
  19), white (D−) → 19 (J3 pin 20); power through its UART port, leave its USB port empty. RGB LED (GPIO48 on v1.0,
  GPIO38 on v1.1): blue = waiting, yellow = copying, green = done, red = error; same blink patterns.
- It writes `Applications/<GAME_FILE>`, then reads it back and compares. If the same file is already there it only
  shows green.

```
main/                 the firmware (ESP-IDF 5.4): main.c (USB host + copy), led.c (WS2812 over RMT), game.opk embedded
components/           usb_host_msc 1.3.1 from espressif/esp-usb (Apache-2.0, LICENCE inside), used without the
                      component manager
funkey-bricks/        BRICKS, the game it carries now (SDL 1.2): make / make test / make funkey (FunKey SDK 2.3.0)
funkey-snake/         SNAKE, the first test game (also on error.blue/funkey)
```

Another game: put its .opk in main/game.opk and set GAME_FILE and GAME_TITLE at the top of main/main.c.
Build: ESP-IDF v5.4.1, `IDF_COMPONENT_MANAGER=0 idf.py -B build -DDOCK_BOARD=XIAO set-target esp32s3 build`, then one
file for the flasher:
`esptool.py --chip esp32s3 merge_bin -o dock-installer.bin --flash_mode dio --flash_size 2MB --flash_freq 80m
0x0 build/bootloader/bootloader.bin 0x8000 build/partition_table/partition-table.bin 0x10000 build/dock_installer.bin`,
copy it to public/dock/flash/ and update the version, md5 and game in its manifest.json. Games for the dock test are
not published on error.blue/funkey (error.sync would put them on the FunKey first).

Not tested on a real FunKey yet (SNAKE version 2026-12-21, BRICKS version 2026-12-22).
