#pragma once
#include <stdint.h>
/* The DevKitC-1's RGB LED: GPIO48 on v1.0 boards, GPIO38 on v1.1. Both are driven. */
void led_init(void);
void led_set(uint8_t r, uint8_t g, uint8_t b);
