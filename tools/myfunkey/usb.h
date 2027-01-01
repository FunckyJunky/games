/* usb.h - the FunKey's USB for MY FUNKEY: is a computer (or the dock) on the cable, lend it the card, take it back, and read how the sync goes.
 * The FunKey's own "share" script does the lending (as error.dos's USB.EXE does). While the card is lent /mnt is not there, so progress.txt, which
 * the dock and error.blue/my write on the card, is read straight from the partition (FAT32, read only). MF_SYS and MF_DEV are for the tests. */
#include <ctype.h>
static const char *sys_(const char *p) { static char b[300]; snprintf(b, sizeof b, "%s%s", getenv("MF_SYS") ? getenv("MF_SYS") : "", p); return b; }
static int rd(const char *p, char *o, int n) { FILE *f = fopen(sys_(p), "r"); o[0] = 0; if (!f) return 0; if (!fgets(o, n, f)) o[0] = 0; fclose(f); o[strcspn(o, "\r\n")] = 0; return o[0] != 0; }
#define LUN "/sys/kernel/config/usb_gadget/FunKey/functions/mass_storage.mmcblk0p4/lun.0/file"
static int usb_power(void) { char b[32]; return rd("/sys/class/power_supply/axp20x-usb/present", b, sizeof b) && atoi(b) == 1; }
static int usb_host(void) { char b[64]; return usb_power() && rd("/sys/class/udc/musb-hdrc.1.auto/state", b, sizeof b) && !strcmp(b, "configured"); }
static int usb_lent(void) { char b[200]; return rd(LUN, b, sizeof b) && !strncmp(b, "/dev/", 5); }
static int usb_lend(void) { return system("share start >/dev/null 2>&1") == 0; }
static int usb_back(void) { return system("share stop >/dev/null 2>&1") == 0; }
/* sectors written to the card so far */
static unsigned long long usb_wrote(void) { char l[300], n[40]; unsigned long long v[7]; FILE *f = fopen(sys_("/proc/diskstats"), "r"); unsigned long long o = 0; if (!f) return 0; while (fgets(l, sizeof l, f)) if (sscanf(l, "%*d %*d %39s %llu %llu %llu %llu %llu %llu %llu", n, v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6) == 8 && !strcmp(n, "mmcblk0p4")) o = v[6]; fclose(f); return o; }

