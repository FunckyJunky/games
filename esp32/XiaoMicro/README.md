# MICRO.OCO

A Seeed XIAO ESP32S3 Sense (8 MB flash, 8 MB PSRAM, OV2640 or OV3660) as a WiFi camera for error.blue/micro.oco.

- **Flash and setup:** error.blue/xiao (Chrome or Edge on a computer). The USB commands are at the top of `XiaoMicro.ino`.
- **Link:** one WebSocket to `/api/micro/ws` (`src/micro.js` describes the messages). JPEG pictures go out only while a page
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
- **Light:** USER LED (GPIO21, on = LOW) is on while the camera runs.

Build (core 3.3.13, ArduinoJson 7):

    arduino-cli compile --fqbn "espressif:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=8M,PSRAM=opi,PartitionScheme=default_8MB" \
      --build-path /tmp/xiao-build esp32/XiaoMicro
    tools/xiao-fwpub.sh esp32/XiaoMicro /tmp/xiao-build

`certs.h` is the same as in RlcdMp3.
