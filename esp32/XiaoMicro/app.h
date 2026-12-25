// MICRO.OCO: what the parts share. See XiaoMicro.ino.
#pragma once
#include <Arduino.h>
#define MO_VERSION "1.4"

struct Settings {
  // camera
  int res = 1, q = 1;                 // 0 320x240, 1 640x480, 2 800x600, 3 1280x720 · 0 small, 1 normal, 2 sharp
  bool flip = false, mirror = false;
  int night = 0;                      // 0 off, 1 night, 2 extra dark: the sensor may take longer and amplify more
  int ev = 0;                         // exposure -2..2
  // battery
  int bat = 0;                        // 0 USB only, 1 a battery without resistors (estimated), 2 with two resistors on D0 (measured)
  int cap = 500;                      // mAh (only for the page's estimate)
  int low = 8;                        // percent: below this it goes to sleep to save the cell
  int fps = 10;                       // at most this many pictures a second on battery; 0 = as fast as it goes
  float cal = 1.0f;                   // multimeter / measured
};
extern Settings S;
void saveSettings();

namespace battery {
void begin();
void tick();                          // every loop
int percent();                        // 0..100, -1 = unknown
void full();                          // estimated: it was just charged
int milli();                          // the cell, mV
bool usb();                           // a computer on the USB-C (a plain charger can't be seen)
bool empty();                         // below the limit for a while
int readNow();                        // one measurement, mV
int toPercent(int mv);
}

namespace cam {
bool on(bool forShot = false);        // power it up with the settings
void off();                           // standby: the sensor can't be switched off on this board
bool isOn();
const char* name();                   // OV2640, OV3660, "" = none found
bool small(const uint8_t* jpg, size_t len, int w, int h, int div, uint8_t* out);   // RGB565, div 1, 2, 4, 8
extern bool be;                       // and which byte of it comes first (found out at the start)
void findOrder();
void look();                          // flip, mirror, night, exposure
}

namespace mic {
static const int PART = 4000;         // a quarter of a second, 8 bit mu-law, 16 kHz
void on();
void off();
bool isOn();
bool works();
size_t next(uint8_t* out);            // out: 8 + PART bytes; 0 = nothing ready
}
void led();                           // the orange light: on while the camera looks or the microphone listens

namespace net {
void begin();
void scan();                          // NET <dBm>|<channel>|<1 = open>|<name> ... END SCAN <n>
void newWifi();
void newCode();
void shot();                          // SHOT <base64 JPEG>
void printState();                    // LINK <state>|<wifi>|<ip>|<dBm>|<watching>|<message>
bool resting();                       // nothing going on: may sleep
void bye();                           // before deep sleep
}
