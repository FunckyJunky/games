/* figures.h - Nora, Kit, a hand, the man with the sponge, and the little pictures inside the big drops */
#define SKIN C(0xd89a78)
/* Nora's head in profile, looking left; units about 100 x 130 */
static const short FACE[] = { 44,10, 37,20, 34,31, 34,39, 32,44, 28,50, 24,55, 24,58, 29,60, 30,62, 27,65, 27,67, 30,69, 28,72, 29,75, 32,78, 31,83, 34,88, 42,90, 53,88, 58,94, 57,108, 52,124, 88,124, 84,100, 88,70, 86,36, 70,12 };
static const short HAIR[] = { 40,26, 40,14, 50,5, 66,2, 82,7, 93,20, 98,40, 97,62, 95,80, 101,92, 92,100, 82,94, 76,84, 71,72, 66,60, 60,44, 54,34, 46,29 };
static const short FRINGE[] = { 39,28, 42,12, 58,3, 76,8, 74,24, 62,34, 52,38, 46,34 };
static const short EAR[] = { 64,53, 70,50, 74,55, 71,64, 66,68 };
static const short COAT[] = { 46,114, 58,106, 86,106, 106,116, 124,138, 132,190, 16,190, 26,148, 36,124 };
static const short COLL[] = { 45,100, 58,106, 80,100, 96,106, 93,121, 74,128, 54,126, 42,114 };
/* mood 0 calm, 1 smile, 2 sad, 3 surprised; lk = the warm lamp behind her, lc = its colour; wc, w = the light of the window */
static void nora(float x, float y, float s, int mood, float blink, u32 lc, float lk, u32 wc, float w, float al)
{
    u32 dk = C(0x20162c), sk = mixc(dk, C(0xe8a888), .52f + .34f * w), hr = mixc(C(0x1c0e18), C(0x8a3c24), .38f + .3f * lk), ct = mixc(C(0x10101e), C(0x34587c), .55f), sf = mixc(C(0x20101a), C(0xd85040), .62f + .2f * w);
    float m = mood == 1 ? -2.2f : mood == 2 ? 1.8f : 0; int k, i;
    POLYS(COAT, x, y, s, s, ct, al); POLYS(FACE, x, y, s, s, sk, al);
    { static short q[sizeof FACE / sizeof(short)]; int n = sizeof FACE / 4; for (k = 0; k < 2; k++) { for (i = 0; i < n; i++) { q[i * 2] = FACE[i * 2] + (i < 22 ? 7 + k * 8 - (i > 3 && i < 9 ? 2 : 0) : 0); q[i * 2 + 1] = FACE[i * 2 + 1] + (i > 14 && i < 21 ? -2 - k * 3 : 0); } polyS(q, n, x, y, s, s, mixc(sk, C(0x6a3040), .16f), al * .6f); } }        /* the cheek turns away from the window, in two soft tones */
    polyS((const short[]) { 43,90, 53,87, 62,80, 84,80, 84,108, 57,110, 58,95 }, 7, x, y, s, s, mixc(sk, dk, .40f), al * .8f);                                    /* shade under the chin */
    ell(x + 46 * s, y + 63 * s, 7 * s, 4.6f * s, C(0xe06858), al * (.16f + (mood == 1 ? .12f : 0)));
    /* mouth */
    cap(x + 29 * s, y + 66.6f * s, 1.1f * s, x + 36 * s, y + (66.4f + m) * s, .5f * s, C(0x8a3440), al); if (mood == 1) cap(x + 36 * s, y + (66.4f + m) * s, .5f * s, x + 38 * s, y + (64.6f + m) * s, .4f * s, C(0x8a3440), al * .8f); if (mood == 3) ell(x + 31 * s, y + 67.5f * s, 2.6f * s, 3.2f * s, C(0x6a2030), al);
    cap(x + 28.4f * s, y + 56.6f * s, .5f * s, x + 31 * s, y + 57.4f * s, .5f * s, mixc(sk, dk, .55f), al * .8f);
    /* eye */
    if (blink > .5f) { cap(x + 36 * s, y + 46 * s, .9f * s, x + 45 * s, y + 46.6f * s, .7f * s, dk, al); }
    else { float eh = mood == 3 ? 4.4f : 3.3f; ell(x + 40.4f * s, y + 45 * s, 4.4f * s, eh * s, C(0xfff2e6), al); ell(x + 38.6f * s, y + 45.2f * s, 2.3f * s, (eh - .3f) * s, C(0x3a5a60), al); ell(x + 38 * s, y + 45.2f * s, 1.3f * s, 1.9f * s, C(0x140a10), al); disc(x + 38.6f * s, y + 44 * s, .8f * s, C(0xffffff), al); cap(x + 35.6f * s, y + (45.6f - eh) * s, .9f * s, x + 45.6f * s, y + (47 - eh) * s, 1 * s, dk, al); cap(x + 35.6f * s, y + (45.6f - eh) * s, .7f * s, x + 33.6f * s, y + (44 - eh) * s, .4f * s, dk, al); }
    cap(x + 36 * s, y + (mood == 3 ? 34.4f : mood == 2 ? 36.4f : 37) * s, .9f * s, x + 47 * s, y + (mood == 2 ? 38.4f : mood == 3 ? 34.6f : 36.4f) * s, 1.3f * s, mixc(dk, hr, .6f), al);
    POLYS(HAIR, x, y, s, s, hr, al); POLYS(EAR, x, y, s, s, mixc(sk, dk, .12f), al); cap(x + 69 * s, y + 55 * s, .6f * s, x + 70.5f * s, y + 61 * s, .6f * s, mixc(sk, dk, .45f), al * .8f); POLYS(FRINGE, x, y, s, s, mixc(hr, C(0xd87040), .16f), al);
    for (k = 0; k < 6; k++) { float u = k * 7.4f; cap(x + (50 + u * .9f) * s, y + (9 + k * .9f) * s, .5f * s, x + (56 + u) * s, y + (31 + k * 8.4f) * s, 1.0f * s, mixc(hr, C(0xffa060), .20f + .22f * lk), al * .5f); cap(x + (56 + u) * s, y + (31 + k * 8.4f) * s, 1.0f * s, x + (70 + u * .74f) * s, y + (54 + k * 8) * s, .4f * s, mixc(hr, C(0xffa060), .20f + .22f * lk), al * .5f); }
    POLYS(COLL, x, y, s, s, sf, al); for (k = 0; k < 3; k++) cap(x + (50 - k * 2) * s, y + (109 + k * 5.4f) * s, .9f * s, x + (92 - k * 5) * s, y + (107 + k * 6) * s, .7f * s, mixc(sf, dk, .42f), al * .7f); cap(x + 47 * s, y + 103 * s, .8f * s, x + 60 * s, y + 107 * s, .8f * s, mixc(sf, C(0xffd0b0), .5f), al * .6f);
    disc(x + 69 * s, y + 71 * s, 1.7f * s, C(0xffe0a0), al);
    /* rim: the reading lamp behind her */
    { static const short R[] = { 52,4, 66,2, 77,5, 85,10, 92,18, 96,29, 98,41, 98,54, 97,68, 96,79 }; for (k = 0; k < 9; k++) cap(x + R[k * 2] * s, y + R[k * 2 + 1] * s, 1.5f * s, x + R[k * 2 + 2] * s, y + R[k * 2 + 3] * s, 1.5f * s, lc, al * lk * .85f); cap(x + 106 * s, y + 117 * s, 1.4f * s, x + 124 * s, y + 139 * s, 1.4f * s, lc, al * lk * .7f); cap(x + 94 * s, y + 109 * s, 1.2f * s, x + 106 * s, y + 117 * s, 1.4f * s, lc, al * lk * .7f); }
    /* and the cold light of the window on her face */
    for (k = 1; k < 17; k++) cap(x + (FACE[k * 2] + 1.1f) * s, y + FACE[k * 2 + 1] * s, .8f * s, x + (FACE[k * 2 + 2] + 1.1f) * s, y + FACE[k * 2 + 3] * s, .8f * s, wc, al * w * .6f);
}
/* a man in a long coat seen from the train */
static void kit_figure(float x, float by, float s, float t, int wave)
{
    u32 ct = C(0x3a3a5c), dk = C(0x241c34), sk = C(0xc88868), rim = C(0xffe2a8); float br = sn(t * 1.6f) * .8f;
    ell(x, by + 1, 24 * s, 4 * s, C(0x3a2848), .5f); cap(x - 6 * s, by - 26 * s, 5 * s, x - 7 * s, by, 4 * s, dk, 1); cap(x + 6 * s, by - 26 * s, 5 * s, x + 8 * s, by, 4 * s, dk, 1);
    { static const short B[] = { -11,-82, 11,-82, 18,-72, 17,-40, 20,-20, -20,-20, -17,-40, -18,-72 }; POLY(B, x, by + br * .3f, s, s, ct, 1); } rect(x - .8f, by - 78 * s, 1.6f, 56 * s, dk, .7f);
    cap(x - 16 * s, by - 72 * s, 5 * s, x - 21 * s, by - 42 * s, 4 * s, ct, 1); disc(x - 21 * s, by - 38 * s, 3.6f * s, sk, 1);
    if (wave) { float a = sn(t * 6) * 5; cap(x + 15 * s, by - 74 * s, 5 * s, x + 28 * s, by - 88 * s, 4 * s, ct, 1); cap(x + 28 * s, by - 88 * s, 4 * s, x + (30 + a) * s, by - 112 * s, 3.4f * s, ct, 1); disc(x + (31 + a) * s, by - 117 * s, 4.4f * s, sk, 1); }
    else { cap(x + 16 * s, by - 72 * s, 5 * s, x + 21 * s, by - 42 * s, 4 * s, ct, 1); disc(x + 21 * s, by - 38 * s, 3.6f * s, sk, 1); }
    rect(x - 4 * s, by - 90 * s, 8 * s, 10 * s, sk, 1); ell(x, by - 99 * s + br * .4f, 9.4f * s, 11.5f * s, sk, 1); half(x, by - 99 * s, 10.6f * s, 14 * s, C(0x4a2a24), 1); disc(x + 6 * s, by - 111 * s, 3 * s, C(0x4a2a24), 1); ell(x, by - 91 * s, 7 * s, 4.4f * s, C(0x4a2a24), .75f);
    disc(x - 3.4f * s, by - 98.5f * s, 1.1f * s, dk, 1); disc(x + 3.4f * s, by - 98.5f * s, 1.1f * s, dk, 1); { float z = maxf(.7f, .8f * s); cap(x - 3.6f * s, by - 93 * s, z, x, by - 91.4f * s, z, C(0xfff0e0), .95f); cap(x, by - 91.4f * s, z, x + 3.6f * s, by - 93 * s, z, C(0xfff0e0), .95f); cap(x - 5.4f * s, by - 101.6f * s, z * .7f, x - 1.8f * s, by - 102 * s, z * .7f, C(0x4a2a24), 1); cap(x + 1.8f * s, by - 102 * s, z * .7f, x + 5.4f * s, by - 101.6f * s, z * .7f, C(0x4a2a24), 1); disc(x, by - 96 * s, 1.5f * s, C(0xb87058), .8f); }
    cap(x - 10 * s, by - 84 * s, 3 * s, x + 10 * s, by - 84 * s, 3 * s, C(0xf0b040), 1); cap(x + 7 * s, by - 82 * s, 2.6f * s, x + 8 * s, by - 60 * s, 2.6f * s, C(0xf0b040), 1);
    cap(x - 18 * s, by - 72 * s, .8f, x - 18 * s, by - 22 * s, .8f, rim, .8f); cap(x - 9 * s, by - 104 * s, .8f, x - 9 * s, by - 94 * s, .8f, rim, .8f);
}
/* an open hand, palm to the glass: (x, y) is the palm */
static void hand_shape(float x, float y, float s, void (*dot)(float, float, float))
{
    static const float F[5][4] = { { -8, -9, -13, -27 }, { -3, -11, -5, -33 }, { 3, -11, 4, -34 }, { 8, -9, 12, -28 }, { 10, 2, 22, -9 } }; int i, k; for (i = 0; i < 5; i++) for (k = 0; k <= 8; k++) { float u = k / 8.f; dot(x + (F[i][0] + (F[i][2] - F[i][0]) * u) * s, y + (F[i][1] + (F[i][3] - F[i][1]) * u) * s, (4.3f - .5f * u) * s); } for (k = 0; k < 6; k++) dot(x + (k - 2.5f) * 2.6f * s, y, 9.5f * s); dot(x, y + 5 * s, 10 * s);
}
static u32 hs_c; static float hs_a, hs_ox, hs_oy;
static void hs_draw(float x, float y, float r) { disc(x + hs_ox, y + hs_oy, r, hs_c, hs_a); }
static void hand(float x, float y, float s, u32 c, float a) { hs_c = C(0x0a0610); hs_a = a * .16f; hs_ox = 3; hs_oy = 4; hand_shape(x, y, s, hs_draw); hs_ox = hs_oy = 0; hs_a = a; hs_c = mixc(c, C(0x200c10), .45f); hand_shape(x, y, s * 1.06f, hs_draw); hs_c = c; hand_shape(x, y, s, hs_draw); ell(x - 1, y + 2, 7 * s, 5 * s, C(0xffc8b0), a * .35f); }
static void fingertip(float x, float y, u32 c, float a)             /* her hand from the back: one finger writes, the others are curled up */
{
    u32 d = mixc(c, C(0x200c14), .42f), l = mixc(c, C(0xffe0cc), .4f); int k;
    cap(x + 6, y + 8, 7, x + 40, y + 70, 24, C(0x0a0610), a * .28f); cap(x + 36, y + 66, 21, x + 70, y + 130, 19, d, a); cap(x + 35, y + 66, 19, x + 70, y + 130, 17, c, a);
    for (k = 2; k >= 0; k--) { cap(x + 30 + k * 10, y + 53 + k * 5, 8, x + 23 + k * 10, y + 66 + k * 5, 7.4f, d, a); cap(x + 30 + k * 10, y + 52 + k * 5, 6.8f, x + 23 + k * 10, y + 65 + k * 5, 6.2f, c, a); }
    cap(x, y + 3, 6.6f, x + 12, y + 28, 7.6f, d, a); cap(x + 12, y + 28, 7.6f, x + 26, y + 56, 9.4f, d, a); cap(x, y + 3, 5.4f, x + 12, y + 28, 6.4f, c, a); cap(x + 12, y + 28, 6.4f, x + 26, y + 56, 8.2f, c, a);
    cap(x + .4f, y + 2.6f, 3.1f, x + 2.6f, y + 7, 3.3f, mixc(l, C(0xffb0a8), .5f), a); cap(x - 1, y + 2, 1, x + .4f, y + 5, 1, C(0xfff4ec), a * .7f); cap(x + 7, y + 24, .6f, x + 15, y + 21, .6f, d, a * .8f); cap(x + 8.6f, y + 27, .6f, x + 16, y + 24, .6f, d, a * .8f);
}
/* the man with the sponge, behind the glass; big, round, very serious */
static void cleaner(float x, float y, float t, float reach)
{
    u32 b = C(0x2e6a5c), dk = C(0x0e2a26), sk = C(0xd8986c); float w = sn(t * 3) * 2;
    ell(x, y + 128, 62, 70, b, 1); rect(x - 34, y + 74, 8, 90, dk, 1); rect(x + 26, y + 74, 8, 90, dk, 1); disc(x - 30, y + 80, 3.4f, C(0xffe080), 1); disc(x + 30, y + 80, 3.4f, C(0xffe080), 1);
    ell(x, y + 34 + w * .4f, 27, 30, sk, 1); ell(x - 26, y + 36, 5, 8, sk, 1); ell(x + 26, y + 36, 5, 8, sk, 1); half(x, y + 20 + w * .4f, 29, 24, dk, 1); rect(x - 31, y + 18 + w * .4f, 62, 5, dk, 1); disc(x, y + 9, 4, C(0xffe080), 1);
    ell(x, y + 42 + w * .4f, 7, 6, C(0xe88868), 1); { static const short M[] = { -20,50, -8,44, 0,48, 8,44, 20,50, 22,58, 10,55, 0,57, -10,55, -22,58 }; POLY(M, x, y + w * .4f, 1, 1, C(0x5a4030), 1); }
    ell(x - 9, y + 32 + w * .4f, 3.6f, 2.6f, C(0xfff8f0), 1); ell(x + 9, y + 32 + w * .4f, 3.6f, 2.6f, C(0xfff8f0), 1); disc(x - 9 + sn(t) * 1.4f, y + 32.5f + w * .4f, 1.7f, dk, 1); disc(x + 9 + sn(t) * 1.4f, y + 32.5f + w * .4f, 1.7f, dk, 1); cap(x - 14, y + 27, 1.4f, x - 5, y + 28.5f, 1.2f, C(0x5a4030), 1); cap(x + 5, y + 28.5f, 1.2f, x + 14, y + 27, 1.4f, C(0x5a4030), 1);
    cap(x + 46, y + 92, 14, x + 78, y + 60 - reach * 50, 11, b, 1); disc(x + 80, y + 54 - reach * 54, 10, sk, 1);
}

