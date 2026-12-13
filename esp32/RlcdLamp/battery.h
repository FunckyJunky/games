// Battery for the Waveshare ESP32-S3-RLCD-4.2 (18650 holder, ETA6098 charger), shared by every RLCD program.
// The master copy is esp32/common/rlcd_battery/; tools/rlcd-battery-sync.sh copies it into each sketch.
//
// What the board gives us: the battery's voltage on GPIO 4 (ADC1, 200k/100k divider = 1:3). The charger's STAT pin
// only drives the board's LED and USB power (VBUS) goes to no pin, so "charging" is worked out:
//  - a computer on the USB port (the USB-serial sees its frames)            -> on power
//  - the voltage jumps up by 30+ mV and stays up (a charger plugged in)      -> on power, until it jumps down again
//  - the voltage keeps rising for minutes, or sits at the charger's 4.2 V   -> on power
// While on power the percentage only goes up (the charger lifts the voltage, so it is an estimate).
#pragma once
#include <stdint.h>
#include <stddef.h>

namespace battery {

typedef void (*Px)(int x, int y, bool lit);

void  begin(int pin = 4);
void  update();          // call often (every loop is fine): reads at most 4 times a second
bool  present();         // a battery in the holder (a sensible voltage)
float volts();           // smoothed battery voltage
int   percent();         // 0..100, steadied (what the icon shows)
bool  charging();        // on USB power and not full yet
bool  power();           // on USB power (charging or full)
bool  full();            // on USB power and full
bool  usbHost();         // a computer on the USB port
const char* status();    // "ON BATTERY", "CHARGING", "FULL", "NO BATTERY"
void  describe(char* out, size_t n);  // "3.92 V  72 %  CHARGING (USB)"
uint32_t stamp();        // changes whenever what the icon shows changes (to redraw only then)

// The indicator: [bolt] 87% [|||||  ]  (bolt only on power).
// size 1 = 11 px high (5x7 digits); size 2 = 14 px high, double-height digits like the 8x16 DOS text.
// ink = the colour of the marks; the box behind it (1 px margin round it) is painted !ink.
int  width(int size = 1);
int  height(int size = 1);
int  draw(int x, int y, Px px, bool ink = true, int size = 1);       // top-left; returns the width
int  drawRight(int xr, int y, Px px, bool ink = true, int size = 1); // right edge at xr; returns the left x

#ifndef ARDUINO
void simSet(float v, bool power);  // the PC simulators: a made-up battery
#endif

}  // namespace battery
