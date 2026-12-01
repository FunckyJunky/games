ERROR-BIOS + NEWS-CUBE for the Waveshare ESP32-S3-Touch-AMOLED-2.16 (the cube)

ERROR-BIOS is the cube's base system: it stays on the cube and only connects to WiFi,
downloads firmwares from error.blue onto the SD card (A:\FIRMWARE\) and loads the one you
pick. The cube then starts straight in that firmware, with all of the cube for itself.

INSTALL (once)
  Double-click flash.bat with the cube plugged in by USB (or: flash.bat COM7).
  The cube's WiFi, settings and files stay (drive C:\ and the SD card).
  It restarts in NEWS-CUBE.

THE SD CARD
  FAT32 (exFAT doesn't work: the cube's file system can't read it). Cards over 32 GB
  come as exFAT: format them as FAT32 with a tool like "FAT32 Format" (guiformat) or
  Rufus (Windows' own format window only offers exFAT for big cards). Any size works.

THE FIRMWARE MENU
  Hold + while switching the cube on (keep holding until ERROR-BIOS appears).
  (Not -: that's the chip's BOOT button; held at switch-on it starts the USB flasher.)
  Tap a firmware: LOAD+START (it's downloaded onto the SD card first, then loaded),
  or START. WIFI: pick a network. Buttons: - / + choose, hold + OK, hold - back,
  hold PWR: off.

UPDATES
  The firmware checks error.blue by itself and hands the update to ERROR-BIOS, which
  downloads it, loads it and starts the firmware again (at night, with the screen dim).

FILES (offsets)
  bootloader.bin  0x0
  partitions.bin  0x8000    factory 2 MB (ERROR-BIOS), app0 4 MB (the firmware), C: 9.9 MB
  boot_app0.bin   0xe000    (starts the firmware in app0)
  bios.bin        0x10000   ERROR-BIOS
  news.bin        0x210000  NEWS-CUBE

More: https://error.blue/cube/bios/
