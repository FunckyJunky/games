# MICRO.OCO

A Seeed XIAO ESP32S3 Sense (8 MB flash, 8 MB PSRAM, OV2640 or OV3660) as a WiFi camera for error.blue/micro.oco.

- **Flash and setup:** error.blue/xiao (Chrome or Edge on a computer). The USB commands are at the top of `XiaoMicro.ino`.
- **Link:** one WebSocket to `/api/micro/ws` (`src/micro.js` describes the messages). Live JPEG pictures go out only while a page
  watches, at most three ahead of the server's answers. Otherwise the camera is in standby and the chip runs at 80 MHz with
  WiFi modem sleep. The certificate is always checked: the login code goes over this link.
- **Who owns the app:** the first board with a login code. Another board (or this one after a full erase) takes over only with
  the same code. The code is never in the repo or in the firmware. Never print it or the WiFi password on the serial port.
- **Power:** USB-C only (mode 0), a battery without resistors (mode 1, the percentage is estimated from typical currents since
  FULL and never puts it to sleep), or a measured battery (mode 2): the XIAO can't measure its own battery. Two equal resistors from battery + to D0 (GPIO1) and D0 to GND, then
  pick it on the flash page. Under the limit it sleeps and looks again every 15 minutes. USB shows only for a computer,
  a plain charger can't be seen.
- **Night** (`night` 0/1/2, set from the app): a higher gain ceiling and extra frame time for the exposure, so fewer pictures a
  second in the dark. The app adds its own brightening on top. The lens has an infrared filter: it still needs a little light.
- **Guard:** the server switches it on with an area (a mask over a 40 x 30 grid). `motion.h` compares the picture with a learned
  background three times a second and sends the cells that move; `src/micro_guard.js` decides if that is somebody coming closer.
  On {t:"snap"} the board sends a 320 wide picture for the AI (Workers AI, detr-resnet-50), turned upright and brightened. Tests:
  `test/motion_test.cpp`, `src/micro_guard.test.mjs`. The camera runs all the time then: that costs battery.
- **Microphone** (1.4, `mic.cpp`): PDM, clock GPIO42, data GPIO41, 16 kHz. Runs only while a signed-in page asks ({t:"ear"}). Loudness is
  evened out, then mu-law, 16 KB a second in pieces of 4000 bytes behind "OCOA" + number + loudness. Pages: `public/micro.oco/ear.js`.
- **Updates over WiFi** (from 1.4): a signed-in page sends {t:"update"}, the server answers the board {t:"up", md5} and the board fetches
  `/api/micro/fw`. The new program must reach error.blue once, or the next restart brings the old one back.
- **Light:** USER LED (GPIO21, on = LOW) is on while the camera runs (also for the guard) or the microphone listens (`led()`).

Build (core 3.3.13, ArduinoJson 7):

    arduino-cli compile --fqbn "espressif:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=8M,PSRAM=opi,PartitionScheme=default_8MB" \
      --build-path /tmp/xiao-build esp32/XiaoMicro
    tools/xiao-fwpub.sh esp32/XiaoMicro /tmp/xiao-build

`certs.h` is the same as in RlcdMp3.
