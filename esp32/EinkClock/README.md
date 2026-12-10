# EINK-CLOCK (CLOCK.EXE)

A clock with 34 faces for the **Elecrow CrowPanel ESP32 2.13" E-Paper HMI** (DIE01021S: ESP32-S3, 8 MB flash, 250 x 122
black-and-white e-paper, a dial, MENU and EXIT buttons, USB-C through a CH340K).

**Putting it on:** Chrome or Edge on a computer, **error.blue/eink**: BACK UP THE BOARD once (Elecrow's demo, 8 MB),
then FLASH CLOCK.EXE. The page sets the time from the computer right after, and can give the clock your WiFi.

## The faces

01 BIG · 02 ERROR-DOS · 03 CLASSIC · 04 ANALOG · 05 BAUHAUS · 06 FLIP · 07 SEGMENT · 08 DOT MATRIX · 09 NIXIE ·
10 WORDS · 11 LETTER GRID · 12 BINARY · 13 ROMAN · 14 SERIF · 15 POSTER · 16 CALENDAR · 17 PROGRESS · 18 RINGS ·
19 24 HOUR (sunrise/sunset, moon) · 20 WORLD (four cities) · 21 GEEK · 22 DOTS ·
23 WEATHER (now: temperature, sky, feels like, wind, today's max/min) · 24 FORECAST (today, tomorrow, the day after) ·
25 DAY GRAPH (the next 24 hours: temperature line over rain-chance bars) · 26 WEATHER DIAL (an analog clock with the
next 12 hours' weather at their hours) · 27 DOS WEATHER · 28 BIG + WEATHER

Art faces, only the time and the coming hours' weather (no date, no battery):
29 SKYLINE (each building an hour, as tall as it will be warm; lit windows at night, clouds and rain on the roofs) ·
30 HORIZON (the next 24 hours as hills, warm is high; sky with clouds, rain, snow, fog, stars, sun or moon above each hour;
the time cut into the land) · 31 ENSO (a brush circle that starts at the hour hand and runs 11 hours on, thick where
it's warm, drying out at the end; each hour's weather beside it; the weather word and the temperature as a seal) ·
32 WEATHER TYPE (each digit filled with the weather of its 3 hours: sunburst, starry night, cloud scallops, fog dashes,
rain lines, snow flakes, zigzag thunder; the temperature under it) · 33 TOPO (a contour map whose mountain is the warm
part of the day; rain fills the valleys, snow on the tops; summit and hollow with the warmest and coldest temperature,
a compass with the wind) · 34 HALFTONE (dots as big as it will be warm, hour by hour; rain rises as strokes up to the
rain chance, snow as crosses, clouds as rings; hollow time on top)

Day and month names, WORDS and LETTER GRID come in English, Nederlands and Deutsch. 12/24 hour, paper (black on white) or
ink (white on black), upside down. AUTO CHANGE goes to the next face every 1/5/15/60 minutes or every day.

## Weather

With WiFi set, the clock goes online at start-up and then **once every 3 hours** (on battery and on USB) for a few
seconds: NTP time, then the weather from **Open-Meteo** (api.open-meteo.com, free, no key, HTTPS without certificate check),
then WiFi off. The CPU runs at 160 MHz during that visit for the TLS handshake, 80 MHz otherwise. Request:
current temperature_2m, apparent_temperature, relative_humidity_2m, weather_code, is_day, wind (speed, direction,
gusts); hourly temperature_2m, precipitation_probability, weather_code, is_day (forecast_hours=25, from the current
hour); daily weather_code, max/min, precipitation_probability_max, precipitation_sum (forecast_days=4); timezone=auto,
timeformat=unixtime. Parsed with ArduinoJson into a 196-byte WxStore kept in RTC memory and in flash ("wx"), so a restart
still has it. The faces read it through fillWeather(): the coming hours from the current one, the days from today (a
forecast fetched before midnight shifts by a day), and from an hour after the fetch "now" is the hourly forecast's. Older
than 36 hours: not shown. Icons are drawn (weatherIcon in faces.cpp: sun, moon, clouds, rain, drizzle, snow, fog, thunder,
showers), the words come in EN/NL/DE.

Place: LOC (default 52.26, 12.76: between Brück, 52.20/12.77, and Kloster Lehnin, 52.32/12.75) and PLACE (the name on
the screen, default BRÜCK/LEHNIN). Changing LOC fetches again at the next WiFi visit; `WEATHER NOW` goes online at once.

## Power

On battery, once the time is set, the ESP32 is in **deep sleep** with WiFi and the processor off. It wakes up once a
minute (timer) to change the screen, about half a second, and when a button is pressed (EXIT, MENU, the dial: they have
4.7k pull-ups, ext1 wake-up; not BOOT, GPIO 0). The screen chip sleeps too; its power (GPIO 7), RST and CS are held high
through the sleep. What it must remember (the picture on the screen for quick updates, the face, the battery estimate, the
drift) is in the RTC memory (about 4 KB). Roughly: 0.5 mA asleep (mostly the UART level shifters' pull-ups leaking into the
unpowered USB side, a fixed cost of the board) plus about 7 µAh per minute awake: some 20 mAh a day, 6-7 weeks on 1000 mAh.
Without power saving it used about 25 mA all the time (under 2 days).

On USB power it stays awake (WiFi off), so error.blue/eink can talk to it. POWER SAVE OFF (menu, or `SAVE 0`) keeps it
awake on battery too. After a restart it stays awake 1 minute (3 minutes when the time isn't set), then sleeps; without the
time it sleeps until a button (and retries WiFi every hour if it has some).

**USB detection:** UART0 RX (GPIO 44) goes through a 2N7002 level shifter to the CH340, whose side is pulled up to VBUS.
With USB, the CH340's TX idles high: GPIO 44 reads high. Without USB, VBUS is 0 V and the shifter pulls GPIO 44 low.

**Battery:** there is no battery voltage line to the ESP32 on this board (schematic: the TP4054-type charger's CHRG pin is
not connected either). So the level is an estimate: it counts the charger's ~300 mA while on USB and, on battery, 0.6 mA
asleep, 28 mA awake, 100 mA with WiFi, for the battery size set (BATTERY, `BAT <mAh>`; default 1000). It's saved once an
hour so it survives a restart. One real measurement: the 3.3 V supply, read on the EXIT button's line (its 4.7k pull-up
against the ESP32's own pull-down, ADC), calibrated on USB. When it sags 4.5% the battery is nearly empty: LOW, whatever the
estimate said. Icon: 3 bars FULL (over 66%), 2 MEDIUM, 1 LOW (with a !), a bolt in front = on USB and not full yet.

**Time in deep sleep:** the sleep timer runs on the ESP32-S3's internal RC oscillator (no 32 kHz crystal on this board),
which can be off by a few tenths of a percent (minutes a day). Each time the time is set from outside (NTP, or TIME from
the page after a while asleep) the clock compares, works out the drift in ppm over the time spent asleep, and from then on
corrects the time after every sleep and shortens or lengthens the sleep so it wakes just after the minute. With WiFi it also
fetches the time every 3 hours. INFO shows the drift.

## On the board

| | in the clock | in the menu |
|---|---|---|
| dial up / down | previous / next face (its name shows at the bottom until the next minute) | move; while changing: the value |
| press the dial, MENU | the menu | change (press again = done; SET TIME: hours, then minutes) |
| EXIT | a clean refresh | back / close |
| hold EXIT | paper / ink | |
| hold BOOT | fetch the time now (WiFi; only while awake) | |

Menu: FACE, AUTO CHANGE, HOURS, COLOURS, LANGUAGE, SCREEN (upside down), CLEAN EVERY, SET TIME, SET DATE, WIFI TIME,
POWER SAVE, BATTERY (size), SCREEN CHIP, INFO, EXIT. It closes by itself after 30 seconds on battery, 90 on USB.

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

115200 baud, one per line: `HELLO` (→ `EINK-CLOCK 1.1 chip=SSD1680 valid=1 usb=1`), `TIME <unix>`, `TZ <POSIX rule>`,
`WIFI <name><TAB><password>` / `WIFI OFF`, `SYNC`, `SCAN` (`NET rssi|channel|open|name` ... `END SCAN`), `STYLE 1-22`,
`STYLES`, `NEXT`, `PREV`, `AUTO 0|1|5|15|60|1440`, `MODE 12|24`, `DARK 0|1`, `LANG EN|NL|DE`, `FLIP 0|1`,
`CLEAN 10|30|60`, `CHIP AUTO|SSD1680|JD79661`, `LOC <lat> <lon>`, `CITY <1-4> <NAME>|<POSIX rule>` (or `-`),
`PLACE <name>`, `WEATHER` (what it has) / `WEATHER NOW` (go online for time + weather now),
`BAT 300|500|1000|1500|2000|3000` (battery size) / `BAT FULL` (the estimate starts from full), `SAVE 0|1` (power save),
`REFRESH`, `SHOT` (the last drawing as hex, 32 bytes x 122 rows, bit 1 = black), `INFO` (with usb, bat, batPct, charging,
railLow, drift, wakes). Only while it's awake: on USB power it always is.

## Files

```
EinkClock.ino   buttons, menu, WiFi time, USB commands, when to refresh, deep sleep, drift, battery estimate
epd.cpp/.h      the screen (both chips)
gfx.cpp/.h      the 250x122 drawing surface: shapes, patterns ("grey"), GFX fonts with UTF-8, the 8x8 PC font
faces.cpp/.h    the 22 faces, the menu, boot and info screens (no Arduino: sim/ builds them on a PC)
fonts.h         made by tools/mkfonts.py from Anton, Archivo Black, Inter, Lora (OFL) and DejaVu Sans Mono
sim/            sim/build.sh [hour min lang h12 bat charging] draws every screen into sim/out/*.png and sheet.png
                (bat: -1 none, 0 low, 1 medium, 2 full; the published pictures use 17 9 0 0 2 0)
```

## Build and publish

Arduino IDE: ESP32S3 Dev Module, USB CDC On Boot **Disabled**, Flash Size 8MB, Partition Scheme
"8M with spiffs (3MB APP/1.5MB SPIFFS)", PSRAM disabled. Library: ArduinoJson 7 (for the weather). arduino-cli:

```
esp32/EinkClock/sim/build.sh 17 9 0 0 2 0
arduino-cli compile --fqbn "espressif:esp32:esp32s3:CDCOnBoot=default,FlashSize=8M,PartitionScheme=default_8MB" \
  --build-path /tmp/eink-build esp32/EinkClock
tools/eink-fwpub.sh esp32/EinkClock /tmp/eink-build
```

eink-fwpub.sh copies the .bins, the face pictures (programs/clock/faces/NN.png) and an animated screen.gif to
public/eink/programs/clock/ and writes public/eink/programs.json.
