// C6 board: the touch screen (touch.cpp).
#pragma once
bool touchBegin();                       // after lcdBegin; true = a touch chip answered
bool touchRead(int* x, int* y);          // a finger is down (upright panel coordinates); call often
const char* touchName();
