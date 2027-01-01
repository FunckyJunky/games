/* sync.c - the error.sync dock's sync: news, apps and firmware from error.blue onto a FunKey's card.
 * See sync.h. Follows error.sync's rules (errorsync-readme, "Apps from error.blue" and "Firmware from error.blue"):
 *   - every download is checked against the catalog's SHA-256 before it takes the place of anything;
 *   - copies go through .part files, so nothing half-copied ever looks finished;
 *   - nothing on the card is ever deleted except an old version of an app it replaces;
 *   - an app taken off the card by hand is not put back (FunKey/.errorsync/dock.txt remembers it);
 *   - firmware only for a FunKey that already runs error.dos (FunKey/.errordos/release.txt), only a newer one,
 *     never next to another update that is waiting, and a version taken off the card is not put back. */
#include "sync.h"
#include "net.h"
#include "dsha.h"
#include "cJSON.h"
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#define BUF_ALLOC(n) heap_caps_malloc((n), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)
#else
#define BUF_ALLOC(n) malloc(n)
#endif

#define CHUNK    16384
#define MAX_OPK  256
#define MAX_REC  96
#define MAX_GONE 64
#define REL      128

typedef struct { char rel[REL]; long long size; long mtime; } opk_t;
typedef struct { char id[48], ver[24], sha[65], rel[REL]; long long size; long mtime; } rec_t;

typedef struct {
    const sync_cfg_t *cfg;
    sync_result_t *res;
    unsigned char *buf;
    /* progress.txt */
    int seq, step, steps, pct;
    char title[24], detail[100];
    time_t last_prog;
    /* dock.txt */
    rec_t rec[MAX_REC];
    int nrec;
    char gone[MAX_GONE][48];
    int ngone;
    char fwput[24];
    long long again, front;            /* the newest "put it back" and start screen already done (linked FunKeys) */
    char link[20];                     /* this FunKey's own page (FunKey/.errorlink/link.txt), "" = none */
    /* the OPKs on the card */
    opk_t opk[MAX_OPK];
    int nopk;
    char seen[MAX_REC][48];            /* apps that are on the card after this run */
    int nseen;
} S;

/* ------------------------------------------------------------------ small helpers */

static void say(S *s, const char *fmt, ...)
{
    char line[200];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    if (s->cfg->status) s->cfg->status(line, s->cfg->arg);
}

static int cancelled(S *s) { return s->cfg->cancel && s->cfg->cancel(s->cfg->arg); }

static void fail(S *s, const char *fmt, ...)
{
    char line[128];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    if (!s->res->error[0]) snprintf(s->res->error, sizeof s->res->error, "%s", line);
    say(s, "! %s", line);
}

static void full(S *s, char *out, size_t n, const char *rel) { snprintf(out, n, "%s/%s", s->cfg->root, rel); }

int sync_vercmp(const char *a, const char *b)
{
    while (*a || *b) {
        if (isdigit((unsigned char)*a) && isdigit((unsigned char)*b)) {
            long x = strtol(a, (char **)&a, 10), y = strtol(b, (char **)&b, 10);
            if (x != y) return x < y ? -1 : 1;
        } else {
            int x = tolower((unsigned char)*a), y = tolower((unsigned char)*b);
            if (x != y) return (*a == 0) ? -1 : (*b == 0) ? 1 : (x < y ? -1 : 1);
            if (*a) a++;
            if (*b) b++;
        }
    }
    return 0;
}

/* names that are safe to use as a file or folder on the card and in a URL */
static int safe_name(const char *n, int maxlen)
{
    int l = (int)strlen(n);
    if (l == 0 || l > maxlen || n[0] == '.' || strstr(n, "..")) return 0;
    for (const char *p = n; *p; p++)
        if (!(isalnum((unsigned char)*p) || *p == '_' || *p == '-' || *p == '.' || *p == ' ')) return 0;
    return 1;
}

static int safe_urlpath(const char *p)
{
    if (!p[0] || p[0] == '/' || strstr(p, "..") || strlen(p) > 200) return 0;
    for (; *p; p++)
        if (!(isalnum((unsigned char)*p) || strchr("_-./", *p))) return 0;
    return 1;
}

static int is_hex64(const char *h)
{
    if (!h || strlen(h) != 64) return 0;
    for (; *h; h++) if (!isxdigit((unsigned char)*h)) return 0;
    return 1;
}

static long long file_size(const char *path, long *mtime)
{
    struct stat st;
    if (stat(path, &st) != 0 || !S_ISREG(st.st_mode)) return -1;
    if (mtime) *mtime = (long)st.st_mtime;
    return (long long)st.st_size;
}

static void mkdirs(S *s, const char *rel)       /* rel: "FunKey/.errorsync" */
{
    char p[300], part[300];
    snprintf(part, sizeof part, "%s", rel);
    for (char *c = part; ; c++) {
        if (*c == '/' || *c == 0) {
            char keep = *c;
            *c = 0;
            full(s, p, sizeof p, part);
            mkdir(p, 0755);
            if (!keep) break;
            *c = keep;
        }
    }
}

/* SHA-256 of a file on the card (hex), with progress; returns 0 if read whole */
static int hash_file(S *s, const char *path, char hex[65], long long size, int pct0, int pct1)
{
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    dsha_t c;
    uint8_t d[32];
    long long done = 0;
    size_t n;
    dsha_init(&c);
    while ((n = fread(s->buf, 1, CHUNK, f)) > 0) {
        dsha_update(&c, s->buf, n);
        done += (long long)n;
        if (size > 0 && pct1 > pct0) s->pct = pct0 + (int)((pct1 - pct0) * (done * 1.0 / size));
        if (cancelled(s)) break;
    }
    int err = ferror(f) || cancelled(s);
    fclose(f);
    dsha_final(&c, d);
    dsha_hex(d, hex);
    return err ? -1 : 0;
}

