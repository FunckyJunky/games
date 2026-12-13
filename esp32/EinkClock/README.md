# EINK-CLOCK (CLOCK.EXE)

One clock face for the **Elecrow CrowPanel ESP32 2.13" E-Paper HMI** (DIE01021S: ESP32-S3, 8 MB flash, 250 x 122
black-and-white e-paper, a dial, MENU and EXIT buttons, USB-C through a CH340K), made to last on a battery.

**Putting it on:** Chrome or Edge on a computer, **error.blue/eink**: BACK UP THE BOARD once (Elecrow's demo, 8 MB),
then FLASH CLOCK.EXE. The page sets the time from the computer right after, and can give the clock your WiFi and the place
for the weather.

## The face: NEXT HOURS

The time big (Anton, 66 px digits; 12-hour with AM/PM), the battery top right (a moon in front = power save on, a bolt =
charging), and under it four columns: NOW, +3, +6 and +9 hours, each with the sky as a picture and the temperature.
Messages (POWER SAVE ON, TIME OK (NTP), BATTERY = FULL) show as a small tag at the bottom left until the next minute.
Without weather yet: NO WEATHER YET. Without the time: an ERROR-DOS screen that says how to set it. After a brown-out
restart (the battery ran empty): BATTERY EMPTY, asleep until a button is pressed (which then counts the battery as full).

Paper (black on white) or ink (white on black): COLOURS / hold EXIT. 12/24 hour, upside down. The menu, boot and info
screens are ERROR-DOS (8x8 PC font, white on black).

1.6 has only this face. The other faces of 1.0-1.4, the date, auto change, languages and world cities are gone (in the git
history); 1.5 (an ERROR-DOS face without weather) was a misunderstanding, but its power saving stays.

## Weather

With WiFi set, every 3 hours (and at start-up), in the same short WiFi visit as the time: Open-Meteo
(api.open-meteo.com, free, no key, HTTPS without certificate check; CPU at 160 MHz for the handshake, 80 MHz otherwise):
current temperature_2m, weather_code, is_day; hourly the same for the next 25 hours (timezone=auto, timeformat=unixtime).
Kept in RTC memory and in flash ("wx"), so a restart still has it; an hour after a fetch "now" comes from the hourly
forecast, after 36 hours nothing is shown. Place: LOC (default 52.26, 12.76, between Brück and Kloster Lehnin), PLACE (its
name, on INFO). `WEATHER NOW` goes online at once.

## Power

With POWER SAVE on (the standard), once the time is set, the ESP32 is in **deep sleep** with WiFi and the processor off.
It wakes up once a minute (timer) to change the screen and when a button is pressed (EXIT, MENU, the dial: 4.7k pull-ups,
ext1 wake-up; not BOOT, GPIO 0). The screen chip sleeps too; its power (GPIO 7), RST and CS are held high through the
sleep, and the red LED (GPIO 19) is held off. What it must remember (the picture for quick updates, the battery
estimate, the drift) is in the RTC memory (about 4 KB).

**Power saving (since 1.5):**
- It sleeps **on USB power too**: awake only 1 minute after a restart (3 without the time), 6 seconds after a button,
  2 minutes after a USB command (only real commands count), and while the menu is open. error.blue/eink restarts it
  with the RESET line (RTS) when it doesn't answer.
- **Light sleep while the screen redraws** (the JD79661 does a full refresh every minute, about 1-1.5 s): it naps in
  15 ms steps (about 0.3 mA for the ESP32) with the screen's lines held, unless the USB serial was used in the last
  2 minutes (light sleep loses incoming characters).
- WiFi only every 3 hours, for the time and the weather together (one screen update right after, with the new weather).
- **Brown-out guard:** a restart from a voltage dip doesn't start WiFi again (which would dip it again, over and over).

**USB or battery (1.6):** this board can't see USB power. The CH340 runs on the USB 5 V and talks to the ESP32 through
2N7002 level shifters; without USB the 3.3 V side's pull-up leaks through the MOSFET's body diode into the dead 5 V side,
so UART0 RX (GPIO 44) still reads high, and no pin with an ADC sees the 5 V or the battery (schematic). 1.1-1.5 took
"GPIO 44 high" as USB, so on battery they said USB and counted the battery as charging. 1.6: "USB" = a computer sent a
command in the last 10 minutes (that's when the battery estimate counts charging). A plain USB charger isn't seen; after
charging from one, BATTERY FULL in the menu (or IT'S FULL NOW on the page, `BAT FULL`).

Roughly, on battery: 0.5 mA asleep (mostly the level shifters' pull-ups leaking into the unpowered USB side, a fixed cost
of the board), a few µAh per minute awake: some 15-20 mAh a day, about 3 weeks on 400 mAh. Not measured on the board.

**The MENU button switches power save off and on** (a POWER SAVE ON/OFF tag; it works from sleep too);
so do POWER SAVE in the menu and `SAVE 0|1`. While power save is on, a small **moon** sits in front of the battery icon.
Off keeps it awake all the time. Without the time it sleeps until a button (and retries WiFi every hour if it has some).

**Battery:** there is no battery voltage line to the ESP32 on this board (schematic: the 4054-type charger's CHRG pin is
not connected either). So the level is an estimate: ~300 mA charging while a computer is there, otherwise 0.6 mA asleep,
25 mA awake (6 mA napping during a redraw), 100 mA with WiFi, for the battery size set (BATTERY, `BAT <mAh>`; default
1000). It's saved once an hour so it survives a restart. One real measurement: the 3.3 V supply, read on the EXIT
button's line (its 4.7k pull-up against the ESP32's own pull-down, ADC), calibrated while a computer is there. When it
sags 4.5% the battery is nearly empty: LOW, whatever the estimate said. Icon: 3 bars FULL (over 66%), 2 MEDIUM, 1 LOW
(with a !), a bolt = charging, a moon = power save.

**Time in deep sleep:** the sleep timer runs on the ESP32-S3's internal RC oscillator (no 32 kHz crystal on this board),
which can be off by a few tenths of a percent (minutes a day). Each time the time is set from outside (NTP, or TIME from
the page after a while asleep) the clock compares, works out the drift in ppm over the time spent asleep, and from then on
corrects the time after every sleep and shortens or lengthens the sleep so it wakes just after the minute. With WiFi it also
fetches the time every 3 hours. INFO shows the drift.

## On the board

| | in the clock | in the menu |
|---|---|---|
| dial up / down | (nothing) | move; while changing: the value |
| press the dial | the menu | change (press again = done; SET TIME: hours, then minutes) |
| MENU | power save on / off (moon by the battery = on) | power save on / off |
| EXIT | a clean refresh | back / close |
| hold EXIT | paper / ink | |
| hold BOOT | fetch the time and the weather now (WiFi; only while awake) | |

Menu: HOURS, COLOURS (paper / ink), SCREEN (upside down), CLEAN EVERY, SET TIME, SET DATE, WIFI TIME (time and
weather now), POWER SAVE, BATTERY (size), BATTERY FULL (press after charging), SCREEN CHIP, INFO, EXIT. It closes by itself after 30 seconds (90 while the USB serial is in
use or power save is off).

## Time

The ESP32 keeps the time while it has power (also in deep sleep); there is no clock chip on this board. Three ways to set
it: SET TIME on error.blue/eink (over the cable), WiFi (it fetches the time from pool.ntp.org at start-up and every 3 hours,
WiFi off in between), or SET TIME / SET DATE in the menu. Opening the USB port can restart the board
(the CH340's DTR/RTS lines drive RESET and BOOT): the page then sees `valid=0` in HELLO's answer and sends the time again by
itself. If the clock doesn't answer, the page restarts it with RTS and does the same.

## The screen: two chips

CrowPanels are made with either an **SSD1680** or a **JD79661** screen chip (Elecrow lists both). epd.cpp does both:
after a reset an idle SSD1680 holds BUSY low and an idle JD79661 holds it high, so begin() tells them apart; if an update
times out it switches to the other one. SCREEN CHIP in the menu (or `CHIP` over USB) fixes it by hand.

- SSD1680: Elecrow's init (their demo, factory_soucecode/2.1.3_tow), quick partial updates (0x22 0xFC, the old picture in
  RAM 0x26, the new one in 0x24) every minute, a full refresh (0x22 0xF7) every CLEAN EVERY minutes, deep sleep between.
- JD79661: the sequence and waveform tables of the House Cat firmware for this board (MIT), which come from Elecrow's
  JD79661 code: a quick full refresh (about 0.7 s) every time, deep sleep between.

Orientation: drawing x/y map onto the panel's 122 x 250 memory as panel x = y, panel row = 249 - x (Elecrow's
USE_HORIZONTIAL 2); the JD79661 gets the rows the other way round. Pins: power 7, BUSY 9, RST 10, MOSI 11, SCK 12, DC 13,
CS 14; MENU 2, EXIT 1, dial up 6, down 4, press 5, BOOT 0.

## USB commands

115200 baud, one per line: `HELLO` (→ `EINK-CLOCK 1.6 chip=JD79661 valid=1 usb=1`), `TIME <unix>`, `TZ <POSIX rule>`,
`WIFI <name><TAB><password>` / `WIFI OFF`, `SYNC`, `SCAN` (`NET rssi|channel|open|name` ... `END SCAN`), `MODE 12|24`,
`DARK 0|1` (paper / ink), `FLIP 0|1`, `CLEAN 10|30|60`, `CHIP AUTO|SSD1680|JD79661`, `LOC <lat> <lon>`,
`PLACE <name>`, `WEATHER` (what it has) / `WEATHER NOW` (go online for the time and the weather now),
`BAT 300|500|1000|1500|2000|3000` (battery size) / `BAT FULL` (the estimate starts from full), `SAVE 0|1` (power save),
`REFRESH`, `SHOT` (the last drawing as hex, 32 bytes x 122 rows, bit 1 = black), `INFO` (with usb, bat, batPct, charging,
railLow, drift, nap, wakes, wxAge, lat, lon, place). It answers while it's awake; each command keeps it awake 2 more
minutes and counts as "on USB" for 10.

## Files

```
EinkClock.ino   buttons, menu, WiFi time, USB commands, when to refresh, deep sleep, drift, battery estimate
epd.cpp/.h      the screen (both chips), light-sleep naps while it works
gfx.cpp/.h      the 250x122 drawing surface: shapes, GFX fonts with UTF-8, the 8x8 PC font (font8x8.h)
faces.cpp/.h    the face, the weather pictures, the menu, boot, info and empty screens (no Arduino: sim/ builds them on a PC)
fonts.h         made by tools/mkfonts.py from Anton and Inter (OFL)
sim/            sim/build.sh [hour min h12 bat charging usb saving] draws every screen into sim/out/*.png (env NOWX=1:
                no weather)
                (bat: -1 none, 0 low, 1 medium, 2 full; the published picture uses 17 9 0 2 0 0 1)
```

## Build and publish

Arduino IDE: ESP32S3 Dev Module, USB CDC On Boot **Disabled**, Flash Size 8MB, Partition Scheme
"8M with spiffs (3MB APP/1.5MB SPIFFS)", PSRAM disabled. Library: ArduinoJson 7 (the weather). arduino-cli:

```
esp32/EinkClock/sim/build.sh 17 9 0 2 0 0 1
arduino-cli compile --fqbn "espressif:esp32:esp32s3:CDCOnBoot=default,FlashSize=8M,PartitionScheme=default_8MB" \
  --build-path /tmp/eink-build esp32/EinkClock
tools/eink-fwpub.sh esp32/EinkClock /tmp/eink-build
```

eink-fwpub.sh copies the .bins, the face picture (programs/clock/faces/01.png) and screen.gif to
public/eink/programs/clock/ and writes public/eink/programs.json.
