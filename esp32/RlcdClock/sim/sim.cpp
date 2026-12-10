// Draws RLCD-CLOCK's screens on a PC: ./build.sh writes out/*.ppm (and PNGs when Python has Pillow).
// The picture is made from the packed buffer that goes to the screen, decoded with Waveshare's layout,
// so it also checks gfx::pack().
#include <stdio.h>
#include <string.h>
#include "../gfx.h"
#include "../screen.h"
#include "../battery.h"

static uint8_t packed[gfx::PACKED];

static void save(const char* name, bool paper) {
  gfx::pack(packed, paper);
  char path[128];
  snprintf(path, sizeof path, "out/%s.ppm", name);
  FILE* f = fopen(path, "wb");
  fprintf(f, "P6\n%d %d\n255\n", gfx::W, gfx::H);
  for (int y = 0; y < gfx::H; y++)
    for (int x = 0; x < gfx::W; x++) {
      int iy = gfx::H - 1 - y;
      uint8_t b = packed[(x >> 1) * (gfx::H / 4) + (iy >> 2)];
      bool white = b & (1 << (7 - (((iy & 3) << 1) | (x & 1))));
      uint8_t c[3] = {28, 30, 30};
      if (white) { c[0] = 206; c[1] = 208; c[2] = 198; }
      fwrite(c, 1, 3, f);
    }
  fclose(f);
}

int main() {
  ClockView v;
  v.valid = true;
  v.year = 2026; v.mon = 12; v.mday = 8; v.wday = 2; v.yday = 341;
  v.hour = 19; v.min = 27; v.sec = 43; v.zone = "CET";
  v.haveSensor = true; v.tempC = 21.3f; v.hum = 45; v.batV = 3.98f;
  v.prompt = "TIME /SYNC PC   OK";
  v.timeSrc = "PC 19:02"; v.tz = "CET-1CEST,M3.5.0,M10.5.0/3"; v.wifi = "OFF"; v.uptimeS = 5025;
  battery::simSet(3.95f, false); battery::begin(4);
  drawClock(v); save("clock", false);
  save("clock-paper", true);
  battery::simSet(4.02f, true); battery::update();
  drawClock(v); save("clock-charging", false);
  battery::simSet(3.95f, false); battery::update();

  v.blinkOn = false; v.h12 = true; v.hour = 7; v.min = 5; v.sec = 8; v.prompt = "MODE 12H";
  drawClock(v); save("clock-12h", false);

  v.blinkOn = true; v.h12 = false; v.hour = 19; v.sec = 43; v.info = true;
  drawClock(v); save("info", false);

  ClockView n;
  n.prompt = "TIME NOT SET. GO TO error.blue/rlcd";
  n.haveSensor = true; n.tempC = 20.9f; n.hum = 51; n.batV = 0;
  drawClock(n); save("notset", false);

  const char* boot[] = {
    "ERROR-BIOS 1.0  (C) error.blue",
    "",
    "ESP32-S3 240 MHz ........... OK",
    "PSRAM 8192K ................ OK",
    "RLCD 400x300 ST7305 ........ OK",
    "RTC PCF85063A .............. OK",
    "SENSOR SHTC3 ............... OK",
    "",
    "C:\\>CLOCK.EXE",
  };
  drawBoot(boot, 9, true); save("boot", false);
  printf("ok\n");
  return 0;
}