static int write_small(S *s, const char *rel, const char *data, size_t len)
{
    char p[300], tmp[310];
    full(s, p, sizeof p, rel);
    snprintf(tmp, sizeof tmp, "%s.part", p);
    FILE *f = fopen(tmp, "wb");
    if (!f) return -1;
    size_t w = fwrite(data, 1, len, f);
    int bad = w != len || fflush(f) != 0 || fsync(fileno(f)) != 0;
    fclose(f);
    if (bad) { unlink(tmp); return -1; }
    unlink(p);
    if (rename(tmp, p) != 0) { unlink(tmp); return -1; }
    s->res->bytes += (long long)len;
    return 0;
}

/* ------------------------------------------------------------------ progress.txt (error.dos's USB.EXE shows it) */

static void prog(S *s, const char *state, int force)
{
    time_t now = time(NULL);
    if (!force && now == s->last_prog) return;
    s->last_prog = now;
    char p[300], txt[1024];
    int n = snprintf(txt, sizeof txt, "errorsync-progress 1\nseq=%d\nstate=%s\npct=%d\nstep=%d\nsteps=%d\ntitle=%s\ndetail=%s\nby=dock\n",
                     s->seq, state, s->pct < 0 ? 0 : s->pct > 100 ? 100 : s->pct, s->step, s->steps, s->title, s->detail);
    for (int i = 0; i < 3; i++)
        if (s->res->line[i][0] && n < (int)sizeof txt - 140) n += snprintf(txt + n, sizeof txt - n, "line=%s\n", s->res->line[i]);
    memset(txt + n, '\n', sizeof txt - n);      /* always 1024 bytes, written in place */
    full(s, p, sizeof p, "FunKey/.errorsync/progress.txt");
    FILE *f = fopen(p, "r+b");
    if (!f) f = fopen(p, "wb");
    if (!f) return;
    fwrite(txt, 1, sizeof txt, f);
    fflush(f);
    fsync(fileno(f));
    fclose(f);
}

static void prog_start(S *s)
{
    char p[300], line[64];
    full(s, p, sizeof p, "FunKey/.errorsync/progress.txt");
    FILE *f = fopen(p, "rb");
    s->seq = 1;
    if (f) {
        while (fgets(line, sizeof line, f))
            if (!strncmp(line, "seq=", 4)) { s->seq = atoi(line + 4) + 1; break; }
        fclose(f);
    }
    if (s->seq < 1 || s->seq > 1000000000) s->seq = 1;
}

/* ------------------------------------------------------------------ dock.txt: what the dock put on this card */

static void notes_load(S *s)
{
    char p[300], line[400];
    full(s, p, sizeof p, "FunKey/.errorsync/dock.txt");
    FILE *f = fopen(p, "rb");
    if (!f) return;
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (!strncmp(line, "app=", 4) && s->nrec < MAX_REC) {
            rec_t *r = &s->rec[s->nrec];
            char *f0 = line + 4, *t[6];
            int k = 0;
            for (char *q = strtok(f0, "|"); q && k < 6; q = strtok(NULL, "|")) t[k++] = q;
            if (k < 5) continue;
            snprintf(r->id, sizeof r->id, "%s", t[0]);
            snprintf(r->ver, sizeof r->ver, "%s", t[1]);
            snprintf(r->sha, sizeof r->sha, "%s", t[2]);
            snprintf(r->rel, sizeof r->rel, "%s", t[3]);
            r->size = atoll(t[4]);
            r->mtime = k > 5 ? atol(t[5]) : 0;
            s->nrec++;
        } else if (!strncmp(line, "gone=", 5) && s->ngone < MAX_GONE) {
            snprintf(s->gone[s->ngone++], 48, "%s", line + 5);
        } else if (!strncmp(line, "fw=", 3)) {
            snprintf(s->fwput, sizeof s->fwput, "%s", line + 3);
        } else if (!strncmp(line, "again=", 6)) {
            s->again = atoll(line + 6);
        } else if (!strncmp(line, "front=", 6)) {
            s->front = atoll(line + 6);
        }
    }
    fclose(f);
}

static void notes_save(S *s)
{
    size_t cap = 320 + (size_t)s->nrec * 320 + (size_t)s->ngone * 56, n = 0;
    char *t = malloc(cap);
    if (!t) return;
    n += snprintf(t + n, cap - n, "# error.sync dock: what it put on this FunKey (do not edit)\n");
    for (int i = 0; i < s->nrec; i++)
        n += snprintf(t + n, cap - n, "app=%s|%s|%s|%s|%lld|%ld\n", s->rec[i].id, s->rec[i].ver, s->rec[i].sha,
                      s->rec[i].rel, s->rec[i].size, s->rec[i].mtime);
    for (int i = 0; i < s->ngone; i++) n += snprintf(t + n, cap - n, "gone=%s\n", s->gone[i]);
    if (s->fwput[0]) n += snprintf(t + n, cap - n, "fw=%s\n", s->fwput);
    if (s->again) n += snprintf(t + n, cap - n, "again=%lld\n", s->again);
    if (s->front) n += snprintf(t + n, cap - n, "front=%lld\n", s->front);
    write_small(s, "FunKey/.errorsync/dock.txt", t, n);
    s->res->bytes -= (long long)n;                /* bookkeeping, not a sync */
    free(t);
}

