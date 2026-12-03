// The 320x172 screen: an index buffer (one byte per pixel) turned into colours while it is sent.
// S3 board: the 1.47" LCD shows it as it is. C6 board: the 1.8" AMOLED (368x448) shows it bigger, turned any of
// four ways (lcd_amoled.cpp).
#pragma once
#include <stdint.h>
#include "config.h"

#define LCD_W 320
#define LCD_H 172

#if HF_C6
void lcdBegin(int turn);                     // turn: quarter turns, 0 = upright (the picture across the short side)
void lcdTurn(int turn);
int lcdTurnNow();
bool lcdIsSh8601();                          // the first board version's screen chip (else CO5300)
bool lcdToFb(int px, int py, int* fx, int* fy);   // a point on the panel -> the 320x172 picture (false = outside it)
// C6: "plane" in lcdPush is 8-bit (G.big, passed as a uint16_t pointer): its colours come from this 256-colour table
void lcdPlanePal(const uint16_t* pal);
#else
void lcdBegin(bool flip);
void lcdFlip(bool flip);                     // turn the picture round (USB plug left or right)
#endif
// lutDim != null: scanlines. plane != null: pixels with colour number 255 take their colour from it (photo / colour video)
void lcdPush(const uint8_t* fb, const uint16_t* lut, const uint16_t* lutDim, const uint16_t* plane);
void lcdBacklight(int percent);              // 0 = off
int lcdBacklightPin();
uint16_t lcdColor(int r, int g, int b);      // RGB565 the way the panel takes it from memory
