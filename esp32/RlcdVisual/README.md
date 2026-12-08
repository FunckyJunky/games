# RLCD-VISUAL (VISUAL.EXE)

Sound visualizers and demo-style animations for the **Waveshare ESP32-S3-RLCD-4.2** (4.2" reflective LCD, 400x300).
Flash it with Chrome at **error.blue/rlcd**; that page also has buttons for every mode, AUTO, colours and mic gain.

Modes: 01 SPECTRUM · 02 SCOPE · 03 RADIAL · 04 WATERFALL · 05 VU METERS · 06 STARFIELD · 07 HYPERCUBE · 08 PLASMA ·
09 TUNNEL · 10 LIFE · 11 CHAR RAIN · 12 BLOBS. AUTO (on at first) moves to the next mode every 20 s.

- **KEY** click = next mode · **KEY** hold = AUTO on/off · **BOOT** click = PAPER / DOS colours · **BOOT** hold = keep the top bar on.
- USB (115200, one command per line): `HELLO`, `MODE <1-12>`, `NEXT`, `AUTO 0|1`, `PAPER 0|1`, `HUD 0|1`, `GAIN <0-37>`, `INFO`.

The two microphones (ES7210) are read at 16 kHz with Waveshare's own codec code for this board (`src/ExternLib`:
Espressif's esp_codec_dev and codec_board, as shipped in Waveshare's 07_Audio_Test). `analysis.cpp` does a 1024-point FFT
every 16 ms: 48 log bands (40 Hz-7.6 kHz) with automatic gain, the waveform, levels per mic, bass/mid/treble and beats + BPM.

```
RlcdVisual.ino   start-up, sound task (core 0), buttons, USB commands, AUTO, top bar
analysis.cpp/.h  sound -> AudioFrame (no Arduino code)
fx.cpp/.h        the 12 modes and the top bar (no Arduino code)
gfx.cpp/.h       1-bit framebuffer, DOS text grid, lines, circles, Bayer dithering, fast byte packing for the ST7305
rlcd.cpp/.h      ST7305 screen, here at 20 MHz SPI
sim/             a made-up song through the same code on a PC: ./build.sh -> sim/out/*.gif, preview.gif, sheet.png
```

Arduino IDE: board **ESP32S3 Dev Module**, USB CDC On Boot **Enabled**, Flash Size **16MB**, PSRAM **OPI PSRAM**,
Partition Scheme **16M Flash (3MB APP/9.9MB FATFS)**. Publish a build for the flasher:
`tools/rlcd-fwpub.sh esp32/RlcdVisual /tmp/rlcdvisual`.
