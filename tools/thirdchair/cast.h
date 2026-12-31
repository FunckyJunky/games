/* cast.h - everybody and everything made of clay.  World: x to the right, y down, y = 0 is the back edge of the table */
typedef struct { float x, y, s, lx, ly, mouth, blink, mood, t, bob; float ax[2], ay[2], up; int hold; float turn; } Actor;     /* a = where the hands are (relative), up = 0..1 how much the hands count */
static int grp = 1; static float th_z = 22;
#define E(dx, dy, z, rx, ry, rz, m, k) egg(X + (dx) * S_, Y + (dy) * S_, Zb + (z) * S_, (rx) * S_, (ry) * S_, (rz) * S_, m, g, (k) * S_)
#define SA(x0, y0, z0, r0, x1, y1, z1, r1, m, k) saus(X + (x0) * S_, Y + (y0) * S_, Zb + (z0) * S_, (r0) * S_, X + (x1) * S_, Y + (y1) * S_, Zb + (z1) * S_, (r1) * S_, m, g, (k) * S_)
static void eyeball(float X, float Y, float Zb, float S_, int g, float dx, float dy, float z, float r, const Actor *a, int skin, float side)
{
    float bl = a->blink, l = r * .42f; E(dx, dy, z, r, r, r, MX_EYE, 0); E(dx + a->lx * l, dy + a->ly * l, z + r * .72f, r * .50f, r * .54f, r * .42f, MX_PUP, 0); E(dx + a->lx * l - r * .18f, dy + a->ly * l - r * .22f, z + r * 1.12f, r * .15f, r * .15f, r * .1f, MX_EYE, 0);
    if (bl > .1f) E(dx, dy - r * (1.15f - bl * 1.1f), z + r * .55f, r * 1.12f, r * (.35f + bl * .75f), r * .75f, skin, 0);
    if (a->mood < -.2f) SA(dx - r * 1.1f, dy - r * (side > 0 ? .95f : side < 0 ? .35f : .6f), z + r * .9f, r * .34f, dx + r * 1.1f, dy - r * (side > 0 ? .35f : side < 0 ? .95f : .6f), z + r * .9f, r * .34f, skin, 0);
}
static void hand3(float X, float Y, float Zb, float S_, int g, float x0, float y0, float x1, float y1, float r, int m, int m2)
{
    float dx = x1 - x0, dy = y1 - y0, l = 1 / sqrtf(dx * dx + dy * dy + 1), mx = (x0 + x1) * .5f + dy * l * 9 * (x0 < 0 ? -1 : 1), my = (y0 + y1) * .5f + 8; int i; dx *= l; dy *= l;
    SA(x0, y0, 4, r * 1.15f, mx, my, 16, r, m, 8); SA(mx, my, 16, r, x1, y1, 26, r * .95f, m, 8); E(x1, y1, 28, r * 1.35f, r * 1.25f, r * 1.1f, m, 5); for (i = -1; i <= 1; i++) E(x1 + dx * r * 1.2f - dy * i * r * .95f, y1 + dy * r * 1.2f + dx * i * r * .95f, 30, r * .62f, r * .62f, r * .6f, m2, 3);
}
static void boluma(const Actor *a)
{
    float X = a->x, Y = a->y + a->bob, Zb = -30, S_ = a->s, sw = 2.5f * sn(a->t * 1.3f), br = 1.4f * sn(a->t * 1.7f), hx = a->lx * 5 + a->turn * 6; int g = grp++, i; if (SX(X + 90 * S_) < 0 || SX(X - 90 * S_) > W) return;
    E(0, -16, -14, 58, 54 + br, 34, MX_OOMU, 0); E(6 + hx * .3f, -6, 6, 38, 36, 20, MX_BELLY, 14); E(-44, 4, 0, 24, 26, 20, MX_OOMU, 14); E(44, 4, 0, 24, 26, 20, MX_OOMU, 14);
    E(hx, -66 + br, 2, 40, 31, 30, MX_OOMU, 18); E(hx - 25, -58 + br, 14, 14, 12, 14, MX_OOMU, 9); E(hx + 25, -58 + br, 14, 14, 12, 14, MX_OOMU, 9);
    { static const float SP[6][3] = { { -40, -26, 7 }, { -33, -40, 5 }, { 38, -32, 6 }, { 45, -20, 4 }, { -28, -78, 5 }, { 30, -76, 4 } }; for (i = 0; i < 6; i++) E(SP[i][0] + (i > 3 ? hx : 0), SP[i][1] + br, i > 3 ? 18 : 10, SP[i][2], SP[i][2], 8, MX_OOMU2, 4); }
    { float ex[3] = { -21, 0, 21 }, ey[3] = { -90, -97, -90 }; for (i = 0; i < 3; i++) { E(hx * 1.1f + ex[i], ey[i] + br + 3, 8, 12.5f, 12, 13, MX_OOMU, 9); eyeball(X, Y, Zb, S_, g, hx * 1.2f + ex[i], ey[i] + br, 16, i == 1 ? 9.5f : 8.2f, a, MX_OOMU, i - 1.f); } }
    { float o = a->mouth, m = a->mood; E(hx * 1.4f, -56 + br, 26, 17 - o * 4, 2.4f + o * 10, 7, MX_MOUTH, 0); if (o > .25f) { E(hx * 1.4f - 6, -62 - o * 3 + br, 31, 3.2f, 3.4f, 3, MX_TOOTH, 0); E(hx * 1.4f + 6, -62 - o * 3 + br, 31, 3.2f, 3.4f, 3, MX_TOOTH, 0); } else { float c = m * 5; SA(hx * 1.4f - 18, -57 - c + br, 29, 3, hx * 1.4f - 13, -55 + br, 30, 2.2f, MX_MOUTH, 2); SA(hx * 1.4f + 13, -55 + br, 30, 2.2f, hx * 1.4f + 18, -57 - c + br, 29, 3, MX_MOUTH, 2); } }
    SA(hx, -106 + br, 6, 3.4f, hx + sw + 2, -122 + br, 6, 2.4f, MX_BARK, 3); E(hx + sw - 6, -124 + br, 6, 8, 6, 6, MX_LEAF, 4); E(hx + sw + 9, -127 + br, 8, 9, 6.5f, 6, MX_LEAF, 4); E(hx + sw * 1.3f + 2, -134 + br, 6, 6.5f, 7, 6, MX_LEAF, 4);
    { float u = a->up; hand3(X, Y, Zb, S_, g, -50, -28, mixf(-54, a->ax[0], u), mixf(10, a->ay[0], u), 9.5f, MX_OOMU, MX_OOMU2); hand3(X, Y, Zb, S_, g, 50, -28, mixf(52, a->ax[1], u), mixf(10, a->ay[1], u), 9.5f, MX_OOMU, MX_OOMU2); }
}
static void tsk(const Actor *a)
{
    float X = a->x, Y = a->y + a->bob, Zb = -30, S_ = a->s, sw = 3 * sn(a->t * 2.3f), br = 1.2f * sn(a->t * 3.1f), hx = a->lx * 6 + a->turn * 6, hy = -90 + br, fl = 4 * sn(a->t * 5) + a->mood * 5; int g = grp++, i, q; if (SX(X + 90 * S_) < 0 || SX(X - 90 * S_) > W) return;
    E(0, 2, -8, 30, 26, 22, MX_KRIT, 0); E(0, -18, -4, 25, 19, 20, MX_KRIT, 8); E(1, -36, 0, 20, 16, 17, MX_KRIT, 7); E(0, -52 + br, 2, 15, 14, 14, MX_KRIT, 7); for (i = 0; i < 4; i++) E(hx * .1f * i, -2 - i * 17, 13 - i * 1.5f, 17 - i * 3.4f, 5.5f - i * .5f, 6, MX_KRIT2, 3);
    SA(0, -52 + br, 2, 9, hx * .7f, hy + 14, 4, 8, MX_KRIT, 6);
    /* thin ears: the light shines through them */
    for (q = -1; q <= 1; q += 2) { E(hx + q * 33, hy - 4 - fl, -4, 15, 11, 3, MX_FIN, 3); E(hx + q * 42, hy - 12 - fl * 1.6f, -5, 9, 8, 3, MX_FIN, 4); E(hx + q * 35, hy + 7 - fl * .5f, -4, 9, 6, 3, MX_FIN, 4); }
    E(hx, hy, 8, 31, 16, 20, MX_KRIT, 5); E(hx * 1.1f, hy + 12, 12, 17, 13, 15, MX_KRIT, 9); E(hx, hy - 9, 8, 20, 11, 14, MX_KRIT2, 6);
    for (q = -1; q <= 1; q += 2) { SA(hx + q * 10, hy - 15, 8, 3.4f, hx + q * 19 + sw * .6f, hy - 32, 6, 2.4f, MX_HORN, 3); SA(hx + q * 19 + sw * .6f, hy - 32, 6, 2.4f, hx + q * 14 + sw * 1.4f, hy - 43, 6, 1.8f, MX_HORN, 2); E(hx + q * 14 + sw * 1.4f, hy - 45, 7, 4.2f, 4.2f, 4, MX_FIN, 0); }
    { static const float R_[5] = { 5, 6.4f, 7.6f, 6.4f, 5 }; for (i = 0; i < 5; i++) { float ex = (i - 2) * 11.6f; eyeball(X, Y, Zb, S_, g, hx * 1.25f + ex, hy - 2 + absf(i - 2.f) * -1.6f, 24 - absf(i - 2.f) * 4, R_[i], a, MX_KRIT, (i - 2) * .5f); } }
    { float o = a->mouth; for (q = -1; q <= 1; q += 2) { SA(hx * 1.4f + q * 9, hy + 15, 24, 4, hx * 1.4f + q * (11 + o * 6), hy + 23, 26, 3.2f, MX_HORN, 3); SA(hx * 1.4f + q * (11 + o * 6), hy + 23, 26, 3.2f, hx * 1.4f + q * (3 + o * 8), hy + 31, 27, 1.4f, MX_HORN, 2); } if (o > .1f) E(hx * 1.4f, hy + 19, 22, 6, 2 + o * 6, 5, MX_MOUTH, 0); }
    { float u = a->up; for (q = 0; q < 2; q++) { int s = q ? 1 : -1; float x1 = mixf(s * 40.f, a->ax[q], u), y1 = mixf(8, a->ay[q], u), mx = s * 38 + (x1 - s * 38) * .35f, my = minf(-34, y1 - 16); SA(s * 14, -40, 4, 5, mx, my, 12, 4.2f, MX_KRIT, 4); SA(mx, my, 12, 4.2f, x1, y1, 22, 3.6f, MX_KRIT, 4); SA(x1, y1, 24, 3.6f, x1 - 5, y1 + 8, 26, 1.8f, MX_HORN, 2); SA(x1, y1, 24, 3.6f, x1 + 5, y1 + 8, 26, 1.8f, MX_HORN, 2); SA(s * 17, -20, 6, 4.4f, s * 34, -10 + br, 14, 3.6f, MX_KRIT, 4); SA(s * 34, -10 + br, 14, 3.6f, s * 24, 6, 20, 3, MX_KRIT, 3); SA(s * 24, 6, 20, 3, s * 19, 11, 21, 1.6f, MX_HORN, 1); } }
}
static void pell(const Actor *a)                                /* the clerk */
{
    float X = a->x, Y = a->y + a->bob * .4f, Zb = -8, S_ = a->s, sw = 1.5f * sn(a->t * 1.9f), f = a->turn >= 0 ? 1.f : -1.f, dr = a->mood < 0 ? 5.f : 0.f; int g = grp++, q;
    E(4 * f, -4, 0, 25, 6, 8, MX_SNAIL, 0); E(-16 * f, -4, 0, 9, 4, 6, MX_SNAIL, 4); SA(16 * f, -6, 4, 7, 21 * f, -21 + dr, 6, 6, MX_SNAIL, 5); E(22 * f, -25 + dr, 8, 9, 8, 8, MX_SNAIL, 4);
    E(-5 * f, -20, 2, 19, 18, 13, MX_SHELL, 0); E(-4 * f, -19, 9, 13, 12.5f, 9, MX_SHELL2, 0); E(-5 * f, -20, 13, 9.5f, 9, 8, MX_SHELL, 0); E(-4 * f, -19.5f, 18, 5.5f, 5, 5, MX_SHELL2, 0); E(-4.5f * f, -20, 21, 2.6f, 2.5f, 3, MX_SHELL, 0);
    E(-5 * f, -41, 4, 5, 4.5f, 5, MX_BRASS, 0); E(-5 * f, -37.5f, 5, 6.5f, 2, 5, MX_BRASS, 1); E(-5 * f, -46, 4, 1.8f, 2, 2, MX_BRASS, 0);
    for (q = -1; q <= 1; q += 2) { float ex = 22 * f + q * 5 + sw * .5f, ey = -41 + dr * 1.6f; SA(22 * f + q * 3, -30 + dr, 8, 1.9f, ex, ey, 9, 1.6f, MX_SNAIL, 2); eyeball(X, Y, Zb, S_, g, ex, ey - 3, 10, 4.7f, a, MX_SNAIL, 0); }
    E(26 * f, -22 + dr, 15, 3.6f, .8f + a->mouth * 3, 2, MX_MOUTH, 0); E(17 * f - 3, -13, 11, 4, 3, 2.5f, MX_RED, 0); E(17 * f + 4, -13, 11, 4, 3, 2.5f, MX_RED, 0); E(17 * f + .5f, -13, 13, 1.8f, 1.8f, 2, MX_BRASS, 0);
}
static void kidO(float x, float y, float s, float t, float blink) { Actor a = { 0 }; float X = x, Y = y, Zb = th_z + 2, S_ = s, b = absf(sn(t * 3)) * 2; int g = grp++; a.lx = sn(t * .7f) * .6f; a.blink = blink; E(0, -10 - b, 0, 13, 13, 11, MX_OOMU, 0); E(0, -6 - b, 6, 9, 8, 6, MX_BELLY, 4); E(-7, -20 - b, 4, 5, 5, 5, MX_OOMU, 4); E(7, -20 - b, 4, 5, 5, 5, MX_OOMU, 4); eyeball(X, Y, Zb, S_, g, -7, -20 - b, 6, 4, &a, MX_OOMU, 0); eyeball(X, Y, Zb, S_, g, 0, -23 - b, 7, 4.4f, &a, MX_OOMU, 0); eyeball(X, Y, Zb, S_, g, 7, -20 - b, 6, 4, &a, MX_OOMU, 0); E(0, -11 - b, 11, 4, 1.6f, 2, MX_MOUTH, 0); SA(0, -27 - b, 4, 1.3f, 1, -33 - b, 4, 1, MX_BARK, 0); E(4, -35 - b, 5, 4, 2.8f, 3, MX_LEAF, 0); }
static void kidK(float x, float y, float s, float t, float blink) { Actor a = { 0 }; float X = x, Y = y, Zb = th_z + 2, S_ = s, b = absf(sn(t * 4.3f)) * 3; int g = grp++, i; a.lx = sn(t * .9f + 1) * .6f; a.blink = blink; E(0, -6 - b, 0, 8, 8, 7, MX_KRIT, 0); E(-13, -21 - b, 0, 6, 5, 2, MX_FIN, 0); E(13, -21 - b, 0, 6, 5, 2, MX_FIN, 0); E(0, -19 - b, 4, 12, 8, 8, MX_KRIT, 3); for (i = -1; i <= 1; i++) eyeball(X, Y, Zb, S_, g, i * 7.f, -20 - b, 10, i ? 3.2f : 4, &a, MX_KRIT, 0); SA(-4, -26 - b, 4, 1.2f, -7, -33 - b, 4, .9f, MX_HORN, 0); SA(4, -26 - b, 4, 1.2f, 7, -33 - b, 4, .9f, MX_HORN, 0); E(0, -13 - b, 11, 2.5f, 1.4f, 2, MX_MOUTH, 0); }
/* a person, about 40 high: you (blue coat, cap) and Wren (yellow coat, red hair) */
static void person(float x, float y, float s, float face, float walk, int wren, float lamp)
{
    float X = x, Y = y, Zb = 24, S_ = s, a = sn(walk), b = absf(cs(walk)) * 1.5f, f = face; int g = grp++, c = wren ? MX_WREN : MX_COAT; Actor e = { 0 }; e.lx = f * .5f;
    SA(-3, -12, 0, 3.2f, -3 + a * 5 * f, -2, 0, 3, MX_DARK, 0); SA(3, -12, 0, 3.2f, 3 - a * 5 * f, -2, 0, 3, MX_DARK, 0); E(0, -18 - b, 2, 8.5f, 10, 8, c, 3); E(0, -11 - b, 2, 9, 5, 8, c, 4); SA(-6 * f, -23 - b, 6, 3, -8 * f - a * 3, -13 - b, 9, 2.6f, c, 2); E(-8 * f - a * 3, -11 - b, 9, 2.6f, 2.6f, 2.6f, MX_SKIN, 0);
    E(0, -34 - b, 4, 9, 9, 8.5f, MX_SKIN, 0); if (wren) { E(-1 * f, -39 - b, 4, 10, 6.5f, 9, MX_HAIR, 3); E(-8 * f, -32 - b, 2, 5, 9, 6, MX_HAIR, 3); } else { E(0, -40.5f - b, 4, 9.6f, 5, 9, c, 2); SA(2 * f, -38 - b, 10, 2, 11 * f, -37 - b, 9, 1.6f, c, 2); }
    E(3.5f * f - 3, -34 - b, 12, 1.3f, 1.8f, 1, MX_PUP, 0); E(3.5f * f + 3, -34 - b, 12, 1.3f, 1.8f, 1, MX_PUP, 0); E(5 * f, -30.5f - b, 12, 2, .8f, 1, MX_MOUTH, 0); E(7 * f, -32.5f - b, 11, 2, 1.8f, 2, MX_SKIN, 1);
    if (lamp > 0) { SA(5 * f, -23 - b, 8, 3, 13 * f, -21 - b, 12, 2.6f, c, 2); E(14 * f, -21 - b, 12, 2.6f, 2.6f, 2.6f, MX_SKIN, 0); E(16 * f, -13 - b, 12, 4, 5, 4, MX_FLAME, 0); E(16 * f, -18.5f - b, 12, 3.6f, 1.6f, 3.4f, MX_BRASS, 0); E(16 * f, -7.5f - b, 12, 4, 1.6f, 3.6f, MX_BRASS, 0); } else { SA(6 * f, -23 - b, 8, 3, 9 * f + a * 3, -13 - b, 9, 2.6f, c, 2); E(9 * f + a * 3, -11 - b, 9, 2.6f, 2.6f, 2.6f, MX_SKIN, 0); }
}
/* ---- things.  (x, y) is the middle of the foot; about 26 wide at s = 1 ---- */
enum { TH_NONE, TH_WATER, TH_FISH, TH_STONE, TH_FIRE, TH_TREE, TH_HOUSE, TH_SUN, TH_KIDO, TH_KIDK, TH_ICE, TH_STAR, TH_NIGHT, TH_SHIP, TH_FOREST, TH_HEART, TH_SONG, TH_WAR, TH_BED, TH_CHAIR, TH_BIG, TH_MANY, TH_EMPTY, TH_SHIPS, TH_RAIN, TH_TOY, TH_KEY, TH_HORN, TH_N };
static void star5(float x, float y, float z, float r, float rot, int m, int g) { int i; for (i = 0; i < 5; i++) { float a = rot + i * 1.2566f; saus(x, y, z, r * .52f, x + sn(a) * r, y - cs(a) * r, z - 1, r * .16f, m, g, r * .3f); } }
static void thing(int id, float x, float y, float s, float t)
{
    float X = x, Y = y, Zb = th_z, S_ = s; int g = grp++, i;
    switch (id) {
    case TH_WATER: E(0, -3, 0, 9.5f, 4, 8, MX_GLASS, 0); SA(0, -6, 0, 9, 0, -20, 0, 10, MX_GLASS, 3); E(0, -22, 7, 10, 3.6f, 5, MX_WATER, 0); E(-2 + 2 * sn(t * 2), -22.5f, 9.6f, 4, 1.2f, 3, MX_ICE, 0); SA(-6, -8, 8, 1.2f, -7, -17, 8, 1, MX_EYE, 0); break;
    case TH_FISH: E(-2, -8, 2, 13, 7.5f, 6, MX_FISH, 0); E(-3, -5.5f, 4, 9, 4, 5, MX_EYE, 3); SA(9, -8, 2, 3, 16, -14, 2, 2.4f, MX_FISH2, 2); SA(9, -8, 2, 3, 16, -2.5f, 2, 2.4f, MX_FISH2, 2); SA(-1, -13, 3, 2.6f, 4, -17, 2, 1.4f, MX_FISH2, 2); E(-9, -9.5f, 7, 2.3f, 2.3f, 2, MX_EYE, 0); E(-9.4f, -9.5f, 8.6f, 1.2f, 1.2f, 1, MX_PUP, 0); break;
    case TH_STONE: E(0, -8, 0, 13, 9, 9, MX_STONE, 0); E(5, -12, 2, 8, 6.5f, 7, MX_STONE, 5); E(-7, -5, 3, 7, 5, 6, MX_STONE, 4); break;
    case TH_FIRE: { float f = sn(t * 9) * 1.2f; E(0, -2, 0, 11, 3, 8, MX_BRASS, 0); SA(0, -4, 0, 6, 0, -15, 0, 5.6f, MX_WAX, 2); E(4, -13, 5, 1.8f, 4, 2, MX_WAX, 2); E(0, -23, 2, 4, 6, 4, MX_FLAME, 3); SA(0, -25, 2, 3, f, -32, 2, .8f, MX_FLAME, 3); break; }
    case TH_TREE: SA(0, -1, 0, 4, 0, -16, 0, 3, MX_BARK, 2); SA(0, -13, 0, 2, 7, -20, 2, 1.4f, MX_BARK, 2); E(-6, -23, 2, 9, 8, 8, MX_LEAF, 4); E(7, -24, 3, 8.5f, 7.5f, 8, MX_LEAF, 4); E(0, -32, 2, 9, 8, 8, MX_LEAF, 4); break;
    case TH_HOUSE: { float r[6] = { x - 15 * s, y - 16 * s, x, y - 31 * s, x + 15 * s, y - 16 * s }; box(x - 11 * s, y - 18 * s, 22 * s, 18 * s, Zb + 8 * s, 3 * s, MX_WALL, g); slab(r, 3, Zb + 13 * s, 4 * s, MX_ROOF, g); E(0, -5, 7, 4, 7, 3, MX_DARK, 0); E(2, -5, 9.5f, .9f, .9f, 1, MX_BRASS, 0); break; }
    case TH_SUN: for (i = 0; i < 8; i++) { float a = i * .7854f + t * .3f; SA(sn(a) * 11, -16 - cs(a) * 11, 0, 2.6f, sn(a) * 16, -16 - cs(a) * 16, 0, 1.4f, MX_SUN, 0); } E(0, -16, 2, 10, 10, 9, MX_SUN, 2); break;
    case TH_KIDO: kidO(x, y, s, t, 0); break; case TH_KIDK: kidK(x, y, s, t, 0); break;
    case TH_ICE: { float p[8] = { x - 11 * s, y - 20 * s, x + 9 * s, y - 23 * s, x + 12 * s, y - 2 * s, x - 10 * s, y }; slab(p, 4, Zb + 10 * s, 5 * s, MX_ICE, g); E(-4, -15, 9.6f, 3, 2, 2, MX_EYE, 0); break; }
    case TH_STAR: star5(x, y - 15 * s, Zb, 13 * s, .2f * sn(t), MX_SUN, g); break;
    case TH_NIGHT: E(0, -16, -4, 17, 15, 6, MX_NIGHT, 0); E(-3, -17, 0, 8.5f, 8.5f, 6, MX_WAX, 0); E(1.5f, -18.5f, 4, 7.5f, 7.5f, 5, MX_NIGHT, 0); E(9, -23, 3, 1.6f, 1.6f, 2, MX_SUN, 0); E(10, -11, 3, 1.4f, 1.4f, 2, MX_SUN, 0); E(-13, -10, 1, 1.3f, 1.3f, 2, MX_SUN, 0); break;
    case TH_SHIP: { float p[8] = { x - 15 * s, y - 11 * s, x + 15 * s, y - 11 * s, x + 9 * s, y - 2 * s, x - 10 * s, y - 2 * s }, q[6] = { x + 1 * s, y - 33 * s, x + 12 * s, y - 14 * s, x + 1 * s, y - 14 * s }; slab(p, 4, Zb + 8 * s, 4 * s, MX_WOOD, g); SA(0, -11, 4, 1.4f, 0, -34, 4, 1.2f, MX_BARK, 0); slab(q, 3, Zb + 7 * s, 2 * s, MX_CLOUD, g); for (i = 0; i < 4; i++) E(-13 + i * 9.f, -1 + sn(t * 2 + i) * .8f, 9, 6, 2.6f, 4, MX_WATER, 2); break; }
    case TH_FOREST: thing(TH_TREE, x - 10 * s, y - 3 * s, s * .62f, t); thing(TH_TREE, x + 11 * s, y - 2 * s, s * .66f, t); thing(TH_TREE, x, y, s * .74f, t); break;
    case TH_HEART: E(-6, -20, 2, 8, 8, 7, MX_HEART, 3); E(6, -20, 2, 8, 8, 7, MX_HEART, 3); SA(-8, -16, 1, 6, 0, -5, 1, 2, MX_HEART, 4); SA(8, -16, 1, 6, 0, -5, 1, 2, MX_HEART, 4); E(0, -15, 2, 8, 8, 7, MX_HEART, 4); break;
    case TH_SONG: E(-8, -5, 2, 5.5f, 4.2f, 4, MX_SONG, 0); E(8, -8, 2, 5.5f, 4.2f, 4, MX_SONG, 0); SA(-4, -5, 2, 1.5f, -4, -26, 2, 1.5f, MX_SONG, 0); SA(12, -8, 2, 1.5f, 12, -29, 2, 1.5f, MX_SONG, 0); SA(-4, -26, 2, 2.6f, 12, -29, 2, 2.6f, MX_SONG, 0); break;
    case TH_WAR: E(-7, -22, 2, 9, 7, 7, MX_DARK, 0); E(6, -24, 2, 10, 8, 8, MX_DARK, 4); E(0, -19, 4, 9, 5, 6, MX_DARK, 4); SA(1, -16, 4, 2, -4, -9, 4, 2, MX_SUN, 0); SA(-4, -9, 4, 1.8f, 3, -9, 4, 1.8f, MX_SUN, 0); SA(3, -9, 4, 1.8f, -2, 0, 4, .8f, MX_SUN, 0); break;
    case TH_BED: box(x - 16 * s, y - 9 * s, 32 * s, 7 * s, Zb + 6 * s, 3 * s, MX_WOOD, g); E(-9, -11, 4, 6, 3.6f, 5, MX_CLOUD, 0); E(4, -10, 5, 11, 5.5f + .7f * sn(t * 1.4f), 6, MX_COAT, 0); SA(-15, -2, 2, 2, -15, -17, 2, 2, MX_WOOD, 0); SA(15, -2, 2, 2, 15, -12, 2, 2, MX_WOOD, 0); break;
    case TH_CHAIR: SA(-7, 0, 4, 1.7f, -7, -13, 4, 1.8f, MX_WOOD, 0); SA(7, 0, 4, 1.7f, 7, -13, 4, 1.8f, MX_WOOD, 0); SA(-5, -4, -4, 1.4f, -5, -13, -4, 1.4f, MX_WOOD, 0); SA(5, -4, -4, 1.4f, 5, -13, -4, 1.4f, MX_WOOD, 0); box(x - 9.5f * s, y - 16 * s, 19 * s, 5.5f * s, Zb + 8 * s, 2.4f * s, MX_WOOD, g); SA(-7, -15, -4, 1.8f, -8, -33, -6, 1.9f, MX_WOOD, 0); SA(7, -15, -4, 1.8f, 8, -33, -6, 1.9f, MX_WOOD, 0); box(x - 9 * s, y - 34 * s, 18 * s, 6 * s, Zb - 2 * s, 2.4f * s, MX_WOOD, g); SA(-6, -22, -5, 1.4f, 6, -22, -5, 1.4f, MX_WOOD, 0); break;
    case TH_BIG: { float k = 1 + .25f * sn(t * 1.5f); E(0, -16, 0, 14 * k, 14 * k, 12, MX_STONE, 0); E(16, -3, 2, 3, 3, 3, MX_STONE, 0); break; }
    case TH_MANY: for (i = 0; i < 7; i++) E(-12 + (i % 4) * 8.f + (i > 3 ? 4 : 0), i > 3 ? -12.f : -4.f, i > 3 ? 0 : 4, 4, 4, 4, i % 3 == 0 ? MX_RED : i % 3 == 1 ? MX_SUN : MX_FISH, 0); break;
    case TH_EMPTY: E(0, -2, 0, 12, 3, 8, MX_WALL, 0); E(0, -3, 4, 9, 1.8f, 5, MX_DARK, 0); break;
    case TH_SHIPS: for (i = 0; i < 3; i++) { float px_ = x + (i - 1) * 11 * s, py = y - (i == 1 ? 18 : 10) * s; egg(px_, py, Zb + i, 4 * s, 9 * s, 4 * s, MX_STONE, g, 0); egg(px_, py - 5 * s, Zb + i + 3 * s, 1.8f * s, 1.8f * s, s, MX_ICE, g, 0); egg(px_, py + 11 * s, Zb + i, 2.4f * s, (4 + sn(t * 11 + i)) * s, 2 * s, MX_FLAME, g, 0); } break;
    case TH_RAIN: E(-7, -26, 2, 9, 7, 7, MX_CLOUD, 0); E(6, -28, 2, 10, 8, 8, MX_CLOUD, 4); for (i = 0; i < 5; i++) { float q = t * 1.2f + i * .37f; q -= fli(q); E(-11 + i * 5.5f, -18 + q * 17, 3, 1.4f, 2.6f, 2, MX_WATER, 0); } break;
    case TH_TOY: E(0, -8, 0, 8, 8, 8, MX_RED, 0); E(0, -8, 3, 8.3f, 2, 6, MX_CLOUD, 0); break;
    case TH_KEY: SA(-3, -4, 0, 1.8f, 14, -4, 0, 1.8f, MX_BRASS, 0); SA(10, -4, 0, 1.6f, 10, 1, 0, 1.6f, MX_BRASS, 0); SA(14, -4, 0, 1.6f, 14, 2, 0, 1.6f, MX_BRASS, 0); for (i = 0; i < 8; i++) { float a = i * .7854f; SA(-9 + 6 * sn(a), -4 + 6 * cs(a), 0, 1.9f, -9 + 6 * sn(a + .7854f), -4 + 6 * cs(a + .7854f), 0, 1.9f, MX_BRASS, 0); } break;
    case TH_HORN: E(0, -4, 0, 9, 4.5f, 7, MX_WOOD, 0); SA(2, -7, 2, 2, 6, -15, 2, 2.4f, MX_BRASS, 2); SA(6, -15, 2, 2.4f, -2, -24, 4, 6, MX_BRASS, 3); E(-4, -26, 9, 7, 7, 3, MX_BRASS, 0); E(-4, -26, 11.5f, 4.5f, 4.5f, 2, MX_DARK, 0); break;
    default: break; }
}
static void bubble(float x, float y, float s, int id, float t, float k)       /* a thought, with a thing in it */
{
    float X = x, Y = y, Zb = 16, S_ = s * k; int g = grp++; if (k < .05f) return; E(0, 0, 0, 24, 19, 8, MX_THINK, 0); E(-17, 6, 0, 13, 11, 7, MX_THINK, 5); E(17, 6, 0, 13, 11, 7, MX_THINK, 5); E(-12, -10, 0, 13, 11, 7, MX_THINK, 5); E(12, -10, 0, 14, 11, 7, MX_THINK, 5); E(0, 23, 0, 5, 4, 4, MX_THINK, 0); E(-3, 31, 0, 3, 2.6f, 3, MX_THINK, 0); th_z = 34; thing(id, x, y + 15 * S_, S_ * .92f, t); th_z = 22;
}
