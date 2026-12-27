/* world.h - turns a file into a place: houses, floors, far planes, weather that hangs in the air, and everybody in it */
typedef struct { Pal p; int gm; u32 g0, g1; int wm; u32 wall[4], roof[3]; float cut; int bd, air; u32 plat, edge; } Theme;
enum { AIR_NONE, AIR_DUST, AIR_RAIN, AIR_LEAF, AIR_SNOW, AIR_PETAL, AIR_PAPER };
enum { BD_TOWN, BD_HILLS, BD_SEA, BD_DARK, BD_HALL, BD_WINTER, BD_STORM };
static const Theme TM[NTH] = {
    /* key      sky       bounce    ink0      ink1      ink2      paper     sk0       sk1      az     el    fog */
    { { 0xffdca8, 0x9aa4e8, 0xffb890, 0x201a48, 0x5a5098, 0xb8a4c8, 0xfff2dc, 0x5a78b8, 0xffd8a8, 2.45f, .72f, 0 }, MT_COBBLE, 0xb0a498, 0xb0a498, MT_FACADE, { 0xe8b060, 0xd87860, 0xf0dcb8, 0x88a8a0 }, { 0xb85038, 0x8a4848, 0x6a5870 }, 0, BD_TOWN, AIR_DUST, 0xb89870, 0x6a5048 },
    { { 0xffe0b0, 0xa098e0, 0xffa890, 0x2c1438, 0x74427a, 0xc898ac, 0xfff0e0, 0x7868b0, 0xffc8a0, 2.30f, .74f, 0 }, MT_COBBLE, 0xa89ca0, 0xa89ca0, MT_FACADE, { 0xc8706c, 0xe8c890, 0x90a0b8, 0xd89878 }, { 0x584868, 0x7a4048, 0x584868 }, 0, BD_TOWN, AIR_DUST, 0xb89870, 0x5a4450 },
    { { 0xffe8b0, 0x98b8e0, 0xd0e890, 0x10302c, 0x3a7060, 0xa0c098, 0xf8f8dc, 0x68a8d0, 0xf8ecb8, 2.55f, .78f, 0 }, MT_GRASS, 0x7aa850, 0x7aa850, MT_FACADE, { 0xf4ead4, 0xe8d8c0, 0xf4ead4, 0xe8d8c0 }, { 0x4a8878, 0x4a8878, 0x4a8878 }, 0, BD_HILLS, AIR_PETAL, 0xb89870, 0x6a5038 },
    { { 0xffd8b8, 0xa8a0e8, 0xffb8b0, 0x380f38, 0x8a3c74, 0xdc9cac, 0xfff0e8, 0x8878c0, 0xffc0b0, 2.40f, .70f, 0 }, MT_TILE, 0xc8b8a8, 0xc8b8a8, MT_FACADE, { 0xf0c8b0, 0xf8ead8, 0xe8a890, 0xf0c8b0 }, { 0xa85060, 0x885068, 0xa85060 }, 0, BD_SEA, AIR_PETAL, 0xb89870, 0x7a5050 },
    { { 0xfff0c8, 0x88b0e0, 0xb0e0e0, 0x0c2844, 0x2c688c, 0x88b8bc, 0xf4f8e8, 0x4888b8, 0xf0e8c8, 2.35f, .80f, 0 }, MT_PLANK, 0xb89470, 0xb89470, MT_FACADE, { 0xc85848, 0xe8d8b8, 0x5888a0, 0xe0a850 }, { 0x485868, 0x784840, 0x485868 }, 0, BD_SEA, AIR_DUST, 0xb89870, 0x4a4038 },
    { { 0xffd498, 0xa898d0, 0xffb070, 0x341810, 0x8c4c30, 0xd8a070, 0xfff4d8, 0x8898c8, 0xffd098, 2.60f, .66f, 0 }, MT_COBBLE, 0xc0ac90, 0xc0ac90, MT_FACADE, { 0xd8a058, 0xb86848, 0xe8d0a0, 0xc88858 }, { 0x9a4a30, 0x9a4a30, 0x784038 }, 0, BD_TOWN, AIR_DUST, 0xb89870, 0x6a4a38 },
    { { 0xffd890, 0x7860a8, 0xd08060, 0x140c2c, 0x48307c, 0xa878b0, 0xffecd0, 0x0c0818, 0x2a1838, 1.95f, .95f, 0 }, MT_CARPET, 0x8a3040, 0x8a3040, MT_CURTAIN, { 0x8a2438, 0x8a2438, 0x8a2438, 0x8a2438 }, { 0x3a2030, 0x3a2030, 0x3a2030 }, .62f, BD_DARK, AIR_DUST, 0xc08850, 0x4a2830 },
    { { 0xffcc90, 0x8c98c8, 0xf0a868, 0x1c2438, 0x4c6480, 0xb0b0a8, 0xfcf0d8, 0x8090b0, 0xf8c898, 2.75f, .62f, 0 }, MT_COBBLE, 0xa09888, 0xa09888, MT_FACADE, { 0x90806c, 0xc89868, 0x788890, 0xc89868 }, { 0x584850, 0x884838, 0x584850 }, 0, BD_TOWN, AIR_LEAF, 0xb89870, 0x5a4840 },
    { { 0xa8c0d8, 0x7890b0, 0x88a8b0, 0x0c1c2c, 0x305468, 0x80a4a8, 0xe4f0ec, 0x384858, 0x90a8b0, 2.20f, .90f, 0 }, MT_PLANK, 0x8a7c70, 0x8a7c70, MT_BRICK, { 0x8a5048, 0x8a5048, 0x8a5048, 0x8a5048 }, { 0x404858, 0x404858, 0x404858 }, 0, BD_STORM, AIR_RAIN, 0x8a7c70, 0x3a3838 },
    { { 0xffe4b0, 0x9088b0, 0xe0b080, 0x2a1a14, 0x785040, 0xc8a480, 0xfff6e0, 0x3a2c38, 0xc89868, 2.05f, .84f, 0 }, MT_TILE, 0xb8a488, 0xb8a488, MT_WALL, { 0xc8a880, 0xc8a880, 0xc8a880, 0xc8a880 }, { 0x584038, 0x584038, 0x584038 }, .8f, BD_HALL, AIR_DUST, 0xa88860, 0x4a3830 },
    { { 0xffd0b0, 0x90a8f0, 0xd0c0f0, 0x141c48, 0x4a5ca0, 0xa4b4dc, 0xf8fcff, 0x4858a0, 0xffc0b0, 2.50f, .56f, 0 }, MT_SNOW, 0xb8c0dc, 0xb8c0dc, MT_WALL, { 0xc8c8d8, 0xc8c8d8, 0xc8c8d8, 0xc8c8d8 }, { 0xf0f4ff, 0xf0f4ff, 0xf0f4ff }, 0, BD_WINTER, AIR_SNOW, 0xb89870, 0x6a7090 },
    { { 0xffc880, 0x486878, 0xc07848, 0x0c1c20, 0x2c5450, 0x90a078, 0xfff0c8, 0x081014, 0x183030, 2.30f, .86f, 0 }, MT_CARPET, 0x2c5a50, 0x2c5a50, MT_DRAWERS, { 0x8a5838, 0x8a5838, 0x8a5838, 0x8a5838 }, { 0x3a2820, 0x3a2820, 0x3a2820 }, .85f, BD_DARK, AIR_PAPER, 0xb89870, 0x3a2820 },
    { { 0x98a8e8, 0x5868b0, 0xe0a060, 0x0a0c28, 0x2c3872, 0x7888b8, 0xffecc0, 0x0c1030, 0x384888, 2.35f, .80f, 0 }, MT_COBBLE, 0x9890a0, 0x9890a0, MT_FACADE, { 0xb08068, 0x98849c, 0xc0a088, 0x7888a0 }, { 0x584050, 0x484868, 0x584050 }, 0, BD_TOWN, AIR_DUST, 0xb89870, 0x4a3c50 },
};
static Board B0, B; static int curcase = -1, curth; static const Deco *decos; 
/* ---- decoration ---- */
static void deco(const Deco *d)
{
    float x = d->x + .5f, y = d->y + .5f, z = d->z; int i; model(0, 0, 0, 0, 1);
    switch (d->k) {
    case D_AWN: { u32 a = d->v ? 0x8a5a90 : 0xd84838; for (i = 0; i < 6; i++) { float u = d->x + i / 6.f; face4(v3(u, d->y, z + .28f), v3(u + .1667f, d->y, z + .28f), v3(u + .1667f, d->y + .55f, z), v3(u, d->y + .55f, z), 4, v3(u, d->y, z - 1), i & 1 ? 0xfaf0e0 : a); face4(v3(u, d->y + .55f, z), v3(u + .1667f, d->y + .55f, z), v3(u + .1667f, d->y + .55f, z - .1f), v3(u, d->y + .55f, z - .1f), 4, v3(u, d->y, z), i & 1 ? 0xfaf0e0 : a); } } break;
    case D_SIGN: box(x - .02f, d->y, z + .3f, x + .02f, d->y + .55f, z + .34f, 0x302830); if (d->v == 0) { limb(v3(x, d->y + .38f, z + .1f), v3(x + .03f, d->y + .38f, z + .1f), .2f, .2f, 8, 0xe8b860); limb(v3(x - .02f, d->y + .38f, z + .1f), v3(x + .05f, d->y + .38f, z + .1f), .07f, .07f, 6, 0x8a5030); } else box(x - .025f, d->y + .16f, z - .12f, x + .025f, d->y + .52f, z + .26f, d->v == 1 ? 0x3a7a6a : d->v == 2 ? 0x282430 : 0x506878); break;
    case D_LINE: { float ln = 2.4f; static const u32 LC[5] = { 0xf8f0e0, 0xd86858, 0x6890b8, 0xf0c860, 0xf8f0e0 }; for (i = 0; i < 6; i++) { float a = i / 6.f, b = (i + 1) / 6.f, za = z - .5f * 4 * a * (1 - a) * .5f, zb = z - .5f * 4 * b * (1 - b) * .5f; limb(v3(x - ln / 2 + ln * a, y, za), v3(x - ln / 2 + ln * b, y, zb), .012f, .012f, 3, 0x403840); if (i > 0) { uint8_t q = noshadow; box(x - ln / 2 + ln * a - .13f, y - .012f, za - .38f, x - ln / 2 + ln * a + .13f, y + .012f, za - .01f, LC[i % 5]); noshadow = q; } } } break;
    case D_CLOCK: { float r = d->v ? .52f : .42f; limb(v3(x, d->y - .02f, z), v3(x, d->y + .08f, z), r + .07f, r + .07f, 8, 0x4a3838); limb(v3(x, d->y + .08f, z), v3(x, d->y + .10f, z), r, r, 8, 0xfff6e0); noshadow = 1; { float a = 6.2831853f * (4 + 32 / 60.f) / 12, b = 6.2831853f * 32 / 60; for (i = 0; i < 12; i++) { float q = i * .5236f; box(x + sn(q) * r * .84f - .02f, d->y + .10f, z + cs(q) * r * .84f - .02f, x + sn(q) * r * .84f + .02f, d->y + .115f, z + cs(q) * r * .84f + .02f, 0x302028); } limb(v3(x, d->y + .12f, z), v3(x + sn(a) * r * .5f, d->y + .12f, z + cs(a) * r * .5f), .035f, .025f, 4, 0x201820); limb(v3(x, d->y + .13f, z), v3(x + sn(b) * r * .78f, d->y + .13f, z + cs(b) * r * .78f), .025f, .018f, 4, 0x201820); } noshadow = 0; } break;
    case D_BENCH: { float f = d->d == 1 ? -1 : 1; box(x - .42f, y - .13f, .20f, x + .42f, y + .13f, .26f, 0xa06a40); box(x - .42f, y + f * .16f - .02f, .30f, x + .42f, y + f * .16f + .02f, .52f, 0xa06a40); box(x - .36f, y - .1f, 0, x - .30f, y + .16f, .22f, 0x383038); box(x + .30f, y - .1f, 0, x + .36f, y + .16f, .22f, 0x383038); } break;
    case D_STALL: { static const u32 FR[4] = { 0xe85838, 0xf0b030, 0x88b048, 0xb05890 }; int k; box(x - .44f, y - .05f, 0, x + .44f, y + .40f, .42f, 0x9a6a40); for (k = 0; k < 4; k++) for (i = 0; i < 3; i++) blob3(x - .33f + k * .22f, y + .04f + i * .13f, .46f + (i == 1) * .03f, .075f, .075f, .07f, 5, FR[(k + d->v) & 3]); box(x - .46f, y - .08f, 0, x - .41f, y - .03f, 1.25f, 0x6a4a30); box(x + .41f, y - .08f, 0, x + .46f, y - .03f, 1.25f, 0x6a4a30); for (i = 0; i < 6; i++) { float u = x - .5f + i / 6.f; face4(v3(u, y - .18f, 1.36f), v3(u + .1667f, y - .18f, 1.36f), v3(u + .1667f, y + .5f, 1.06f), v3(u, y + .5f, 1.06f), 4, v3(u, y, 0), i & 1 ? 0xfaf0e0 : d->v ? 0x4888a0 : 0x5a9a58); } } break;
    case D_BUNT: { static const u32 LC[4] = { 0xf0c040, 0xd84848, 0x4888b8, 0xf8f0e0 }; int n = d->v * 3; noshadow = 0; for (i = 0; i < n; i++) { float u = d->x + .3f + i / 3.f, t = (float)i / n, zz = z - 4 * t * (1 - t) * .5f; face4(v3(u, y, zz), v3(u + .28f, y, zz), v3(u + .14f, y, zz - .28f), v3(u + .14f, y, zz - .28f), 3, v3(u, y - 1, zz), LC[i & 3]); } } break;
    case D_BOX: { static const u32 FC[3] = { 0xe85060, 0xf0c040, 0xf0f0ff }; box(x - .24f, d->y, z, x + .24f, d->y + .18f, z + .14f, 0x8a5838); for (i = 0; i < 4; i++) blob3(x - .17f + i * .11f, d->y + .10f, z + .19f, .07f, .07f, .07f, 5, i & 1 ? FC[d->v % 3] : 0x5a9048); } break;
    case D_BOAT: { u32 c = d->v ? 0xf0f0e8 : 0xc84838; V3 in; model(x, y, -.12f, d->d ? 1.4f : .15f, 1); in = M(0, 0, .2f); { V3 a = M(-.75f, -.25f, .30f), b = M(.45f, -.28f, .30f), c0 = M(.95f, 0, .38f), e = M(.45f, .28f, .30f), f = M(-.75f, .25f, .30f), a1 = M(-.65f, -.15f, 0), b1 = M(.45f, -.16f, 0), c1 = M(.75f, 0, 0), e1 = M(.45f, .16f, 0), f1 = M(-.65f, .15f, 0); face4(a, b, b1, a1, 4, in, c); face4(b, c0, c1, b1, 4, in, c); face4(c0, e, e1, c1, 4, in, c); face4(e, f, f1, e1, 4, in, c); face4(f, a, a1, f1, 4, in, c); in = M(0, 0, -.3f); face4(M(-.7f, -.2f, .16f), M(.5f, -.2f, .16f), M(.5f, .2f, .16f), M(-.7f, .2f, .16f), 4, in, 0xa87848); } box(-.25f, -.26f, .22f, -.10f, .26f, .28f, 0xc89860); limb(v3(.2f, 0, .2f), v3(.2f, 0, 1.5f), .03f, .02f, 4, 0x6a4a30); } break;
    case D_BUSH: { u32 c = d->v == 2 ? 0xe8f0ff : d->v ? 0x4a8a50 : 0x5a9a48; blob3(x - .12f, y, .20f, .28f, .26f, .24f, 7, c); blob3(x + .18f, y + .06f, .16f, .22f, .22f, .20f, 6, c); if (d->v != 2) for (i = 0; i < 5; i++) blob3(x - .25f + i * .13f, y + .16f + (i & 1) * .06f, .20f + (i % 3) * .07f, .045f, .045f, .045f, 4, d->v ? 0xf8f0f0 : 0xf0a0b0); } break;
    case D_TABLE: limb(v3(x, y, 0), v3(x, y, .40f), .05f, .05f, 5, 0x504048); limb(v3(x, y, .40f), v3(x, y, .45f), .33f, .33f, 8, 0xf8f4ec); limb(v3(x - .1f, y, .45f), v3(x - .1f, y, .56f), .05f, .06f, 6, 0x5888b0); box(x + .04f, y - .08f, .45f, x + .2f, y + .08f, .49f, 0xc85040); break;
    case D_ARCH: { limb(v3(x - .85f, y - .32f, 0), v3(x - .85f, y - .32f, 3.6f), .13f, .10f, 8, 0xe0c8a0); limb(v3(x + .85f, y - .32f, 0), v3(x + .85f, y - .32f, 3.6f), .13f, .10f, 8, 0xe0c8a0); noshadow = 1; for (i = 0; i < 3; i++) { box(x - .55f + i * .40f, d->y + .01f, 1.5f, x - .22f + i * .40f, d->y + .03f, 3.1f, 0xffe8b0); FB[*nF - 6].ni = FB[*nF - 5].ni = FB[*nF - 4].ni = FB[*nF - 3].ni = NI_GLOW; } noshadow = 0; box(x - 1.f, d->y, 1.36f, x + 1.f, d->y + .12f, 1.46f, 0xa88458); } break;
    case D_TRAIN: { float y0 = d->y + 1.12f; box(-.4f, y0, -.35f, 6.6f, y0 + .95f, -.1f, 0x282430); box(-.3f, y0 + .02f, -.1f, 6.5f, y0 + .92f, .62f, 0x2c6a5c); box(-.3f, y0 + .02f, .62f, 6.5f, y0 + .92f, .74f, 0xe8d8a8); box(-.35f, y0, .74f, 6.55f, y0 + .95f, .86f, 0x5a4a50); } break;
    case D_BOLLARD: limb(v3(x, y + .2f, 0), v3(x, y + .2f, .28f), .11f, .09f, 7, 0x383840); limb(v3(x, y + .2f, .28f), v3(x, y + .2f, .36f), .14f, .14f, 7, 0x484850); break;
    case D_CASES: box(x - .30f, y - .2f, 0, x + .22f, y + .12f, .30f, 0x9a6038); box(x - .22f, y - .16f, .30f, x + .18f, y + .10f, .50f, 0x506a80); box(x + .24f, y - .1f, 0, x + .40f, y + .2f, .40f, 0xb04840); break;
    case D_CHAND: limb(v3(x, y, z), v3(x, y, z + 2), .02f, .02f, 4, 0xd0a040); limb(v3(x, y, z), v3(x, y, z + .08f), .52f, .52f, 8, 0xe8b848); { int nd; noshadow = 1; for (i = 0; i < 8; i++) { float a = i * .785f; nd = *nF; blob3(x + cs(a) * .48f, y + sn(a) * .48f, z + .2f, .05f, .05f, .09f, 5, 0xfff0b0); for (; nd < *nF; nd++) FB[nd].ni = NI_GLOW; } noshadow = 0; } break;
    case D_SEATS: for (i = 0; i < 2; i++) { float u = x - .25f + i * .5f; box(u - .2f, y - .12f, 0, u + .2f, y + .2f, .24f, 0xa83848); box(u - .2f, y + .14f, .24f, u + .2f, y + .24f, .56f, 0xb84050); } break;
    case D_BALC: box(d->x - .1f, d->y, z, d->x + 1.1f, d->y + .42f, z + .08f, 0xf0e0d0); for (i = 0; i < 7; i++) box(d->x - .08f + i * .19f, d->y + .36f, z + .08f, d->x - .05f + i * .19f, d->y + .40f, z + .38f, 0x504050); box(d->x - .1f, d->y + .35f, z + .38f, d->x + 1.1f, d->y + .42f, z + .42f, 0x504050); break;
    case D_SNOWMAN: blob3(x, y, .22f, .27f, .27f, .25f, 8, 0xf8fcff); blob3(x, y, .58f, .19f, .19f, .19f, 8, 0xf8fcff); blob3(x, y, .85f, .13f, .13f, .13f, 7, 0xf8fcff); limb(v3(x, y + .10f, .85f), v3(x, y + .30f, .83f), .03f, .004f, 4, 0xf08030); limb(v3(x, y, .94f), v3(x, y, 1.12f), .11f, .10f, 7, 0x302838); limb(v3(x - .02f, y, .72f), v3(x + .02f, y, .74f), .15f, .15f, 7, 0x2f7a5a); break;
    case D_DESK: box(d->x - .4f, y - .3f, .42f, d->x + 1.6f, y + .4f, .50f, 0x9a6238); box(d->x - .3f, y - .25f, 0, d->x + .2f, y + .35f, .42f, 0x7a4a2c); box(d->x + 1.f, y - .25f, 0, d->x + 1.5f, y + .35f, .42f, 0x7a4a2c); box(d->x + .3f, y - .1f, .50f, d->x + .7f, y + .2f, .53f, 0xfff8e8); box(d->x + .9f, y - .15f, .50f, d->x + 1.25f, y + .1f, .64f, 0xc84838); limb(v3(d->x - .15f, y, .5f), v3(d->x - .15f, y, .9f), .03f, .03f, 5, 0xe0b040); limb(v3(d->x - .15f, y, .84f), v3(d->x - .15f, y, 1.06f), .2f, .09f, 8, 0x3aa070); { int nd = *nF; noshadow = 1; blob3(d->x - .15f, y, .83f, .1f, .1f, .05f, 6, 0xfff0a8); for (; nd < *nF; nd++) FB[nd].ni = NI_GLOW; noshadow = 0; } break;
    case D_WINDOW: noshadow = 1; box(d->x, d->y, z, d->x + d->v, d->y + .05f, z + 1.7f, 0x8ab8d8); { int nd = *nF - 6; for (; nd < *nF; nd++) FB[nd].ni = NI_GLOW; } for (i = 0; i <= d->v * 2; i++) box(d->x + i * .5f - .04f, d->y, z, d->x + i * .5f + .04f, d->y + .1f, z + 1.7f, 0x5a3a28); box(d->x - .06f, d->y, z - .06f, d->x + d->v + .06f, d->y + .14f, z + .04f, 0x5a3a28); box(d->x - .06f, d->y, z + 1.66f, d->x + d->v + .06f, d->y + .12f, z + 1.76f, 0x5a3a28); box(d->x - .06f, d->y, z + .84f, d->x + d->v + .06f, d->y + .09f, z + .90f, 0x5a3a28); noshadow = 0; break;
    case D_CURT: { float s = d->v ? 1 : -1; curfl = (curfl & 0xe0) | MT_CURTAIN; box(x - .40f, d->y - .05f, 0, x + .40f, d->y + .16f, 2.9f, 0xc03048); curfl &= 0xe0; (void)s; } break;
    default: break; }
}
static int bcut(int y, int h) { (void)y; return h; }
static float half_[BH];                                                      /* unused rows stay 0 */
static void build_static(int th, const Board *b, const Deco *dc, int ndc, int quad_)
{
    const Theme *t = &TM[th]; int x, y, i; uint8_t done[BH][BW]; int fx = (int)cs(0); (void)fx; (void)half_; (void)bcut;
    memset(done, 0, sizeof done); memset(wallmask, 0, sizeof wallmask); FB = SF; nF = &nS; maxF = MAXS; nS = 0; curfl = 0; noshadow = 0; has_water = 0; curice = th == TH_WINTER; P = t->p; model(0, 0, 0, 0, 1);
    for (y = 0; y < b->h; y++) for (x = 0; x < b->w; x++) { int d; if (hgt(b, x, y) >= 2) continue; for (d = 0; d < 4; d++) { int X = x + DX[d], Y = y + DY[d]; if (inb(b, X, Y) && b->m[Y][X] >= '2' && b->m[Y][X] <= '9') wallmask[y + 1][x + 1] |= 1 << d; if (inb(b, X, Y) && b->m[y][x] != '=' && b->m[Y][X] == '=') wallmask[y + 1][x + 1] |= 1 << d; } }
    /* floors */
    for (y = 0; y < b->h; y++) for (x = 0; x < b->w; x++) {
        char c = b->m[y][x]; V3 in = v3(x + .5f, y + .5f, -1); if (c >= '2' && c <= '9') continue;
        if (c == '~') { int ice = th == TH_WINTER; has_water = 1; curfl = MT_WATER; face4(v3(x, y, -.12f), v3(x + 1, y, -.12f), v3(x + 1, y + 1, -.12f), v3(x, y + 1, -.12f), 4, in, ice ? 0x5888c0 : th == TH_RAIN ? 0x3c6070 : 0x3890a8); curfl = 0; for (i = 0; i < 4; i++) { int X = x + DX[i], Y = y + DY[i]; if (inb(b, X, Y) && b->m[Y][X] == '~') continue; if (!inb(b, X, Y)) continue; { float x0 = i == 0 ? x + 1 : x, x1 = i == 2 ? x : x + 1, y0 = i == 1 ? y + 1 : y, y1 = i == 3 ? y : y + 1; if (i == 0) x0 = x1 = x + 1; if (i == 2) x0 = x1 = x; if (i == 1) y0 = y1 = y + 1; if (i == 3) y0 = y1 = y; face4(v3(x0, y0, -.12f), v3(x1, y1, -.12f), v3(x1, y1, 0), v3(x0, y0, 0), 4, v3(x + .5f + DX[i] * 2, y + .5f + DY[i] * 2, 0), t->edge); } } continue; }
        curfl = c == '=' ? (th == TH_STAGE ? MT_PLANK : MT_PLANK) : t->gm; { float z = c == '=' ? 1 : 0; if (c == '=' && th == TH_HALL) { z = 1; } face4(v3(x, y, z), v3(x + 1, y, z), v3(x + 1, y + 1, z), v3(x, y + 1, z), 4, in, c == '=' ? t->plat : ((x + y) & 1 ? t->g0 : t->g1));
            if (z > 0) for (i = 0; i < 4; i++) { int X = x + DX[i], Y = y + DY[i]; if (inb(b, X, Y) && b->m[Y][X] == '=') continue; { float x0 = x, x1 = x + 1, y0 = y, y1 = y + 1; if (i == 0) x0 = x1; if (i == 2) x1 = x0; if (i == 1) y0 = y1; if (i == 3) y1 = y0; curfl = MT_WALL; face4(v3(x0, y0, 0), v3(x1, y1, 0), v3(x1, y1, 1), v3(x0, y0, 1), 4, v3(x + .5f, y + .5f, .5f), t->edge); } } }
        curfl = 0;
        if (c == 'T') { u32 g = th == TH_WINTER ? 0xb0bcdc : th == TH_LANE ? 0xe09038 : th == TH_RAIN ? 0x4a7058 : 0x5a9a4a, g2 = th == TH_WINTER ? 0xc8d0e8 : th == TH_LANE ? 0xf0b048 : th == TH_RAIN ? 0x5a8060 : 0x78b458; float k = .9f + .25f * rnd(x, y + 5); model(x + .5f, y + .5f, 0, rnd(x, y) * 6, k); limb(v3(0, 0, 0), v3(.03f, 0, .95f), .10f, .06f, 6, 0x6a4a38); blob3(0, 0, 1.25f, .46f, .44f, .42f, 8, g); blob3(.2f, .12f, 1.55f, .32f, .32f, .32f, 7, g2); blob3(-.2f, -.1f, 1.62f, .28f, .3f, .28f, 7, g); model(0, 0, 0, 0, 1); limb(v3(x + .5f, y + .5f, 0), v3(x + .5f, y + .5f, .05f), .33f, .30f, 8, t->edge); }
    }
    /* the table the model stands on */
    { float w = b->w, h = b->h; for (i = 0; i < 4; i++) { float x0 = i == 0 ? w : 0, x1 = i == 2 ? 0 : w, y0 = i == 1 ? h : 0, y1 = i == 3 ? 0 : h, k; for (k = 0; k < 2; k++) { float o = k ? .10f : 0, za = k ? -.34f : -.125f, zb = k ? -.62f : -.34f; float X0 = x0 + (x0 > 0 ? o : -o), X1 = x1 + (x1 > 0 ? o : -o), Y0 = y0 + (y0 > 0 ? o : -o), Y1 = y1 + (y1 > 0 ? o : -o); if (!k) za = 0; face4(v3(X0, Y0, za), v3(X1, Y1, za), v3(X1, Y1, zb), v3(X0, Y0, zb), 4, v3(w / 2, h / 2, za), k ? 0x4a3430 : t->edge); } }
      /* water has no lip at the edge of the model */ }
    { float w = b->w + .1f, h = b->h + .1f; box(-.1f, -.1f, -.36f, w, h, -.34f, 0x6a4c40); }
    /* houses: one per group of equal letters */
    for (y = 0; y < b->h; y++) for (x = 0; x < b->w; x++) if (b->m[y][x] >= '2' && b->m[y][x] <= '9' && !done[y][x]) {
        char c = b->m[y][x]; int x1 = x, y1 = y, X, Y, near_; float h = c - '0', f; u32 wc, rc; V3 in;
        while (x1 + 1 < b->w && b->m[y][x1 + 1] == c && !done[y][x1 + 1]) x1++;
        while (y1 + 1 < b->h) { int ok = 1; for (X = x; X <= x1; X++) if (b->m[y1 + 1][X] != c || done[y1 + 1][X]) ok = 0; if (!ok || (t->cut > 0 && x1 > x)) break; y1++; }
        for (Y = y; Y <= y1; Y++) for (X = x; X <= x1; X++) done[Y][X] = 1;
        wc = t->wall[(x * 3 + y) & 3]; rc = t->roof[(x + y) % 3]; if (t->cut > 0) h *= t->cut;
        f = -((x + x1 + 1) * .5f - b->w * .5f) * sn(.42f + quad_ * 1.5708f) + ((y + y1 + 1) * .5f - b->h * .5f) * cs(.42f + quad_ * 1.5708f); near_ = f > (t->cut > 0 ? .8f : 1.2f); if (near_) h = .22f;         /* houses between us and the scene are cut away */
        curfl = t->wm; in = v3((x + x1 + 1) / 2.f, (y + y1 + 1) / 2.f, h / 2); { float X0 = x, X1 = x1 + 1, Y0 = y, Y1 = y1 + 1; if (near_) curfl = 0;
            face4(v3(X0, Y1, 0), v3(X1, Y1, 0), v3(X1, Y1, h), v3(X0, Y1, h), 4, in, wc); face4(v3(X0, Y0, 0), v3(X1, Y0, 0), v3(X1, Y0, h), v3(X0, Y0, h), 4, in, wc); face4(v3(X0, Y0, 0), v3(X0, Y1, 0), v3(X0, Y1, h), v3(X0, Y0, h), 4, in, wc); face4(v3(X1, Y0, 0), v3(X1, Y1, 0), v3(X1, Y1, h), v3(X1, Y0, h), 4, in, wc);
            curfl = 0; if (near_ || t->cut > 0) { face4(v3(X0, Y0, h), v3(X1, Y0, h), v3(X1, Y1, h), v3(X0, Y1, h), 4, in, near_ ? 0x5a4048 : rc); }
            else { float o = .14f, rz = h + minf(X1 - X0, Y1 - Y0) * .42f; box(X0 - .06f, Y0 - .06f, h - .06f, X1 + .06f, Y1 + .06f, h + .02f, 0xf0e4d0); X0 -= o; X1 += o; Y0 -= o; Y1 += o; in = v3((X0 + X1) / 2, (Y0 + Y1) / 2, h - 1); curfl = MT_ROOF;
                if (X1 - X0 >= Y1 - Y0) { float ym = (Y0 + Y1) / 2; V3 a = v3(X0, ym, rz), e = v3(X1, ym, rz); face4(v3(X0, Y1, h), v3(X1, Y1, h), e, a, 4, in, rc); face4(v3(X0, Y0, h), v3(X1, Y0, h), e, a, 4, in, rc); curfl = 0; face4(v3(X0 + o, Y0 + o, h), v3(X0 + o, Y1 - o, h), v3(X0 + o, ym, rz - .05f), v3(X0 + o, ym, rz - .05f), 3, in, wc); face4(v3(X1 - o, Y0 + o, h), v3(X1 - o, Y1 - o, h), v3(X1 - o, ym, rz - .05f), v3(X1 - o, ym, rz - .05f), 3, in, wc); }
                else { float xm = (X0 + X1) / 2; V3 a = v3(xm, Y0, rz), e = v3(xm, Y1, rz); face4(v3(X1, Y0, h), v3(X1, Y1, h), e, a, 4, in, rc); face4(v3(X0, Y0, h), v3(X0, Y1, h), e, a, 4, in, rc); curfl = 0; face4(v3(X0 + o, Y1 - o, h), v3(X1 - o, Y1 - o, h), v3(xm, Y1 - o, rz - .05f), v3(xm, Y1 - o, rz - .05f), 3, in, wc); face4(v3(X0 + o, Y0 + o, h), v3(X1 - o, Y0 + o, h), v3(xm, Y0 + o, rz - .05f), v3(xm, Y0 + o, rz - .05f), 3, in, wc); }
                curfl = MT_BRICK; { float cx = X0 + (X1 - X0) * .72f, cy = Y0 + (Y1 - Y0) * .35f; box(cx - .14f, cy - .14f, h, cx + .14f, cy + .14f, rz + .3f, 0xa85840); curfl = 0; box(cx - .17f, cy - .17f, rz + .3f, cx + .17f, cy + .17f, rz + .37f, 0xd8c8b0); } } }
        curfl = 0; }
    { int qn = quad_ == 2; for (i = 0; i < ndc; i++) if (dc[i].k) { int k = dc[i].k; if (qn && (k == D_AWN || k == D_SIGN || k == D_CLOCK || k == D_BOX || k == D_BALC || k == D_ARCH || k == D_LINE || k == D_WINDOW || k == D_CURT || k == D_STALL)) continue; if (k != D_BIRDS && k != D_LAMPS && k != D_LEAF) deco(&dc[i]); } }
    curfl = 0; noshadow = 0; FB = DF; nF = &nD; maxF = MAXD; sl_new = 1; sun_set(t->p.az, t->p.el, b->w * .5f, b->h * .5f, 8.6f); sm_static();
}
/* ---- far planes: bands of town, hills or sea that slide against each other when the camera turns ---- */
static int bdkind;
static void bd_paint(void)
{
    int x, y, k; float yw = cam.yaw * 95; const float zoom = cam.S / 23;
    for (y = 0; y < H; y++) { u32 c; sky_col(y, &c); for (x = 0; x < W; x++) fb[y * W + x] = c; }
    if (bdkind == BD_DARK) { for (y = 0; y < H; y++) for (x = 0; x < W; x++) { float d = ((x - 120) * (x - 120) + (y - 100) * (y - 100)) / 26000.f; fb[y * W + x] = mixc(C(P.sk1), C(P.sk0), d); } return; }
    if (bdkind != BD_HALL && bdkind != BD_STORM) { float sx = 120 + sn(cam.yaw - 1.1f) * 170; disc(sx, 40, 19, C(0xfff4d0), .9f); disc(sx, 40, 26, C(0xffe8b8), .25f); disc(sx, 40, 36, C(0xffe8b8), .14f);
        for (k = 0; k < 6; k++) { float cx = rnd(k, 71) * 420 - yw * (.25f + .08f * k), cy = 14 + rnd(k, 72) * 60; int j; cx -= fli(cx / 420) * 420; cx -= 90; for (j = 0; j < 5; j++) ell(cx + j * 13 - 26, cy + (j & 1) * 3, 17 - absf(j - 2) * 3, 5 - absf(j - 2), C(0xfff4e8), .42f); } }
    for (k = 0; k < 3; k++) {
        float base = 88 + k * 30, sc_ = .5f + k * .45f, hz = .30f + k * .23f; u32 far_ = C(P.sk1), nr = mixc(C(P.ink1), C(P.sky), .4f), c = mixc(far_, nr, hz);
        if (bdkind == BD_SEA && k > 0) { for (y = (int)base; y < H; y++) for (x = 0; x < W; x++) { int g = ((ntex[((y * 7) & 255) * 256 + (((int)(x + yw * sc_) * (3 - k)) & 255)]) > 190); fb[y * W + x] = mixc(c, g ? C(0xfff4e0) : C(P.ink1), g ? .30f : (y - base) / 260); } break; }
        for (x = 0; x < W; x++) { float u = (x + yw * sc_ * 1.6f) / (zoom > .1f ? 1 : 1), top; int q;
            if (bdkind == BD_HILLS || bdkind == BD_SEA || bdkind == BD_WINTER) { top = base - 26 * n1(u * .012f, k + 3) - 10 * n1(u * .05f, k + 9); if (bdkind != BD_SEA) { int ti = fli(u / 9); float tu = u / 9 - ti - .5f, th_ = 6 + 9 * rnd(ti, k + 40); top -= maxf(0, th_ * (1 - absf(tu) * 2.1f)); } }
            else if (bdkind == BD_HALL) { int ti = fli(u / 34); float tu = u / 34 - ti - .5f; top = base - 40 + (absf(tu) < .36f ? 26 - sqrtf(maxf(0, .13f - tu * tu)) * 66 : 0); }
            else { int ti = fli(u / (15 + k * 6)); float tu = u / (15 + k * 6) - ti, hh = 10 + 26 * rnd(ti, k + 21); top = base - hh; if (rnd(ti, k + 5) > .45f) top -= (.5f - absf(tu - .5f)) * 15; if (rnd(ti, k + 55) > .86f) top -= absf(tu - .5f) < .12f ? 26 : 0; if (tu > .72f && tu < .86f && rnd(ti, k + 31) > .5f) top -= 5; }
            for (q = (int)top < 0 ? 0 : (int)top; q < H; q++) { float hz2 = cl01((q - base) / 60.f); fb[q * W + x] = mixc(c, far_, hz2 * .8f); }
            if (bdkind == BD_TOWN && k > 0) { int ti = fli(u / (15 + k * 6)), wx = (int)(u - ti * (15 + k * 6)); for (q = (int)top + 14; q < base + 4; q += 8) if ((wx % 6) >= 2 && (wx % 6) < 4 && (hsh(ti * 7 + wx / 6, q / 8 + k) & 7) < 3 && q > 0 && q < H - 2) { px(x, q, C(0xffe8b0), .7f); px(x, q + 1, C(0xffe8b0), .7f); } } }
    }
}
/* ---- air: it hangs still, and moves only with the world's own time ---- */
static void air_draw(int kind)
{
    int i, n = kind == AIR_RAIN ? 150 : kind == AIR_SNOW ? 110 : kind == AIR_DUST ? 46 : 40;
    if (!kind) return;
    for (i = 0; i < n; i++) {
        float fall = kind == AIR_RAIN ? 9.f : kind == AIR_SNOW ? .55f : kind == AIR_LEAF ? .9f : kind == AIR_PETAL ? .7f : kind == AIR_PAPER ? .12f : -.10f, X = rnd(i, 301) * (B.w + 1) - .5f, Y = rnd(i, 302) * (B.h + 1) - .5f, h = 5.2f, z = rnd(i, 303) * h - wt * fall * (.8f + .4f * rnd(i, 304)), s; V3 p, q; z -= fli(z / h) * h; s = wt * (1 + rnd(i, 305)) + i;
        if (kind != AIR_RAIN) { X += sn(s * .9f) * .3f; Y += cs(s * .7f) * .3f; } p = proj(v3(X, Y, z)); if (!seen(p, 0)) continue;
        switch (kind) {
        case AIR_RAIN: q = proj(v3(X + .02f, Y, z + .38f)); { int k; for (k = 0; k <= 8; k++) px((int)(p.x + (q.x - p.x) * k / 8), (int)(p.y + (q.y - p.y) * k / 8), C(0xeaf6ff), .62f - k * .05f); } if (z < .5f) { px((int)p.x - 2, (int)p.y - 1, C(0xffffff), .6f); px((int)p.x + 2, (int)p.y - 1, C(0xffffff), .6f); px((int)p.x, (int)p.y - 2, C(0xffffff), .5f); } break;
        case AIR_SNOW: disc(p.x, p.y, .7f + rnd(i, 306) * .8f, C(0xffffff), .9f); break;
        case AIR_LEAF: { float a = sn(s * 2) * 2.4f; tri(p.x - 2.4f, p.y - a * .5f, p.x + 2.4f, p.y + a * .5f, p.x, p.y + 2.4f, C(i & 1 ? 0xe08830 : 0xc85028), .95f); } break;
        case AIR_PETAL: { float a = sn(s * 2) * 1.5f; ell(p.x, p.y, 1.6f, 1 + absf(a) * .4f, C(i & 1 ? 0xffd0d8 : 0xfff4f0), .9f); } break;
        case AIR_PAPER: { float a = sn(s) * 2; tri(p.x - 3, p.y - a, p.x + 3, p.y + a, p.x - 1, p.y + 3, C(0xfff4dc), .8f); } break;
        default: px((int)p.x, (int)p.y, C(0xfff0c8), .55f + .3f * sn(s)); if (i % 5 == 0) px((int)p.x + 1, (int)p.y, C(0xfff0c8), .4f); break; }
    }
}
static void deco_moving(const Deco *dc, int n) { int i, k; for (i = 0; i < n; i++) if (dc[i].k == D_BIRDS) { for (k = 0; k < 4; k++) { float a = wt * 1.1f + k * 1.4f, r = 1.0f + k * .35f; bird(dc[i].x + .5f + cs(a) * r, dc[i].y + .5f + sn(a) * r, dc[i].z + k * .25f, a + 1.57f, wt * 3 + k * .3f, 0xf8f4ec); } } }
static void deco_glow(const Deco *dc, int n)                                 /* strings of lamps, drawn as light */
{
    int i, k; for (i = 0; i < n; i++) if (dc[i].k == D_LAMPS) { int m = dc[i].v * 2; for (k = 0; k <= m; k++) { float t = (float)k / m, z = dc[i].z - (dc[i].z > 1.5f ? 4 * t * (1 - t) * .35f : 0); V3 p = proj(v3(dc[i].x + .3f + t * dc[i].v, dc[i].y + .5f, z)); if (!seen(p, .1f)) continue; disc(p.x, p.y, 1.6f, C(0xfff0b8), 1); glow(p.x, p.y, 18, C(0xffc870), .13f); } }
        else if (dc[i].k == D_DESK) { V3 p = proj(v3(dc[i].x - .15f, dc[i].y + .5f, .85f)); glow(p.x, p.y, 70, C(0xffc870), .55f); }
        else if (dc[i].k == D_WINDOW) { V3 p = proj(v3(dc[i].x + dc[i].v * .5f, dc[i].y, dc[i].z + .8f)); glow(p.x, p.y, 60, C(0x88b8e0), .35f); }
        else if (dc[i].k == D_CHAND) { V3 p = proj(v3(dc[i].x + .5f, dc[i].y + .5f, dc[i].z + .2f)); glow(p.x, p.y, 60, C(0xffd080), .5f); }
}
/* sun shafts: dusty light between the houses, lying along the sun's own direction */
static void shafts(float k)
{
    int i, s; for (i = 0; i < 3; i++) { V3 a = v3(B.w * (.25f + .27f * i), B.h * (.35f + .15f * (i & 1)), 0), b = vadd(a, vmul(sunD, 6.5f)), p = proj(a), q = proj(b); for (s = 0; s < 14; s++) { float t = s / 13.f, w = 15 + 5 * t; glow(mixf(p.x, q.x, t), mixf(p.y, q.y, t), w * cam.S / 23, C(P.key), k * (.13f + .05f * t) * (t < .15f ? t * 6 : 1)); } }
}
static void load_place(int th, const Board *b, const Deco *dc, int quad_) { curth = th; B0 = *b; B = *b; decos = dc; bdkind = TM[th].bd; backdrop = bd_paint; sl_new = bd_new = 1; build_static(th, &B, dc, 14, quad_); light_tables(1); bloom_th = th == TH_WINTER ? 246 : 224; static_layer(); }
