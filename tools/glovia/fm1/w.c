/* The FM-1's own screen of JAM WITH GLOVIA in the Glovia app on the phone: her hut is drawn by the very same code
 * (../glo12/app.c), and fed with what the FM-1 tells (glo_net.inc). Nothing sounds here. */
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <math.h>
#include "plat.h"
#include "app.h"
static void lcd_sync(void) {}
#define GLO_WEB 1
static float w_say;
static uint32_t PX[240 * 240], NOW;
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p)
{
    uint32_t i, j;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++, p++)
            if (x + i < 240u && y + j < 240u) {
                uint32_t c = (uint32_t)(*p >> 8 | (*p & 255u) << 8), r = c >> 11, g = c >> 5 & 63u, b = c & 31u;
                PX[(y + j) * 240u + x + i] = 0xff000000u | (b << 3 | b >> 2) << 16 | (g << 2 | g >> 4) << 8 | (r << 3 | r >> 2);
            }
}
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c) { (void)x, (void)y, (void)w, (void)h, (void)c; }
#define ANN_NOW 0
static int ann_on(void) { return 0; }
static int ann_where(void) { return 0; }
static void ann_say(const char *a, int b, int c) { (void)a, (void)b, (void)c; }
static void ann_tick(uint32_t t) { (void)t; }
#include "gfx.c"
static uint32_t plat_remote_keys(void) { return 0; }
#include "touch.h"
#include "touch.c"
#include "app.c"
uint32_t plat_ms(void) { return NOW; }
#define OUT(n) __attribute__((export_name(#n)))
static float w_beat;                         /* where the music is, in steps */
static uint32_t w_you, w_her, w_t;
static uint8_t w_go;
OUT(zet) void zet(uint32_t bpm, uint32_t key, uint32_t mood, uint32_t var, uint32_t kit, uint32_t gkit, uint32_t sel, uint32_t fl, uint32_t en, uint32_t you, uint32_t her, uint32_t book, int32_t root, uint32_t kind, uint32_t hers)
{
    SG.bpm = (uint8_t)clamp((int32_t)bpm, 40, 200), SG.key = (uint8_t)(key % 12u), SG.mood = mood & 3u, SG.var = (uint8_t)(var % NVAR);
    SG.kit = (uint8_t)(kit % nkit());
    if (SG.gkit != gkit % nkit()) SG.gkit = (uint8_t)(gkit % nkit()), g_task = w_go ? 3 : 0;
    if (!w_go) G.kit = SG.gkit;
    SG.m[M_SEL] = (uint8_t)clamp((int32_t)sel, 0, 10), sel_now = SG.m[M_SEL];
    playing = fl & 1u, paused = (fl & 2u) != 0, asleep = (fl & 4u) != 0, idle_ = (fl & 8u) != 0, spin_down = 0;
    SG.energy = 5, flow = (float)en, jturn = hers ? 1 : 0;
    if (w_go) {                              /* the new notes go up one by one, not all in one frame */
        if (you > lead_hits - g_hits + w_you) w_you = you - (lead_hits - g_hits);
        if (her > g_hits + w_her) w_her = her - g_hits;
        if (w_you > 8u) lead_hits += w_you - 8u, w_you = 8;
        if (w_her > 8u) lead_hits += w_her - 8u, g_hits += w_her - 8u, w_her = 8;
        if (book > BOOK.count) fly_t = nod_t = NOW | 1u;
    } else
        g_hits = her, lead_hits = you + her, ui.spark_seen = lead_hits;
    hist_n = 1;
    BOOK.count = book < NBOOK ? book : NBOOK;
    if (root >= 0) chord_root = (uint8_t)(root % 12), chord_kind = (uint8_t)kind;
    w_go = 1;
}
OUT(beeld) uint32_t *beeld(uint32_t ms)
{
    uint32_t dt = ms - NOW, s, p;
    NOW = ms;
    if (dt > 200u) dt = 200;
    if (playing && !paused) {
        p = (uint32_t)w_beat;
        w_beat += (float)dt * (float)SG.bpm / 15000.0f;
        if (w_beat >= 64.0f) w_beat -= 64.0f;
        s = (uint32_t)w_beat & 63u, pos = s, song_t0 += s != p;
        if (s != p && SG.m[M_SEL]) {
            if (!(s & 7u)) lv_kick = 1;
            if ((s & 7u) == 4u) lv_snare = 1;
            if (!(s & 1u)) lv_hat = 0.8f;
        }
    }
    lv_kick *= 0.82f, lv_snare *= 0.82f, lv_hat *= 0.7f;
    if (NOW - w_t > 130u && (w_you || w_her)) {
        w_t = NOW;
        if (w_you && (!w_her || (NOW & 1u))) w_you--, lead_hits++;
        else if (w_her) w_her--, lead_hits++, g_hits++;
    }
    draw();
    return PX;
}

OUT(zeg) void zeg(float v) { w_say = v; }
OUT(draai) void draai(void) { g_task = 3; }
/* she alone, for the way into the FM-1 and out of it: her own drawing, 72 by 72, nothing behind her */
OUT(pop_) uint32_t *pop_(float ph, float mv, float tw, float wv, int blink, int side, int up)
{
    static uint32_t o[72 * 72];
    int32_t i, j, a = arm, s = sit;
    float w = sway;
    arm = up, sit = 0, sway = 0;
    glovia(ph, mv, tw, wv, blink, side, 0);
    arm = a, sit = s, sway = w;
    for (j = 0; j < 72; j++)
        for (i = 0; i < 72; i++)
            o[j * 72 + i] = sm[j][i] ? 0xff000000u | (sp[j][i] & 255u) << 16 | (sp[j][i] & 0xff00u) | sp[j][i] >> 16 & 255u : 0;
    return o;
}
/* where she stands in the picture, for the little window on her */
OUT(gx) float gx(void) { return G.x; }
/* 1: she sits on the floor, with the guitar */
OUT(zit) int zit(void) { return sit; }
