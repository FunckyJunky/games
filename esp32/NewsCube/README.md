# NEWS-CUBE

The morning paper on the Waveshare **ESP32-S3-Touch-AMOLED-2.16** (the ERROR-CUBE). Every morning at about 06:00 a new
paper lands on error.blue: the news as little games, the weather all the way through, things to learn and a brand-new
game of the day. NEWS-CUBE starts straight in it.

- **Install:** error.blue/news/flash (USB from Chrome or Edge), or **NEWS-CUBE-flash.zip** there: unzip, plug the cube
  in, double-click `flash.bat`. Nothing is erased (WiFi, settings, files stay).
- **WiFi, the usual way:** no WiFi yet? The cube shows the networks it finds (saved ones first, then the strongest);
  tap yours and type the password on the cube's keyboard. It tries saved networks by itself first. Nothing else starts
  until it's connected; then the paper opens. (No phone hotspot.)
- **Everything ERROR-CUBE has** is still there: hold - on the paper's cover goes to the ERROR-DOS menu (NEWS is in its
  WEB folder too). Updates: NEWS-CUBE checks public/news/flash/firmware.json. Back to ERROR-CUBE: SYSTEM > UPDATE >
  FW Other > ERROR-CUBE.

## New in 1.3: ERROR-BIOS

- NEWS-CUBE works with **ERROR-BIOS** (esp32/CubeBios), the cube's new base system: install both once with
  error.blue/cube/bios/ERROR-BIOS-flash.zip (WiFi, settings and drive C: stay). Then **hold + while switching on**
  for the firmware menu. NEWS-CUBE's updates are loaded by ERROR-BIOS (it sets NVS `bios`/`do` and restarts into
  it; ERROR-BIOS downloads, loads and starts it again, screen dim). Without ERROR-BIOS on the cube (the old
  NEWS-CUBE-flash.zip) nothing changes: it updates itself as before.

## The slideshow (NEWS app 3.6, no firmware update needed)

- **SLIDESHOW** on the front page (next to NEWSREEL), or hold + there: the whole paper hands-free, like the news on
  TV: the front page scrolling through all the headlines, the weather (the timeline moving on), then every story:
  its page, then its newsreel read aloud; the things to learn the same way; today's game and the score; then back
  to the front page. With a topic picked: only that topic's stories. Tap / hold +: pause; - / + or swipe: back /
  on; swipe up / down: volume; hold - or the X: stop. The screen stays on while it runs.

## New in 1.2.2

- **Volume:** SETTINGS > Volume (0-100 %, tap the left / right half, or hold + to go up and round) and Game sounds
  on / off (the voices still speak). While a story is read aloud: - / + next to STOP; in the newsreel: swipe up / down.
  Web apps: `volume()` / `volume(v)`.

## New in 1.2 (1.2.1)

- **Only the paper.** No ERROR-DOS at all: no boot text, no menu, no apps, no glitches, scanlines or 3D effects, no
  chat or messages. It starts with the masthead and opens the paper; the only other screens are its own, in the
  paper's look: the WiFi page (when there's no WiFi yet, or from SETTINGS) and SETTINGS.
- **SETTINGS** (PWR twice, or hold PWR): WiFi, brightness, sound, screen off after, updates (check / install),
  restart, turn off. Firmware updates install by themselves while the screen is off.
- **Read aloud:** LISTEN on every story (on its picture, and on the story page). A man's voice, sometimes a woman's.
  The newsreel speaks too: the story is read while its picture pans by, the facts typed in time with the voice.
  error.blue makes the voices each morning (/api/news/say, Workers AI) and the cube downloads them with the paper
  (C:\appdata\news\DATE_<id>.mp3, ~40 s each), so they work offline too.
- Web apps: `aplay(name)`, `apause(on)`, `astate()`, `fsize(name)`.
- 1.2.1: right after the start it fetches what the paper on the cube is missing (e.g. the voices, the first time).

## New in 1.1.1

- **Always the newest NEWS app.** The cube keeps the app (C:\apps\news.js) and opens it before WiFi is up, so a cube
  that had the old app kept showing it. Now, once WiFi is up, it compares its copy with error.blue's apps.json and
  downloads a newer one, then restarts the paper with it (straight away in the first 3 minutes, otherwise the next
  time the screen goes off). It checks again every 6 hours.
- After SETUP (PWR twice) the paper starts again (it showed THE APP STOPPED).

## New in 1.1

- **Like an old newspaper:** paper-coloured pages, real newspaper type (Old Standard TT and a blackletter masthead,
  both SIL Open Font License, built into the firmware: `ptext()`), and a halftone picture for every headline (maps
  and drawings made for the paper, no press photos: `picture()`).
- **A real front page:** the masthead with the weather and the time in its "ears", then a bar of topics (ALL, WORLD,
  NL, SPORT, LEARN, ...). ALL: the lead story with its picture, every other headline in two columns, the weather and
  the game of the day; scroll with your finger. A topic: just its stories, bigger, with their pictures and teasers.
  Tap a story to open it. The topic you picked is remembered.
- **Buttons:** - / + = the previous / next page (round and round). PWR = screen off / on; while it's off the touch
  screen is off too (only a button wakes it). PWR twice = SETUP. Hold PWR = the power menu. (Set once; SETUP >
  BUTTONS can change them.)
- **Works all day without WiFi:** every morning from 06:05 the cube downloads the whole day by itself, also with the
  screen off: the paper, every picture, the game of the day and the weather for 7 days hour by hour, into
  C:\appdata\news\. Away from WiFi it opens straight in that paper; the weather shows the forecast for the hour
  you're in. (With "WiFi while the screen is off: OFF" it turns WiFi on for the download and off again.) Weather
  again every 2 hours while there's WiFi.
