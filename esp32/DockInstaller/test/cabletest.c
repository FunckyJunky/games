/* cc -I../main cabletest.c && ./a.out : the cable's states with made-up wires */
#include <stdio.h>
#include "cable.h"
static int run(const char *name, int dp, int dm, int crossed, int sec, cable_t want, int wantswap)
{
    cable_s c = { 0 }; int t = 0, up = 0, at = -1;      /* dp, dm: the wires that connect; up: samples since it could be seen right */
    for (; t < sec * 20; t++) {
        int right = crossed == c.swapped, line = right ? (dp ? 1 : 0) : (dp ? 2 : 0);
        up = right && dp && dm ? up + 1 : 0;
        if (cable_step(&c, up > 16 ? 1 : line, up > 16)) up = 0;
        if (c.v == CABLE_OK && at < 0) at = t;
    }
    int ok = c.v == want && (want != CABLE_OK || c.swapped == wantswap);
    printf("%s %s: state %d swapped %d, answer after %.1f s\n", ok ? "ok " : "BAD", name, c.v, c.swapped, at / 20.);
    return !ok;
}
int main(void) { return run("good cable", 1, 1, 0, 10, CABLE_OK, 0) + run("green and white swapped", 1, 1, 1, 10, CABLE_OK, 1) + run("nothing", 0, 0, 0, 20, CABLE_NONE, 0) + run("white loose", 1, 0, 0, 20, CABLE_BAD, 0); }
