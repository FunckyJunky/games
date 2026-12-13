# MATRIX (ESP32-C3 OLED + 16x16 WS2812B)

NOTIFY MATRIX, ALARM MATRIX and MUSIC MATRIX in one app, on WiFi, run from a web app from anywhere.
Install: https://error.blue/c3/flash/#matrix (never erases: the three apps' saved settings carry over).
The web app: https://error.blue/c3/matrix/ (over USB on the flash page, or from anywhere through error.blue).

## What shows (first what matters most)

1. **ALARM** (alarm.h, alarm_fx.h): the iPhone's alarm (the Clock app's notification), the SUNRISE before it, the night light.
2. **NOTIFY** (notify.h, notify_art.h): each notification as 3D word art, calls, messages typed on the web app.
3. **The look** (dev.h `mode`): AUTO = the MUSIC (music.h, 31 scenes) while the iPhone plays, else the IN BETWEEN look
   (`inb`): FIRE (fire.h, burn timer, fed by notifications), CLOCK, DIM CLOCK, BADGE, STARS, GLOW, DARK. Or one look always.
   Changes fade (600 ms). Standby keeps the panel dark (an alarm still lights it).

## Links

- Bluetooth (ble.cpp, from NOTIFY's ancs.cpp): one link to the iPhone for ANCS (notifications), AMS (music, through music.h's
  musOnConnect / musSubscribe / musBleWork hooks; one GATT procedure at a time on the worker) and the phone's clock.
  Its own static random address (a new device on the iPhone), advertised as a HID remote soliciting ANCS (and AMS in the
  scan response).
- WiFi (net.h): set over USB on the web app (scan, connect; the password never goes through error.blue). Then NTP, the
  Deezer tempo look-up (music.h, on the relay task) and the relay.
- error.blue (net.h): one WebSocket over TLS to Home Front (src/homefront.js) as an LED MATRIX (mx:1), id HF-3D + MAC, a home
  code made up on the first start. The web app connects to /api/hf/ws?id=...&home=... and sends {t:"req", r, p}; the board
  answers {t:"res", r, s, j}. Paths must fit the relay's REQ_RE (/[a-z]{1,6}, query of 200 safe characters).

## Requests (USB "@@<id> /path?k=v" -> "@@<id> {json}", or through the relay)

`/hi` `/s` (everything for the first screen) `/f` (the picture, hex) — DEVICE `/ds` `/dset` `/dcmd` — MUSIC `/ms` `/mc` `/mt`
`/mset` — NOTIFY `/ns` `/nset` `/ncmd` `/fire` `/napps` `/nmute` — ALARM `/as` `/aset` `/acmd` `/aapps` `/awake` — WiFi `/ws`
`/wscan` `/wset` `/wdel` `/rset` (the last four over USB only).

## Settings

"c3matrix" (dev, btname, tz, ssid, pass, home), "mmatrix" (the board's wiring, turn, brightness, power, OLED, shared with the
other C3 apps), "c3notify" (NOTIFY + FIRE), "c3alarm" (ALARM), "hfmatrix" / "c3music" (MUSIC).

## Memory

The C3 has no PSRAM: Bluetooth, WiFi and one TLS connection (~45 KB) have to fit next to the three apps. 12 notifications
kept (inbox.h CAP), a shorter text strip (notify_art.h STRIP_MAX 2200), no task of its own for the tempo look-up. The relay
waits while the heap is short; /s and the relay's pings report the lowest free heap.

## Build

Arduino core esp32 3.3.13, FastLED 3.10.10, U8g2 2.36.19, NimBLE-Arduino 2.6.0, ArduinoJson 7.4.3,
`espressif:esp32:esp32c3:CDCOnBoot=cdc,PartitionScheme=min_spiffs` -> public/c3/flash/c3matrix.bin (manifest-matrix.json).
