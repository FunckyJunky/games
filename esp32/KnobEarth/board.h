// board.h: the ELECROW CrowPanel 2.1" rotary display (ESP32-S3R8, 16 MB flash, 480 x 480 round ST7701 RGB panel,
// CST8xx touch, rotary knob with push, PCF8574 I/O expander). Pins and the panel's start-up sequence are ELECROW's own
// (github.com/Elecrow-RD/CrowPanel-2.1inch-HMI-ESP32-Rotary-Display-480-480-IPS-Round-Touch-Knob-Screen).
#pragma once
#include <Arduino.h>

namespace board {

// I2C bus (touch 0x15, expander 0x21)
constexpr int I2C_SDA = 38, I2C_SCL = 39;
// knob: A/B on GPIOs, the push switch on the expander (P5, low = pressed)
constexpr int ENC_A = 42, ENC_B = 4;
constexpr int BACKLIGHT = 6, LED = 43;

bool begin();                        // power, panel, touch, knob. false if the panel didn't start
uint16_t *frame(int i);              // the three frame buffers (PSRAM)
void present(int i);                 // show frame i from the next refresh on
void waitShown();                    // until the last present() is on screen (then the one before is free)
uint32_t refreshes();                // panel refresh count

void backlight(int percent);         // 0..100
void screenOn();                     // backlight power after the first picture is ready

bool touch(int &x, int &y);          // one finger, screen pixels
bool knobPressed();                  // the push switch
int32_t knobCount();                 // +1 per step clockwise (two per click)

const uint8_t *mapTextures(uint32_t &size);   // tex partition, mapped; nullptr if missing
}  // namespace board
