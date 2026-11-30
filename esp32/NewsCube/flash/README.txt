NEWS-CUBE for the Waveshare ESP32-S3-Touch-AMOLED-2.16 (the ERROR-CUBE)
The morning paper: every day at about 06:00 new news as little games, the weather,
things to learn and a brand-new game, from error.blue.

INSTALL
  Double-click flash.bat with the cube plugged in by USB (or: flash.bat COM7).
  Nothing is erased: your WiFi, settings and files stay.

FIRST START
  No WiFi yet? The cube shows the WiFi networks it finds: tap yours, type the
  password on the cube. The paper opens as soon as it's connected.
  Swipe left / right (or - / +) through the pages. Hold - : back to the cover;
  on the cover: the ERROR-DOS menu (everything ERROR-CUBE has; NEWS is in WEB).

FILES (offsets)
  bootloader.bin  0x0
  partitions.bin  0x8000   (16 MB: two 3 MB app slots + the 9 MB C: drive)
  boot_app0.bin   0xe000
  news.bin        0x10000  (NEWS-CUBE itself)

UPDATES
  NEWS-CUBE checks error.blue/news/flash/firmware.json by itself (SETUP > UPDATES).
  The paper and today's game need no update: they're downloaded every morning.

BACK TO ERROR-CUBE
  On the cube: UPDATE > FW Other > ERROR-CUBE (over WiFi). Or error.blue/cube/flash.

More: https://error.blue/news
