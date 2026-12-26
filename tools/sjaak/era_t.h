/* era_t.h - the names and colours of the seasons (see era.h) */
#define NERA 5
#define EGOAL 160
static int era, ep, cyc, upg; static float ugt;
static const char *EN[NERA] = { "SJAAK DOS", "SJAAK 95", "SJAAK XP", "SJAAK VISTA", "SJAAK 12" };
static const float EH[NERA] = { .435f, .12f, .58f, .49f, .80f };                     /* the colour of his scope */
static const int ES[NERA] = { 5, 1, 2, 3, 4 };                                        /* the style of his windows: see win() */
static const uint16_t ESAV[NERA] = { 0x2007, 0x0a1c, 0x103b, 0x7fc0, 0x7fff };       /* which screensavers (bit k - 1) */
