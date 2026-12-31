/* the launcher's little screen on the PC: gcc -I$U8G2/src/clib oled.c $U8G2/src/clib/u8*.c -o oled && ./oled out.pgm */
#include <stdlib.h>
#include "u8g2.h"
#include "../oled_ui.h"
static uint8_t cb(u8x8_t* a, uint8_t b, uint8_t c, void* d) { return 1; }
int main(int c, char** v) {
  static u8g2_t g; u8g2_Setup_ssd1306_i2c_72x40_er_f(&g, U8G2_R0, cb, cb); u8g2_InitDisplay(&g);
  OledState S[] = { {O_CHECK}, {O_MENU,"PET",0,0,6,0,1,0,1}, {O_MENU,"PET",0,0,6,0,1,0,1}, {O_MENU,"CAMPFIRE",0,2,6,0,1,0,0,0.6f}, {O_MENU,"PET",0,2,6,0,1,0,1,0.3f},
    {O_MENU,"WIFI",0,5,6,0,0,1,0,0.5f}, {O_MENU,"PLAYER",0,5,6,14,1,0,1}, {O_INSTALL,"CAMPFIRE",47}, {O_START,"PLAYER"}, {O_NOWIFI,"",0,0,0,0,0,0,0,0.7f}, {O_SETUP,"ERROR-LINK-DAF0"}, {O_SETUP,"ERROR-LINK-DAF0"},
    {O_PHONE}, {O_PHONE}, {O_JOIN,"ziggozuuring1993"}, {O_WIFIOK}, {O_BADPASS}, {O_CRASHED,"PET",0,0,6,0,1,0,1} };
  unsigned M[] = {0,0,2000,0,0,0,0,0,0,0,0,4000,0,4000,1500,0,0,0};
  int n = sizeof S / sizeof *S, C = 6, R = (n + 5) / 6, Z = 4, W = C * (72 * Z + 12), H = R * (40 * Z + 12);
  unsigned char* o = calloc(W, H); memset(o, 60, W * H);
  for (int i = 0; i < n; i++) { S[i].ms = M[i]; S[i].wifi = i != 5; oledDraw(&g, &S[i]); uint8_t* b = u8g2_GetBufferPtr(&g); int bw = 8 * u8g2_GetBufferTileWidth(&g);
    for (int y = 0; y < 40 * Z; y++) for (int x = 0; x < 72 * Z; x++) o[(i / C * (40 * Z + 12) + 6 + y) * W + i % C * (72 * Z + 12) + 6 + x] = b[y / Z / 8 * bw + x / Z] >> (y / Z % 8) & 1 ? 255 : 0; }
  FILE* f = fopen(v[1], "wb"); fprintf(f, "P5 %d %d 255\n", W, H); fwrite(o, 1, W * H, f); return 0;
}
