#pragma once
/* The status light. XIAO ESP32S3 (DOCK_XIAO): the yellow USER LED on GPIO21 (on when low), dimmed by PWM.
 * DevKitC-1: the WS2812 RGB LED (GPIO48 on v1.0 boards, GPIO38 on v1.1; both driven), in one colour per pattern. */
typedef enum {
    LED_OFF,
    LED_SETUP,       /* fades in and out: the setup page is open (WiFi ERROR-DOCK) */
    LED_CONNECTING,  /* fast flicker: joining the WiFi */
    LED_WIFI,        /* slow, slow, fast, pause: on the WiFi, waiting for the FunKey */
    LED_FUNKEY,      /* two short blinks: FunKey found, choose MOUNT USB on it */
    LED_SYNC,        /* 3 fast, 1 slow: syncing with error.blue */
    LED_DONE,        /* on: done, press A Done / EJECT USB on the FunKey */
    LED_ERROR,       /* 5 very fast blinks, pause: something went wrong (tries again by itself) */
} led_mode_t;

/* the cable (cable.h), for the screen of the S3OLED board: its state, and test = somebody tapped BOOT */
extern volatile int led_cable, led_swapped, led_test;
void led_init(void);                 /* starts the light's own task */
void led_mode(led_mode_t m);