static rec_t *rec_find(S *s, const char *id, const char *rel)
{
    for (int i = 0; i < s->nrec; i++)
        if (!strcmp(s->rec[i].id, id) && (!rel || !strcasecmp(s->rec[i].rel, rel))) return &s->rec[i];
    return NULL;
}

static void rec_set(S *s, const char *id, const char *ver, const char *sha, const char *rel, long long size, long mtime)
{
    rec_t *r = rec_find(s, id, rel);
    if (!r) {
        if (s->nrec >= MAX_REC) return;
        r = &s->rec[s->nrec++];
    }
    snprintf(r->id, sizeof r->id, "%s", id);
    snprintf(r->ver, sizeof r->ver, "%s", ver);
    snprintf(r->sha, sizeof r->sha, "%s", sha);
    snprintf(r->rel, sizeof r->rel, "%s", rel);
    r->size = size;
    r->mtime = mtime;
}

static void mark_seen(S *s, const char *id)
{
    for (int i = 0; i < s->nseen; i++) if (!strcmp(s->seen[i], id)) return;
    if (s->nseen < MAX_REC) snprintf(s->seen[s->nseen++], 48, "%s", id);
}

static int was_seen(S *s, const char *id)
{
    for (int i = 0; i < s->nseen; i++) if (!strcmp(s->seen[i], id)) return 1;
    return 0;
}

static int is_gone(S *s, const char *id)
{
    for (int i = 0; i < s->ngone; i++) if (!strcmp(s->gone[i], id)) return 1;
    return 0;
}

/* ------------------------------------------------------------------ a FunKey with its own page (error.dos HOME, tools/myfunkey) */

static void link_load(S *s)
{
    char p[300], line[80];
    full(s, p, sizeof p, "FunKey/.errorlink/link.txt");
    FILE *f = fopen(p, "rb");
    if (!f) return;
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (strncmp(line, "id=", 3) || strlen(line) != 19) continue;
        int ok = 1;
        for (char *c = line + 3; *c; c++) if (!isdigit((unsigned char)*c) && !islower((unsigned char)*c)) ok = 0;
        if (ok) snprintf(s->link, sizeof s->link, "%s", line + 3);
    }
    fclose(f);
}

/* turned on again on the page: it is put back, even though it was taken off the card before */
static void ungone(S *s, const char *id)
{
    for (int i = 0; i < s->ngone; i++) if (!strcmp(s->gone[i], id)) { memmove(s->gone[i], s->gone[--s->ngone], 48); i--; }
    for (int r = 0; r < s->nrec; r++) {
        char p[300];
        full(s, p, sizeof p, s->rec[r].rel);
        if (!strcmp(s->rec[r].id, id) && file_size(p, NULL) < 0) { s->rec[r] = s->rec[--s->nrec]; r--; }
    }
}

/* the start screen chosen on the page: once for each choice, so Switch OS on the FunKey still works after it */
static void do_front(S *s, cJSON *my)
{
    const char *fr = cJSON_GetStringValue(cJSON_GetObjectItem(my, "front"));
    cJSON *at = cJSON_GetObjectItem(my, "frontAt");
    if (!fr || !cJSON_IsNumber(at) || (long long)at->valuedouble <= s->front) return;
    if (strcmp(fr, "errordos") && strcmp(fr, "pocketdos") && strcmp(fr, "pocketdos2") && strcmp(fr, "skullray")) return;
    char t[32];
    int n = snprintf(t, sizeof t, "%s\n", fr);
    if (write_small(s, "FunKey/.frontend", t, (size_t)n) != 0) { fail(s, "start screen: could not write it"); return; }
    s->front = (long long)at->valuedouble;
    notes_save(s);
    say(s, "Start screen: %s", fr);
}

/* ------------------------------------------------------------------ the OPKs on the card (top folder and first-level folders, where the FunKey looks) */

static void scan_dir(S *s, const char *rel)
{
    char p[300];
    if (rel[0]) full(s, p, sizeof p, rel); else snprintf(p, sizeof p, "%s", s->cfg->root);
    DIR *d = opendir(p);
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d)) && s->nopk < MAX_OPK) {
        size_t l = strlen(e->d_name);
        if (e->d_name[0] == '.' || l < 5 || strcasecmp(e->d_name + l - 4, ".opk")) continue;
        if (strlen(rel) + l + 2 > REL) continue;               /* a name too long to keep: left alone */
        opk_t *o = &s->opk[s->nopk];
        if (rel[0]) snprintf(o->rel, sizeof o->rel, "%s/%s", rel, e->d_name); else snprintf(o->rel, sizeof o->rel, "%s", e->d_name);
        full(s, p, sizeof p, o->rel);
        o->size = file_size(p, &o->mtime);
        if (o->size >= 0) s->nopk++;
    }
    closedir(d);
}

static void scan_card(S *s)
{
    s->nopk = 0;
    scan_dir(s, "");
    DIR *d = opendir(s->cfg->root);
    if (!d) return;
    struct dirent *e;
    char names[48][64];
    int nn = 0;
    while ((e = readdir(d)) && nn < 48) {
        if (e->d_name[0] == '.' || strlen(e->d_name) >= 64) continue;
        char p[300];
        struct stat st;
        full(s, p, sizeof p, e->d_name);
        if (stat(p, &st) == 0 && S_ISDIR(st.st_mode)) snprintf(names[nn++], 64, "%s", e->d_name);
    }
    closedir(d);
    for (int i = 0; i < nn; i++) scan_dir(s, names[i]);
}

