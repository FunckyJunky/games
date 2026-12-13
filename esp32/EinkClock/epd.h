// epd.h: the CrowPanel 2.13" e-paper (122 x 250, used in landscape as 250 x 122).
// CrowPanels are made with two different screen chips (Elecrow lists "SSD1680Z, JD79661"), so this driver does both:
//  - SSD1680: BUSY is high while busy. Quick partial updates (about 0.4 s) and a full clean refresh (about 2 s).
//  - JD79661: BUSY is low while busy. Every update is a quick full refresh (about 0.7 s), Elecrow's own waveform.
// begin() tells them apart by the BUSY line's idle level after a reset; when an update times out on the guessed chip
// it switches to the other one and tries again. The guess can also be fixed (menu SCREEN CHIP, USB command CHIP).
#pragma once
#include <stdint.h>

namespace epd {

enum Chip : uint8_t { AUTO = 0, SSD1680 = 1, JD79661 = 2 };

// forced: AUTO, SSD1680 or JD79661. fromSleep: woken from deep sleep, keep what the RTC memory knows (no detection)
void begin(Chip forced, bool fromSleep = false);
// before deep sleep: hold the screen's power, RST and CS lines
void holdForSleep();
Chip chip();
bool autoDetected();
const char* chipName();

// show the 250x122 drawing (gfx::fb, bit 1 = black). full = a clean refresh (flashes), else a quick update.
// flip = upside down, dark = white on black. Returns false when the screen didn't answer.
bool show(const uint8_t* fb, bool full, bool flip, bool dark);
uint32_t lastMs();  // how long the last update took

// while the screen works (BUSY), let the ESP32 nap in light sleep (about 0.3 mA instead of about 20 mA) between
// looks at BUSY. Off while the USB serial is in use: light sleep loses characters that come in.
void allowNap(bool on);
uint32_t nappedMs();  // light sleep during the last update

}  // namespace epd
