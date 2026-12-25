/* world.h - one valley, ten thousand years.  Everything is a function of place x and year T. */
#define WW 3400.f
#define TREE_H 272.f
enum { V_SINGER, V_BIRD, V_FIRE, V_FOUNDER, V_GIRL, V_STAY, V_TWIN, NV };
enum { IT_NONE, IT_SEED, IT_EMBER, IT_STAR, IT_BLOSSOM };
typedef struct {
    float x, y, vy, T, vel, best; int dir, ground, plat, item, seen, voices, treeset, done, intro; float itemT, treeX, treeT; uint8_t vis[52][13]; int asked, track;
} Game;
static Game G;
static float rt;                 /* real seconds */
#define HAS(v) (G.voices >> (v) & 1)
#define TMAX (G.done ? 10400.f : 10000.f)

/* ---- the look of each age ---- */
typedef struct { float T; u32 c[13]; float night, stars, sx, sy, sr, cloud, grass, amb; } Key;
enum { K_ST, K_SM, K_SB, K_SUN, K_FOG, K_TOP, K_BODY, K_VD, K_VL, K_WA, K_WB, K_CL, K_AMB };
static const Key KEY[] = {
/*  T       skyT      skyM      skyB      sun       fog       top       body      vegD      vegL      watA      watB      cloud     ambient  night star sx  sy  sr  cld gr */
{ 0,     {0x143c5c,0x3f8a96,0xffd0a0,0xfff0c8,0x4fa3a3,0x3f8f84,0x24485a,0x123c4a,0x2fa08c,0x2fa8a4,0x052a4a,0xffe4c8,0xa8d8d8}, .25f,.1f, 40,150,13,.35f,2 },
{ 700,   {0x1f5a78,0x5fb0b0,0xffe0b0,0xfff4d0,0x7fc4b8,0x5a9f78,0x35505a,0x16505a,0x4fc09a,0x38b8b0,0x0a3a5a,0xfff0d8,0xb8e0d8}, .15f,0, 60,120,12,.4f,2 },
{ 1200,  {0x3a8f9c,0x9fd8b8,0xfff0b8,0xfffbe0,0xa8dcb8,0x6fbf5a,0x4a5a44,0x124a44,0x5fd08a,0x3ab0a0,0x0c4a58,0xffffff,0xe0f8e0}, 0,0, 84,74,11,.45f,6 },
{ 1850,  {0x2f8fa8,0x8fdcc4,0xf6f6b8,0xfffde8,0x98d8a8,0x7fd04a,0x4a5638,0x0e4a3a,0x8fe06a,0x2fa090,0x0c4a50,0xffffff,0xf0ffe8}, 0,0, 104,52,11,.5f,7 },
{ 2200,  {0x2a1828,0x903a34,0xff9a48,0xffd890,0xb05840,0x5a4a34,0x382a2c,0x1c1420,0x8a5a34,0x5a5048,0x20202a,0x6a3a38,0xe0a080}, .45f,.05f, 120,64,14,.95f,2 },
{ 2600,  {0x101c3c,0x35608c,0xc0dce4,0xffffff,0x88b0c8,0xe4f0fa,0x5a789a,0x1c3450,0x90b8d0,0x6ab0d0,0x103050,0x8aa8c8,0xa8c4e4}, .5f,.6f, 150,120,9,.35f,0 },
{ 3000,  {0x081030,0x1c3a70,0x70b0c8,0xe8f4ff,0x4a7aa0,0xc8dcf4,0x40608c,0x101f40,0x6890b8,0x5aa0c8,0x0c2848,0x4a6a98,0x7c98cc}, .75f,1.f, 170,150,8,.2f,0 },
{ 3450,  {0x3f78b4,0xa0cce4,0xfff0dc,0xffffff,0xc0dcec,0xf4faff,0x7090b0,0x2c4c60,0xa8ccd4,0x78c0dc,0x184868,0xffffff,0xe4f0ff}, 0,0, 120,60,10,.5f,0 },
{ 3800,  {0x3f86cc,0x9cd2f0,0xffecc8,0xfffce8,0xc4e0dc,0x86c04c,0x6a5a40,0x1f5038,0x90d058,0x48a8c8,0x165070,0xffffff,0xfffaf0}, 0,0, 110,44,10,.55f,5 },
{ 4350,  {0x4a7cc0,0xf0c890,0xffb660,0xfff0b0,0xf0c088,0xd8a83c,0x7a5434,0x4a4020,0xe8b040,0x5aa0a8,0x1c4a60,0xffe4b8,0xffe4b8}, .05f,0, 160,110,13,.5f,7 },
{ 5000,  {0x5a5880,0xc88470,0xf8b878,0xffe0a0,0xc09080,0x8a8a48,0x5a4438,0x2c3028,0x8a9048,0x608088,0x20384a,0xc8a090,0xe0b8a0}, .3f,0, 190,130,14,.8f,3 },
{ 5600,  {0x141038,0x5a2868,0xf06070,0xffb080,0x70407c,0x3c3450,0x2a2238,0x141428,0x4a4870,0x38406c,0x101430,0x643a70,0x8878b0}, .85f,.3f, 206,166,15,.6f,1 },
{ 6000,  {0x070620,0x24124c,0xc83088,0xff90a0,0x40205c,0x302a4c,0x1e1a30,0x0c0c20,0x383a68,0x303468,0x0a0c28,0x3c1c54,0x6860a0}, 1.f,.35f, 214,200,14,.5f,1 },
{ 6450,  {0x040c1a,0x14344c,0x4ac0a8,0xc0ffe0,0x205060,0x2c4048,0x1a262e,0x0a1820,0x305a58,0x246068,0x081c28,0x1c4450,0x588898}, .95f,.8f, 214,230,10,.25f,1 },
{ 6680,  {0x18222c,0x35464f,0x74847e,0xb0c0c0,0x4c5c64,0x3c4c44,0x283238,0x101c20,0x3c5a50,0x3c5a64,0x0c1c28,0x2a363e,0x788c94}, .6f,0, 20,220,10,1.2f,2 },
{ 7150,  {0x0c1434,0x30407c,0xb080b0,0xe8e0ff,0x4c5c94,0x2f7468,0x24304c,0x0c2438,0x349880,0x2c6c94,0x0a1c40,0x54609c,0x7890c4}, .8f,1.f, 20,210,10,.35f,6 },
{ 7700,  {0x10204a,0x4a5c9c,0xe0a0b0,0xffe0e0,0x7078a8,0x3c9474,0x2c3c54,0x0e3040,0x4cc094,0x3484a4,0x0c2848,0x8a80b0,0x98a8d4}, .6f,.7f, 24,180,11,.4f,7 },
{ 8250,  {0x3c6498,0xdcb0b4,0xffdca8,0xfff4d8,0xd8bcb0,0x84b468,0x5c5450,0x20504c,0xa0d080,0x5cacb0,0x184c60,0xffe8dc,0xf8ece0}, .05f,.0f, 60,90,13,.45f,6 },
{ 8700,  {0x9a7858,0xe8a868,0xffd888,0xfff0c0,0xe8b078,0xd89c58,0x8c5438,0x5c3c28,0xc89048,0x90a088,0x3c4c40,0xffd8a0,0xffe0b8}, 0,0, 100,60,17,.3f,1 },
{ 9300,  {0x46121e,0xb0342a,0xff8c40,0xffc878,0xd05c38,0xc85430,0x702c28,0x2c1018,0x984030,0x702c28,0x280c14,0xd05c38,0xffa880}, .25f,.1f, 140,90,32,.3f,0 },
{ 10000, {0x12040e,0x541020,0xd8401c,0xff7038,0x7c2020,0x8a3428,0x3c1820,0x140810,0x5c2424,0x3c1820,0x140810,0x6c1c20,0xc87064}, .55f,.75f, 158,118,46,.2f,0 },
{ 10180, {0x182c5c,0x8c5c88,0xffa870,0xffe8b0,0xb07c88,0x6c9458,0x4c4448,0x1c3440,0x88b068,0x4888a0,0x143450,0xffc0a0,0xe8c4b8}, .3f,.4f, 158,140,30,.4f,4 },
{ 10400, {0x3c7cc4,0xb0d8e8,0xffe4c0,0xfff8dc,0xd0dcdc,0x90cc58,0x68543c,0x24583c,0xa8e070,0x50b8cc,0x185474,0xffffff,0xfffaf0}, 0,0, 158,60,18,.5f,7 },
};
#define NKEY (int)(sizeof KEY / sizeof KEY[0])
static Key pal(float T)
{
    Key k; int i, j; float f;
    for (i = 0; i < NKEY - 2 && KEY[i + 1].T < T; i++) { }
    f = cl01((T - KEY[i].T) / (KEY[i + 1].T - KEY[i].T));
    for (j = 0; j < 13; j++) k.c[j] = 0xff000000u | mixc(KEY[i].c[j], KEY[i + 1].c[j], f);
#define KF(m) k.m = mixf(KEY[i].m, KEY[i + 1].m, f)
    KF(night); KF(stars); KF(sx); KF(sy); KF(sr); KF(cloud); KF(grass); k.T = T; k.amb = 1;
    return k;
}
static Key E;
static u32 lit(u32 c) { return mixc(mulc(c, E.c[K_AMB]), E.c[K_FOG], .10f); }

