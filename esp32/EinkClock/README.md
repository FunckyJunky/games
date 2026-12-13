# EINK-CLOCK (CLOCK.EXE)

One clock face for the **Elecrow CrowPanel ESP32 2.13" E-Paper HMI** (DIE01021S: ESP32-S3, 8 MB flash, 250 x 122
black-and-white e-paper, a dial, MENU and EXIT buttons, USB-C through a CH340K), made to last on a battery.

**Putting it on:** Chrome or Edge on a computer, **error.blue/eink**: BACK UP THE BOARD once (Elecrow's demo, 8 MB),
then FLASH CLOCK.EXE. The page sets the time from the computer right after, and can give the clock your WiFi.

## The face

ERROR-DOS, in the boot screen's 8x8 PC font, white on black (or black on white: COLOURS / hold EXIT):

```
ERROR-BIOS 1.1  (C) error.blue
C:\>CLOCK.EXE
  1 7 : 0 9          <- the time, 48 px high (12-hour: 40 px and AM/PM)
POWER ..... BATTERY FULL   (moon) [battery]
TIME ...... NTP 14:02
C:\>_                <- messages (POWER SAVE ON, TIME OK (NTP)...) appear here
```

Without the time it says TIME NOT SET and how to set it. After a brown-out restart (the battery ran empty) it shows
BATTERY EMPTY and sleeps until a button is pressed.

1.5 dropped everything else that 1.0-1.4 had: the other faces, the weather (Open-Meteo), the date, auto change, the
languages and the world cities. They are in the git history.

## Power

With POWER SAVE on (the standard), once the time is set, the ESP32 is in **deep sleep** with WiFi and the processor off.
It wakes up once a minute (timer) to change the screen and when a button is pressed (EXIT, MENU, the dial: 4.7k pull-ups,
ext1 wake-up; not BOOT, GPIO 0). The screen chip sleeps too; its power (GPIO 7), RST and CS are held high through the
sleep, and the red LED (GPIO 19) is held off. What it must remember (the picture for quick updates, the battery
estimate, the drift) is in the RTC memory (about 4 KB).

**What 1.5 changed (1.1-1.4 lasted only about 12 hours):**
- It sleeps **on USB power too.** 1.1-1.4 stayed awake (about 25 mA) whenever it thought USB was there, and that came from
  UART0 RX (GPIO 44) reading high. Without USB that line sits half-way (the 2N7002 level shifter's body diode into the
  dead VBUS side), so it can read high on battery as well; and a power bank on the USB-C is USB anyway. So nothing hangs on
  that guess any more: it stays awake 1 minute after a restart (3 without the time), 6 seconds after a button, 2 minutes
  after a USB command (only real commands count: a loose RX line makes noise), and while the menu is open.
  error.blue/eink restarts it with the RESET line (RTS) when it doesn't answer.
- **Light sleep while the screen redraws.** The JD79661 does a full refresh every minute (about 1-1.5 s with BUSY low);
  1.4 waited for it awake at 80 MHz. Now it naps in light sleep in 15 ms steps (about 0.3 mA for the ESP32), with the
  screen's lines held. Not while the USB serial was used in the last 2 minutes (light sleep loses incoming characters).
- **No weather:** no HTTPS fetch at 160 MHz every 3 hours, only NTP (WiFi on for a few seconds at 80 MHz). The 3-hourly
  time syncs don't redraw the screen.
- **Brown-out guard:** a restart from a voltage dip doesn't start WiFi again (which would dip it again, over and over).

Roughly, on battery: 0.5 mA asleep (mostly the level shifters' pull-ups leaking into the unpowered USB side, a fixed cost
of the board), a few µAh per minute awake: some 15-20 mAh a day, about 3 weeks on 400 mAh. Not measured on the board.

**The MENU button switches power save off and on** (C:\>POWER SAVE ON/OFF on the prompt line; it works from sleep too);
so do POWER SAVE in the menu and `SAVE 0|1`. While power save is on, a small **moon** sits in front of the battery icon.
Off keeps it awake all the time. Without the time it sleeps until a button (and retries WiFi every hour if it has some).

**Battery:** there is no battery voltage line to the ESP32 on this board (schematic: the TP4054-type charger's CHRG pin is
not connected either). So the level is an estimate: it counts the charger's ~300 mA while it thinks USB is there and
otherwise 0.6 mA asleep, 25 mA awake (6 mA napping during a redraw), 100 mA with WiFi, for the battery size set
(BATTERY, `BAT <mAh>`; default 1000). It's saved once an hour so it survives a restart. One real measurement: the 3.3 V
supply, read on the EXIT button's line (its 4.7k pull-up against the ESP32's own pull-down, ADC), calibrated on USB. When
it sags 4.5% the battery is nearly empty: LOW, whatever the estimate said. POWER on the face says what it thinks:
BATTERY FULL/MEDIUM/LOW, USB or CHARGING (USB). Icon: 3 bars FULL (over 66%), 2 MEDIUM, 1 LOW (with a !), a bolt =
charging, a moon = power save.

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
| hold EXIT | black / white | |
| hold BOOT | fetch the time now (WiFi; only while awake) | |

