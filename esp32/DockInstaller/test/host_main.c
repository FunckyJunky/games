/* host_main.c - runs the dock's sync on a PC with a folder as the FunKey's card:  ./docktest CARD [apps] [fw] [news]
 * FREE_MB=<n>: pretend the card has that much room. STOP_AT=<bytes>: pretend the FunKey is unplugged after that many
 * bytes have been written to the card. */
#include "sync.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/statvfs.h>

static const char *card;
static long long free_space(void *arg)
{
    (void)arg;
    if (getenv("FREE_MB")) return atoll(getenv("FREE_MB")) * 1048576LL;
    struct statvfs v;
    return statvfs(card, &v) == 0 ? (long long)v.f_bavail * v.f_frsize : -1;
}
static void status(const char *line, void *arg) { (void)arg; if (!getenv("QUIET")) printf("  | %s\n", line); }
static int cancel(void *arg)
{
    (void)arg;
    static int n;
    const char *s = getenv("STOP_AT");
    return s && ++n > atoi(s);          /* counts the dock's checks, about one per 8 KB block */
}

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "usage: docktest CARD [apps] [fw] [news]\n"); return 2; }
    card = argv[1];
    sync_cfg_t cfg = { .root = card, .base = "https://error.blue", .free_space = free_space, .status = status, .cancel = cancel };
    if (argc == 2) cfg.apps = cfg.firmware = cfg.news = 1;
    for (int i = 2; i < argc; i++) {
        if (!strcmp(argv[i], "apps")) cfg.apps = 1;
        if (!strcmp(argv[i], "fw")) cfg.firmware = 1;
        if (!strcmp(argv[i], "news")) cfg.news = 1;
    }
    sync_result_t r;
    sync_run(&cfg, &r);
    printf("ok=%d reached=%d new=%d updated=%d current=%d left=%d failed=%d fw=%d news=%d bytes=%lld\n", r.ok, r.reached,
           r.apps_new, r.apps_updated, r.apps_current, r.apps_left, r.apps_failed, r.fw_put, r.news_written, r.bytes);
    for (int i = 0; i < 3; i++) if (r.line[i][0]) printf("  %s\n", r.line[i]);
    if (r.error[0]) printf("  error: %s\n", r.error);
    return r.ok ? 0 : 1;
}
