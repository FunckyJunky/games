/* led.c - the status light's patterns (see led.h). Each blink pattern is a list of times in ms, on first. */
#include "led.h"
#include <math.h>
#ifdef DOCK_S3OLED
#include "oled.h"
#endif
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"

static const int p_connecting[] = { 80, 120, 0 };
static const int p_wifi[]       = { 500, 300, 500, 300, 120, 1300, 0 };                 /* slow slow fast (pause) */
static const int p_funkey[]     = { 120, 180, 120, 1580, 0 };
static const int p_sync[]       = { 100, 100, 100, 100, 100, 100, 650, 750, 0 };       /* 3 fast 1 slow */
static const int p_error[]      = { 60, 60, 60, 60, 60, 60, 60, 60, 60, 1400, 0 };

static volatile led_mode_t mode = LED_OFF;
volatile int led_cable, led_swapped, led_test;
void led_mode(led_mode_t m) { mode = m; }

#ifdef DOCK_XIAO
#include "driver/ledc.h"
#define LED_PIN 21
static void hw_init(void)
{
    ledc_timer_config_t t = { .speed_mode = LEDC_LOW_SPEED_MODE, .duty_resolution = LEDC_TIMER_10_BIT,
                              .timer_num = LEDC_TIMER_0, .freq_hz = 5000, .clk_cfg = LEDC_AUTO_CLK };
    ledc_timer_config(&t);
    ledc_channel_config_t c = { .gpio_num = LED_PIN, .speed_mode = LEDC_LOW_SPEED_MODE, .channel = LEDC_CHANNEL_0,
                                .timer_sel = LEDC_TIMER_0, .duty = 0, .hpoint = 0, .flags.output_invert = 1 };
    ledc_channel_config(&c);
}
static void hw_level(int lvl, led_mode_t m)          /* lvl 0..255 */
{
    (void)m;
    uint32_t duty = (uint32_t)(lvl * lvl) * 1023 / (255 * 255);   /* looks even to the eye */
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}
#else
#include "driver/rmt_tx.h"
#ifdef DOCK_S3OLED
#define NPIN 1
static const int pins[NPIN] = { 39 };          /* 01Space ESP32-S3 0.42" OLED */
#else
#define NPIN 2
static const int pins[NPIN] = { 48, 38 };
#endif
static rmt_channel_handle_t chan[NPIN];
static rmt_encoder_handle_t enc;
static void hw_init(void)
{
    rmt_bytes_encoder_config_t bc = {
        .bit0 = { .level0 = 1, .duration0 = 3, .level1 = 0, .duration1 = 9 },
        .bit1 = { .level0 = 1, .duration0 = 9, .level1 = 0, .duration1 = 3 },
        .flags.msb_first = 1,
    };
    if (rmt_new_bytes_encoder(&bc, &enc) != ESP_OK) return;
    for (int i = 0; i < NPIN; i++) {
        rmt_tx_channel_config_t cfg = { .gpio_num = pins[i], .clk_src = RMT_CLK_SRC_DEFAULT, .resolution_hz = 10000000,
                                        .mem_block_symbols = 64, .trans_queue_depth = 2 };
        if (rmt_new_tx_channel(&cfg, &chan[i]) == ESP_OK) rmt_enable(chan[i]); else chan[i] = NULL;
    }
}
static void hw_level(int lvl, led_mode_t m)
{
    static const uint8_t rgb[][3] = { {0,0,0}, {60,0,80}, {0,40,80}, {0,0,80}, {0,60,60}, {80,60,0}, {0,80,0}, {90,0,0} };
    uint8_t grb[3] = { (uint8_t)(rgb[m][1] * lvl / 255), (uint8_t)(rgb[m][0] * lvl / 255), (uint8_t)(rgb[m][2] * lvl / 255) };
    rmt_transmit_config_t tc = { .loop_count = 0 };
    for (int i = 0; i < NPIN; i++) if (chan[i]) rmt_transmit(chan[i], enc, grb, sizeof grb, &tc);
    for (int i = 0; i < NPIN; i++) if (chan[i]) rmt_tx_wait_all_done(chan[i], 50);
}
#endif

static const int *pattern(led_mode_t m)
{
    switch (m) {
    case LED_CONNECTING: return p_connecting;
    case LED_WIFI: return p_wifi;
    case LED_FUNKEY: return p_funkey;
    case LED_SYNC: return p_sync;
    case LED_ERROR: return p_error;
    default: return NULL;
    }
}

static void led_task(void *arg)
{
    led_mode_t cur = (led_mode_t)-1;
    int idx = 0, left = 0, last = -1;
    uint32_t t = 0;
    for (;; t += 20) {
        led_mode_t m = mode;
        if (m != cur) { cur = m; idx = 0; left = 0; t = 0; }
        int lvl = 0;
        const int *p = pattern(m);
        if (m == LED_DONE) lvl = 255;
        else if (m == LED_SETUP) lvl = (int)(127.5f - 127.5f * cosf((float)(t % 2400) * (6.2831853f / 2400.f)));
        else if (p) {
            if (left <= 0) {
                if (left < 0 || t) idx++;
                if (!p[idx]) idx = 0;
                left = p[idx];
            }
            lvl = (idx % 2 == 0) ? 255 : 0;
            left -= 20;
        }
#ifdef DOCK_S3OLED
        if (t % 200 == 0) oled_show(m, t / 200);
#endif
        if (lvl != last || m == LED_SETUP) { hw_level(lvl, m); last = lvl; }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

void led_init(void)
{
    hw_init();
    hw_level(0, LED_OFF);
#ifdef DOCK_S3OLED
    oled_init();
#endif
    xTaskCreate(led_task, "led", 4096, NULL, 3, NULL);
}
