// HOME FRONT firmware settings. One sketch, three boards (the build picks by chip, and HF_RLCD for the RLCD):
//  - ESP32-S3: Waveshare / diymore ESP32-S3-LCD-1.47 (or 1.47B), 172x320 ST7789, used sideways (320x172).
//  - ESP32-C6: Waveshare ESP32-C6-Touch-AMOLED-1.8, 368x448 AMOLED (CO5300, or SH8601 on the first version) with
//    touch, no PSRAM. It draws a 224x184 picture, shown at 2x on the 448x368 panel (lcd.h, lcd_amoled.cpp).
//  - ESP32-S3 with HF_RLCD: Waveshare ESP32-S3-RLCD-4.2, 4.2" reflective LCD, 400x300 black and white (lcd_rlcd.cpp).
#pragma once
#include "sdkconfig.h"

#define HF_VERSION      "1.20"

// The RLCD board is an ESP32-S3 too, so it is chosen by hand: its build passes -DHF_RLCD=1
// (tools/rlcd-fwpub.sh; in the Arduino IDE, change the 0 below to 1).
#ifndef HF_RLCD
#define HF_RLCD         0
#endif

#if CONFIG_IDF_TARGET_ESP32C6
#define HF_C6           1
#define HF_HW           "c6-amoled-1.8"   // in the hello: error.blue picks this board's firmware for updates
#elif HF_RLCD
#define HF_C6           0
#define HF_HW           "s3-rlcd-4.2"
#else
#define HF_C6           0
#define HF_HW           "s3-lcd-1.47"
#endif

// error.blue: the device's web app lives at https://error.blue/thuisfront/dev, its connection is this WebSocket
#define HF_HOST         "error.blue"
#define HF_PORT         443
#define HF_WS_PATH      "/thuisfront/dev/ws"

// the setup WiFi the board makes when it has no WiFi: HOMEFRONT-XXXX (open), page at http://192.168.4.1
#define HF_AP_PREFIX    "HOMEFRONT-"

#if HF_C6
// ---- ESP32-C6-Touch-AMOLED-1.8 (Waveshare's pin list, the same on every version of the board) ----
#define PIN_AMOLED_CS   5
#define PIN_AMOLED_CLK  0
#define PIN_AMOLED_D0   1
#define PIN_AMOLED_D1   2
#define PIN_AMOLED_D2   3
#define PIN_AMOLED_D3   4
#define AMOLED_W        368               // the panel, upright
#define AMOLED_H        448
#define AMOLED_HZ       40000000          // QSPI clock
#define PIN_I2C_SDA     8                 // touch, motion sensor, IO expander, power chip, clock chip
#define PIN_I2C_SCL     7
#define PIN_TOUCH_INT   15
#define EXP_ADDR        0x20              // TCA9554 IO expander: pin 4 = screen reset, 5 = touch reset, 7 = speaker amp
#define EXP_LCD_RST     4
#define EXP_TP_RST      5
#define TOUCH_CST820    0x15              // V2 / V3 board (CO5300 screen)
#define TOUCH_FT3168    0x38              // first board (SH8601 screen)
#define PIN_BUTTON      9                 // BOOT
#define PIN_RGB         -1                // no RGB LED on this board
#elif HF_RLCD
// ---- ESP32-S3-RLCD-4.2 (screen pins in lcd_rlcd.cpp) ----
#define PIN_BUTTON      0           // BOOT
#define PIN_KEY         18          // KEY: COMM CHAT and back
#define PIN_RGB         -1          // no RGB LED (GPIO 38 is the TF card's clock here)
#else
// ---- ESP32-S3-LCD-1.47 (the same on the 1.47 and the 1.47B, only the backlight differs) ----
#define PIN_LCD_MOSI    45
#define PIN_LCD_SCLK    40
#define PIN_LCD_CS      42
#define PIN_LCD_DC      41
#define PIN_LCD_RST     39
// backlight: -1 = find out: the 1.47B has a QMI8658 motion sensor on SDA 48 / SCL 47 and its backlight on 46;
// the plain 1.47 has its backlight on 48
#define PIN_LCD_BL      -1
#define LCD_SPI_HZ      80000000
#define LCD_ROW_OFFSET  34          // the 172 visible lines sit at 34..205 of the chip's 240

#define PIN_BUTTON      0           // BOOT
#define PIN_RGB         38          // the RGB LED
#endif

// how long to try one WiFi network (ms), at full power and then at low power
#define WIFI_TRY_MS     12000