/* ---- the sixteen memories: small round pictures, about 100 x 100 around (0, 0) ---- */
#define NMEM 16
static const struct { const char *t, *s; } MEM[NMEM] = {
    { "The rules", "Two drops. No touching the glass. First one down wins. Kit wrote it on a napkin." },
    { "Green sweets", "The winner got the green sweet. I still like the green ones." },
    { "Red boots", "He wore his red boots to bed, in case it rained." },
    { "The bad road", "Kit drew a road that went up. \"Water is clever,\" he said." },
    { "Dad's boat", "The Marigold. She leaked. Dad said: she is only thirsty." },
    { "One oar", "We always lost one oar. Always the same one." },
    { "Torch faces", "In tunnels Kit made scary faces with a torch. I was never scared. I was." },
    { "Mum's scarf", "It smelled of oranges. I am wearing it now." },
    { "The clean window", "Once Dad washed the car. We cried until it rained again." },
    { "Tooth", "He lost a tooth on the way to the sea. We searched for it for two hours." },
    { "Snow day", "The car stopped in the snow. We raced snowflakes. It took all day." },
    { "Shared gloves", "One pair of gloves. One hand each. The other hands held on." },
    { "The big wave", "Kit said he was not wet. He had a fish in his pocket." },
    { "The last letter", "I wrote him a letter. I never sent it. It is in my bag, eleven years old." },
    { "Sunflowers", "There was one flower for every car. Kit counted them, and he counted wrong." },
    { "Look closer", "In every picture he looks at me, not at the drops. I never saw that." } };
