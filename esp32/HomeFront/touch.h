// C6 board: the touch screen (touch.cpp).
#pragma once
bool touchBegin();                       // after lcdBegin; true = a touch chip answered
bool touchRead(int* x, int* y);          // a finger is down (upright panel coordinates); call often
const char* touchName();
// the PWR button: the AXP2101 power chip (I2C 0x34) notes its short presses (holding it 6 s still switches off)
bool pwrKeyBegin();                      // after lcdBegin; true = the power chip answered
bool pwrKeyShort();                      // a short press since the last call (call often)
