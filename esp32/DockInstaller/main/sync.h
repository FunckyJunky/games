/* sync.h - what the error.sync dock does with a FunKey's card once it is open: the same as error.sync on a PC
 * for three things, from error.blue:
 *   news      News/edition.txt (today's error.blue paper and the weather, error.sync's edition format)
 *   apps      every app on error.blue/funkey: new ones installed, newer versions replace the old file
 *   firmware  a newer error.dos .fwu put at the top of the card (Recovery installs it at EJECT USB)
 * It writes FunKey/.errorsync/progress.txt like error.sync (error.dos shows it) and keeps its own notes in
 * FunKey/.errorsync/dock.txt. Plain C and POSIX files, so it builds for the ESP32 and for a PC test. */
#pragma once

typedef struct {
    const char *root;                 /* the card's folder: "/fk" on the dock */
    const char *base;                 /* "https://error.blue" */
    int apps, firmware, news;         /* what to sync (1 = yes) */
    long long (*free_space)(void *arg);           /* bytes free on the card, -1 if not known */
    void (*status)(const char *line, void *arg);  /* what it is doing now, for the log and the web page */
    int (*cancel)(void *arg);                      /* non-zero: stop as soon as possible (FunKey unplugged) */
    void *arg;
} sync_cfg_t;

typedef struct {
    int ok;                           /* 1: every step went well */
    int reached;                      /* error.blue answered */
    int apps_new, apps_updated, apps_current, apps_left, apps_failed;
    int fw_put, news_written;
    long long bytes;                  /* written to the card */
    char line[3][128];                /* one line per step (news, apps, firmware) */
    char error[128];                  /* the first thing that went wrong */
} sync_result_t;

/* returns res->ok */
int sync_run(const sync_cfg_t *cfg, sync_result_t *res);

/* compares version strings like "3.8" and "3.10": <0, 0, >0 */
int sync_vercmp(const char *a, const char *b);
