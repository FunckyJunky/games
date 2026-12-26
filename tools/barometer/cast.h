/* cast.h - the guests and the staff.  Every one is a pile of simple solids, baked in two sizes: small for the hotel, big for talking. */
enum { RAIN, SUN, FROST, FOG, WIND, THUNDER, NG, VANE = NG, COOK, FELIX, PAGE, BO, CAT, YOU, NCH };
static const char *CN[NCH] = { "Miss Rain", "Mr. Sun", "Madame Frost", "Old Fog", "Little Wind", "Big Thunder", "Mr. Vane", "Mama Pepper", "Felix", "Miss Page", "Bo", "The cat", "You" };
static const char *SN[NG] = { "RAIN", "SUN", "FROST", "FOG", "WIND", "THUNDER" };
static const u32 CC[NCH] = { 0x7fb0e6, 0xffc848, 0xc4f0ff, 0xc9bfe0, 0x8fe6b8, 0xb39cff, 0xe8737c, 0xffb98a, 0xe6d6b0, 0x9fd48a, 0xe0c070, 0xffe070, 0xf0e0c0 };
#define SKIN 0xe8b48c
static void eyes(float x, float y, float d, float z, int f, u32 c) { if (f == 3) { bx(x - d - 1.2f, y, 2.4f, 1, z, c); bx(x + d - 1.2f, y, 2.4f, 1, z, c); } else { el(x - d, y, z, 1.15f, 1.6f, c); el(x + d, y, z, 1.15f, 1.6f, c); el(x - d - .3f, y - .6f, z + 1, .5f, .5f, EM(0xffffff)); el(x + d - .3f, y - .6f, z + 1, .5f, .5f, EM(0xffffff)); } }
static void mouth(float x, float y, float z, int f, u32 c) { if (f == 2) el(x, y, z, 1.7f, 1.8f, c); else bx(x - 1.6f, y, 3.2f, 1, z, c); }
/* f: 0, 1 breathing - 2 mouth open - 3 eyes closed */
static void cast_build(int ch, int f)
{
    float b = f == 1 ? .7f : 0; int i; Prim *p; pn = 0;
    switch (ch) {
    case RAIN:
        cp(-2.5f, -3, 1.6f, -3, -.6f, 1.9f, 0, 0x26304e); cp(2.5f, -3, 1.6f, 3, -.6f, 1.9f, 0, 0x26304e);
        p = tz(0, -21 + b, 9, -3, 17, 0, SH_(0x3f6fb5, 60)); p->pat = 1; p->c2 = SH_(0x3664a8, 60); cp(-5, -18 + b, 2, -7.5f, -10, 1.7f, 5, SH_(0x4a7cc4, 60)); cp(5, -18 + b, 2, 8, -11, 1.7f, 5, SH_(0x4a7cc4, 60));
        cp(8.6f, -13, .8f, 9.4f, -1, .4f, 7, 0x8a4a5e); cp(8.6f, -13, 1.6f, 9.2f, -4, .7f, 6, 0xc05a72);                                       /* the closed umbrella */
        bx(-5, -21.5f + b, 10, 2.4f, 7, 0xe9e2f2);
        el(0, -27 + b, 0, 6.4f, 7, 0x22335e); el(0, -25.8f + b, 2.5f, 4.9f, 5.6f, 0xc4d6ee); el(-4.8f, -24 + b, 4, 2, 4.6f, 0x22335e); el(4.8f, -24 + b, 4, 2, 4.6f, 0x22335e); el(-1, -30.4f + b, 4, 5, 2.6f, 0x2a3f72);
        el(0, -33.4f + b, 4, 9.4f, 2.6f, 0x5f78b8); for (i = 0; i < 5; i++) el(-8 + i * 4, -34.6f + b - (i == 1 || i == 2) * 1.8f, 3 - (i & 1), 3.2f - (i == 0 || i == 4) * .8f, 2.8f, 0x86a0dc); for (i = 0; i < 3; i++) el(-7 + i * 7, -30 + b + (i & 1) * -30, 5, .8f, 1.5f, SH_(0x6fb4ff, 110));                                              /* a small cloud for a hat */
        eyes(0, -25.5f + b, 2.2f, 8, f, 0x22284a); mouth(0, -22.4f + b, 8, f, 0x7a3a5a); el(-3.4f, -23.2f + b, 7.2f, .8f, 1.3f, SH_(0x5fa0ee, 120)); break;
    case SUN:
        for (i = 0; i < 12; i++) { float a = i * .5236f + (f & 1) * .16f, r = 14.5f + (i & 1) * 2; cp(sn(a) * 10, -18 + b + cs(a) * 10, 2.4f, sn(a) * r, -18 + b + cs(a) * r, .5f, -9, SH_(0xffa22e, 0) | 0xc8000000u); }
        cp(-4, -7, 2, -4.6f, -1, 1.6f, 0, 0xf0a040); cp(4, -7, 2, 4.6f, -1, 1.6f, 0, 0xf0a040); bx(-8, -1.6f, 6, 1.8f, 6, 0x8a3b2e); bx(2, -1.6f, 6, 1.8f, 6, 0x8a3b2e);
        el(0, -18 + b, 0, 11, 11, 0xb8ffc53a); p = tz(0, -13 + b, 21, -5, 17, 2.5f, 0x2fa39a); p->pat = 5; p->c2 = 0xf2e2b0; bx(-2.2f, -13 + b, 4.4f, 8, 12, 0xb8ffc53a);
        bx(-7, -22.5f + b, 6, 4, 12, SH_(0x1c1424, 120)); bx(1, -22.5f + b, 6, 4, 12, SH_(0x1c1424, 120)); bx(-1, -21.8f + b, 2, 1, 12, 0x1c1424); bx(-6, -22 + b, 2, 1, 13, EM(0xfff2d0)); bx(2, -22 + b, 2, 1, 13, EM(0xfff2d0));
        if (f == 2) el(0, -15.8f + b, 11, 2.6f, 2, 0x8a2a1c); else cp(-3, -16.4f + b, .6f, 0, -15.4f + b, .7f, 11, 0x9a3a1c), cp(0, -15.4f + b, .7f, 3, -16.4f + b, .6f, 11, 0x9a3a1c);
        el(-7.6f, -17 + b, 9, 1.6f, 1.2f, 0xd8ff8a3a); el(7.6f, -17 + b, 9, 1.6f, 1.2f, 0xd8ff8a3a); break;
    case FROST:
        p = tz(0, -22 + b, 7, 0, 19, 0, SH_(0x9fd8ee, 90)); p->pat = 1; p->c2 = SH_(0x86c4e4, 100); for (i = 0; i < 5; i++) cp(-8 + i * 4, -3, 1.6f, -8 + i * 4, .4f, .3f, 6, SH_(0xe6fbff, 110));
        cp(-4, -20 + b, 1.7f, -7, -12, 1.3f, 5, SH_(0xb8e6f6, 90)); cp(4, -20 + b, 1.7f, 6, -13, 1.3f, 6, SH_(0xb8e6f6, 90)); cp(6, -13, 1.2f, 2, -15 + b, 1, 8, 0xe9f4fa);
        for (i = 0; i < 7; i++) { float q = i - 3; cp(q * 1.6f, -21 + b, 1.4f, q * 3.4f, -29 + b + absf(q) * .8f, .3f, -3, SH_(0xd4f4ff, 120)); }                /* collar of ice */
        el(0, -27.5f + b, 1.5f, 4.2f, 5.6f, 0xeaf2fa); el(0, -31.6f + b, 0, 4.8f, 3.4f, 0xffffff); el(0, -34.6f + b, 1, 2.8f, 2.6f, 0xf4faff);
        for (i = 0; i < 5; i++) { float q = i - 2; cp(q * 2, -33 + b, 1, q * 2.9f, -39 + b + absf(q) * 1.4f, .3f, 3, SH_(0x8fe0ff, 127) | 0x90000000u); }
        eyes(0, -27.8f + b, 1.9f, 6, f, 0x2a4a7a); mouth(0, -24.4f + b, 6, f, 0x8a3a7a); bx(-3.4f, -30.3f + b, 2.6f, .8f, 7, 0x6a8ab0); bx(.8f, -30.3f + b, 2.6f, .8f, 7, 0x6a8ab0); break;
    case FOG:
        for (i = 0; i < 9; i++) { p = el(-9 + (i * 7) % 19, -4 - (i * 5) % 9, -6, 6, 4.4f, 0xb9b0d2); p->al = 150; }
        el(0, -12 + b, 0, 10.5f, 11, 0xc2b8da); el(-6, -6, 1, 6, 5.4f, 0xb4aace); el(6, -6, 1, 6, 5.4f, 0xb4aace); el(0, -21 + b, 1, 7.4f, 7, 0xd2cae6);
        cp(-9, -14 + b, 2.2f, -11, -8, 1.8f, 4, 0xc2b8da); cp(9, -14 + b, 2.2f, 11.5f, -9, 1.8f, 4, 0xc2b8da); cp(12, -11, .8f, 12, .2f, .7f, 5, 0x6a4430); cp(12, -11, .9f, 9.6f, -11.6f, .9f, 5, 0x6a4430);
        tz(0, -31.5f + b, 11, -26, 12, 1, 0x4a3a56); bx(-9, -26.6f + b, 18, 1.8f, 8, 0x3c2e48); bx(-5.8f, -28.4f + b, 11.6f, 1.8f, 8.5f, 0xa0506a);
        eyes(0, -21.6f + b, 2.7f, 8, f == 0 ? 3 : f, 0x3a2e50); cp(0, -18 + b, 1.6f, -6, -16.4f + b, .7f, 8, 0xf4f0fa); cp(0, -18 + b, 1.6f, 6, -16.4f + b, .7f, 8, 0xf4f0fa); el(0, -19.4f + b, 9, 1.4f, 1.2f, 0xe0b4cc); if (f == 2) el(0, -15.4f + b, 8, 1.6f, 1.4f, 0x5a3a5a); break;
    case WIND:
        cp(-2, -7, 1.6f, -3.4f, -1, 1.7f, 0, 0x5a4a3a); cp(2, -7, 1.6f, 3.4f, -1, 1.7f, 0, 0x5a4a3a); tz(0, -15 + b, 7, -5, 11, 0, 0x4fbf8f); cp(-3, -13 + b, 1.6f, -7.5f, -15 + b * 3, 1.4f, 3, 0x5fd0a0); cp(3, -13 + b, 1.6f, 7.5f, -16 - b * 3, 1.4f, 3, 0x5fd0a0);
        cp(-1, -15.6f + b, 1.8f, -8, -17 - b * 3, 1.5f, 6, 0xf0663c); cp(-8, -17 - b * 3, 1.5f, -14, -14 + b * 4, 1.8f, 5, 0xf0663c); cp(-2, -15.6f + b, 1.8f, 3, -15.4f + b, 1.6f, 6, 0xf0663c);     /* the scarf */
        el(0, -21 + b, 1, 5.6f, 5.6f, 0xcdeedd); for (i = 0; i < 6; i++) cp(3 - i * 1.3f, -25 + b, 2, -5 - i * 1.6f, -31 + b + i * 2 + (f & 1), .5f, i, 0xe8fff2);
        bx(-5.6f, -26.4f + b, 11.2f, 1.4f, 7.4f, 0x6a4430); el(-2.5f, -25.6f + b, 7, 2.3f, 2, SH_(0xffd27a, 127)); el(2.5f, -25.6f + b, 7, 2.3f, 2, SH_(0xffd27a, 127));
        eyes(.4f, -20.8f + b, 2.2f, 7.4f, f, 0x1e4a3a); el(.4f, -17.8f + b, 6, f == 2 ? 2.4f : 1.9f, f == 2 ? 2 : .8f, 0xa03a4a); break;
    case THUNDER:
        cp(-5, -7, 2.4f, -5.5f, -1, 2.4f, 0, 0x241c3a); cp(5, -7, 2.4f, 5.5f, -1, 2.4f, 0, 0x241c3a);
        el(0, -16 + b, 0, 13, 11, 0x57488a); el(-9, -21 + b, 1, 7, 6.4f, 0x64549a); el(9, -21 + b, 1, 7, 6.4f, 0x64549a); el(-5, -29 + b, 1, 7, 6.4f, 0x6f5fa8); el(5, -29 + b, 1, 7, 6.4f, 0x6f5fa8); el(0, -33 + b, 0, 6, 5, 0x7a6ab4); el(0, -24 + b, 4, 8, 7, 0x6f5fa8);
        cp(-12, -17 + b, 3, -14, -9, 2.6f, 4, 0x57488a); cp(12, -17 + b, 3, 14, -9, 2.6f, 4, 0x57488a); p = bx(9.6f, -9, 9, 7, 9, 0x8a5a34); p->pat = 4; p->c2 = 0xc08a54; bx(12.4f, -10.4f, 3.6f, 1.6f, 8, 0x4a2c1c); bx(9.6f, -6.4f, 9, 1, 10, 0xd0a050);
        cp(-1, -14.5f + b, 1.7f, -4, -14.5f + b, 2.2f, 11, 0xffd23c); cp(1, -14.5f + b, 1.7f, 4, -14.5f + b, 2.2f, 11, 0xffd23c); el(0, -14.5f + b, 13, 1.2f, 1.2f, 0xe09020);
        eyes(0, -25.4f + b, 3, 11, f, f == 3 ? 0x2a2048 : (int)EM(0xffe88a)); mouth(0, -20.6f + b, 11, f, 0x241a40); bx(-5, -29 + b, 3.6f, 1, 11, 0x2e2450); bx(1.4f, -29 + b, 3.6f, 1, 11, 0x2e2450); break;
    case VANE:
        cp(-2, -12, 1.7f, -2.4f, -1, 1.7f, 0, 0x2a1a2c); cp(2, -12, 1.7f, 2.4f, -1, 1.7f, 0, 0x2a1a2c); tz(0, -23 + b, 9.5f, -10, 10.5f, 1, 0x9a2438); for (i = 0; i < 4; i++) { el(-1.8f, -20.5f + b + i * 3, 6, .7f, .7f, SH_(0xffd060, 120)); el(1.8f, -20.5f + b + i * 3, 6, .7f, .7f, SH_(0xffd060, 120)); }
        cp(-5, -21 + b, 1.8f, -6.4f, -12, 1.4f, 3, 0xaa2c42); cp(5, -21 + b, 1.8f, 6.4f, -12, 1.4f, 3, 0xaa2c42); bx(-6.4f, -23 + b, 3, 1.6f, 6, SH_(0xffd060, 120)); bx(3.4f, -23 + b, 3, 1.6f, 6, SH_(0xffd060, 120));
        el(0, -28.5f + b, 1, 4.4f, 5.4f, SKIN); for (i = 0; i < 4; i++) el(-3 + i * 2, -34 + b - (i == 1 || i == 2) * 1.6f, 1, 1.9f, 2.4f, 0xe23c3c); cp(0, -28 + b, 1.2f, 3.6f, -26.6f + b, .5f, 6, 0xf0b040); el(1, -24.4f + b, 5, 1.2f, 2, 0xd23434);
        eyes(0, -29.4f + b, 2, 5.4f, f, 0x2a1a2c); if (f == 2) el(-.6f, -25 + b, 6, 1.3f, 1.2f, 0x5a1a22); break;
    case COOK:
        cp(-3, -6, 2, -3.4f, -1, 2, 0, 0x4a2c3c); cp(3, -6, 2, 3.4f, -1, 2, 0, 0x4a2c3c); tz(0, -21 + b, 13, -4, 20, 0, 0xc8553a); tz(0, -17 + b, 10, -5, 14, 4, 0xf4ece0); cp(-7, -18 + b, 2.6f, -10, -11, 2.2f, 4, 0xc8553a); cp(7, -18 + b, 2.6f, 11, -14, 2.2f, 4, 0xc8553a);
        cp(11, -14, .8f, 13, -25, .7f, 7, 0xb0b8c4); el(13, -26, 7, 2.4f, 2, SH_(0xd0d8e4, 127)); el(0, -25.4f + b, 1, 6, 5.6f, 0x8a5236); tz(0, -34 + b, 11, -29, 9, 1, 0xf6f0e6); el(-3.6f, -34.6f + b, 1, 3.8f, 3, 0xffffff); el(3.6f, -34.6f + b, 1, 3.8f, 3, 0xffffff); el(0, -36 + b, 1, 4, 3, 0xffffff);
        eyes(0, -26 + b, 2.4f, 7, f, 0x24141c); mouth(0, -22.4f + b, 7, f, 0xc03040); break;
    case FELIX:
        tz(0, -20 + b, 9, -6, 12, 0, 0x26203a); bx(-2, -20 + b, 4, 9, 6, 0xf0ece4); el(0, -25 + b, 1, 4.6f, 5.4f, SKIN); el(-1, -29.6f + b, 1, 5, 2.6f, 0x3a2418); cp(-5, -18 + b, 1.7f, -9, -12, 1.4f, 5, 0x2e2844); cp(5, -18 + b, 1.7f, 4, -11, 1.4f, 6, 0x2e2844); eyes(0, -25.6f + b, 2, 6, f, 0x2a1a2c); mouth(0, -22.2f + b, 6, f, 0x9a3a3a); cp(-3, -5, 1.6f, -3, -.8f, 1.6f, 0, 0x1c1628); cp(3, -5, 1.6f, 3, -.8f, 1.6f, 0, 0x1c1628); break;
    case PAGE:
        tz(0, -20 + b, 8.6f, -2, 13, 0, 0x7a4a6a); tz(0, -20 + b, 9.4f, -9, 11, 1, 0x5f9a5a); cp(-4.6f, -18 + b, 1.8f, -5, -11, 1.4f, 4, 0x6aa864); cp(4.6f, -18 + b, 1.8f, 5, -11, 1.4f, 4, 0x6aa864); bx(-4, -13.4f, 8, 5.4f, 8, 0xc04a3a); el(0, -25 + b, 1, 4.6f, 5.2f, 0xf0c8a0); el(0, -28.4f + b, .4f, 5.4f, 3.4f, 0xc8c0cc); el(0, -32 + b, 1, 2.6f, 2.4f, 0xd8d0dc);
        el(-2.1f, -25 + b, 5.6f, 1.9f, 1.8f, SH_(0xbfe6ff, 127)); el(2.1f, -25 + b, 5.6f, 1.9f, 1.8f, SH_(0xbfe6ff, 127)); eyes(0, -25 + b, 2.1f, 7.6f, f, 0x2a1a2c); mouth(0, -21.8f + b, 6, f, 0x9a3a4a); break;
    case BO:
        cp(-3, -7, 2, -3.6f, -1, 2.2f, 0, 0x4a5a3a); cp(3, -7, 2, 3.6f, -1, 2.2f, 0, 0x4a5a3a); tz(0, -20 + b, 11, -5, 14, 0, 0x4f7a44); tz(0, -17 + b, 7, -6, 9, 3, 0x7a5a3a); cp(-6, -18 + b, 2.2f, -8, -10, 1.8f, 4, 0xd8b070); cp(6, -18 + b, 2.2f, 8, -10, 1.8f, 4, 0xd8b070); el(0, -24.4f + b, 1, 5, 5.2f, 0xc88a5c); el(0, -21 + b, 3.4f, 4.6f, 3.6f, 0xe8e0d0); tz(0, -31.6f + b, 7, -28, 9, 1, 0xe0b850); bx(-8.6f, -28.8f + b, 17.2f, 1.8f, 7, 0xe8c460); eyes(0, -25.6f + b, 2.1f, 7, f, 0x2a1a2c); if (f == 2) el(0, -21.6f + b, 8, 1.6f, 1.4f, 0x7a2a2a); break;
    case CAT:
        el(0, -5 + b, 0, 5.6f, 5, 0x2a2236); el(0, -11.6f + b, 1, 4.6f, 4, 0x322a40); cp(-3, -14 + b, 1.6f, -4, -17.4f + b, .4f, 1, 0x322a40); cp(3, -14 + b, 1.6f, 4, -17.4f + b, .4f, 1, 0x322a40); cp(5, -2, 1.2f, 9, -5 - b * 2, 1.1f, 0, 0x2a2236); cp(9, -5 - b * 2, 1.1f, 8.4f, -9 - b * 2, 1, 0, 0x2a2236); if (f == 3) eyes(0, -11.6f + b, 1.9f, 6, 3, 0x8a7a40); else { el(-1.9f, -12 + b, 6, 1.2f, 1.3f, EM(0xffe04a)); el(1.9f, -12 + b, 6, 1.2f, 1.3f, EM(0xffe04a)); } if (f == 2) el(0, -9.4f + b, 6, 1.2f, 1.2f, 0xc05a6a); el(-2.4f, -.8f, 3, 1.6f, 1, 0x3a324a); el(2.4f, -.8f, 3, 1.6f, 1, 0x3a324a); break;
    case YOU:
        cp(-2, -7, 1.7f, -2.2f, -1, 1.7f, 0, 0x20304a); cp(2, -7, 1.7f, 2.2f, -1, 1.7f, 0, 0x20304a); tz(0, -17 + b, 8, -6, 10.5f, 1, 0x1f7a78); el(0, -14.4f + b, 6, .8f, .8f, SH_(0xffd060, 120)); el(0, -11 + b, 6, .8f, .8f, SH_(0xffd060, 120)); cp(-4, -15 + b, 1.6f, -8, -12.5f + b, 1.4f, 4, 0x259490); cp(4, -15 + b, 1.6f, 5.4f, -9, 1.4f, 3, 0x259490); bx(1, -14.6f + b, 3, 1.6f, 6.4f, SH_(0xffe9a8, 120));
        el(0, -22 + b, 1, 4.8f, 5, 0xeec29c); el(0, -25 + b, .6f, 5.2f, 3, 0x5a3420); tz(0, -30 + b, 7.4f, -26.4f + b, 8, 1.4f, 0x1f7a78); bx(-4.2f, -27.2f + b, 8.4f, 1.3f, 5.4f, SH_(0xffd060, 120)); eyes(0, -21.8f + b, 2, 6, f, 0x2a1a2c); if (f == 2) mouth(0, -18.8f + b, 6, f, 0x9a3a3a); else { cp(-1.7f, -19 + b, .3f, 0, -18.5f + b, .42f, 6, 0x8a4438); cp(0, -18.5f + b, .42f, 1.7f, -19 + b, .3f, 6, 0x8a4438); } break;
    }
}
static Sp WS[NCH][4], BIG[NCH][4]; static uint8_t big_ok[NCH];
static void cast_bake(void) { int c, f; for (c = 0; c < NCH; c++) for (f = 0; f < 4; f++) { int w = c == THUNDER ? 44 : 38; cast_build(c, f); WS[c][f] = bake(w, 46, w / 2, 43, 1, 1); } }
#define BSC 2.9f
static void big_bake(int c) { int f; if (big_ok[c]) return; for (f = 0; f < 4; f++) { cast_build(c, f); BIG[c][f] = bake(118, 124, 59, 122, BSC, 1); } big_ok[c] = 1; }
/* very near: only for the trailer and the last picture */
static Sp HUGE_[NCH][3]; static uint8_t huge_ok[NCH];
static void huge_bake(int c) { static const float HY[NCH] = { 27, 17, 29, 21, 21, 24, 28, 27, 26, 26, 26, 12, 21 }; int f; if (huge_ok[c]) return; for (f = 0; f < 3; f++) { float s = c == SUN || c == THUNDER ? 4.6f : 5.4f; cast_build(c, f); HUGE_[c][f] = bake(200, 236, 100, 100 + (int)(HY[c] * s), s, 1); } huge_ok[c] = 1; }