Menu: HOURS, COLOURS (black DOS / white paper), SCREEN (upside down), CLEAN EVERY, SET TIME, SET DATE, WIFI TIME,
POWER SAVE, BATTERY (size), SCREEN CHIP, INFO, EXIT. It closes by itself after 30 seconds (90 while the USB serial is in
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

115200 baud, one per line: `HELLO` (→ `EINK-CLOCK 1.5 chip=JD79661 valid=1 usb=1`), `TIME <unix>`, `TZ <POSIX rule>`,
`WIFI <name><TAB><password>` / `WIFI OFF`, `SYNC`, `SCAN` (`NET rssi|channel|open|name` ... `END SCAN`), `MODE 12|24`,
`DARK 1|0` (white on black / black on white), `FLIP 0|1`, `CLEAN 10|30|60`, `CHIP AUTO|SSD1680|JD79661`,
`BAT 300|500|1000|1500|2000|3000` (battery size) / `BAT FULL` (the estimate starts from full), `SAVE 0|1` (power save),
`REFRESH`, `SHOT` (the last drawing as hex, 32 bytes x 122 rows, bit 1 = black), `INFO` (with usb, bat, batPct, charging,
railLow, drift, nap, wakes). It answers while it's awake; each command keeps it awake 2 more minutes.

## Files

```
EinkClock.ino   buttons, menu, WiFi time, USB commands, when to refresh, deep sleep, drift, battery estimate
epd.cpp/.h      the screen (both chips), light-sleep naps while it works
gfx.cpp/.h      the 250x122 drawing surface: shapes, the 8x8 PC font (font8x8.h)
faces.cpp/.h    the face, the menu, boot, info and empty screens (no Arduino: sim/ builds them on a PC)
sim/            sim/build.sh [hour min h12 bat charging usb saving] draws every screen into sim/out/*.png
                (bat: -1 none, 0 low, 1 medium, 2 full; the published picture uses 17 9 0 2 0 0 1)
```

## Build and publish

Arduino IDE: ESP32S3 Dev Module, USB CDC On Boot **Disabled**, Flash Size 8MB, Partition Scheme
"8M with spiffs (3MB APP/1.5MB SPIFFS)", PSRAM disabled. No libraries. arduino-cli:

```
esp32/EinkClock/sim/build.sh 17 9 0 2 0 0 1
arduino-cli compile --fqbn "espressif:esp32:esp32s3:CDCOnBoot=default,FlashSize=8M,PartitionScheme=default_8MB" \
  --build-path /tmp/eink-build esp32/EinkClock
tools/eink-fwpub.sh esp32/EinkClock /tmp/eink-build
```

eink-fwpub.sh copies the .bins, the face picture (programs/clock/faces/01.png) and screen.gif to
public/eink/programs/clock/ and writes public/eink/programs.json.