/* ------------------------------------------------------------------ downloads onto the card */

typedef struct { S *s; long long base, total; int pct0, pct1; } tick_t;

static void on_tick(long long done, void *arg)
{
    tick_t *t = arg;
    S *s = t->s;
    long long at = t->base + done;
    if (t->total > 0) s->pct = t->pct0 + (int)((t->pct1 - t->pct0) * (at * 1.0 / t->total));
    if (s->last_prog != time(NULL)) {
        say(s, "%s: %s %.1f of %.1f MB", s->title, s->detail, at / 1048576.0, t->total / 1048576.0);
        prog(s, "syncing", 0);
    }
}

static int cancel_cb(void *arg) { tick_t *t = arg; return cancelled(t->s); }

static int room_for(S *s, long long need)
{
    long long fr = s->cfg->free_space ? s->cfg->free_space(s->cfg->arg) : -1;
    if (fr >= 0 && fr < need + 1048576) {
        fail(s, "the card is full: %s needs %.1f MB, %.1f MB free", s->detail, need / 1048576.0, fr / 1048576.0);
        return 0;
    }
    return 1;
}

/* download url to rel (through rel.part), check size and SHA-256, then put it in place of whatever is there */
static int fetch_to(S *s, const char *url, const char *rel, long long size, const char *sha, int pct0, int pct1)
{
    char p[300], tmp[310], err[100] = "";
    if (!room_for(s, size)) return -1;
    full(s, p, sizeof p, rel);
    snprintf(tmp, sizeof tmp, "%s.part", p);
    for (int attempt = 1; attempt <= 3 && !cancelled(s); attempt++) {
        FILE *f = fopen(tmp, "wb");
        if (!f) { fail(s, "cannot write %s on the card", rel); return -1; }
        dsha_t c;
        uint8_t d[32];
        char hex[65];
        tick_t t = { s, 0, size, pct0, pct1 };
        dsha_init(&c);
        long long got = net_get_file(url, f, &c, NULL, size, on_tick, cancel_cb, &t, err, sizeof err);
        int bad = got < 0 || fflush(f) != 0 || fsync(fileno(f)) != 0;
        fclose(f);
        dsha_final(&c, d);
        dsha_hex(d, hex);
        if (!bad && got == size && !strcasecmp(hex, sha)) {
            unlink(p);
            if (rename(tmp, p) != 0) { unlink(tmp); fail(s, "cannot put %s in place", rel); return -1; }
            s->res->bytes += got;
            return 0;
        }
        unlink(tmp);
        if (got >= 0 && !bad) snprintf(err, sizeof err, "%s came wrong (%lld bytes, SHA-256 %.12s)", rel, got, hex);
        say(s, "%s: try %d: %s", s->title, attempt, err[0] ? err : "write failed");
    }
    fail(s, "%s: %s", rel, err[0] ? err : "could not download it");
    return -1;
}

/* ------------------------------------------------------------------ news */

static long long edition_field(const char *txt, const char *key)
{
    size_t kl = strlen(key);
    for (const char *p = txt; p && *p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : NULL) {
        if (!strncmp(p, "story", 5) && (p[5] == '\n' || p[5] == '\r')) break;   /* header only */
        if (!strncmp(p, key, kl) && p[kl] == '=') return atoll(p + kl + 1);
    }
    return -1;
}

static int edition_by_us(const char *txt)
{
    for (const char *p = txt; p && *p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : NULL) {
        if (!strncmp(p, "story", 5)) break;
        if (!strncmp(p, "by=error.blue", 13)) return 1;
    }
    return 0;
}

static void do_news(S *s)
{
    char url[200], err[100] = "", *ed = NULL, p[300];
    snprintf(s->title, sizeof s->title, "News");
    snprintf(s->detail, sizeof s->detail, "News/edition.txt");
    prog(s, "syncing", 1);
    snprintf(url, sizeof url, "%s/api/news/funkey", s->cfg->base);
    long n = net_get_mem(url, &ed, 512 * 1024, err, sizeof err);
    if (n <= 0 || !strstr(ed, "\nunix=") || !strstr(ed, "\nstory")) {
        snprintf(s->res->line[0], sizeof s->res->line[0], "News: error.blue's paper did not come (%s)", n <= 0 ? err : "not a paper");
        fail(s, "news: %s", n <= 0 ? err : "not a paper");
        free(ed);
        return;
    }
    long long paper = edition_field(ed, "unix"), fetched = edition_field(ed, "fetched");
    /* what is on the card now */
    char head[2048] = "";
    full(s, p, sizeof p, "News/edition.txt");
    FILE *f = fopen(p, "rb");
    if (f) { size_t r = fread(head, 1, sizeof head - 1, f); head[r] = 0; fclose(f); }
    int write = 1;
    if (head[0]) {
        long long cu = edition_field(head, "unix"), cf = edition_field(head, "fetched");
        if (edition_by_us(head)) write = cu < paper || (cu == paper && fetched - cf >= 3600);   /* same paper: new weather after an hour */
        else write = cu < paper;                                     /* error.sync's own edition stays while it is newer */
    }
    if (!write) {
        snprintf(s->res->line[0], sizeof s->res->line[0], "News: the FunKey already has the newest");
    } else {
        mkdirs(s, "News");
        if (write_small(s, "News/edition.txt", ed, (size_t)n) == 0) {
            s->res->news_written = 1;
            char date[16] = "";
            const char *pp = strstr(ed, "\npaper=");
            if (pp) sscanf(pp + 7, "%15[^\n]", date);
            snprintf(s->res->line[0], sizeof s->res->line[0], "News: today's paper%s%s and the weather", date[0] ? " of " : "", date);
        } else {
            snprintf(s->res->line[0], sizeof s->res->line[0], "News: could not write it on the card");
            fail(s, "news: could not write News/edition.txt");
        }
    }
    say(s, "%s", s->res->line[0]);
    free(ed);
}

