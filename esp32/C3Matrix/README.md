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
the signal for anything else.

MODES: what a button does depends on what shows (`irModeNow()`): MUSIC, FIRE, CLOCK, DIM CLOCK, BADGE, STARS, GLOW, DARK,
a NOTIFICATION (or a call), the ALARM (sunrise, night light), STANDBY. Every button on the list has a press, a hold and a
double press in EVERY MODE (`IrBind.a / h / d`, "irmap"), and may have its own in each mode (`irLay`, 255 = as in every
mode, "irlay"). The mode is the one at the moment of the press. The ELEGOO remote starts with a set: in the music VOL+/-
the iPhone's volume, UP/DOWN the scene (held: tempo), EQ a random look; in the fire VOL+ blows, VOL- pokes, UP/DOWN +/-10
minutes, EQ a log (held: light it), ST/REPT a marshmallow, FUNC/STOP out; on the clocks EQ shows the time and ST/REPT
12/24 h; a notification: PLAY answers a call, POWER declines; the alarm: any button stops it; standby: any wakes it.

A button with only a press acts at once (brightness, volume, poking and blowing on the fire repeat while held); with a
hold or a double press it acts when let go (220 ms without a frame), a double press within the double time. THE FEEL
("irfeel"): the hold and double press times, the repeat speed, what shows a press (blue LED, a dot on the panel, the OLED:
the mode, the button, what it did), the lock (only Lock works). 1.4-1.7's lists move over (1.7's macros are gone).
1.9: ~25 more actions (brightness 10/25/50/75/100 % and a step through them, a sleep timer, every wood for the fire,
previous colours, the randomizer, the song's name, fade and quiet hours on / off, HELP: the OLED lists what each button
does in the mode, 4 lines a page). Holds to begin with: 0 = help, 9 = sleep timer +; in the fire 1-8 = the woods (1.8's
lists get these where nothing was set). The sleep timer (its step, the music paused, a fade in its last minute; "Z12m" on
the OLED). A LEVEL BAR on the panel's bottom row for brightness, the iPhone's volume, the fire's time, the sleep timer. The
press dot in the mode's colour. Held ↻ actions can be switched off. TEACH ANOTHER REMOTE: each button gets a second code
(`IrBind.p2 / k2`): `/irset?learn=i`, the next press of a button not on the list becomes it (another button's own code is
refused); the web app walks through all 21.
Routes: `/ir` (the last press, the mode now, the sleep timer, teaching), `/irmap` (tn: the taught code), `/irlay` (?m= one
mode's own; without: how many in each), `/irset` (on, pin, i&a|h|d [&m=], i&n, add, del, reset, m&clear, m&first, learn,
i&forget, forgetall, the feel), `/irs` (the feel), `/irsleep?m=`.

## Requests (USB: "@@<id> /path?k=v" -> "@@<id> {json}")

`/hi` `/s` (everything for the first screen) `/f` (the picture, hex) — DEVICE `/ds` `/dset` `/dcmd` — MUSIC `/ms` `/mc` `/mt`
`/mset` — NOTIFY `/ns` `/nset` `/ncmd` `/fire` `/napps` `/nmute` — ALARM `/as` `/aset` `/acmd` `/aapps` `/awake` — REMOTE `/ir` `/irmap` `/irset`.

## Settings

"c3matrix" (dev, btname, tz), "mmatrix" (the board's wiring, turn, brightness, power, OLED, shared with the other C3 apps),
"c3notify" (NOTIFY + FIRE), "c3alarm" (ALARM), "hfmatrix" / "c3music" (MUSIC).

## Build

Arduino core esp32 3.3.13, FastLED 3.10.10, U8g2 2.36.19, NimBLE-Arduino 2.6.0,
`espressif:esp32:esp32c3:CDCOnBoot=cdc,PartitionScheme=min_spiffs` -> public/c3/flash/c3matrix.bin (manifest-matrix.json).
