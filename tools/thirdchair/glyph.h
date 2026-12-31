/* glyph.h - one picture for every meaning, made of a round half and a straight half.  The Oomu write the round half, the Krit the straight one */
enum { C_WATER, C_FISH, C_STONE, C_SUN, C_TREE, C_HOUSE, C_CHILD, C_GIVE, C_TAKE, C_YOU, C_WE, C_NO, C_GOOD, C_SLEEP, C_FIRE, C_MANY, C_BIG, C_COME, C_GO, C_WAR, C_SONG, C_WORD, C_HEART, NC, C_HAND = C_GIVE, C_WALK = C_GO, C_NEW = 30, C_END = -1 };
enum { L_O, L_K, L_BOTH };                                      /* languages */
static const char *GLOSS[NC][2] = { { "water", 0 }, { "fish", 0 }, { "stone", 0 }, { "sun", 0 }, { "tree", 0 }, { "house", 0 }, { "child", 0 }, { "give", "give" }, { "take", "take" }, { "you", 0 }, { "we", 0 }, { "no", 0 }, { "good", 0 }, { "sleep", 0 }, { "fire", 0 }, { "many", 0 }, { "big", 0 }, { "come", 0 }, { "go", 0 }, { "war", 0 }, { "song", 0 }, { "word", 0 }, { "heart", 0 } };
typedef struct { float x, y, rx, ry, a, b; } Arc;  typedef struct { float a, b, c, d; } Lin;
#define FC 0, 1
static const Arc ARCS[NC][4] = {
    { { -3.2f, -1, 3.2f, 2.8f, .5f, 1 }, { 3.2f, -1, 3.2f, 2.8f, 0, .5f }, { -3.2f, 5, 3.2f, 2.8f, .5f, 1 }, { 3.2f, 5, 3.2f, 2.8f, 0, .5f } }, { { -2, 0, 6.5f, 4.8f, FC }, { -5, -1, .7f, .7f, FC } }, { { 0, 6, 8.5f, 11, .5f, 1 }, { -2, 2, 2.6f, 3, .5f, .8f } }, { { 0, 0, 5, 5, FC }, { 0, 0, 2.2f, 2.2f, .45f, .80f } }, { { 0, -3.6f, 6.6f, 5.6f, FC }, { 2.4f, -4, 1.4f, 1.4f, FC }, { -2.6f, -2.4f, 1.4f, 1.4f, FC } }, { { 0, 9, 3, 6, .5f, 1 }, { 0, -2.4f, 1.6f, 1.6f, FC } },
    { { 0, -.5f, 3.4f, 3.4f, FC }, { 0, 7, 9, 15, .58f, .92f } }, { { 0, 0, 7.5f, 7.5f, 0, .5f }, { 0, .5f, 2.3f, 2.3f, FC } }, { { 0, 0, 7.5f, 7.5f, 0, .5f }, { 0, .5f, 2.3f, 2.3f, FC } }, { { 0, 0, 8, 6, FC }, { 0, 0, 2, 2, FC } }, { { -3.4f, 0, 4.6f, 4.6f, FC }, { 3.4f, 0, 4.6f, 4.6f, FC } }, { { 0, 0, 8.6f, 8.6f, FC } }, { { 0, 0, 7.5f, 7.5f, .04f, .46f } },
    { { -4.6f, -4, 3.4f, 3.2f, 0, .5f }, { 4.6f, -4, 3.4f, 3.2f, 0, .5f } }, { { 0, -2.5f, 4.4f, 6.6f, FC }, { 0, 0, 1.7f, 2.8f, FC } }, { { -6, -5, 2.1f, 2.1f, FC }, { 0, -5, 2.1f, 2.1f, FC }, { 6, -5, 2.1f, 2.1f, FC } }, { { 0, 4, 2.6f, 2.8f, .5f, 1 }, { 0, 4, 5.4f, 6, .5f, 1 }, { 0, 4, 8.2f, 9.6f, .5f, 1 } }, { { -3.4f, 4, 2.6f, 4, FC }, { 3.4f, -4, 2.6f, 4, FC } }, { { -3.4f, 4, 2.6f, 4, FC }, { 3.4f, -4, 2.6f, 4, FC } },
    { { -4.6f, -3, 4.2f, 4.2f, .22f, .9f }, { 3.6f, -4.4f, 5, 4.6f, -.42f, .26f } }, { { -6, 6, 2.8f, 2.4f, FC }, { 5, 4, 2.8f, 2.4f, FC } }, { { -3.4f, 0, 5.6f, 7, .06f, .94f }, { -3.4f, 0, 2.2f, 2.6f, FC } }, { { -4.2f, -3, 4.2f, 4.6f, .5f, 1 }, { 4.2f, -3, 4.2f, 4.6f, .5f, 1 } } };
