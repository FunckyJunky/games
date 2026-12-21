/* led.c - the ESP32-S3-DevKitC-1's WS2812 RGB LED, through the RMT peripheral.
 * Board v1.0 has it on GPIO48, v1.1 on GPIO38; this drives both pins. */
#include "led.h"
#include "driver/rmt_tx.h"
#include "esp_log.h"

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

void led_set(uint8_t r, uint8_t g, uint8_t b)
{
    uint8_t grb[3] = { g, r, b };
    rmt_transmit_config_t tc = { .loop_count = 0 };
    for (int i = 0; i < 2; i++)
        if (chan[i]) rmt_transmit(chan[i], enc, grb, sizeof grb, &tc);
    for (int i = 0; i < 2; i++)
        if (chan[i]) rmt_tx_wait_all_done(chan[i], 100);
}
