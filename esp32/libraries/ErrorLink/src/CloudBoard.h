// CloudBoard: the pins of the boards the LAUNCHER, ErrorLink and their apps run on; the chip decides.
//   ESP32-C3 0.42" OLED board:            OLED SDA 5 / SCL 6, BOOT 9, blue LED 8 (lit when LOW), LED panel DIN on 3
//   01Space ESP32-S3-0.42OLED (S3FH4R2):  OLED SDA 41 / SCL 40, BOOT 0, its RGB LED (39) stays off, LED panel DIN on 35 (CLOUD MATRIX 3)
//     (github.com/01Space/ESP32-S3-0.42OLED). A later version of it is said to have the OLED on SDA 48 / SCL 47: cbOled() looks which one answers.
#pragma once
#include <Arduino.h>
#include <Wire.h>
#if CONFIG_IDF_TARGET_ESP32S3
#define CB_SDA    41
#define CB_SCL    40
#define CB_BOOT   0
#define CB_LED    -1
#define CB_PANEL  35
#define CB_LIST   "/c3/launch-s3"                  // its apps on error.blue: built for this chip
#else
#define CB_SDA    5
#define CB_SCL    6
#define CB_BOOT   9
#define CB_LED    8
#define CB_PANEL  3
#define CB_LIST   "/c3/launch"
#endif
template <class O> inline void cbOled(O& oled) {    // before oled.begin(); include U8g2lib.h too
#if CONFIG_IDF_TARGET_ESP32S3 && !defined(LINK_SIM)
  static int8_t alt = -1;
  if (alt < 0) {
    auto there = [](int sda, int scl) { Wire.begin(sda, scl, 100000u); Wire.beginTransmission(0x3C); bool ok = Wire.endTransmission() == 0; Wire.end(); return ok; };
    alt = !there(CB_SDA, CB_SCL) && there(48, 47);
  }
  if (alt) u8x8_SetPin_HW_I2C(oled.getU8x8(), 255, 47, 48);
#endif
}
