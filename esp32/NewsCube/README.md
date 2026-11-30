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

## New in 1.0.1

- **Fix: "FROZE (TASK WDT) IN https"** right after the paper opened. Web apps' downloads (the app file itself, and
  `get()`: the paper, the weather, today's game) used HTTPClient's getString(), whose read (Stream::readBytes) waits
  for slow TLS data without ever sleeping, up to the request's timeout (9-15 s): longer than the 5 s watchdog. They now
  use HTTP/1.0 and cloud.cpp's own read loop (readBody) that always sleeps, like downloads since ERROR-CUBE 1.5.1;
  other answers with a Content-Length use it too.

## The paper (public/cube/apps/news.js)

| page | |
|---|---|
| COVER | good morning, the date, the weather now (big), rain / frost in words, today's line, how far you are |
| WEATHER | a 48-hour timeline you drag: temperature curve, rain (chance + mm), day and night, icons every 3 hours; the next 5 days |
| NEWS x 6 | the story's picture and teaser, ► PLAY its game (or JUST READ), then the headline, how you did, the story, the source |
| LEARN x 3 | the same, with a surprising fact |
| TODAY'S GAME | a new game every day, loaded from public/news/days/DATE.js (`new Function`: no firmware update needed) |
| SCORE | today's points, a box per item, your streak, when the next paper comes |

The weather (time, icon, temperature, chance of rain) is at the top of every page. Swipe left / right or - / + to turn
pages; hold + = OK / PLAY; hold - = back to the cover (in a game: stop it). Story games: quiz, true or false (swipe,
tilt or - / +), guess the number (slider), put in order, word scramble, catch (tilt the basket). Points and the streak
are kept on the cube (`save`). A new paper is fetched by itself once the date changes (every 20 minutes until it's
there), the weather every 30 minutes. While you read, the screen may go to sleep as usual (`stayAwake(false)`); during
a game it stays on.

## How it's made

```
NewsCube.ino          ERROR-CUBE's start-up, + no phone hotspot
src/news/news_config.h  name, version, update address, NEWS_APP ("news")
src/news/news.cpp     the start: the WiFi screen (scan, pick, password), then the NEWS web app
src/apps, board, core, js, lib, net, ui   symlinks to ../ErrorCube/src (all of ERROR-CUBE)
flash/                flash.bat + README.txt (go into NEWS-CUBE-flash.zip)
test/wx.json          a saved weather answer for the simulator and tools/news-check.py
DAILY.md              what the scheduled task does every morning (research, write, make the game, check, publish)
```

Shared with ERROR-CUBE (in its next build): config.h includes `src/news/news_config.h`; `uiStart()` opens `newsStart()`
on top of the menu under `NEWS_CUBE`; the boot text says FW_NAME; web apps get `stayAwake(on)` and their errors on the
serial port; UPDATE > FW Other offers NEWS-CUBE (from NEWS-CUBE: ERROR-CUBE) instead of a CANCEL button (hold - closes).

- **Server:** src/news.js: `GET /api/news/weather?lat=&lon=` -> a compact 7-day forecast from Open-Meteo (cached 20 min).
- **The paper's files:** public/news/today.json, public/news/days/DATE.json + DATE.js, public/news/days/index.json.
- **Check a paper:** `python3 tools/news-check.py DATE` (text limits, game data, ES5, then the simulator plays it all;
  screenshots in /tmp/news-check/sheet.png).
- **Simulator:** `sh esp32/ErrorCube/sim/build-news.sh`, then commands on stdin (see sim.cpp; `msg {"cmd":"page","n":3}`
  jumps to a page). `SIM_WEB=public SIM_WX=esp32/NewsCube/test/wx.json`, `SIM_NOWIFI=1` starts at the WiFi screen.
- **Build + publish the firmware:** bump CUBE_VERSION in src/news/news_config.h, `tools/news-fwpub.sh "notes"`, push.
  Arduino-ESP32 3.3.11, GFX Library for Arduino **1.6.5** (1.6.4 doesn't compile against 3.3.11's SPI), SensorLib
  0.3.3, XPowersLib 0.2.6, ArduinoJson 7; board settings as ERROR-CUBE (esp32/ErrorCube/README.md).
