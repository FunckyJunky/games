// ST7305 reflective LCD of the Waveshare ESP32-S3-RLCD-4.2 (400x300, 1 bit), over SPI.
// Pins and start-up commands come from Waveshare's own examples (github.com/waveshareteam/ESP32-S3-RLCD-4.2).
#pragma once
#include <stdint.h>

namespace rlcd {
constexpr int PIN_SCK = 11, PIN_MOSI = 12, PIN_DC = 5, PIN_CS = 40, PIN_RST = 41, PIN_TE = 6;

void begin(uint32_t spiHz = 10000000);  // Waveshare's examples use 10-24 MHz
void show(bool paper, bool rot180 = false);  // sends gfx::fb to the screen (rot180: upside down)
}