static const Lin LINS[NC][12] = {
    { { -8.5f, -8, -6.5f, 9 }, { -6.5f, 9, 6.5f, 9 }, { 6.5f, 9, 8.5f, -8 } }, { { 4.5f, 0, 9, -5.5f }, { 9, -5.5f, 9, 5.5f }, { 9, 5.5f, 4.5f, 0 } }, { { -9.5f, 6, 9.5f, 6 }, { 1, -3, 4, 0 }, { 4, 0, 1, 3 } },
    { { 6.8f, 0, 9.6f, 0 }, { -6.8f, 0, -9.6f, 0 }, { 0, 6.8f, 0, 9.6f }, { 0, -6.8f, 0, -9.6f }, { 4.9f, 4.9f, 6.9f, 6.9f }, { -4.9f, 4.9f, -6.9f, 6.9f }, { 4.9f, -4.9f, 6.9f, -6.9f }, { -4.9f, -4.9f, -6.9f, -6.9f } },
    { { 0, -1, 0, 9.5f }, { 0, 4, -4, 0 }, { 0, 4, 4, 0 }, { -5, 9.5f, 5, 9.5f } }, { { -9.5f, -1, 0, -9.5f }, { 0, -9.5f, 9.5f, -1 }, { -7, 1, -7, 9.5f }, { 7, 1, 7, 9.5f }, { -7, 9.5f, 7, 9.5f } }, { { 0, 3, 0, 6.5f }, { -4, 4.4f, 4, 4.4f }, { 0, 6.5f, -3, 9.8f }, { 0, 6.5f, 3, 9.8f } },
    { { -4, 2, 8, -8 }, { 2.5f, -8.5f, 8, -8 }, { 8, -8, 7, -2.5f }, { -9, -5, -9, 9 }, { -9, 9, 1, 9 } }, { { 4, 2, -8, -8 }, { -2.5f, -8.5f, -8, -8 }, { -8, -8, -7, -2.5f }, { 9, -5, 9, 9 }, { 9, 9, -1, 9 } },
    { { -8, -8, -8, 8 }, { -5, 0, 8.5f, 0 }, { 4, -4.5f, 8.5f, 0 }, { 4, 4.5f, 8.5f, 0 } }, { { 8, -8, 8, 8 }, { 5, 0, -8.5f, 0 }, { -4, -4.5f, -8.5f, 0 }, { -4, 4.5f, -8.5f, 0 } }, { { -6, 6, 6, -6 }, { -9, 9, -7.5f, 7.5f }, { 9, -9, 7.5f, -7.5f } }, { { -4, -8.5f, -4, -3 }, { 4, -8.5f, 4, -3 } },
    { { -9, -8, -9, 9 }, { -9, 4, 9, 4 }, { 9, 4, 9, 9 } }, { { -8.5f, 9.5f, 8.5f, 5 }, { -8.5f, 5, 8.5f, 9.5f } }, { { -6, -1, -6, 9 }, { 0, -1, 0, 9 }, { 6, -1, 6, 9 } },
    { { -9, -9, -5.5f, -5.5f }, { -9, -9, -9, -5 }, { -9, -9, -5, -9 }, { 9, -9, 5.5f, -5.5f }, { 9, -9, 9, -5 }, { 9, -9, 5, -9 }, { -9, 9, -5.5f, 5.5f }, { -9, 9, -9, 5 }, { -9, 9, -5, 9 }, { 9, 9, 5.5f, 5.5f }, { 9, 9, 9, 5 }, { 9, 9, 5, 9 } },
    { { 0, -7, -7, 0 }, { -7, 0, 0, 7 }, { 8, -7, 1, 0 }, { 1, 0, 8, 7 } }, { { 0, -7, 7, 0 }, { 7, 0, 0, 7 }, { -8, -7, -1, 0 }, { -1, 0, -8, 7 } },
    { { 1.5f, -1.5f, -3, 4 }, { -3, 4, 2.5f, 4 }, { 2.5f, 4, -2, 10 } }, { { -3.4f, 6, -3.4f, -7 }, { 7.6f, 4, 7.6f, -9 }, { -3.4f, -7, 7.6f, -9 }, { -3.4f, -3.5f, 7.6f, -5.5f } }, { { 4.4f, -4, 9.4f, -7 }, { 5, 0, 9.8f, 0 }, { 4.4f, 4, 9.4f, 7 } }, { { -8.4f, -2.6f, 0, 9 }, { 0, 9, 8.4f, -2.6f } } };
