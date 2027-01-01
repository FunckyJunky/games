/* cable.h - what the data wires of a (homemade) cable tell, and putting swapped ones right. A FunKey pulls its D+ up as soon as it has power; if it
 * is D- that goes up, green and white are the wrong way round. The ESP32-S3 can swap its own D+ and D- (USB_WRAP), so then nobody has to open the
 * cable. Only the thinking is here (also built on a PC, test/cabletest.c); main.c's cable_task measures and swaps. */
#pragma once
typedef enum { CABLE_NONE,      /* no signal on either wire: nothing plugged in, no data wires, or the FunKey is off */
               CABLE_TRY,       /* a signal, but the FunKey doesn't answer (yet) */
               CABLE_BAD,       /* a signal and never an answer, either way round: one of the two wires doesn't connect */
               CABLE_OK } cable_t;
typedef struct { cable_t v; int swapped, n, hi, tries; } cable_s;
#define CABLE_WIN 60            /* samples a round: 3 s at 50 ms; a FunKey that can answer has done so within one second */
/* one sample every 50 ms. line: bit 0 D+ up, bit 1 D- up. answered: a device is there. Returns 1 when D+ and D- must be swapped now */
static inline int cable_step(cable_s *c, int line, int answered)
{
    if (answered) { c->v = CABLE_OK; c->n = c->hi = c->tries = 0; return 0; }
    if (c->v == CABLE_OK) c->v = CABLE_NONE;                       /* it went away */
    c->hi += line != 0;
    if (++c->n < CABLE_WIN) return 0;
    int signal = c->hi > CABLE_WIN / 6;
    c->n = c->hi = 0;
    if (!signal) { c->v = CABLE_NONE; c->tries = 0; return 0; }
    c->tries++;
    c->v = c->tries >= 5 ? CABLE_BAD : CABLE_TRY;
    c->swapped = !c->swapped;
    return 1;
}
