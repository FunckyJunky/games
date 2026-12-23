/* net_host.c - the dock's downloads for the PC test: https://error.blue/<path> is read from $WEBROOT/<path>.
 * FAIL_ONCE=<text>: the first download whose address contains it comes with a wrong byte (a damaged download).
 * CUT_AT=<bytes>: downloads stop after that many bytes in total (the network went away). */
#include "net.h"
#include <stdlib.h>
#include <string.h>

static long long total_sent;
static int failed_once;

static FILE *open_url(const char *url, char *err, size_t errlen)
{
    const char *pre = "https://error.blue/";
    if (strncmp(url, pre, strlen(pre))) { snprintf(err, errlen, "not error.blue"); return NULL; }
    char p[600];
    const char *root = getenv("WEBROOT") ? getenv("WEBROOT") : "web";
    snprintf(p, sizeof p, "%s/%s", root, url + strlen(pre));
    FILE *f = fopen(p, "rb");
    if (!f) snprintf(err, errlen, "HTTP 404");
    return f;
}

long net_get_mem(const char *url, char **out, long max, char *err, size_t errlen)
{
    *out = NULL;
    FILE *f = open_url(url, err, errlen);
    if (!f) return -1;
    char *b = malloc((size_t)max + 1);
    long n = (long)fread(b, 1, (size_t)max + 1, f);
    fclose(f);
    if (n > max) { free(b); snprintf(err, errlen, "too big"); return -1; }
    b[n] = 0;
    *out = b;
    return n;
}

long long net_get_file(const char *url, FILE *out, dsha_t *a, dsha_t *b, long long expect,
                       net_tick_fn tick, int (*cancel)(void *), void *arg, char *err, size_t errlen)
{
    FILE *f = open_url(url, err, errlen);
    if (!f) return -1;
    static unsigned char buf[8192];
    long long done = 0, cut = getenv("CUT_AT") ? atoll(getenv("CUT_AT")) : -1;
    const char *fo = getenv("FAIL_ONCE");
    int damage = fo && strstr(url, fo) && !failed_once;
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) {
        if (cut >= 0 && total_sent + (long long)n > cut) { fclose(f); snprintf(err, errlen, "the connection broke"); return -1; }
        if (damage && done == 0) { buf[0] ^= 0xff; failed_once = 1; }
        if (fwrite(buf, 1, n, out) != n) { fclose(f); snprintf(err, errlen, "write failed"); return -1; }
        if (a) dsha_update(a, buf, n);
        if (b) dsha_update(b, buf, n);
        done += (long long)n;
        total_sent += (long long)n;
        if (tick) tick(done, arg);
        if (cancel && cancel(arg)) { fclose(f); snprintf(err, errlen, "stopped"); return -1; }
    }
    fclose(f);
    if (expect >= 0 && done != expect) { snprintf(err, errlen, "size %lld, not %lld", done, expect); return -1; }
    return done;
}