typedef struct { float t0, t1; const char *n, *s; } Era;
static const Era ERA[] = { { 0, 900, "THE DEEP", "before anyone" }, { 900, 2050, "THE GREEN", "everything at once" }, { 2050, 2450, "THE BURNING", "the mountain speaks" },
    { 2450, 3600, "THE ICE", "hold on" }, { 3600, 4900, "THE PEOPLE", "hello, hello" }, { 4900, 6300, "THE LIGHTS", "never dark again" }, { 6300, 6560, "THE LEAVING", "one way" },
    { 6560, 6950, "THE RAIN", "washing up" }, { 6950, 8450, "THE QUIET", "nobody's garden" }, { 8450, 10001, "THE RED", "an old sun" }, { 10001, 10500, "THE MORNING", "" } };
#define NERA 11
static int era_of(float T) { int i; for (i = 0; i < NERA - 1; i++) if (T < ERA[i].t1) return i; return NERA - 1; }

/* ---- water ---- */
static float curve(const float (*k)[2], int n, float T)
{
    int i; for (i = 0; i < n - 2 && k[i + 1][0] < T; i++) { }
    return mixf(k[i][1], k[i + 1][1], cl01((T - k[i][0]) / (k[i + 1][0] - k[i][0])));
}
static float sea(float T)
{
    static const float K[][2] = { { 0, 304 }, { 450, 288 }, { 900, 155 }, { 1150, 70 }, { 2300, 45 }, { 2420, -90 }, { 3550, -90 }, { 3700, 60 }, { 5200, 58 }, { 6400, 74 }, { 6640, 152 }, { 6760, 146 }, { 6950, 112 }, { 7400, 72 }, { 8200, 56 }, { 8800, -20 }, { 9200, -90 }, { 10020, -90 }, { 10200, 50 }, { 10400, 60 } };
    return curve(K, 20, T);
}
/* ---- land ---- */
static float bed(float x)
{
    static const float K[][2] = { { -400, 260 }, { -60, 230 }, { 0, 196 }, { 120, 160 }, { 215, 176 }, { 345, 176 }, { 430, 126 }, { 520, 106 }, { 800, 105 }, { 1000, 99 }, { 1140, 103 }, { 1370, 104 }, { 1470, 90 }, { 1540, 56 }, { 1860, 54 },
        { 1940, 104 }, { 2060, 112 }, { 2330, 122 }, { 2440, 128 }, { 2700, 128 }, { 2800, 124 }, { 3140, 116 }, { 3400, 112 }, { 3460, 150 }, { 3800, 280 } };
    int i; float f; for (i = 0; i < 23 && K[i + 1][0] < x; i++) { }
    f = cl01((x - K[i][0]) / (K[i + 1][0] - K[i][0])); f = f * f * (3 - 2 * f); return mixf(K[i][1], K[i + 1][1], f);
}
static float mount(float T) { return sst(1000, 2150, T) * (1 - .16f * sst(2700, 9000, T)); }
static float iceT(float T) { return sst(2380, 2820, T) * (1 - sst(3280, 3640, T)); }
static float flat_at(float x) { return sst(215, 235, x) * (1 - sst(325, 345, x)) + sst(2520, 2545, x) * (1 - sst(2655, 2680, x)) + sst(3230, 3250, x) * (1 - sst(3330, 3350, x)); }
static float ground(float x, float T)
{
    float g = bed(x), u, I, it, rough = 1 - minf(1, flat_at(x));
    g += (n1(x * .045f, 3) - .5f) * 9 * rough + (n1(x * .17f, 4) - .5f) * 3 * rough;
    if (x > 520 && x < 800) { float s = sst(1350, 5600, T), hw = 34 + 62 * s; float w = 1 - sst(hw, hw + 13, absf(x - 660)); g -= w * (88 * s + 6 * n1(x * .09f, 9) * s); }
    if (x > 2740 && x < 3190) {
        float m = mount(T), d = absf(x - 2970); u = cl01(1 - (d - 34) / 176); g += 182 * m * u * u * (1.55f - .55f * u); if (d < 34) g -= 20 * m * (1 - (d / 34) * (d / 34)); }
    I = iceT(T);
    if (I > 0) { it = 142 + 84 * sst(1760, 1960, x) * (1 - sst(2560, 2760, x)) + 5 * n1(x * .02f + T * .004f, 12); if (it > g) g += (it - g) * I; g += 2 * I * rough; }
    u = sst(8700, 9200, T) * (1 - sst(10000, 10250, T));
    if (u > 0) g += u * rough * 13 * n1(x * .014f - T * .004f, 21) * (1 - sst(520, 560, x) * (1 - sst(770, 800, x)));
    u = x - 3290; if (T > 1240 && T < 2400 && u > -60 && u < 60) { float d = u * u / 1100; if (d < 1) g -= 15 * (1 - d) * (1 - sst(1700, 2400, T)); }
    return g;
}
/* ---- the year-tree ---- */
static float tree_grow(float T)
{
    float g; if (!G.treeset || T < G.treeT) return 0;
    if (G.treeT < 2420) { if (T > 2900) return 0; T = minf(T, 2420); }
    g = (T - G.treeT) / 2100; g = g > 1 ? 1 : g; return g * (1.6f - .6f * g);
}
static int tree_dead(float T) { return (G.treeT < 2420 && T > 2400) || (T > 8900 && T < 10050); }
static int tree_blossom(float T) { return G.treeset && T - G.treeT >= 1900 && !tree_dead(T); }
/* ---- things you can stand on ---- */
enum { P_NONE, P_NEEDLE, P_LEDGE, P_TOWER, P_TREE, P_BRIDGE, P_HULL };
static float tower_h(float T) { return T < 4700 ? 0 : 332 * minf(1, (T - 4700) / 850) * (1 - .72f * sst(7900, 9100, T)); }
static float bridge_on(float T) { return sst(4300, 4420, T) * (1 - sst(6620, 6660, T)); }
static int plat(int id, float T, float *x0, float *x1, float *y)
{
    switch (id) {
    case P_NEEDLE: *x0 = 1232; *x1 = 1304; *y = 382; return 1;
    case P_LEDGE: *x0 = 2052; *x1 = 2186; *y = 240; return 1;
    case P_TOWER: *x0 = 2560; *x1 = 2640; *y = 128 + tower_h(T); return T > 4700;
    case P_TREE: { float g = tree_grow(T); *x0 = G.treeX - 7 - 34 * g; *x1 = G.treeX + 7 + 34 * g; *y = ground(G.treeX, T) + 3 + TREE_H * g; return g > .004f; }
    case P_BRIDGE: *x0 = 536; *x1 = 784; *y = 110; return bridge_on(T) > .9f;
    }
    return 0;
}
/* ---- buildings ---- */
typedef struct { float x, w, h, t0, t1, t2; int st, sd; } Bld;
static Bld bld[90]; static int nbld;
static void world_init(void)
{
    int i; float x;
#define ADD(X, WD, HT, A0, A1, A2, ST) do { Bld *b = &bld[nbld++]; b->x = X; b->w = WD; b->h = HT; b->t0 = A0; b->t1 = A1; b->t2 = A2; b->st = ST; b->sd = nbld * 17 + 5; } while (0)
    for (i = 0, x = 2210; x < 2790; i++) {                                    /* huts, then houses */
        float w = 26 + rnd(i, 50) * 12;
        if (x + w > 2535 && x < 2665) { x = 2668; continue; }
        if (!(x + w > 2392 && x < 2452)) { ADD(x, w, 17 + rnd(i, 51) * 5, 3700 + rnd(i, 52) * 250, 4080, 4150, 0); ADD(x, w + 4, 24 + rnd(i, 53) * 14, 4120 + rnd(i, 54) * 200, 5000 + rnd(i, 55) * 120, 5160, 1); }
        x += w + 10 + rnd(i, 56) * 14;
    }
    for (i = 0, x = 830; x < 1130; i++) { float w = 28 + rnd(i, 60) * 8; ADD(x, w, 22 + rnd(i, 61) * 8, 4180 + rnd(i, 62) * 200, 5050 + rnd(i, 63) * 100, 5200, 1); x += 74 + rnd(i, 64) * 40; }
    for (i = 0, x = 2196; x < 2800; i++) {                                    /* the city */
        float w = 34 + rnd(i, 70) * 26;
        if (x + w > 2546 && x < 2654) { x = 2656; continue; }
        ADD(x, w, 74 + rnd(i, 71) * 130, 5060 + rnd(i, 72) * 420, 6700 + rnd(i, 73) * 500, 9300 + rnd(i, 74) * 500, 2); x += w + 2 + rnd(i, 75) * 10; }
    for (i = 0, x = 812; x < 1460; i++) { float w = 32 + rnd(i, 80) * 22; if (x + w > 1150 && x < 1380) { x = 1384; continue; } ADD(x, w, 46 + rnd(i, 81) * 70, 5200 + rnd(i, 82) * 420, 6680 + rnd(i, 83) * 500, 9000 + rnd(i, 84) * 500, 2); x += w + 8 + rnd(i, 85) * 44; }
    for (i = 0, x = 60; x < 200; i++) { float w = 34 + rnd(i, 90) * 14; ADD(x, w, 40 + rnd(i, 91) * 50, 5400 + rnd(i, 92) * 200, 6700, 9100, 2); x += w + 12; }
    ADD(3160, 44, 34, 5900, 6750, 9100, 3); ADD(3348, 40, 40, 5950, 6750, 9100, 3);
    for (i = 0, x = 2220; x < 2790; i++) { float w = 28 + rnd(i, 95) * 10; if (!(x + w > 2546 && x < 2654)) ADD(x, w, 26 + rnd(i, 96) * 12, 10060 + rnd(i, 97) * 200, 11000, 11100, 1); x += w + 24 + rnd(i, 98) * 30; }
}
/* ---- wonders: things worth seeing, noted down by themselves ---- */
typedef struct { float x0, x1, t0, t1; const char *n; int need; } Wonder;
static const Wonder WON[] = {
    { 0, WW, 0, 260, "The first lanterns", -1 }, { 3040, WW, 1216, 1240, "A star falls", -1 }, { 200, 1500, 1500, 1950, "The walking hills", -1 }, { 2500, WW, 2180, 2420, "The mountain burns", -1 },
    { 0, WW, 2860, 3140, "Curtains of green light", -1 }, { 800, 2000, 2700, 3300, "The wool procession", -1 }, { 1500, 1900, 9200, 10000, "A song made of bone", -1 }, { 160, 420, 4450, 4520, "The night of lanterns", V_FOUNDER },
    { 500, 830, 4430, 4700, "Children on the bridge", -1 }, { 1500, 2300, 5700, 6250, "The last train home", -1 }, { 700, 1500, 5930, 5990, "Somebody visits", -1 }, { 3060, WW, 6476, 6500, "The leaving", -1 },
    { 2000, 2900, 6630, 6760, "Fish in the streets", -1 }, { 0, WW, 7130, 7165, "The moon breaks", -1 }, { 2200, 2800, 7200, 7900, "Deer on the avenue", -1 }, { 0, 2100, 7550, 8050, "Ten thousand fireflies", -1 },
    { 0, WW, 9050, 9500, "The dune swimmer", -1 }, { 2040, 2200, 3260, 4600, "Someone drew you", V_FIRE }, { 2900, WW, 6700, 8400, "Her orchard", V_STAY }, { 120, 480, 8400, 9990, "Company", V_TWIN },
};
#define NWON 20
