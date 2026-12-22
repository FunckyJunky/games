#pragma once
#include <stdint.h>
/* The status LED. XIAO ESP32S3 (DOCK_XIAO): the USER LED on GPIO21, on when low.
 * DevKitC-1: the WS2812 RGB LED, GPIO48 on v1.0 boards and GPIO38 on v1.1 (both driven). */
void led_init(void);
void led_show(int on, uint8_t r, uint8_t g, uint8_t b);