/* ------------------------------------------------------------------ apps */

static void do_apps(S *s, cJSON *cat)
{
    cJSON *progs = cJSON_GetObjectItem(cat, "programs");
    int n = cJSON_GetArraySize(progs), i = 0;
    snprintf(s->title, sizeof s->title, "Apps");
    s->detail[0] = 0;
    prog(s, "syncing", 1);
    scan_card(s);
    say(s, "Apps: %d on error.blue, %d OPK files on the card", n, s->nopk);
    int pct0 = s->pct, span = 100 / (s->steps ? s->steps : 1);
    cJSON *it;
    long long again = s->again;
    cJSON_ArrayForEach(it, progs) {
        cJSON *ag = cJSON_GetObjectItem(it, "again");
        const char *ai = cJSON_GetStringValue(cJSON_GetObjectItem(it, "id"));
        if (!ai || !cJSON_IsNumber(ag) || (long long)ag->valuedouble <= s->again) continue;
        ungone(s, ai);
        if ((long long)ag->valuedouble > again) again = (long long)ag->valuedouble;
    }
    s->again = again;
    cJSON_ArrayForEach(it, progs) {
        if (cancelled(s)) break;
        int a0 = pct0 + span * i / (n ? n : 1), a1 = pct0 + span * (i + 1) / (n ? n : 1);
        i++;
        const char *id = cJSON_GetStringValue(cJSON_GetObjectItem(it, "id"));
        const char *ver = cJSON_GetStringValue(cJSON_GetObjectItem(it, "version"));
        const char *opk = cJSON_GetStringValue(cJSON_GetObjectItem(it, "opk"));
        const char *sha = cJSON_GetStringValue(cJSON_GetObjectItem(it, "sha256"));
        const char *folder = cJSON_GetStringValue(cJSON_GetObjectItem(it, "folder"));
        cJSON *sz = cJSON_GetObjectItem(it, "size");
        if (!folder) folder = "Applications";
        if (!id || !ver || !opk || !is_hex64(sha) || !cJSON_IsNumber(sz) || !safe_name(id, 40) || !safe_name(folder, 40) ||
            !safe_urlpath(opk) || strlen(ver) > 20) { say(s, "Apps: skipped an entry the dock does not understand"); continue; }
        long long size = (long long)sz->valuedouble;
        char want[REL], url[300], p[300];
        snprintf(want, sizeof want, "%s.opk", id);
        snprintf(url, sizeof url, "%s/funkey/%s", s->cfg->base, opk);
        snprintf(s->detail, sizeof s->detail, "%s %s", want, ver);
        s->pct = a0;
        /* 1. the same file anywhere on the card: already there */
        int current = 0, named = 0;
        for (int k = 0; k < s->nopk && !current; k++) {
            opk_t *o = &s->opk[k];
            const char *base = strrchr(o->rel, '/') ? strrchr(o->rel, '/') + 1 : o->rel;
            int same_name = !strcasecmp(base, want);
            named |= same_name;
            if (o->size != size) continue;
            rec_t *r = rec_find(s, id, o->rel);
            char hex[65];
            if (r && r->size == o->size && r->mtime == o->mtime && !strcasecmp(r->sha, sha)) current = 1;
            else if (same_name || !r) {               /* only hash files that could be it */
                full(s, p, sizeof p, o->rel);
                say(s, "Apps: checking %s", o->rel);
                if (hash_file(s, p, hex, o->size, a0, a0) == 0 && !strcasecmp(hex, sha)) {
                    current = 1;
                    rec_set(s, id, ver, hex, o->rel, o->size, o->mtime);
                }
            }
        }
        if (current) { s->res->apps_current++; mark_seen(s, id); continue; }
        /* 2. an older version under its name: replace each copy */
        if (named) {
            for (int k = 0; k < s->nopk; k++) {
                opk_t *o = &s->opk[k];
                const char *base = strrchr(o->rel, '/') ? strrchr(o->rel, '/') + 1 : o->rel;
                if (strcasecmp(base, want)) continue;
                say(s, "Apps: updating %s to %s", o->rel, ver);
                if (fetch_to(s, url, o->rel, size, sha, a0, a1) == 0) {
                    long mt = 0;
                    full(s, p, sizeof p, o->rel);
                    o->size = file_size(p, &mt);
                    o->mtime = mt;
                    rec_set(s, id, ver, sha, o->rel, size, mt);
                    s->res->apps_updated++;
                    mark_seen(s, id);
                } else s->res->apps_failed++;
            }
            notes_save(s);
            continue;
        }
        /* 3. not on the card: new, unless it was there before and someone took it off */
        if (rec_find(s, id, NULL) || is_gone(s, id)) {
            if (!is_gone(s, id) && s->ngone < MAX_GONE) snprintf(s->gone[s->ngone++], 48, "%s", id);
            s->res->apps_left++;
            say(s, "Apps: %s was taken off the FunKey, so it stays off", want);
            continue;
        }
        char rel[REL];
        snprintf(rel, sizeof rel, "%s/%s", folder, want);
        mkdirs(s, folder);
        say(s, "Apps: installing %s %s", rel, ver);
        if (fetch_to(s, url, rel, size, sha, a0, a1) == 0) {
            long mt = 0;
            full(s, p, sizeof p, rel);
            file_size(p, &mt);
            rec_set(s, id, ver, sha, rel, size, mt);
            s->res->apps_new++;
            mark_seen(s, id);
            notes_save(s);
        } else s->res->apps_failed++;
    }
    /* notes about files that are not there any more go; an app with none left on the card was taken off */
    for (int r = 0; r < s->nrec; r++) {
        char p[300];
        full(s, p, sizeof p, s->rec[r].rel);
        if (file_size(p, NULL) < 0) {
            if (!was_seen(s, s->rec[r].id) && !is_gone(s, s->rec[r].id) && s->ngone < MAX_GONE)
                snprintf(s->gone[s->ngone++], 48, "%s", s->rec[r].id);
            s->rec[r] = s->rec[--s->nrec];
            r--;
        }
    }
    notes_save(s);
    char *l = s->res->line[1];
    int m = snprintf(l, 128, "Apps:");
    if (s->res->apps_new) m += snprintf(l + m, 128 - m, " %d new,", s->res->apps_new);
    if (s->res->apps_updated) m += snprintf(l + m, 128 - m, " %d updated,", s->res->apps_updated);
    if (s->res->apps_failed) m += snprintf(l + m, 128 - m, " %d failed,", s->res->apps_failed);
    m += snprintf(l + m, 128 - m, " %d already on the FunKey", s->res->apps_current);
    if (s->res->apps_left) snprintf(l + m, 128 - m, ", %d left off", s->res->apps_left);
    say(s, "%s", l);
}

