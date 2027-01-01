/* oled.h - the little screen of the 01Space ESP32-S3 0.42" OLED (72 by 40, SSD1306, I2C: SDA 41, SCL 40, or 48 and 47): what to do now, in two lines, with a bar
 * that moves while it syncs. Without an answer from the screen it does nothing. */
#pragma once
#include <string.h>
#include "driver/i2c_master.h"
#include "font.h"
#include "cable.h"
static i2c_master_dev_handle_t scr;
static uint8_t ob[1 + 360];                      /* 0x40, then 5 rows of 72 columns of 8 dots */
static int oled_cmd(const uint8_t *c, int n) { uint8_t b[40] = { 0 }; memcpy(b + 1, c, (size_t)n); return i2c_master_transmit(scr, b, (size_t)n + 1, 50) == ESP_OK; }
static void oled_init(void)
{
    static const int P[2][2] = { { 41, 40 }, { 48, 47 } };      /* a later version of the board has the screen on 48 and 47 */
    i2c_master_bus_handle_t bus = NULL;
    for (int i = 0; i < 2 && !bus; i++) {
        i2c_master_bus_config_t bc = { .i2c_port = -1, .sda_io_num = P[i][0], .scl_io_num = P[i][1], .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7, .flags.enable_internal_pullup = true };
        if (i2c_new_master_bus(&bc, &bus) != ESP_OK) { bus = NULL; continue; }
        if (i2c_master_probe(bus, 0x3c, 100) != ESP_OK) { i2c_del_master_bus(bus); bus = NULL; }
    }
    if (!bus) return;
    i2c_device_config_t dc = { .dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = 0x3c, .scl_speed_hz = 400000 };
    if (i2c_master_bus_add_device(bus, &dc, &scr) != ESP_OK) { scr = NULL; return; }
    /* as U8g2's SSD1306_72X40_ER, which drives this screen in the Cloud Matrix */
    static const uint8_t I[] = { 0xae, 0xd5, 0x80, 0xa8, 0x27, 0xd3, 0x00, 0xad, 0x30, 0x8d, 0x14, 0x40, 0xa6, 0xa4, 0xa1, 0xc8, 0xda, 0x12, 0x81, 0x6f, 0xd9, 0x22, 0xdb, 0x20, 0x2e, 0x20, 0x02, 0xaf };
    if (!oled_cmd(I, sizeof I)) scr = NULL;
}
static void oled_text(int y, const char *s)      /* 10 letters a line, 7 dots each */
{
    int x = (72 - (int)strlen(s) * 7) / 2;
    for (; *s; s++, x += 7) for (int r = 0; r < 16; r++) for (int c = 0; c < 8; c++)
        if (FONT[*s - 32][r] >> (7 - c) & 1 && x + c >= 0 && x + c < 72) ob[1 + (y + r) / 8 * 72 + x + c] |= (uint8_t)(1 << ((y + r) & 7));
}
static void oled_show(led_mode_t m, uint32_t tick)
{
    static const char *T[][2] = { { "ERROR.SYNC", "DOCK" }, { "JOIN WIFI", "ERROR-DOCK" }, { "JOINING", "YOUR WIFI" }, { "READY", "PUT IT IN" }, { "ON FUNKEY:", "MOUNT USB" }, { "SYNCING", "LEAVE IT" }, { "DONE", "TAKE OUT" }, { "NOT ALL", "TRY AGAIN" } };
    static const char *K[][2] = { { "CABLE TEST", "NO SIGNAL" }, { "CHECKING", "THE CABLE" }, { "ONE WIRE", "IS LOOSE" }, { "CABLE OK", "" } };
    static int was = -1;
    int k = led_cable, sw = led_swapped, cable = led_test || (m == LED_WIFI && (k == CABLE_TRY || k == CABLE_BAD));
    int now = cable ? 100 + k * 2 + sw : (int)m, moves = cable ? k == CABLE_TRY || k == CABLE_NONE : m == LED_SYNC || m == LED_CONNECTING;
    if (!scr || (now == was && !moves)) return;
    memset(ob, 0, sizeof ob); ob[0] = 0x40;
    oled_text(0, cable ? K[k][0] : T[m][0]); oled_text(16, !cable ? T[m][1] : k == CABLE_OK ? (sw ? "I SWAPPED" : "AND GOOD") : K[k][1]);
    if (moves) for (int i = 0; i < 18; i++) ob[1 + 4 * 72 + (tick * 6 + (uint32_t)i) % 72] = 0x3c;
    was = now;
    for (int p = 0; p < 5; p++) {
        const uint8_t c[] = { (uint8_t)(0xb0 | p), 0x00 | (28 & 15), 0x10 | (28 >> 4) };
        uint8_t keep = ob[p * 72];
        if (!oled_cmd(c, sizeof c)) { was = -1; return; }
        ob[p * 72] = 0x40;                       /* the byte before this row is borrowed for "data follows" */
        if (i2c_master_transmit(scr, ob + p * 72, 73, 50) != ESP_OK) was = -1;
        ob[p * 72] = keep;
    }
}
