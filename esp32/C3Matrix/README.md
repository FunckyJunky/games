# MATRIX (ESP32-C3 OLED + 16x16 WS2812B)

NOTIFY MATRIX, ALARM MATRIX and MUSIC MATRIX in one app. Bluetooth for the iPhone, every setting over USB (no WiFi since 1.3:
1.0-1.2 had WiFi, a relay to error.blue and a phone setup network).
Install: https://error.blue/c3/flash/#matrix (never erases: the three apps' saved settings carry over).
The web app: on that page (MATRIX), or https://error.blue/c3/matrix/ (Chrome or Edge on a computer, the board on USB).

## What shows (first what matters most)

1. **ALARM** (alarm.h, alarm_fx.h): the iPhone's alarm (the Clock app's notification), the SUNRISE before it, the night light.
2. **NOTIFY** (notify.h, notify_art.h): each notification as 3D word art, calls, messages typed on the web app.
3. **The look** (dev.h `mode`): AUTO = the MUSIC (music.h, 31 scenes) while the iPhone plays, else the IN BETWEEN look
   (`inb`): FIRE (fire.h, burn timer, fed by notifications), CLOCK, DIM CLOCK, BADGE, STARS, GLOW, DARK. Or one look always.
   Changes fade (600 ms). Standby keeps the panel dark (an alarm still lights it).

## Bluetooth

ble.cpp (from NOTIFY's ancs.cpp): one link to the iPhone for ANCS (notifications), AMS (music, through music.h's
musOnConnect / musSubscribe / musBleWork hooks; one GATT procedure at a time on the worker) and the phone's clock (CTS, with
its time zone). Its own static random address (a new device on the iPhone), advertised as a HID remote soliciting ANCS (and
AMS in the scan response). AMS sends no cover art (that needs the internet, or Bluetooth Classic AVRCP, which the C3 lacks).
The tempo: tapped on the web app, or the DEFAULT TEMPO.

## Remote control (ir.h)

An IR receiver (VS1838B / TSOP38238, or a 3-pin module) on GPIO 4 (pin selectable), powered from 3V3. An interrupt times
every edge; frames decode as NEC (the ELEGOO 21-key kit remote: its buttons by name), Samsung, Sony, or a fingerprint of
the signal for anything else. Every button on the list (the ELEGOO remote's 21 to begin with, others added from the web
app) has three actions: a press, a hold and a double press (`IrBind.a / h / d`, ~45 actions or a macro). A button with only
a press acts at once (brightness, volume and blowing on the fire repeat while held); with a hold or a double press it acts
when let go (220 ms without a frame), a double press within the double time. Saved in "irmap" (1.4-1.6's list moves over).

MACROS: up to 12 of up to 8 steps, each step an action (with on / off / switch, a brightness, the macro's words), "only if"
(music plays or not, standby or not, night or day, the 1st / 2nd... press, the iPhone here or away, notifications waiting,
the fire) and a wait after it (to 1 hour). Run from a button, the web app, or by themselves: at a time on chosen days, when
the music starts or stops (3 s), the iPhone comes or goes, a notification arrives, the alarm rings, at power on. Once, a few
times or until stopped; one runs at a time. Saved in "irmac". THE FEEL ("irfeel"): the hold and double press times, the
repeat speed, what shows a press (blue LED, a dot on the panel, the OLED), the lock (only Lock works), the night hours.
Routes: `/ir` (the last press, the macro running), `/irmap`, `/irset` (on, pin, i&a|h|d, i&n, add, del, reset, the feel),
`/irs` (the feel), `/irmac`, `/irmacset` (i, n, x, t, tv, days, rep, off, s; del, dup, run, stop).

## Requests (USB: "@@<id> /path?k=v" -> "@@<id> {json}")

`/hi` `/s` (everything for the first screen) `/f` (the picture, hex) — DEVICE `/ds` `/dset` `/dcmd` — MUSIC `/ms` `/mc` `/mt`
`/mset` — NOTIFY `/ns` `/nset` `/ncmd` `/fire` `/napps` `/nmute` — ALARM `/as` `/aset` `/acmd` `/aapps` `/awake` — REMOTE `/ir` `/irmap` `/irset`.

## Settings

"c3matrix" (dev, btname, tz), "mmatrix" (the board's wiring, turn, brightness, power, OLED, shared with the other C3 apps),
"c3notify" (NOTIFY + FIRE), "c3alarm" (ALARM), "hfmatrix" / "c3music" (MUSIC).

## Build

Arduino core esp32 3.3.13, FastLED 3.10.10, U8g2 2.36.19, NimBLE-Arduino 2.6.0,
`espressif:esp32:esp32c3:CDCOnBoot=cdc,PartitionScheme=min_spiffs` -> public/c3/flash/c3matrix.bin (manifest-matrix.json).