/* ------------------------------------------------------------------ firmware */

static int read_release(S *s, char *fw, size_t fwl, char *mode, size_t model)
{
    char p[300], line[200];
    full(s, p, sizeof p, "FunKey/.errordos/release.txt");
    FILE *f = fopen(p, "rb");
    fw[0] = mode[0] = 0;
    if (!f) return -1;
    while (fgets(line, sizeof line, f)) {
        char *v = strchr(line, '=');
        if (!v) continue;
        *v++ = 0;
        v[strcspn(v, "\r\n")] = 0;
        if (*v == '"') { v++; char *q = strchr(v, '"'); if (q) *q = 0; }
        if (!strcmp(line, "FIRMWARE")) snprintf(fw, fwl, "%s", v);
        else if (!strcmp(line, "MODE")) snprintf(mode, model, "%s", v);
    }
    fclose(f);
    return fw[0] ? 0 : -1;
}

/* an update already waiting at the top of the card: FunKey-*.fwu */
static int waiting_fwu(S *s, char *name, size_t nl)
{
    DIR *d = opendir(s->cfg->root);
    if (!d) return 0;
    struct dirent *e;
    int found = 0;
    while ((e = readdir(d))) {
        size_t l = strlen(e->d_name);
        if (l > 4 && !strcasecmp(e->d_name + l - 4, ".fwu")) { snprintf(name, nl, "%s", e->d_name); found = 1; break; }
    }
    closedir(d);
    return found;
}

