# ERROR.SYNC DOCK (FunKey dock firmware 2.3)

Two boards have a build on error.blue/dock/flash: the Seeed XIAO ESP32S3 (8 MB) and the 01Space ESP32-S3 0.42" OLED (ESP32-S3FH4R2, 4 MB;
`main/oled.h` shows on its screen what to do, and its RGB LED on GPIO39 is the light). The page picks the right one by the size of the chip's
flash (`manifest.json`: `parts`, and `small` for 4 MB). Build the second with `idf.py -B b4 -DSDKCONFIG=b4.cfg
-DSDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.s3oled" -DDOCK_BOARD=S3OLED -DIDF_TARGET=esp32s3 build`, merged with `--flash_size 4MB` into dock-s3oled.bin.

A Seeed XIAO ESP32S3 that syncs a FunKey S with error.blue over WiFi, without a PC. Plug the FunKey into the dock,
choose MOUNT USB on it, and the dock puts on what error.sync on a PC would:

- **news**: `News/edition.txt`, today's error.blue paper and the weather in error.sync's edition format (from
  `error.blue/api/news/funkey`, src/news.js), for NEWS, PULSE SYNC and pocket.dos. It replaces an edition error.sync
  made only when the paper is newer; its own edition gets new weather after an hour.
- **apps**: every app in `error.blue/funkey/catalog.json`. New ones go into their folder (`Applications/<id>.opk`),
  newer versions replace the old file wherever it is (top folder and first-level folders, matched by file name; a
  file with the catalog's SHA-256 anywhere counts as there). An app taken off the card stays off.
- **firmware**: a newer error.dos `.fwu` at the top of the card, from its 24 MiB parts (each checked by SHA-256, the
  whole file too, then read back from the card), only for a FunKey whose `FunKey/.errordos/release.txt` says it runs
  the error.dos firmware, never next to another waiting `.fwu`, and a version taken off the card is not put back. A cut
  download carries on next time from the parts already on the card. Recovery installs it at EJECT USB.

**A FunKey with its own page** (error.dos HOME, `FunKey/.errorlink/link.txt`, tools/myfunkey): the dock reads
`/api/fk/cat/<id>?by=dock` (src/fk.js) in place of catalog.json. It holds that owner's choices: only their games, news and
firmware on or off, the start screen (`front`, written to `FunKey/.frontend` once for each choice) and `again`, an app turned on
again, which is put back even if it was taken off. After a good sync it calls `/api/fk/done/<id>`, so the page says that it is done. Any other FunKey gets catalog.json, as before.

Everything goes through `.part` files and is checked against the catalog's SHA-256 before it takes the place of
anything. It writes `FunKey/.errorsync/progress.txt` like error.sync (error.dos's USB.EXE shows it) and keeps its notes
in `FunKey/.errorsync/dock.txt` (what it put on, apps taken off, the firmware it put on).

**Link from the website:** error.blue/dock/flash section 3 writes the WiFi and the choices straight into the NVS area
(`public/dock/flash/nvs.js`, 0x9000, the keys of `load()` in wifi.c), so the dock joins by itself at its first power-up.
Change the keys or partitions.csv? Change nvs.js too.

**WiFi setup by phone:** with no WiFi saved (or when it can't join, or 10 minutes after holding B for 3 s) the dock opens an
open WiFi **ERROR-DOCK** with a captive setup page (`main/portal.html`, at 192.168.4.1): the networks it sees, the
password, and what to sync (apps / news / firmware, all on to start with). Saved in NVS (namespace `dock`).

**The yellow USER LED** (GPIO21, PWM): fades in and out = setup page open; fast flicker = joining the WiFi; slow,
slow, fast, pause = on the WiFi, waiting; 2 short blinks = FunKey found, choose MOUNT USB; 3 fast 1 slow = syncing;
on = done (A Done / EJECT USB on the FunKey); 5 very fast + pause = went wrong, tries again in a minute. While the
FunKey stays in MOUNT USB it looks again every 30 minutes. The log goes to UART0 (D6/D7), 115200.

**The cable** (`main/cable.h`): the dock measures the two data wires. A signal and no answer within 3 seconds? Then it swaps D+ and D- inside the
chip and tries again, so a cable with green and white the wrong way round just works. Tap B (BOOT) for the cable test on the S3OLED board's screen:
NO SIGNAL, CHECKING, ONE WIRE IS LOOSE or CABLE OK. The log says the same on UART0.

The 01Space board's 5V pin is behind a diode (VBUS -> D2 1N4148W -> +5V, its schematic), so power on that pin does not reach the FunKey: only the split
cable works there. On the XIAO 5V and VBUS are one wire.

**The main board is the 01Space one** (the board of CLOUD MATRIX 3): the flash page is written for it, and section 5 draws it inside the cable with a
cut-off USB-C plug in its port. The XIAO's three wirings are folded away below it.

**The XIAO hidden in a cable** (section 5, XIAO, C): charger and FunKey cable joined red to red and black to black, with branches to 5V and GND; the
FunKey's green and white on the D+ (GPIO20) and D- (GPIO19) pads under the board, the antenna flat beside it. Drawn from the pinout, not built yet.

**Wiring** (error.blue/dock/flash, section 5): the FunKey on the XIAO's USB-C through a USB-C to micro-USB cable,
5 V from a charger into the 5V pin through a Schottky diode, and GND. **Flash** it at error.blue/dock/flash with
Chrome or Edge; once it runs, its USB-C is the FunKey's, so hold B while plugging it into the computer to flash again.

```
main/main.c       USB host (waits for MOUNT USB, opens the FunKey's card), the B button, when to sync, the light
main/sync.c       the sync itself (plain C + POSIX files; also builds on a PC, see test/)
main/net.c        HTTPS downloads (esp_http_client + certificate bundle), streamed onto the card with SHA-256
main/wifi.c       WiFi, the ERROR-DOCK setup page (captive portal: DNS + HTTP), settings in NVS
main/portal.html  the setup page
main/led.c        the light's patterns (LEDC PWM on the XIAO; the WS2812 on a DevKitC-1)
components/       usb_host_msc 1.3.1 (espressif/esp-usb, Apache-2.0) and dns_server (ESP-IDF's captive portal
                  example, Unlicense/CC0), used without the component manager
test/             the sync on a PC with a folder as the card and a made-up error.blue (make; see its Makefile)
funkey-bricks/    BRICKS and SNAKE, the games the 1.x installer firmware carried (1.3 is in git history)
funkey-snake/
```

Build: ESP-IDF v5.4.1, `IDF_COMPONENT_MANAGER=0 idf.py set-target esp32s3 build` (XIAO by default;
`-DDOCK_BOARD=DEVKITC` for an ESP32-S3-DevKitC-1), then one file for the flasher:
`esptool.py --chip esp32s3 merge_bin -o dock-installer.bin --flash_mode dio --flash_size 8MB --flash_freq 80m
0x0 build/bootloader/bootloader.bin 0x8000 build/partition_table/partition-table.bin 0x10000 build/errorsync_dock.bin`,
copy it to public/dock/flash/ and update the version and md5 in its manifest.json. 8 MB flash, 3 MB app partition,
the XIAO's 8 MB octal PSRAM (it carries on without one).
