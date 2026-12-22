/* led.c - the status LED: a plain LED on the XIAO ESP32S3, the WS2812 on the DevKitC-1. */
#include "led.h"
#include "driver/gpio.h"
#include "driver/rmt_tx.h"

#ifdef DOCK_XIAO

#define LED_PIN 21                      /* USER LED, on when the pin is low */
void led_init(void)
{
    gpio_reset_pin(LED_PIN);
    gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT);
    gpio_set_level(LED_PIN, 1);
}
void led_show(int on, uint8_t r, uint8_t g, uint8_t b)
{
    (void)r; (void)g; (void)b;
    gpio_set_level(LED_PIN, on ? 0 : 1);
}

#else

static const int pins[2] = { 48, 38 };
static rmt_channel_handle_t chan[2];
static rmt_encoder_handle_t enc;

void led_init(void)
{
    rmt_bytes_encoder_config_t bc = {
        .bit0 = { .level0 = 1, .duration0 = 3, .level1 = 0, .duration1 = 9 },   /* 0.3 us high, 0.9 us low */
        .bit1 = { .level0 = 1, .duration0 = 9, .level1 = 0, .duration1 = 3 },   /* 0.9 us high, 0.3 us low */
        .flags.msb_first = 1,
    };
    if (rmt_new_bytes_encoder(&bc, &enc) != ESP_OK) return;
    for (int i = 0; i < 2; i++) {
        rmt_tx_channel_config_t cfg = {
            .gpio_num = pins[i],
            .clk_src = RMT_CLK_SRC_DEFAULT,
            .resolution_hz = 10 * 1000 * 1000,
            .mem_block_symbols = 64,
            .trans_queue_depth = 2,
        };
        if (rmt_new_tx_channel(&cfg, &chan[i]) == ESP_OK) rmt_enable(chan[i]);
        else chan[i] = NULL;
    }
}

void led_show(int on, uint8_t r, uint8_t g, uint8_t b)
{
    uint8_t grb[3] = { on ? g : 0, on ? r : 0, on ? b : 0 };
    rmt_transmit_config_t tc = { .loop_count = 0 };
    for (int i = 0; i < 2; i++)
        if (chan[i]) rmt_transmit(chan[i], enc, grb, sizeof grb, &tc);
    for (int i = 0; i < 2; i++)
        if (chan[i]) rmt_tx_wait_all_done(chan[i], 100);
}

#endif
