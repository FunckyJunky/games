/* things.h - what floats, stands and sits in the world */
static const V3 COLS[4] = { { 1.3f, .16f, .10f }, { .12f, 1.05f, .35f }, { 1.2f, 1.05f, .75f }, { .2f, .4f, 1.3f } };   /* red green white blue */
static const char *CN[4] = { "red", "green", "white", "blue" };
typedef struct { float x, z, h, bob, roll, sink, L, B; int type, crew, top, low, nolight, falsy, pale; float t; V3 paint; } Boat;
static const Boat *BB; static float bs, bc;
static P3 bp(float a, float y, float s)              /* along, up, side -> world */
{
    float rl = BB->roll + BB->sink * .9f, y2 = y * cs(rl) - s * sn(rl), s2 = s * cs(rl) + y * sn(rl), pt = a * sn(BB->t * .9f + BB->L) * .03f + a * BB->sink * .28f;
    return p3(BB->x + a * bs + s2 * bc, y2 + BB->bob - BB->sink * 9 + pt, BB->z + a * bc - s2 * bs);
}
static void box(float a0, float a1, float y0, float y1, float w0, float w1, V3 c)
{
    P3 A = bp(a0, y0, -w0), B = bp(a1, y0, -w0), C_ = bp(a1, y0, w0), D = bp(a0, y0, w0), E = bp(a0, y1, -w1), F = bp(a1, y1, -w1), G_ = bp(a1, y1, w1), I = bp(a0, y1, w1);
    quad(A, B, F, E, c); quad(D, C_, G_, I, c); quad(A, D, I, E, c); quad(B, C_, G_, F, c); quad(E, F, G_, I, vk(c, .85f));
}
static void person(float a, float y, float s, int still, int pale, float t, int i)
{
    float sw = still ? 0 : sn(t * 1.7f + i * 2.1f) * .12f, up = still ? 0 : sst(.3f, .9f, sn(t * .9f + i * 1.7f)); V3 coat = i % 3 == 0 ? v3(.75f, .55f, .12f) : i % 3 == 1 ? v3(.10f, .20f, .50f) : v3(.55f, .20f, .14f), skin = pale ? v3(.95f, .98f, 1.f) : v3(.72f, .48f, .36f); if (pale) coat = v3(.10f, .11f, .13f);
    limb(bp(a, y, s), .42f, bp(a + sw, y + 1.75f, s), .56f, coat, 0); limb(bp(a + sw - .5f, y + 1.8f, s), .19f, bp(a + sw - .85f, y + .8f + up * 2.6f, s), .17f, coat, 0); limb(bp(a + sw + .5f, y + 1.8f, s), .19f, bp(a + sw + .75f, y + .8f, s), .17f, coat, 0);
    limb(bp(a + sw, y + 2.75f, s), .44f, bp(a + sw, y + 2.95f, s), .42f, skin, pale ? .10f : .03f); if (!pale) limb(bp(a + sw, y + 3.2f, s), .44f, bp(a + sw, y + 3.35f, s), .36f, vk(coat, .6f), 0);
}
static void boat_parts(const Boat *b)
{
    static const float ST[5][4] = { { -.5f, .70f, 3.0f, .60f }, { -.18f, 1.f, 2.6f, .82f }, { .14f, .96f, 2.8f, .74f }, { .36f, .62f, 3.4f, .38f }, { .5f, .05f, 4.3f, .02f } };
    int i, n = b->type == 2 ? 4 : 5; float k = b->type == 2 ? .30f : b->type == 1 ? .75f : 1, L = b->L, B = b->B; V3 low = v3(.13f, .11f, .11f), dk = v3(.42f, .31f, .20f), wh = v3(.80f, .77f, .68f);
    grit = 1.5f;
    for (i = 0; i < 4; i++) { const float *p = ST[i], *q = ST[i + 1]; int s;
        for (s = -1; s <= 1; s += 2) { quad(bp(p[0] * L, -.8f, s * p[3] * B * .8f), bp(q[0] * L, -.8f, s * q[3] * B * .8f), bp(q[0] * L, q[2] * k * .55f, s * q[1] * B * .94f), bp(p[0] * L, p[2] * k * .55f, s * p[1] * B * .94f), low); quad(bp(p[0] * L, p[2] * k * .55f, s * p[1] * B * .94f), bp(q[0] * L, q[2] * k * .55f, s * q[1] * B * .94f), bp(q[0] * L, q[2] * k, s * q[1] * B), bp(p[0] * L, p[2] * k, s * p[1] * B), b->paint); }
        quad(bp(p[0] * L, p[2] * k * .8f, -p[1] * B), bp(q[0] * L, q[2] * k * .8f, -q[1] * B), bp(q[0] * L, q[2] * k * .8f, q[1] * B), bp(p[0] * L, p[2] * k * .8f, p[1] * B), dk); }
    { const float *p = ST[0]; quad(bp(p[0] * L, -.8f, -p[3] * B * .8f), bp(p[0] * L, -.8f, p[3] * B * .8f), bp(p[0] * L, p[2] * k, p[1] * B), bp(p[0] * L, p[2] * k, -p[1] * B), vk(b->paint, .8f)); } (void)n;
    if (b->type == 0) { box(-.36f * L, -.10f * L, 2.2f, 5.4f, .52f * B, .46f * B, wh); box(-.33f * L, -.14f * L, 5.4f, 5.8f, .56f * B, .56f * B, vk(b->paint, .7f)); { V3 gl = b->nolight ? v3(.05f, .06f, .08f) : v3(1.3f, .85f, .35f); int s; for (s = -1; s <= 1; s += 2) quad(bp(-.32f * L, 3.9f, s * .52f * B), bp(-.15f * L, 3.9f, s * .52f * B), bp(-.15f * L, 4.8f, s * .50f * B), bp(-.32f * L, 4.8f, s * .50f * B), gl); }
        limb(bp(-.22f * L, 5.6f, 0), .16f, bp(-.22f * L, 11.5f, 0), .10f, wh, 0); limb(bp(.24f * L, 2.6f, 0), .16f, bp(.24f * L, 9.f, 0), .10f, dk, 0); limb(bp(-.22f * L, 11, 0), .05f, bp(.46f * L, 4, 0), .05f, dk, 0); limb(bp(.24f * L, 4.f, 0), .1f, bp(-.05f * L, 8.6f, 0), .08f, dk, 0); }
    else if (b->type == 1) { box(-.30f * L, -.02f * L, 1.8f, 3.4f, .5f * B, .42f * B, wh); limb(bp(.06f * L, 2, 0), .16f, bp(.06f * L, 14, 0), .09f, dk, 0); limb(bp(.06f * L, 3.6f, 0), .10f, bp(-.44f * L, 3.7f, .6f), .08f, dk, 0);
        { V3 sail = b->falsy ? v3(.34f, .36f, .38f) : v3(.80f, .72f, .56f); P3 a = bp(.05f * L, 13.4f, 0), c = bp(-.42f * L, 4.0f, .8f), d = bp(.05f * L, 4.f, 0), m = bp(-.16f * L, 8.2f, 1.1f); quad(a, m, d, d, sail); quad(m, c, d, d, vk(sail, .92f)); a = bp(.07f * L, 12, 0); c = bp(.46f * L, 3.6f, 0); d = bp(.10f * L, 4.2f, .9f); quad(a, c, d, d, vk(sail, .96f)); } }
    grit = 1;
}
static void lamps_of(const Boat *b, P3 *t, P3 *l) { BB = b; bs = sn(b->h); bc = cs(b->h); *t = b->type == 0 ? bp(-.22f * b->L, 11.8f, 0) : b->type == 1 ? bp(.06f * b->L, 14.3f, 0) : bp(.4f * b->L, 2.6f, 0); *l = b->type == 0 ? bp(-.22f * b->L, 9.1f, 0) : bp(.06f * b->L, 11.4f, .1f); }
static void boat(const Boat *b, int detail)
{
    int i; float x, y, z; P3 c = p3(b->x, 1, b->z), t, l; if (!proj(c, &x, &y, &z) || x < -160 || x > W + 160) return;
    BB = b; bs = sn(b->h); bc = cs(b->h); if (b->sink < .5f) { float q = absf(sn(b->h - atan2_(b->x, b->z))); foam(b->x, b->z, b->L * (.17f + .42f * q), .45f); }
    if (!b->falsy || !detail) { refl = 1; if (z < 230) boat_parts(b); refl = 0; } boat_parts(b);
    if (z < 150) for (i = 0; i < b->crew; i++) { float a = b->type == 2 ? 0 : b->type == 0 ? (.0f + .082f * i) * b->L : (-.46f + (i > 1 ? .58f + .08f * i : .11f * i)) * b->L; person(a, b->type == 2 ? .5f : b->type == 0 ? 2.4f : 2.1f, b->type == 2 ? 0 : b->type == 0 ? -.1f * b->B : .62f * b->B, b->falsy, b->falsy && b->pale, b->t, i); }
    if (!b->nolight && b->sink < .6f) { lamps_of(b, &t, &l); lampdot(t, COLS[b->top], 1.1f, !b->falsy || !detail); if (b->type != 2) lampdot(l, COLS[b->low], 1.1f, !b->falsy || !detail); }
}
/* THE PILOT: follows ships into port. It has been standing out there longer than the lighthouse. */
static void pilot(float x, float z, float up, float walk, float lean)
{
    float d = sqrtf(x * x + z * z) + .01f, fx = -x / d, fz = -z / d, rx = -fz, rz = fx, y0 = (up - 1) * 19, sw = sn(walk) * 1.f, hx, hy = y0 + 16.8f; V3 sk = v3(.034f, .037f, .044f), fc = v3(.80f, .83f, .82f); int s;
    if (up < .03f) return;
#define Q(s_, y_, f_) p3(x + rx * (s_) + fx * (f_), y0 + (y_), z + rz * (s_) + fz * (f_))
    foam(x, z, 5.5f, .5f * up); for (refl = 1; refl >= 0; refl--) {
        limb(Q(-.9f + sw * .5f, -1, 0), .55f, Q(-.7f, 7.2f, 0), .75f, sk, 0); limb(Q(.9f + sw * .5f, -1, 0), .55f, Q(.7f, 7.2f, 0), .75f, sk, 0); limb(Q(0, 7, 0), 1.05f, Q(lean * .4f, 13.2f, .3f), 1.55f, sk, 0);
        for (s = -1; s <= 1; s += 2) { limb(Q(s * 1.7f + lean * .4f, 13.2f, .3f), .55f, Q(s * 2.7f, 7.6f, .5f + s * sw), .36f, sk, 0); limb(Q(s * 2.7f, 7.6f, .5f + s * sw), .36f, Q(s * 2.4f + sw * .3f, 1.f, 1.1f + s * sw * 1.6f), .24f, sk, 0); }
        limb(Q(lean * .4f, 13.6f, .4f), .45f, Q(lean, 15.4f, .7f), .42f, sk, 0); hx = lean; limb(p3(x + rx * hx + fx * 1.1f, hy - .7f, z + rz * hx + fz * 1.1f), .78f, p3(x + rx * hx + fx * 1.1f, hy + .7f, z + rz * hx + fz * 1.1f), .98f, fc, lamp_at(x, z) * .12f); }
    refl = 0;
}
typedef struct { float x, z, r; } Reef;
#define NREEF 8
static const Reef REEF[NREEF] = { { 66, 190, 17 }, { -112, 168, 19 }, { 176, 118, 18 }, { -196, 52, 18 }, { -120, -96, 17 }, { 20, -178, 18 }, { 205, -40, 16 }, { -30, 128, 12 } };
static void reef(int n)
{
    int i, k; const Reef *q = &REEF[n]; float sx, sy, sz; V3 rk = v3(.30f, .28f, .27f); if (!proj(p3(q->x, 0, q->z), &sx, &sy, &sz) || sx < -90 || sx > W + 90) return;
    foam(q->x, q->z, q->r * 1.25f, .8f); grit = 2.2f;
    for (refl = 1; refl >= 0; refl--) for (i = 0; i < 4; i++) { float a = i * 1.7f + n * 2.3f, m = i ? q->r * .5f : 0, cx = q->x + sn(a) * m, cz = q->z + cs(a) * m, hh = (i ? 4.5f : 9.5f) * (.7f + .6f * rnd(n, i)), rr = q->r * (i ? .34f : .48f); P3 top = p3(cx + (rnd(n, i + 20) - .5f) * rr, hh, cz + (rnd(n, i + 30) - .5f) * rr);
        for (k = 0; k < 6; k++) { float a0 = k * 1.0472f, a1 = a0 + 1.0472f, r0 = rr * (.75f + .5f * rnd(n * 9 + i, k)), r1 = rr * (.75f + .5f * rnd(n * 9 + i, (k + 1) % 6)), h0 = hh * (.35f + .3f * rnd(i * 5 + n, k + 40)), h1 = hh * (.35f + .3f * rnd(i * 5 + n, (k + 1) % 6 + 40)); P3 b0 = p3(cx + sn(a0) * r0, -.5f, cz + cs(a0) * r0), b1 = p3(cx + sn(a1) * r1, -.5f, cz + cs(a1) * r1), m0 = p3(cx + sn(a0) * r0 * .72f, h0, cz + cs(a0) * r0 * .72f), m1 = p3(cx + sn(a1) * r1 * .72f, h1, cz + cs(a1) * r1 * .72f); V3 c = vk(rk, .75f + .5f * rnd(n + i, k + 60)); quad(b0, b1, m1, m0, vk(c, .6f)); quad(m0, m1, top, top, c); } }
    refl = 0; grit = 1;
}
#define GATE 2.3562f                                   /* the harbour is to the south east */
static P3 pol(float a, float r, float y) { return p3(sn(a) * r, y, cs(a) * r); }
static void harbour(float open)
{
    int s, i; V3 st = v3(.40f, .38f, .35f); for (refl = 1; refl >= 0; refl--) for (s = -1; s <= 1; s += 2) for (i = 0; i < 4; i++) { float a0 = GATE + s * (.24f + .10f * i), a1 = a0 + s * .10f, r0 = 66 - i * 3, r1 = 66 - (i + 1) * 3; P3 A = pol(a0, r0, 0), B = pol(a1, r1, 0), C_ = pol(a1, r1 + 6, 0), D = pol(a0, r0 + 6, 0), t; float h = 3.4f;
        A.y = B.y = C_.y = D.y = -.5f; t = A; t.y = h; { P3 u = B, v = C_, w = D; u.y = v.y = w.y = h; quad(A, B, u, t, st); quad(D, C_, v, w, vk(st, .8f)); quad(t, u, v, w, vk(st, 1.15f)); if (!i) quad(A, D, w, t, st); } }
    refl = 0; for (s = -1; s <= 1; s += 2) { P3 a = pol(GATE + s * .26f, 69, 3), b = a; b.y = 7; limb(a, .3f, b, .2f, st, 0); b.y = 7.4f; lampdot(b, COLS[s < 0 ? 0 : 1], .75f, 1); }
    if (open < .95f) for (i = 0; i < 12; i++) { float a = GATE - .24f + .48f * i / 12, b = a + .04f, q = (i - 5.5f) / 6; P3 u = pol(a, 69, 2.6f - (1 - q * q) * 1.5f - open * 4), v = pol(b, 69, 2.6f - (1 - (q + .167f) * (q + .167f)) * 1.5f - open * 4); if (u.y > .1f) limb(u, .16f, v, .16f, v3(.5f, .45f, .4f), 0); }
}
