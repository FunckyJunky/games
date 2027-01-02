/* ui.h - panels, buttons, arrows */
#define INK C(0x0c0a1e)
#define CREAM C(0xfff4e0)
#define DIM C(0x9a9cc4)
#define AMBER C(0xffc44c)
#define TEAL C(0x8cc8ff)
#define ORNG C(0xffa060)
#define ROSE C(0xff6a5c)
static int wrap(int f, const char *s, int x, int y, int w, int lh, u32 c, float a, int draw)     /* x < 0: in the middle; gives the number of lines */
{
    char l[90]; int n = 0, i = 0, li = 0; while (s[i]) { int k = 0, last = -1, j; for (;;) { char ch = s[i + k]; if (!ch || k > 84) { l[k] = 0; if (last < 0 || tw(f, l, 0) <= w) last = k; break; } if (ch == ' ') { l[k] = 0; if (tw(f, l, 0) > w) break; last = k; } l[k] = ch; k++; } if (last <= 0) last = k; for (j = 0; j < last; j++) l[j] = s[i + j]; l[j] = 0; if (draw) { if (x < 0) textc(f, y + li * lh, l, c, a, 0); else text(f, x, y + li * lh, l, c, a, 0); } li++; i += last; while (s[i] == ' ') i++; n++; if (n > 12) break; }
    return li;
}
static void shade_box(int y0, int y1, u32 c, float a) { int y; for (y = y0 < 0 ? 0 : y0; y < y1 && y < H; y++) span(y, 0, W, c, a); }
static void panel(int y) { int k; shade_box(y, H, INK, .84f); for (k = 0; k < 3; k++) span(y + k, 0, W, C(0xffc44c), .5f - k * .16f); }
static void rbox(int x, int y, int w, int h, u32 c, float a) { rect(x + 2, y, w - 4, h, c, a); rect(x + 1, y + 1, 1, h - 2, c, a); rect(x + w - 2, y + 1, 1, h - 2, c, a); rect(x, y + 2, 1, h - 4, c, a); rect(x + w - 1, y + 2, 1, h - 4, c, a); }
static int button(int x, int y, const char *s, u32 c) { int w = tw(2, s, 0) + 9; if (w < 17) w = 17; rbox(x, y + 1, w, 16, C(0), .5f); rbox(x, y, w, 15, c, 1); { int k, x2 = x + (w - tw(2, s, 0)) / 2; const char *p; for (k = 0; k < 1; k++) { int xx = x2; for (p = s; *p; p++) xx += glyph(2, xx, y - 1, *p, INK, 1); } } return x + w; }
static void arrow(float x, float y, int dir, float s, u32 c, float a) { static const float D[4][2] = { { 0, -1 }, { 0, 1 }, { -1, 0 }, { 1, 0 } }; float dx = D[dir][0], dy = D[dir][1]; tri(x + dx * s * 1.25f, y + dy * s * 1.25f, x - dy * s * 1.25f - dx * s * .5f, y + dx * s * 1.25f - dy * s * .5f, x + dy * s * 1.25f - dx * s * .5f, y - dx * s * 1.25f - dy * s * .5f, C(0x100810), a * .8f); tri(x + dx * s * .9f, y + dy * s * .9f, x - dy * s * .85f - dx * s * .3f, y + dx * s * .85f - dy * s * .3f, x + dy * s * .85f - dx * s * .3f, y - dx * s * .85f - dy * s * .3f, c, a); }
static void frame_(int x, int y, int w, int h, u32 c, float a) { rect(x + 2, y, w - 4, 2, c, a); rect(x + 2, y + h - 2, w - 4, 2, c, a); rect(x, y + 2, 2, h - 4, c, a); rect(x + w - 2, y + 2, 2, h - 4, c, a); }
