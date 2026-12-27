/* era_t.h - the names and colours of the seasons (see era.h) */
#include <time.h>
#define NERA 6
static int era, ep, cyc, upg, fin, qst, dseen, cstep, toff, fly; static float ugt, eact; static int ugd = 1; static long lastt;
static const char *EN[NERA] = { "SJAAK DOS", "SJAAK 3.1", "SJAAK 95", "SJAAK XP", "SJAAK VISTA", "SJAAK MAC" };
static const int EG[NERA] = { 125, 125, 125, 125, 125, 125 };                         /* a season is about seven minutes: a point for every five seconds he is played with, and ten for a chore */
#define EGOAL (EG[era])
static const float EH[NERA] = { .435f, .76f, .12f, .58f, .49f, .92f };               /* the colour of his scope */
static const int ES[NERA] = { 5, 6, 1, 2, 3, 4 };                                     /* the style of his windows: see win() */
static const int EPOOL[NERA] = { P_ERA0, P_ERA5, P_ERA1, P_ERA2, P_ERA3, P_ERA4 };
static const uint16_t ESAV[NERA] = { 0x2007, 0x220f, 0x0a1c, 0x103b, 0x7fc0, 0x7fff };       /* which screensavers (bit k - 1) */
static struct tm *nowt(void) { time_t t = time(NULL) + toff * 3600L; return localtime(&t); }
