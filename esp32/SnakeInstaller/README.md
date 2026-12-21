# SNAKE INSTALLER (FunKey dock, step 1)

An ESP32-S3 as the FunKey S's USB host: it copies SNAKE onto a FunKey in MOUNT USB. The first step of the
error.sync dock (an ESP32 that syncs the FunKey from error.blue).

- Board: **ESP32-S3-DevKitC-1** (any flash size). The ESP32-C3 can't do this: it has no USB host.
- Flash it with Chrome or Edge at **error.blue/dock/flash** (FLASH.EXE: FUNKEY DOCK), through the board's UART port.
- Wiring, a cut micro-USB cable: red → 5V, black → G, green (D+) → GPIO20, white (D−) → GPIO19. Leave the board's
  other USB-C port (marked USB) empty: it is wired to the same pins.
- LED (GPIO48 on v1.0 boards, GPIO38 on v1.1; both are driven): blue blinking = waiting, yellow = copying,
  green = done (EJECT USB on the FunKey), red blinking = error (the log on the UART port, 115200, says what).
- It writes `Applications/snake.opk`, then reads it back and compares. If the same file is already there it only
  shows green.

```
main/                 the firmware (ESP-IDF 5.4): main.c (USB host + copy), led.c (WS2812 over RMT), snake.opk embedded
components/           usb_host_msc 1.3.1 from espressif/esp-usb (Apache-2.0, LICENCE inside), used without the
                      component manager
funkey-snake/         the SNAKE game for the FunKey (SDL 1.2): make / make test / make funkey (FunKey SDK 2.3.0)
```

Build: ESP-IDF v5.4.1, `IDF_COMPONENT_MANAGER=0 idf.py set-target esp32s3 build`, then one file for the flasher:
`esptool.py --chip esp32s3 merge_bin -o snake-installer.bin --flash_mode dio --flash_size 2MB --flash_freq 80m
0x0 build/bootloader/bootloader.bin 0x8000 build/partition_table/partition-table.bin 0x10000 build/snake_installer.bin`,
copy it to public/dock/flash/ and update the version and md5 in its manifest.json. A new snake.opk goes into main/
and onto error.blue/funkey with tools/funkey-opkpub.sh.

Not tested on a real FunKey yet (made 2026-12-21).
