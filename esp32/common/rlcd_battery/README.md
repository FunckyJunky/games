# RLCD battery (shared)

`battery.h` / `battery.cpp`: the 18650 battery of the Waveshare ESP32-S3-RLCD-4.2, for every RLCD program
(CLOCK, VISUAL, MUSIC, RADIO, VOYAGE, MP3, HOMEFRONT with HF_RLCD). Edit them here, then `tools/rlcd-battery-sync.sh`
copies them into each sketch.

- **Voltage**: GPIO 4, ADC1, 200k/100k divider (x3), 16 readings every 250 ms, smoothed.
- **Percentage**: an 18650 curve (3.30 V = 0 %, 4.12 V = 100 %, Waveshare's own top), steadied so it doesn't flicker.
- **Charging**: the charger (ETA6098) has no pin to the ESP32 (its STAT drives the LED) and VBUS goes nowhere, so it is
  worked out: a computer on the USB port (the USB-serial sees its frames), a step up of 30+ mV that holds (a charger
  plugged in; a step down = pulled out), a rise over minutes, or the voltage held at the charger's 4.2 V. On power the
  percentage takes 80 mV off for the charger's lift and only goes up, 1 % at most every 30 s.
- **Indicator**: `battery::draw` / `drawRight` with any pixel function: `[bolt] 87% [battery]`, size 1 (11 px) or 2
  (14 px, double-height digits that sit in the 8x16 DOS bars). Blinks under 10 %, the fill runs while charging.
- `battery::describe()` gives the line every program prints after `INFO`: `BATTERY 3.92 V  72 %  CHARGING (USB)`.
- On a PC (the sims) `battery::simSet(volts, onPower)` sets a made-up battery.
