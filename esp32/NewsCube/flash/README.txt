NEWS-CUBE for the Waveshare ESP32-S3-Touch-AMOLED-2.16 (the ERROR-CUBE)
The morning paper: every day at about 06:00 new news as little games, the weather,
things to learn and a brand-new game, from error.blue.

INSTALL
  Double-click flash.bat with the cube plugged in by USB (or: flash.bat COM7).
  Nothing is erased: your WiFi, settings and files stay.

FIRST START
  No WiFi yet? The cube shows the WiFi networks it finds: tap yours, type the
  password on the cube. The paper opens as soon as it's connected.
  The front page: all headlines, topics at the top (tap one), NEWSREEL, SLIDESHOW
  (the whole paper hands-free: every page and every newsreel; also hold + there).
  Each story: PLAY its game, WATCH its newsreel, LISTEN (read aloud), or read it.
  - / + or swipe: the previous / next page. Hold - : back to the front page.
  PWR: screen off / on (touch is off while the screen is off).
  PWR twice (or hold PWR): SETTINGS: WiFi, brightness, volume, game sounds, screen off,
  updates, restart, turn off. While a story is read aloud: - / + for the volume.
  Every morning from 06:05 it downloads the whole day: works all day without WiFi.
  With an SD card in, every paper is kept on it (A:\NEWS\).

FILES (offsets)
  bootloader.bin  0x0
  partitions.bin  0x8000   (16 MB: two 3 MB app slots + the 9 MB C: drive)
  boot_app0.bin   0xe000
  news.bin        0x10000  (NEWS-CUBE itself)

UPDATES
  NEWS-CUBE checks error.blue/news/flash/firmware.json by itself (SETTINGS > Updates).
  The paper and today's game need no update: they're downloaded every morning.

BACK TO ERROR-CUBE
  error.blue/cube/flash (USB). NEWS-CUBE has no menu to switch over WiFi.

More: https://error.blue/news