static void do_firmware(S *s, cJSON *cat)
{
    char *l = s->res->line[2], have[24], mode[16], wait[128];
    snprintf(s->title, sizeof s->title, "Firmware");
    s->detail[0] = 0;
    prog(s, "syncing", 1);
    cJSON *fws = cJSON_GetObjectItem(cat, "firmware"), *fw = NULL, *it;
    cJSON_ArrayForEach(it, fws) {
        const char *id = cJSON_GetStringValue(cJSON_GetObjectItem(it, "id"));
        if (id && !strcmp(id, "errordos")) { fw = it; break; }
    }
    const char *ver = fw ? cJSON_GetStringValue(cJSON_GetObjectItem(fw, "version")) : NULL;
    const char *file = fw ? cJSON_GetStringValue(cJSON_GetObjectItem(fw, "file")) : NULL;
    const char *sha = fw ? cJSON_GetStringValue(cJSON_GetObjectItem(fw, "sha256")) : NULL;
    cJSON *szj = fw ? cJSON_GetObjectItem(fw, "size") : NULL, *parts = fw ? cJSON_GetObjectItem(fw, "parts") : NULL;
    if (!ver || !file || !is_hex64(sha) || !cJSON_IsNumber(szj) || !safe_name(file, 80) || strncasecmp(file, "FunKey-", 7)) {
        snprintf(l, 128, "Firmware: none on error.blue");
        say(s, "%s", l);
        return;
    }
    if (read_release(s, have, sizeof have, mode, sizeof mode) != 0 || !strcasecmp(mode, "opk")) {
        snprintf(l, 128, "Firmware: left alone (the FunKey does not run the error.dos firmware)");
        say(s, "%s", l);
        return;
    }
    if (sync_vercmp(ver, have) <= 0) {
        snprintf(l, 128, "Firmware: error.dos %s is the newest", have);
        say(s, "%s", l);
        return;
    }
    if (waiting_fwu(s, wait, sizeof wait)) {
        snprintf(l, 128, "Firmware: %s is already waiting (EJECT USB installs it)", wait);
        say(s, "%s", l);
        return;
    }
    if (s->fwput[0] && !strcmp(s->fwput, ver)) {
        snprintf(l, 128, "Firmware: error.dos %s was taken off the card, so it stays off", ver);
        say(s, "%s", l);
        return;
    }
    long long size = (long long)szj->valuedouble;
    snprintf(s->detail, sizeof s->detail, "%s", file);
    say(s, "Firmware: error.dos %s for this FunKey (it has %s), %.0f MB", ver, have, size / 1048576.0);

    /* the parts (24 MiB each on error.blue), or the whole file when there are none */
    int np = cJSON_GetArraySize(parts);
    if (np <= 0) np = 1;
    long long *psz = calloc((size_t)np, sizeof *psz);
    char (*psha)[65] = calloc((size_t)np, 65), (*purl)[260] = calloc((size_t)np, 260);
    long long sum = 0;
    int ok = psz && psha && purl;
    if (ok && cJSON_GetArraySize(parts) > 0) {
        int k = 0;
        cJSON_ArrayForEach(it, parts) {
            const char *pp = cJSON_GetStringValue(cJSON_GetObjectItem(it, "path"));
            const char *ps = cJSON_GetStringValue(cJSON_GetObjectItem(it, "sha256"));
            cJSON *pz = cJSON_GetObjectItem(it, "size");
            if (!pp || !safe_urlpath(pp) || !is_hex64(ps) || !cJSON_IsNumber(pz)) { ok = 0; break; }
            snprintf(purl[k], 260, "%s/funkey/%s", s->cfg->base, pp);
            snprintf(psha[k], 65, "%s", ps);
            psz[k] = (long long)pz->valuedouble;
            sum += psz[k++];
        }
    } else if (ok) {
        const char *u = cJSON_GetStringValue(cJSON_GetObjectItem(fw, "url"));
        if (!u || !safe_urlpath(u)) ok = 0;
        else { snprintf(purl[0], 260, "%s/funkey/%s", s->cfg->base, u); snprintf(psha[0], 65, "%s", sha); psz[0] = size; sum = size; }
    }
    if (!ok || sum != size) {
        snprintf(l, 128, "Firmware: the catalog's entry is not complete");
        fail(s, "firmware: the catalog's entry is not complete");
        goto out;
    }
    char p[300], tmp[310];
    full(s, p, sizeof p, file);
    snprintf(tmp, sizeof tmp, "%s.part", p);
    long long have_bytes = file_size(tmp, NULL);
    if (!room_for(s, size - (have_bytes > 0 ? have_bytes : 0))) { snprintf(l, 128, "Firmware: not enough room on the card"); goto out; }
    FILE *f = fopen(tmp, have_bytes > 0 ? "r+b" : "w+b");
    if (!f) { fail(s, "firmware: cannot write %s.part", file); snprintf(l, 128, "Firmware: could not write it"); goto out; }
    dsha_t whole;
    dsha_init(&whole);
    long long off = 0;
    int k = 0;
    int pct0 = s->pct, pct1 = 96;
    /* carry on from an earlier try: keep every part that is already there and right */
    while (have_bytes > 0 && k < np && off + psz[k] <= have_bytes && !cancelled(s)) {
        dsha_t part, w2;
        uint8_t d[32];
        char hex[65];
        long long left = psz[k];
        dsha_init(&part);
        dsha_clone(&w2, &whole);
        fseek(f, (long)off, SEEK_SET);
        say(s, "Firmware: checking part %d of %d already on the card", k + 1, np);
        while (left > 0) {
            size_t n = fread(s->buf, 1, left > CHUNK ? CHUNK : (size_t)left, f);
            if (n == 0) break;
            dsha_update(&part, s->buf, n);
            dsha_update(&w2, s->buf, n);
            left -= (long long)n;
        }
        dsha_final(&part, d);
        dsha_hex(d, hex);
        if (left || strcasecmp(hex, psha[k])) { dsha_free(&w2); break; }
        dsha_free(&whole);
        whole = w2;
        off += psz[k++];
        s->pct = pct0 + (int)((pct1 - pct0) * 0.8 * off / size);
    }
    fflush(f);
    if (ftruncate(fileno(f), (off_t)off) != 0) { /* keeps the end of a broken part: rewritten below anyway */ }
    fseek(f, (long)off, SEEK_SET);
    if (off) say(s, "Firmware: %.0f MB were already on the card", off / 1048576.0);
    for (; k < np && !cancelled(s); k++) {
        int done = 0;
        char err[100] = "";
        for (int attempt = 1; attempt <= 3 && !done && !cancelled(s); attempt++) {
            dsha_t part, w2;
            uint8_t d[32];
            char hex[65];
            tick_t t = { s, off, size, pct0, pct0 + (int)((pct1 - pct0) * 0.8) };
            dsha_init(&part);
            dsha_clone(&w2, &whole);
            snprintf(s->detail, sizeof s->detail, "%s (part %d of %d)", file, k + 1, np);
            long long got = net_get_file(purl[k], f, &part, &w2, psz[k], on_tick, cancel_cb, &t, err, sizeof err);
            dsha_final(&part, d);
            dsha_hex(d, hex);
            if (got == psz[k] && fflush(f) == 0 && !strcasecmp(hex, psha[k])) {
                dsha_free(&whole);
                whole = w2;
                off += got;
                s->res->bytes += got;
                done = 1;
            } else {
                dsha_free(&w2);
                if (got >= 0) snprintf(err, sizeof err, "part %d came wrong", k + 1);
                say(s, "Firmware: part %d, try %d: %s", k + 1, attempt, err);
                fflush(f);
                if (ftruncate(fileno(f), (off_t)off) != 0) { }
                fseek(f, (long)off, SEEK_SET);
            }
        }
        if (!done) {
            fail(s, "firmware: %s", err[0] ? err : "stopped");
            break;
        }
    }
    int bad = fflush(f) != 0 || fsync(fileno(f)) != 0;
    fclose(f);
    uint8_t d[32];
    char hex[65];
    dsha_final(&whole, d);
    dsha_hex(d, hex);
    if (cancelled(s) || bad || off != size) {
        snprintf(l, 128, "Firmware: error.dos %s not complete yet (%.0f of %.0f MB), carries on next time", ver, off / 1048576.0, size / 1048576.0);
        if (!s->res->error[0]) fail(s, "firmware: not complete");
        goto out;
    }
    if (strcasecmp(hex, sha)) {
        unlink(tmp);
        snprintf(l, 128, "Firmware: the download did not match error.blue's SHA-256, thrown away");
        fail(s, "firmware: SHA-256 did not match");
        goto out;
    }
    /* read the copy back from the card, as error.sync does */
    snprintf(s->detail, sizeof s->detail, "%s (checking the copy)", file);
    say(s, "Firmware: checking the copy on the card");
    if (hash_file(s, tmp, hex, size, s->pct, 99) != 0 || strcasecmp(hex, sha)) {
        if (!cancelled(s)) unlink(tmp);
        snprintf(l, 128, "Firmware: the copy on the card was not right%s", cancelled(s) ? "" : ", thrown away");
        fail(s, "firmware: the copy on the card did not match");
        goto out;
    }
    if (rename(tmp, p) != 0) { fail(s, "firmware: cannot rename the .part file"); snprintf(l, 128, "Firmware: could not finish it"); goto out; }
    snprintf(s->fwput, sizeof s->fwput, "%s", ver);
    notes_save(s);
    s->res->fw_put = 1;
    snprintf(l, 128, "Firmware: error.dos %s is on the card; EJECT USB installs it", ver);
    say(s, "%s", l);
out:
    free(psz);
    free(psha);
    free(purl);
}