typedef struct { int fd; uint32_t spc, bps, fat, data, root, max; } fat_t;
static uint32_t le(const uint8_t *p, int n) { uint32_t v = 0; while (n--) v = v << 8 | p[n]; return v; }
static int at(fat_t *F, uint64_t off, void *b, int n) { return pread(F->fd, b, n, (off_t)off) == n; }
static int fat_open(fat_t *F)
{
    uint8_t b[512]; uint32_t rsv, nf, fsz; const char *d = getenv("MF_DEV") ? getenv("MF_DEV") : "/dev/mmcblk0p4";
    if ((F->fd = open(d, O_RDONLY)) < 0) return 0;
    if (!at(F, 0, b, 512) || b[510] != 0x55 || b[511] != 0xaa) goto no;
    F->bps = le(b + 11, 2); F->spc = b[13]; rsv = le(b + 14, 2); nf = b[16]; fsz = le(b + 36, 4); F->root = le(b + 44, 4);
    if (F->bps < 512 || F->bps > 4096 || !F->spc || le(b + 22, 2) || !fsz || F->root < 2) goto no;      /* FAT32 only */
    F->fat = rsv; F->data = rsv + nf * fsz; F->max = fsz * (F->bps / 4); return 1;
no: close(F->fd); return 0;
}
static uint32_t fat_next(fat_t *F, uint32_t c) { uint8_t b[4]; if (c < 2 || c >= F->max || !at(F, (uint64_t)F->fat * F->bps + c * 4ull, b, 4)) return 0; c = le(b, 4) & 0x0fffffff; return c < 2 || c >= 0x0ffffff7 ? 0 : c; }
/* the first cluster and the size of NAME in the folder that starts at cluster c; 0 = not there */
static uint32_t fat_find(fat_t *F, uint32_t c, const char *name, uint32_t *size)
{
    static uint8_t b[65536]; static const uint8_t P[13] = { 1, 3, 5, 7, 9, 14, 16, 18, 20, 22, 24, 28, 30 }; char ln[261] = ""; int i, k, hops = 0, n = (int)(F->spc * F->bps); if (n > (int)sizeof b) return 0;
    for (; c && hops < 64; c = fat_next(F, c), hops++) {
        if (!at(F, ((uint64_t)F->data + (uint64_t)(c - 2) * F->spc) * F->bps, b, n)) return 0;
        for (i = 0; i < n; i += 32) {
            uint8_t *e = b + i; if (!e[0]) return 0; if (e[0] == 0xe5) { ln[0] = 0; continue; }
            if (e[11] == 15) { int s = ((e[0] & 31) - 1) * 13; if (s < 0 || s > 240) continue; if (e[0] & 64) memset(ln, 0, sizeof ln); for (k = 0; k < 13; k++) { uint32_t u = le(e + P[k], 2); ln[s + k] = u == 0xffff ? 0 : u < 128 ? (char)u : '?'; } continue; }
            if (!(e[11] & 8)) {
                if (!ln[0]) { int m = 0; for (k = 0; k < 8 && e[k] != ' '; k++) ln[m++] = (char)e[k]; if (e[8] != ' ') { ln[m++] = '.'; for (k = 8; k < 11 && e[k] != ' '; k++) ln[m++] = (char)e[k]; } ln[m] = 0; }
                if (!strcasecmp(ln, name)) { if (size) *size = le(e + 28, 4); return le(e + 20, 2) << 16 | le(e + 26, 2); }
            }
            ln[0] = 0;
        }
    }
    return 0;
}
typedef struct { int seq, pct, state, dock; char title[30], detail[100]; } prog_t;      /* state: 0 nothing, 1 syncing, 2 done, 3 failed */
static int prog_parse(char *t, prog_t *p)
{
    char *l, *sv = NULL; memset(p, 0, sizeof *p); if (strncmp(t, "errorsync-progress", 18)) return 0;
    for (l = strtok_r(t, "\r\n", &sv); l; l = strtok_r(NULL, "\r\n", &sv)) {
        if (!strncmp(l, "seq=", 4)) p->seq = atoi(l + 4); else if (!strncmp(l, "pct=", 4)) p->pct = atoi(l + 4); else if (!strncmp(l, "title=", 6)) snprintf(p->title, sizeof p->title, "%s", l + 6); else if (!strncmp(l, "detail=", 7)) snprintf(p->detail, sizeof p->detail, "%s", l + 7);
        else if (!strncmp(l, "by=dock", 7)) p->dock = 1; else if (!strncmp(l, "state=", 6)) p->state = !strcmp(l + 6, "syncing") ? 1 : !strcmp(l + 6, "done") ? 2 : !strcmp(l + 6, "failed") ? 3 : 0;
    }
    return 1;
}
static int prog_read(prog_t *p)
{
    fat_t F; uint32_t c, n = 0; char t[2049]; int ok = 0; memset(p, 0, sizeof *p); if (!fat_open(&F)) return 0;
    if ((c = fat_find(&F, F.root, "FunKey", NULL)) && (c = fat_find(&F, c, ".errorsync", NULL)) && (c = fat_find(&F, c, "progress.txt", &n)) && n > 20) { if (n > 2048) n = 2048; if (n > F.spc * F.bps) n = F.spc * F.bps; if (at(&F, ((uint64_t)F.data + (uint64_t)(c - 2) * F.spc) * F.bps, t, (int)n)) { t[n] = 0; ok = prog_parse(t, p); } }
    close(F.fd); return ok;
}