- **The newsreel:** every story as a short old film, made on the cube from the paper itself: a 3-2-1 countdown, the
  topic, the story's picture panning by with the headline and the key facts typed out, flicker and dust. WATCH on a
  story's page; THE NEWSREEL on the front page plays all stories (or the topic's, ~2 min). Tap / hold + = pause,
  - / + or swipe = story back / on, hold - or the X = stop. No video files: it works offline and needs no download.
- **SD card:** with a card in, every paper is kept on it: A:\NEWS\2026-11-30\ (C: keeps only the newest).
- Web apps: `fsave(name, text)` / `fload(name)` (files up to 1 MB in the app's folder), `ptext ptextw pfont picture
  clip` (public/cube/apps/README.md).

## New in 1.0.1

- **Fix: "FROZE (TASK WDT) IN https"** right after the paper opened. Web apps' downloads (the app file itself, and
  `get()`: the paper, the weather, today's game) used HTTPClient's getString(), whose read (Stream::readBytes) waits
  for slow TLS data without ever sleeping, up to the request's timeout (9-15 s): longer than the 5 s watchdog. They now
  use HTTP/1.0 and cloud.cpp's own read loop (readBody) that always sleeps, like downloads since ERROR-CUBE 1.5.1;
  other answers with a Content-Length use it too.

## The paper (public/cube/apps/news.js)

| page | |
|---|---|
| FRONT PAGE | the masthead (weather, time, points), the date, topics; all the headlines (or one topic's), THE NEWSREEL, the weather and today's game |
| WEATHER | a 48-hour timeline you drag: temperature curve, rain (chance + mm), day and night, icons every 3 hours; the next 5 days |
| NEWS x 6 | the story's picture and teaser, ► PLAY its game (or JUST READ), then the headline, how you did, the story, the source |
| LEARN x 3 | the same, with a surprising fact |
| TODAY'S GAME | a new game every day, loaded from public/news/days/DATE.js (`new Function`: no firmware update needed) |
| SCORE | today's points, a box per item, your streak, when the next paper comes |

The weather (time, icon, temperature, chance of rain) is at the top of every page. Swipe left / right or - / + to turn
pages; hold + = OK / PLAY; hold - = back to the front page (in a game: stop it). Story games: quiz, true or false (swipe,
tilt or - / +), guess the number (slider), put in order, word scramble, catch (tilt the basket). Points and the streak
are kept on the cube (`save`). The app reads the paper from the cube (C:\appdata\news, `fload`) and only asks error.blue
when that isn't today's; what it downloads it keeps there too (`fsave`), so it also works offline on an ERROR-CUBE. While you read, the screen may go to sleep as usual (`stayAwake(false)`); during
a game it stays on.

## How it's made

```
NewsCube.ino          ERROR-CUBE's start-up, + no phone hotspot
src/news/news_config.h  name, version, update address, NEWS_APP ("news")
src/news/news.cpp     the start: the WiFi screen (scan, pick, password; skipped with a saved WiFi), then the NEWS web
                      app; the buttons (once); newsLoop(): the morning download (+ SD archive), from loop()
src/apps, board, core, js, lib, net, ui   symlinks to ../ErrorCube/src (all of ERROR-CUBE)
flash/                flash.bat + README.txt (go into NEWS-CUBE-flash.zip)
test/wx.json          a saved weather answer for the simulator and tools/news-check.py
DAILY.md              what the scheduled task does every morning (research, write, make the game, check, publish)
```

Shared with ERROR-CUBE (in its next build): config.h includes `src/news/news_config.h`; `uiStart()` opens `newsStart()`
on top of the menu under `NEWS_CUBE`; the boot text says FW_NAME; web apps get `stayAwake(on)` and their errors on the
serial port; UPDATE > FW Other offers NEWS-CUBE (from NEWS-CUBE: ERROR-CUBE) instead of a CANCEL button (hold - closes).

- **Server:** src/news.js: `GET /api/news/weather?lat=&lon=` -> a compact 7-day forecast from Open-Meteo (cached 20 min);
  `GET /api/news/say?d=DATE&id=ID` -> that story read aloud (MP3, Deepgram Aura on Workers AI, ~$0.015 per 1000
  letters, ~5000 a day; made once, cached 30 days).
- **The paper's files:** public/news/today.json, public/news/days/DATE.json + DATE.js, public/news/days/index.json.
- **Check a paper:** `python3 tools/news-check.py DATE` (text limits, game data, ES5, then the simulator plays it all;
  screenshots in /tmp/news-check/sheet.png).
- **Simulator:** `sh esp32/ErrorCube/sim/build-news.sh`, then commands on stdin (see sim.cpp; `msg {"cmd":"page","n":3}`
  jumps to a page). `SIM_WEB=public SIM_WX=esp32/NewsCube/test/wx.json`, `SIM_NOWIFI=1` starts at the WiFi screen.
- **Build + publish the firmware:** bump CUBE_VERSION in src/news/news_config.h, `tools/news-fwpub.sh "notes"`, push.
  Arduino-ESP32 3.3.11, GFX Library for Arduino **1.6.5** (1.6.4 doesn't compile against 3.3.11's SPI), SensorLib
  0.3.3, XPowersLib 0.2.6, ArduinoJson 7; board settings as ERROR-CUBE (esp32/ErrorCube/README.md).