/* ------------------------------------------------------------------ the whole sync */

int sync_run(const sync_cfg_t *cfg, sync_result_t *res)
{
    memset(res, 0, sizeof *res);
    S *s = calloc(1, sizeof *s);
    if (!s) { snprintf(res->error, sizeof res->error, "out of memory"); return 0; }
    s->cfg = cfg;
    s->res = res;
    s->buf = BUF_ALLOC(CHUNK);
    if (!s->buf) { free(s); snprintf(res->error, sizeof res->error, "out of memory"); return 0; }
    int want_news = cfg->news, want_fw = cfg->firmware;
    link_load(s);
    s->steps = (cfg->news != 0) + (cfg->apps != 0) + (cfg->firmware != 0);
    mkdirs(s, "FunKey/.errorsync");
    prog_start(s);
    notes_load(s);
    snprintf(s->title, sizeof s->title, "error.blue");
    snprintf(s->detail, sizeof s->detail, "catalog");
    prog(s, "syncing", 1);

    char url[200], err[100] = "", *txt = NULL;
    cJSON *cat = NULL;
    if (cfg->apps || cfg->firmware || s->link[0]) {
        if (s->link[0]) { snprintf(url, sizeof url, "%s/api/fk/cat/%s?by=dock", cfg->base, s->link); say(s, "This FunKey has its own page: %s", s->link); }
        else snprintf(url, sizeof url, "%s/funkey/catalog.json", cfg->base);
        long n = net_get_mem(url, &txt, 1024 * 1024, err, sizeof err);
        cat = n > 0 ? cJSON_Parse(txt) : NULL;
        free(txt);
        if (!cat) fail(s, "error.blue's catalog: %s", n > 0 ? "not readable" : err);
        else res->reached = 1;
        cJSON *my = s->link[0] ? cJSON_GetObjectItem(cat, "my") : NULL;
        if (my) {
            cJSON *v = cJSON_GetObjectItem(my, "news");
            if (cJSON_IsNumber(v) && !v->valueint) want_news = 0;
            v = cJSON_GetObjectItem(my, "fw");
            if (cJSON_IsNumber(v) && !v->valueint) want_fw = 0;
            s->steps = (want_news != 0) + (cfg->apps != 0) + (want_fw != 0);
            do_front(s, my);
        }
    }
    if (want_news && !cancelled(s)) {
        s->step++;
        s->pct = 0;
        do_news(s);
        if (res->news_written || strstr(res->line[0], "newest")) res->reached = 1;
    }
    if (cfg->apps && cat && !cancelled(s)) {
        s->step++;
        s->pct = 100 * (s->step - 1) / s->steps;
        do_apps(s, cat);
    } else if (cfg->apps) snprintf(res->line[1], sizeof res->line[1], "Apps: error.blue could not be reached");
    if (want_fw && cat && !cancelled(s)) {
        s->step++;
        s->pct = 100 * (s->step - 1) / s->steps;
        do_firmware(s, cat);
    } else if (want_fw && !cat) snprintf(res->line[2], sizeof res->line[2], "Firmware: error.blue could not be reached");
    cJSON_Delete(cat);

    if (cancelled(s) && !res->error[0]) snprintf(res->error, sizeof res->error, "the FunKey went away");
    res->ok = !res->error[0];
    s->pct = 100;
    snprintf(s->title, sizeof s->title, "%s", res->ok ? "Synced" : "Not all");
    s->detail[0] = 0;
    if (!cancelled(s)) prog(s, res->ok ? "done" : "failed", 1);
    if (res->ok && s->link[0] && !cancelled(s)) {      /* their page says so too */
        char *a = NULL;
        snprintf(url, sizeof url, "%s/api/fk/done/%s?by=dock", cfg->base, s->link);
        net_get_mem(url, &a, 1024, err, sizeof err);
        free(a);
    }
    free(s->buf);
    free(s);
    return res->ok;
}
