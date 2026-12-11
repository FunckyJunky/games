# ALARM MATRIX (ESP32-C3 OLED + 16x16 WS2812B)

When the iPhone's alarm goes off, the whole 16x16 panel turns bright orange (or another colour and look).
Bluetooth only: the board reads the phone's notifications over ANCS (Apple Notification Center Service), the same
way as NOTIFY MATRIX, and an alarm ringing shows up there as a notification from the Clock app
(`com.apple.mobiletimer`). When the phone takes that notification away (stop / snooze), the light stays on for a
while and fades.

Install and set up: https://error.blue/c3/flash/#alarm (INSTALL ALARM MATRIX, then the settings over USB).

## What it does

- **Alarm light**: colour, look (STEADY, BREATHE, FLASH, SUNBURST, WAVE), brightness, how fast it comes on,
  flashing when still ringing after N minutes, stays lit N minutes at N % after you stop it, at most N minutes.
- **What wakes it**: alarms, timers (by the words in the notification), calls (flashes), and any other app
  chosen on the settings page (another alarm app).
- **Sunrise**: learns the first alarm of each weekday (from the notification's time) and rises from deep red to
  full before it; or at set times per day. Optional backup: full light at that time even with no alarm.
- **Night light**: BOOT click or the page; colour, brightness, off after N minutes.
- **In between**: dark, a dim clock (time from the phone's Current Time Service), or a dim glow.
- **Panel**: power limit (mA), turn, wiring (8 ways + corner test), blue LED, OLED on / off / only while lit.

BOOT: click = the light off (while on) or the night light on / off, double = turn 90°, hold 2 s = 10 s test.

## Serial (115200, one command a line)

`@GET` `@SET k=v [k=v ...]` `@INFO` `@APPS` `@WAKE <app id> 0|1` `@TEST ALARM|SUNRISE|CALL [s]` `@NIGHT 0|1`
`@STOP` `@LEARN day minute` `@UNLEARN day|ALL` `@NAME name` `@LIVE 0|1` `@CORNERS` `@FORGET` `@DEFAULTS`
`@RESTART` `@PING`. Replies: `@CFG {json}`, `@INFO {json}`, `@APPS [...]`, `@F <base64 768 bytes>`, `@OK`, `@ERR`.

## Build

Arduino core esp32 3.3.13, FastLED 3.10.10, U8g2 2.36.19, NimBLE-Arduino 2.6.0,
`espressif:esp32:esp32c3:CDCOnBoot=cdc,PartitionScheme=min_spiffs`. Output goes to
`public/c3/flash/alarmmatrix.bin` (manifest `manifest-alarm.json`).

`sim/sim.cpp` renders the looks, the sunrise and the clock on a PC: `g++ -O2 -o sim/asim sim/sim.cpp && sim/asim`.