static void mem_pic(int m, float x, float y, float s)
{
    int k; u32 ink = C(0x2a1c34);
#define P_(a) (x + (a) * s)
#define Q_(a) (y + (a) * s)
#define R_(X, Y, w, h, c) rect(P_(X), Q_(Y), (w) * s, (h) * s, C(c), 1)
#define E_(X, Y, a, b, c) ell(P_(X), Q_(Y), (a) * s, (b) * s, C(c), 1)
#define L_(a, b, r0, c_, d, r1, c) cap(P_(a), Q_(b), (r0) * s, P_(c_), Q_(d), (r1) * s, C(c), 1)
#define T_(a, b, c_, d, e, f, c) tri(P_(a), Q_(b), P_(c_), Q_(d), P_(e), Q_(f), C(c), 1)
    static const u32 BG[16][2] = { { 0xf0d8a8, 0xc88a58 }, { 0xf8c0a0, 0xa85060 }, { 0x8ac0d0, 0x3a6a88 }, { 0xc8d8d8, 0x7898a8 }, { 0xa8dcd8, 0x3a88a0 }, { 0xf0d0a0, 0x4a90a0 }, { 0x3a3050, 0x181428 }, { 0xf0c8b0, 0xb87870 }, { 0xb8e0f0, 0x88b060 }, { 0xf8e0b0, 0xd8a860 }, { 0xd8e8f8, 0x90b0d8 }, { 0xc0d0e8, 0x7088b8 }, { 0x98d8d8, 0x207890 }, { 0xd8b890, 0x7a5040 }, { 0x90d0e0, 0xe0b040 }, { 0xf8e0b8, 0xd09070 } };
    float yy; for (yy = -50; yy < 50; yy += 1 / s) { float h = 2500 - yy * yy; if (h > 0) { h = sqrtf(h) * s; span((int)Q_(yy), x - h, x + h, mixc(C(BG[m][0]), C(BG[m][1]), sst(-30, 40, yy)), 1); } } (void)ink;
    switch (m) {
    case 0: R_(-24, -26, 48, 52, 0xfff8e8); L_(-14, -14, 3, -14, 14, 1, 0x4a90c0); E_(-14, 15, 6, 7, 0x4a90c0); L_(12, -18, 3, 12, 2, 1, 0xe0903a); E_(12, 4, 6, 7, 0xe0903a); L_(-20, 23, .8f, 20, 22, .8f, 0x2a1c34); break;
    case 1: for (k = 0; k < 5; k++) { static const u32 N[5] = { 0xe04848, 0xf0c040, 0x48b050, 0xe88040, 0x9860c0 }; float a = k * 1.257f + .3f, X = k == 2 ? 0 : 22 * cs(a), Y = k == 2 ? 0 : 20 * sn(a); T_(X - 14, Y - 6, X - 14, Y + 6, X - 6, Y, N[k]); T_(X + 14, Y - 6, X + 14, Y + 6, X + 6, Y, N[k]); E_(X, Y, 9, 8, N[k]); E_(X - 3, Y - 3, 2.6f, 2, 0xffffff); } break;
    case 2: for (k = 0; k < 2; k++) { float X = -20 + k * 26; R_(X, -26, 14, 38, 0xd83030); E_(X + 11, 13, 14, 8, 0xd83030); R_(X - 3, 18, 28, 4, 0x3a1818); R_(X, -26, 14, 4, 0xfff0e0); R_(X + 3, -18, 3, 24, 0xf88070); } break;
    case 3: R_(-34, -28, 68, 52, 0xa8c0c8); for (k = 0; k < 8; k++) { float a = -28 + k * 7.f; L_(a, 14 - 26 * sn(k * .4f), 3, a + 7, 14 - 26 * sn((k + 1) * .4f), 3, 0x5a7888); } L_(26, -4, 3, 26, -18, 3, 0x5a7888); T_(18, -14, 34, -14, 26, -26, 0x5a7888); break;
    case 4: case 5: R_(-46, 14, 92, 6, 0x2a7890); T_(-34, 4, 34, 4, 0, 34, 0xe8a030); R_(-26, 4, 52, 9, 0xe8a030); R_(-32, 2, 64, 4, 0xfff0d0); if (m == 4) { L_(-2, 2, 1.4f, -2, -36, 1.2f, 0x5a3a28); T_(1, -34, 1, -2, 28, -2, 0xfff8e8); T_(-5, -28, -5, -2, -22, -2, 0xf0d8c0); } else { L_(-6, -4, 1.6f, 36, 22, 1.6f, 0x7a5030); E_(38, 24, 7, 4, 0x7a5030); E_(-24, 30, 9, 3, 0x7a5030); } R_(-46, 20, 92, 3, 0x9ad8e0); break;
    case 6: T_(0, 44, -30, -34, 30, -34, 0x6a5a48); E_(0, -4, 20, 24, 0xf0b888); E_(0, 14, 9, 5, 0x3a1020); E_(-8, -8, 4, 5, 0xffffff); E_(8, -8, 4, 5, 0xffffff); E_(-8, -7, 2, 2, 0x1a1020); E_(8, -7, 2, 2, 0x1a1020); half(x, Q_(-14), 21 * s, 18 * s, C(0x6a3a20), 1); R_(-5, 30, 10, 18, 0xc0c0d0); break;
    case 7: L_(-26, -20, 8, 0, -10, 8, 0xc84a38); L_(0, -10, 8, 24, -22, 8, 0xc84a38); L_(-2, -8, 8, -12, 34, 8, 0xc84a38); L_(4, -8, 8, 14, 30, 8, 0xe06a50); for (k = 0; k < 5; k++) { L_(-19 + k * 4, 40, 1, -19 + k * 4, 46, 1, 0xf0c8a0); L_(7 + k * 4, 37, 1, 7 + k * 4, 43, 1, 0xf0c8a0); } E_(26, 20, 9, 9, 0xf09030); break;
    case 8: R_(-34, 0, 68, 18, 0xd85a48); T_(-24, 0, 24, 0, 12, -18, 0xd85a48); T_(-24, 0, 12, -18, -14, -18, 0xd85a48); T_(-16, -1, 0, -1, -9, -14, 0xd0f0f8); T_(3, -1, 18, -1, 9, -14, 0xd0f0f8); E_(-20, 19, 8, 8, 0x2a1c34); E_(20, 19, 8, 8, 0x2a1c34); for (k = 0; k < 7; k++) E_(-30 + k * 10, -28 + (k % 3) * 5, 4, 4, 0xffffff); break;
    case 9: E_(-6, 0, 13, 12, 0xffffff); E_(8, 0, 13, 12, 0xffffff); L_(-10, 6, 7, -12, 24, 3, 0xffffff); L_(11, 6, 7, 13, 24, 3, 0xffffff); E_(-9, -4, 3, 4, 0xe8f0ff); L_(-34, 34, 4, 34, 36, 4, 0xe0b878); break;
    case 10: for (k = 0; k < 3; k++) { float a = k * 1.047f; L_(-28 * cs(a), -28 * sn(a), 2.4f, 28 * cs(a), 28 * sn(a), 2.4f, 0xffffff); } for (k = 0; k < 6; k++) { float a = k * 1.047f, b = a + .35f, d = a - .35f; L_(16 * cs(a), 16 * sn(a), 1.8f, 25 * cs(b), 25 * sn(b), 1.6f, 0xffffff); L_(16 * cs(a), 16 * sn(a), 1.8f, 25 * cs(d), 25 * sn(d), 1.6f, 0xffffff); } break;
    case 11: for (k = 0; k < 2; k++) { float X = -18 + k * 36, q = k ? -1 : 1; E_(X, 6, 13, 15, 0x38509a); L_(X - 7, 0, 4.4f, X - 9, -20, 4, 0x38509a); L_(X, -2, 4.4f, X, -26, 4, 0x38509a); L_(X + 7, 0, 4.4f, X + 9, -20, 4, 0x38509a); L_(X + 12 * q, 8, 4.4f, X + 20 * q, 0, 4, 0x38509a); R_(X - 13, 18, 26, 9, 0xf0c048); } break;
    case 12: E_(-8, 14, 40, 26, 0x2a90a8); E_(12, -4, 26, 24, 0x2a90a8); E_(20, -2, 15, 14, 0x98d8d8); for (k = 0; k < 6; k++) E_(-6 + k * 6, -26 + (k & 1) * 4, 5, 5, 0xffffff); E_(-20, 18, 8, 5, 0xf09040); T_(-27, 18, -35, 12, -35, 24, 0xf09040); E_(-15, 17, 1.4f, 1.4f, 0x2a1c34); break;
    case 13: R_(-32, -20, 64, 42, 0xfff4e0); T_(-32, -20, 32, -20, 0, 6, 0xecd8b8); L_(-32, -20, .9f, 0, 6, .9f, 0xa88868); L_(32, -20, .9f, 0, 6, .9f, 0xa88868); E_(0, 5, 6, 6, 0xc84a38); break;
    case 14: for (k = 0; k < 3; k++) { int j; float X = -24 + k * 24, Y = -6 - (k == 1) * 12; L_(X, Y, 2, X, 44, 2, 0x4c7a28); for (j = 0; j < 8; j++) E_(X + 11 * cs(j * .785f), Y + 11 * sn(j * .785f), 5, 5, 0xffc818); E_(X, Y, 7, 7, 0x5a3410); } break;
    default: R_(-34, -26, 68, 40, 0x8ac8d8); R_(-34, -4, 68, 18, 0xe0b040); E_(-14, 22, 13, 14, 0xe0a880); half(P_(-14), Q_(20), 15 * s, 17 * s, C(0x5a2c1c), 1); R_(-30, 18, 9, 20, 0x5a2c1c); E_(15, 26, 11, 12, 0xe8b088); half(P_(16), Q_(23), 12 * s, 13 * s, C(0x7a4a24), 1); E_(9, 26, 1.6f, 2, 0x2a1c34); E_(-14, 46, 18, 12, 0x3a6a98); E_(16, 46, 14, 10, 0xf0a030); break; }
}
