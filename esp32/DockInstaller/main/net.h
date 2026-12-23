/* net.h - HTTPS downloads for the dock (net.c on the ESP32, test/net_host.c on a PC). */
#pragma once
#include <stdio.h>
#include "dsha.h"

typedef void (*net_tick_fn)(long long done, void *arg);

/* GET a small file into memory. Returns its length and a malloc'd, NUL-terminated copy in *out,
 * or -1 with a reason in err (an HTTP status other than 200, too big, no answer). */
long net_get_mem(const char *url, char **out, long max, char *err, size_t errlen);

/* GET url and write it to f at its current position, feeding every byte to sha_a and sha_b (either may be NULL).
 * expect: the size it should have (-1: any). tick is called now and then with the bytes so far.
 * cancel (may be NULL) is asked between blocks; a non-zero answer stops the download.
 * Returns the bytes written, or -1 with a reason in err. */
long long net_get_file(const char *url, FILE *f, dsha_t *sha_a, dsha_t *sha_b, long long expect,
                       net_tick_fn tick, int (*cancel)(void *), void *arg, char *err, size_t errlen);
