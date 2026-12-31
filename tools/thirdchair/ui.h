/* ui.h - words on stones, panels, buttons, the goal line */
#define INK C(0x1a1022)
#define CREAM C(0xfff2dc)
#define DIM C(0xb8a4b4)
#define AMBER C(0xffc050)
#define TEAL C(0x7fd8c4)
#define ORNG C(0xffa060)
#define ROSE C(0xff8090)
static int wrap(int f, const char *s, int x, int y, int w, int lh, u32 c, float a, int draw)     /* x < 0: in the middle; gives the number of lines */
{
    char l[90]; int n = 0, i = 0, li = 0; while (s[i]) { int k = 0, last = -1, j; for (;;) { char ch = s[i + k]; if (!ch || k > 84) { l[k] = 0; if (last < 0 || tw(f, l, 0) <= w) last = k; break; } if (ch == ' ') { l[k] = 0; if (tw(f, l, 0) > w) break; last = k; } l[k] = ch; k++; } if (last <= 0) last = k; for (j = 0; j < last; j++) l[j] = s[i + j]; l[j] = 0; if (draw) { if (x < 0) textc(f, y + li * lh, l, c, a, 0); else text(f, x, y + li * lh, l, c, a, 0); } li++; i += last; while (s[i] == ' ') i++; n++; if (n > 12) break; }
    return li;
}
static void shade_box(int y0, int y1, u32 c, float a) { int y; for (y = y0 < 0 ? 0 : y0; y < y1 && y < H; y++) span(y, 0, W, c, a); }
static void panel(int y) { int k; shade_box(y, H, INK, .84f); for (k = 0; k < 3; k++) span(y + k, 0, W, C(0xe8b868), .5f - k * .16f); }
static void rbox(int x, int y, int w, int h, u32 c, float a) { rect(x + 2, y, w - 4, h, c, a); rect(x + 1, y + 1, 1, h - 2, c, a); rect(x + w - 2, y + 1, 1, h - 2, c, a); rect(x, y + 2, 1, h - 4, c, a); rect(x + w - 1, y + 2, 1, h - 4, c, a); }
static int button(int x, int y, const char *s, u32 c) { int w = tw(2, s, 0) + 9; if (w < 17) w = 17; rbox(x, y + 1, w, 16, C(0), .5f); rbox(x, y, w, 15, c, 1); { int k, x2 = x + (w - tw(2, s, 0)) / 2; const char *p; for (k = 0; k < 1; k++) { int xx = x2; for (p = s; *p; p++) xx += glyph(2, xx, y - 1, *p, INK, 1); } } return x + w; }
static void arrow(float x, float y, int dir, float s, u32 c, float a) { static const float D[4][2] = { { 0, -1 }, { 0, 1 }, { -1, 0 }, { 1, 0 } }; float dx = D[dir][0], dy = D[dir][1]; tri(x + dx * s * 1.25f, y + dy * s * 1.25f, x - dy * s * 1.25f - dx * s * .5f, y + dx * s * 1.25f - dy * s * .5f, x + dy * s * 1.25f - dx * s * .5f, y - dx * s * 1.25f - dy * s * .5f, C(0x100810), a * .8f); tri(x + dx * s * .9f, y + dy * s * .9f, x - dy * s * .85f - dx * s * .3f, y + dx * s * .85f - dy * s * .3f, x + dy * s * .85f - dx * s * .3f, y - dx * s * .85f - dy * s * .3f, c, a); }
static void frame_(int x, int y, int w, int h, u32 c, float a) { rect(x + 2, y, w - 4, 2, c, a); rect(x + 2, y + h - 2, w - 4, 2, c, a); rect(x, y + 2, 2, h - 4, c, a); rect(x + w - 2, y + 2, 2, h - 4, c, a); }
static int nwords(const int8_t *w) { int n = 0; while (n < 8 && w[n] >= 0) n++; return n; }
static int nrm(int c, int l) { return l == L_O ? c == C_TAKE ? C_GIVE : c == C_COME ? C_GO : c : c; }
static int known(int c, int l);
/* a sentence of stones, the middle at cx */
static void sentence(const int8_t *w, int n, int lang, int cx, int y, int sz, int lit, float a)
{
    int t = sz ? TS_SMALL : TS_BIG, gap = sz ? 6 : 6, x = cx - (n * (t + gap) - gap) / 2, i; if (n * (t + gap) > 236 && !sz) { gap = 2; x = cx - (n * (t + gap) - gap) / 2; }
    for (i = 0; i < n; i++, x += t + gap) { int c = w[i], k = known(c, lang) || c == C_NEW, up = lit == i ? 3 : 0; const char *g = k ? gloss(c, lang) : "?"; tile_draw(sz, c, lang, x, y - up, a, lit == i ? 1.15f : 1); if (lit == i) glow(x + t / 2.f, y + t / 2.f, 34, AMBER, .5f); text(2, x + t / 2 - tw(2, g, 0) / 2, y + t - 1, g, k ? CREAM : AMBER, a, 0); }
}
