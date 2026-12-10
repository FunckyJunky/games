# NOTIFY.EXE (RLCD-NOTIFY)

Your iPhone's notifications on the Waveshare ESP32-S3-RLCD-4.2, over Bluetooth LE. No WiFi and no app: the iPhone's own
Apple Notification Center Service (ANCS) sends them. Flash it with Chrome at **error.blue/rlcd** (pick NOTIFY.EXE).

## Pairing (once)

1. On the iPhone: **Settings > Bluetooth**.
2. Tap **RLCD NOTIFY** under OTHER DEVICES (it shows as a remote control), then **Pair**.
3. **Allow** when the phone asks whether RLCD NOTIFY may receive your notifications.

If the board says "Almost there": tap **(i)** next to RLCD NOTIFY and turn on **Share System Notifications**.

NOTIFY.EXE uses its own Bluetooth address (static random, made from the chip's MAC; shown on the pairing screen and by
`INFO`). With the chip's usual address an iPhone that had paired with MUSIC.EXE saw its old device again (under My
Devices, or connected to it by itself) and RLCD NOTIFY never showed up. Pairing NOTIFY.EXE replaces the board's keys for
that iPhone, so if you go back to MUSIC.EXE, forget RLCD MUSIC on the iPhone and pair it again.
After that the phone connects by itself whenever the board is on and in reach.

The phone sends what it shows: apps whose notifications are off (Settings > Notifications) don't come through. When the
board connects, the phone sends the notifications it already has (they come in quietly), then each new one as it comes.

## Screens

- **Clock**: a big clock (set by the phone's Current Time Service; the RTC keeps it when the phone is away), the date, and
  the newest notification. The top bar shows how many are new, the phone's Bluetooth state and battery, the board's battery.
- **Inbox**: all of them, newest first (up to 60): app, time, who and what. A bar on the left marks new ones.
- **One notification** in full, with as many pages as its text needs. A new one pops up like this for 15 seconds
  (with a chime), then the board goes back to where it was.
- **Incoming call**: the caller, ringing: BOOT answers, KEY declines (on the phone).
- **Pairing**: the steps above, until a phone has paired.

## Buttons

| | click | hold |
|---|---|---|
| KEY | next: the inbox, the next one, the next page | back to the clock (on the clock: a test notification) |
| BOOT | open / back | clear it (on the phone too) |

A pop-up: KEY closes it, BOOT keeps it open. A call: BOOT = answer, KEY = decline.

## Sounds

Chimes are made up on the spot (no files): **BELL** (default), **RETRO** (square-wave blips), **SOFT** (marimba) or none,
a different one for messages, mail and calendar alerts, and a ring for calls. Volume 0-100, quiet hours (notifications
still show, silently), calls ringing or not. Notifications the phone marks silent never chime.

## USB commands (115200 baud, one per line)

`HELLO`, `INFO`, `LIST` (`NOTE n|category|new|app|title|text|date` ... `END LIST n`), `TEST [0-11|CALL]`, `CLEAR` (the
board's list), `DISMISS <n>` (clear number n, on the phone too), `FORGET` (drop the pairing), `VOL <0-100>`,
`CHIME <0-3>` (off, bell, retro, soft), `RING 0|1`, `QUIET <from hour> <to hour>` / `QUIET OFF`, `POPUP <seconds>`
(0 = no pop-ups), `PAPER 0|1`, `H12 0|1`, `TZ <POSIX rule>`, `TIME <unix seconds>`.
The NOTIFY.EXE box at error.blue/rlcd does all of these with buttons.

## Files

```
RlcdNotify.ino   screens, buttons, the clock (RTC + the phone's time), settings, USB commands
ancs.cpp/.h      Bluetooth LE (NimBLE): HID remote (so the iPhone lists the board) + ANCS client, phone clock/battery/name
ancsproto.cpp/.h ANCS requests and answers (put together from pieces), no Bluetooth: tested on a PC (sim/test_ancs.cpp)
inbox.cpp/.h     the notifications, newest first; new ones / gone ones as events for the screen
views.cpp/.h     the screens (400x300, 1 bit, ERROR-DOS style) and category icons
font.cpp/.h      text: Inter and Oswald bitmap fonts (fontdata.h, tools/mkfont.py), UTF-8, wrap, drawn emoji
chime.cpp/.h     sounds on the ES8311 speaker
gfx, rlcd, battery: shared with the other RLCD programs
sim/             draws the screens on a PC (sim/build.sh -> sim/out/preview.gif) and tests the ANCS parts
```

Build: board **ESP32S3 Dev Module**, USB CDC On Boot **Enabled**, Flash Size **16MB**, PSRAM **OPI PSRAM**, Partition Scheme
**16M Flash (3MB APP/9.9MB FATFS)**, library **NimBLE-Arduino 2.x**. Publish a build for the flasher:
`tools/rlcd-fwpub.sh esp32/RlcdNotify <build folder>`.

Fonts: Inter and Oswald, both SIL Open Font License 1.1 (tools/Inter-OFL.txt, tools/Oswald-OFL.txt).
