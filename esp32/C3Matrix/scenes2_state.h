// scenes2_state.h: what the five newer scenes (scenes2.h) keep between frames, inside MusicView's union.
#pragma once
#include <stdint.h>

#define FLOW_N 64
struct S2Rip  { int16_t a[18][18], b[18][18]; uint8_t mask[16][16], cur; float acc, rain, splash; };   // RIPPLE
struct S2Rain { float hy[16], sp[16]; uint8_t len[16], lit[16][16], mask[16][16]; int16_t g; uint8_t init; };   // RAIN
struct S2Flow { float px[FLOW_N], py[FLOW_N]; uint8_t trail[16][16][3]; int8_t tx[FLOW_N], ty[FLOW_N];          // FLOW
                uint8_t nT, init; float gather; };
struct S2Knot { float ax, ay, morph; uint8_t pA, qA, pB, qB, init; };                                // KNOT
struct S2Lava { float ph[8], r[8]; uint8_t mask[16][16]; float imprint; uint8_t init; };               // LAVA