/* distance to the strokes, then a groove pressed into the clay that is there */
static float df_[W * H];
static void df_line(int x0, int y0, int x1, int y1, float ax, float ay, float bx, float by, float r) { float dx = bx - ax, dy = by - ay, l = dx * dx + dy * dy, il = l > 1e-4f ? 1 / l : 0; int i, j, a = fli(minf(ax, bx) - r), b = fli(maxf(ax, bx) + r) + 1, c = fli(minf(ay, by) - r), d = fli(maxf(ay, by) + r) + 1; if (a < x0) a = x0; if (b > x1) b = x1; if (c < y0) c = y0; if (d > y1) d = y1; for (j = c; j < d; j++) for (i = a; i < b; i++) { float px_ = i + .5f - ax, py = j + .5f - ay, t = cl01((px_ * dx + py * dy) * il), ex = px_ - dx * t, ey = py - dy * t, q = ex * ex + ey * ey; if (q < df_[j * W + i]) df_[j * W + i] = q; } }
/* parts: 1 round, 2 straight.  cr, sr: turn; k: pixels per grid step; r: half the width of a stroke, in pixels */
static void carve(int cid, int cid2, int parts, float cx, float cy, float k, float r, float cr, float sr, float depth, int mat, int g)
{
    int i, q, x0 = fli(cx - 12 * k - 2), x1 = fli(cx + 12 * k + 2), y0 = fli(cy - 12 * k - 2), y1 = fli(cy + 12 * k + 2), x, y; if (x0 < 0) x0 = 0; if (y0 < cy0) y0 = cy0; if (x1 > W) x1 = W; if (y1 > cy1) y1 = cy1; if (x0 >= x1 || y0 >= y1) return;
    for (y = y0; y < y1; y++) for (x = x0; x < x1; x++) df_[y * W + x] = 1e6f;
#define GX(u, v) (cx + ((u) * cr - (v) * sr) * k)
#define GY(u, v) (cy + ((u) * sr + (v) * cr) * k)
    if (parts & 1) for (i = 0; i < 4; i++) { const Arc *a = &ARCS[cid][i]; if (a->rx <= 0) break; { int n = a->rx * (a->b - a->a) * k > 14 ? 20 : a->rx > 3 ? 14 : 8; float px_ = 0, py = 0; for (q = 0; q <= n; q++) { float t = (a->a + (a->b - a->a) * q / n) * 6.2831853f, u = a->x + a->rx * cs(t), v = a->y + a->ry * sn(t), X = GX(u, v), Y = GY(u, v); if (q) df_line(x0, y0, x1, y1, px_, py, X, Y, r + 1); px_ = X; py = Y; } } }
    if (parts & 2) for (i = 0; i < 12; i++) { const Lin *l = &LINS[cid2][i]; if (l->a == l->c && l->b == l->d) break; df_line(x0, y0, x1, y1, GX(l->a, l->b), GY(l->a, l->b), GX(l->c, l->d), GY(l->c, l->d), r + 1); }
    for (y = y0; y < y1; y++) for (x = x0; x < x1; x++) { int p = y * W + x; float d = df_[p]; if (d < (r + .6f) * (r + .6f) && M_[p] && G_[p] == g) { d = sqrtf(d) / (r + .6f); Z_[p] -= depth * (1 - d * d); if (d < .82f) M_[p] = mat; } }
}
/* ---- letters baked once, drawn as pictures ---- */
typedef struct { int n; u32 *p; } Tile; enum { TS_BIG = 40, TS_SMALL = 28 };
static Tile tile_[2][NC + 1][3];                                /* size, meaning, language (2 = both halves) */
static void tablet(int lang, float cx, float cy, float r, float z, float turn, int g)     /* the piece of clay under a letter */
{
    float s = r; if (lang == L_O) { egg(cx, cy, z - r * .30f, s, s * .97f, r * .62f, MX_TILEO, g, 0); }
    else { static const float P[8][2] = { { -.62f, -.94f }, { .70f, -.98f }, { .98f, -.55f }, { .94f, .66f }, { .58f, .97f }, { -.66f, .93f }, { -.97f, .55f }, { -.93f, -.64f } }; float p[16], c = cs(turn), n = sn(turn); int i; for (i = 0; i < 8; i++) { p[i * 2] = cx + (P[i][0] * c - P[i][1] * n) * s; p[i * 2 + 1] = cy + (P[i][0] * n + P[i][1] * c) * s; } slab(p, 8, z, r * .22f, lang == L_K ? MX_TILEK : MX_TILEN, g); }
}
static void tile_bake(int sz, int c, int l, int ca, int cb)
{
    int n = sz ? TS_SMALL : TS_BIG, x, y; Tile *t = &tile_[sz][c][l]; float k = n * (l == L_O ? .0355f : .0385f); CAM.x = 0; CAM.y = 0; CAM.z = 1; if (!t->p) t->p = malloc(n * n * 4); t->n = n; for (y = 0; y < n + 2; y++) memset(fb + y * W, 0, (n + 2) * 4); clay_clear(0, n + 2); shx = shy = -2; print_ = .8f; tablet(l, n * .5f - 120, n * .5f - 100, n * .485f, 0, 0, 1); if (c == NC) { int q; for (q = 0; q < (n + 2) * W; q++) if (M_[q]) M_[q] = MX_GOLD; }
    carve(ca, cb, l == L_O ? 1 : l == L_K ? 2 : 3, n * .5f, n * .5f, k, sz ? 1.05f : 1.45f, 1, 0, sz ? 1.6f : 2.2f, l == L_BOTH ? MX_DARK : MX_DARK, 1); clay_light(120, 0); for (y = 0; y < n; y++) for (x = 0; x < n; x++) { u32 p = fb[y * W + x]; t->p[y * n + x] = M_[y * W + x] ? (p & 0xffffff) | (!x || !y || x == n - 1 || y == n - 1 || !M_[y * W + x - 1] || !M_[y * W + x + 1] || !M_[(y - 1) * W + x] || !M_[(y + 1) * W + x] ? 0x78000000u : 0xff000000u) : 0; }
    shx = -9; shy = -13; print_ = 1;
}
static void tiles_bake(void)
{
    int c, l, s, i; Rig r = { { .30f, -.70f, .62f, 0xfff0d8, 1.25f, .25f }, { -.75f, .05f, .60f, 0x90a0d0, .45f, .3f }, { -.80f, -.40f, .1f, 0xffe0c0, .5f, .1f }, 0x606070 }; Ball keep[2]; static u32 kf[W * 44]; r.key.x = -.35f; memcpy(keep, ball, sizeof keep); memcpy(kf, fb, sizeof kf); ball_make(&ball[0], &r); ball_make(&ball[1], &r); for (i = 0; i < 1; i++) for (s = 0; s < 2; s++) for (c = 0; c < NC; c++) for (l = 0; l < 3; l++) tile_bake(s, c, l, c, c); memcpy(ball, keep, sizeof keep); memcpy(fb, kf, sizeof kf);
}
static void tile_draw(int sz, int c, int l, int x, int y, float a, float bright)
{
    int i, j, A = (int)(a * 256), n; const Tile *t; if (c == C_NEW) { c = NC; l = 2; } t = &tile_[sz][c][l]; if (!t->p || A <= 0) return; if (A > 256) A = 256; n = t->n; for (j = 0; j < n; j++) if ((unsigned)(y + j) < H) for (i = 0; i < n; i++) if ((unsigned)(x + i) < W) { u32 p = t->p[j * n + i], *o = &fb[(y + j) * W + x + i]; if (p) { u32 p0 = p; if (bright != 1) p = scl(p, bright); *o = mix(*o, p, (A * (int)(p0 >> 24)) / 255); } }
}
static const char *newname = "";
static const char *gloss(int c, int l) { return c == C_NEW ? newname : l == L_O && (c == C_GIVE || c == C_TAKE) ? "give" : l == L_O && (c == C_COME || c == C_GO) ? "go" : GLOSS[c][0]; }
