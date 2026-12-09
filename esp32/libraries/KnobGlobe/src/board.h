// board.h: the ELECROW CrowPanel 2.1" rotary display (ESP32-S3R8, 16 MB flash, 480 x 480 round ST7701 RGB panel,
// CST8xx touch, rotary knob with push, PCF8574 I/O expander).
// The screen is started exactly the way ELECROW's factory firmware does it, with the same libraries
// (GFX Library for Arduino 1.6.7, PCF8574 library 2.3.7: github.com/Elecrow-RD/CrowPanel-2.1inch-HMI-ESP32-Rotary-
// Display-480-480-IPS-Round-Touch-Knob-Screen, example/Arduino/libraries).
#pragma once
#include <Arduino.h>

namespace board {

constexpr int I2C_SDA = 38, I2C_SCL = 39;
constexpr int ENC_A = 42, ENC_B = 4;
constexpr int BACKLIGHT = 6;

bool begin();                        // power, panel, touch, knob. false if the panel didn't start
void screenOn(int percent);          // backlight + LCD power, after the first picture is in place
uint16_t *back();                    // draw here (PSRAM, 480 x 480)...
void present();                      // ...then this puts it on the screen
void present(int dx, int dy);        // ...or shifted (screen shake)
uint32_t refreshes();                // frames the panel has shown (0 if not counted)

void backlight(int percent);         // 0..100
bool touch(int &x, int &y);          // one finger, screen pixels
bool knobPressed();                  // the push switch
int32_t knobCount();                 // +1 per step clockwise

const uint8_t *mapTextures(uint32_t &size);   // tex partition, mapped; nullptr if missing
const char *status();                // one line: what started and what didn't
}  // namespace board
