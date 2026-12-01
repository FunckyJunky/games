// config.h: version, pins and the error.blue address for ERROR-CUBE
// Board: Waveshare ESP32-S3-Touch-AMOLED-2.16 (480x480 AMOLED CO5300, touch CST9220, AXP2101, PCF85063,
// QMI8658, ES8311 + ES7210, TF card). Pins from Waveshare's wiki and pin_config.h.
#pragma once

// PICO-CUBE (esp32/PicoCube) builds from these same files: it has src/pico/pico_config.h, with its own name,
// version, update address and colours (the simulator passes it with -include)
#if !defined(PICO_CUBE) && __has_include("../pico/pico_config.h")
#include "../pico/pico_config.h"
#endif
// EAR-CUBE (esp32/EarCube) the same way: src/ear/ear_config.h
#if !defined(EAR_CUBE) && __has_include("../ear/ear_config.h")
#include "../ear/ear_config.h"
#endif
// DREAM-CUBE (esp32/DreamCube): src/dream/dream_config.h
#if !defined(DREAM_CUBE) && __has_include("../dream/dream_config.h")
#include "../dream/dream_config.h"
#endif
// NEWS-CUBE (esp32/NewsCube): src/news/news_config.h. All of ERROR-CUBE, starting in the NEWS web app
#if !defined(NEWS_CUBE) && __has_include("../news/news_config.h")
#include "../news/news_config.h"
#endif
// MUSIC-CUBE (esp32/MusicCube): src/music/music_config.h. An MP3 player with visualizers, its own screens only
#if !defined(MUSIC_CUBE) && __has_include("../music/music_config.h")
#include "../music/music_config.h"
#endif
// TOLK-CUBE (esp32/TolkCube): src/tolk/tolk_config.h. A Dutch <-> Ukrainian dictionary, its own screens only
#if !defined(TOLK_CUBE) && __has_include("../tolk/tolk_config.h")
#include "../tolk/tolk_config.h"
#endif
// LOG-CUBE (esp32/LogCube): src/log/log_config.h. A piece of wood for the LED matrix's fireplace, its own screens only
#if !defined(LOG_CUBE) && __has_include("../log/log_config.h")
#include "../log/log_config.h"
#endif
#if defined(NEWS_CUBE) || defined(MUSIC_CUBE) || defined(TOLK_CUBE) || defined(LOG_CUBE)
#define OWN_UI 1                                    // only its own screens: no ERROR-DOS menu, popups or opening things from afar
#endif
#if !defined(PICO_CUBE) && !defined(EAR_CUBE) && !defined(DREAM_CUBE) && !defined(NEWS_CUBE) && !defined(MUSIC_CUBE) && !defined(TOLK_CUBE) && !defined(LOG_CUBE)
#define FW_NAME "ERROR-CUBE"
#define FW_ID "error"                               // its id in ERROR-BIOS's list (public/cube/bios/catalog.json)
#define CUBE_VERSION "1.5.7"
#define FW_INFO_PATH "/cube/flash/firmware.json"     // newest firmware: {ver, path, size, md5, notes}
#endif
#define PICO_CUBE_INFO "/pico8/flash/firmware.json"  // the firmwares for this cube: each can install the others
#define EAR_CUBE_INFO "/ear/flash/firmware.json"
#define DREAM_CUBE_INFO "/dream/flash/firmware.json"
#define NEWS_CUBE_INFO "/news/flash/firmware.json"
#define ERROR_CUBE_INFO "/cube/flash/firmware.json"
#ifndef THEME_COLOR
#define THEME_COLOR cfg.color                        // SCHEMES[]: PICO-CUBE has its own
#endif
#define CUBE_HOST "error.blue"
#define CUBE_PORT 443
#define LINK_GAME "error-cube"                      // live link: /api/room/error-cube/<CODE>

// display (QSPI)
#define PIN_LCD_CS 12
#define PIN_LCD_SCLK 38
#define PIN_LCD_D0 4
#define PIN_LCD_D1 5
#define PIN_LCD_D2 6
#define PIN_LCD_D3 7
#define PIN_LCD_RST 39
// shared I2C: touch 0x5A, AXP2101 0x34, QMI8658 0x6B, PCF85063 0x51, ES8311 0x18, ES7210 0x40
#define PIN_SDA 15
#define PIN_SCL 14
#define PIN_TP_INT 11
#define PIN_TP_RST 40
// buttons: + / KEY (KEY3, low = pressed), BOOT / - (GPIO0), PWR goes to the AXP2101
#define PIN_KEY_PLUS 18
#define PIN_KEY_MINUS 0
// sound
#define PIN_I2S_MCLK 42
#define PIN_I2S_BCLK 9
#define PIN_I2S_WS 45
#define PIN_I2S_DOUT 8
#define PIN_I2S_DIN 10
#define PIN_PA 46
// TF card (SPI)
#define PIN_SD_MOSI 1
#define PIN_SD_SCK 2
#define PIN_SD_MISO 3
#define PIN_SD_CS 41
// interrupts
#define PIN_IMU_INT1 17
#define PIN_RTC_INT 13
