/* net.c - HTTPS downloads from error.blue with ESP-IDF's HTTP client and its certificate bundle (see net.h). */
#include "net.h"
#include <stdlib.h>
#include <string.h>
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "esp_heap_caps.h"
#include "esp_log.h"

static const char *TAG = "net";
#define BLOCK 16384

/* opens url and reads the headers; follows up to 3 redirects. Returns the client, or NULL with err set */
static esp_http_client_handle_t open_get(const char *url, int64_t *len, char *err, size_t errlen)
{
    esp_http_client_config_t c = {
        .url = url,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .timeout_ms = 20000,
        .buffer_size = 8192,
        .buffer_size_tx = 1024,
        .user_agent = "error.sync dock/2.0 (FunKey S)",
        .disable_auto_redirect = true,
        .keep_alive_enable = true,
    };
    esp_http_client_handle_t h = esp_http_client_init(&c);
    if (!h) { snprintf(err, errlen, "out of memory"); return NULL; }
    for (int hop = 0; hop < 4; hop++) {
        esp_err_t e = esp_http_client_open(h, 0);
        if (e != ESP_OK) {
            snprintf(err, errlen, "error.blue did not answer (%s)", esp_err_to_name(e));
            break;
        }
        *len = esp_http_client_fetch_headers(h);
        int st = esp_http_client_get_status_code(h);
        if (st == 200) return h;
        if (st >= 300 && st < 400 && hop < 3) {
            esp_http_client_set_redirection(h);
            esp_http_client_flush_response(h, NULL);
            esp_http_client_close(h);
            continue;
        }
        snprintf(err, errlen, "HTTP %d", st);
        break;
    }
    esp_http_client_close(h);
    esp_http_client_cleanup(h);
    return NULL;
}

static void done(esp_http_client_handle_t h)
{
    esp_http_client_close(h);
    esp_http_client_cleanup(h);
}

long net_get_mem(const char *url, char **out, long max, char *err, size_t errlen)
{
    int64_t len = -1;
    *out = NULL;
    esp_http_client_handle_t h = open_get(url, &len, err, errlen);
    if (!h) return -1;
    if (len > max) { snprintf(err, errlen, "too big (%lld bytes)", (long long)len); done(h); return -1; }
    long cap = len > 0 ? (long)len + 1 : 32768, n = 0;
    char *b = heap_caps_malloc((size_t)cap, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!b) b = malloc((size_t)cap);
    if (!b) { snprintf(err, errlen, "out of memory"); done(h); return -1; }
    for (;;) {
        if (n + 4096 + 1 > cap) {
            if (cap >= max + 1) { snprintf(err, errlen, "too big"); free(b); done(h); return -1; }
            long nc = cap * 2 > max + 1 ? max + 1 : cap * 2;
            char *nb = realloc(b, (size_t)nc);
            if (!nb) { snprintf(err, errlen, "out of memory"); free(b); done(h); return -1; }
            b = nb;
            cap = nc;
        }
        int r = esp_http_client_read(h, b + n, (int)(cap - n - 1 > 4096 ? 4096 : cap - n - 1));
        if (r < 0) { snprintf(err, errlen, "the connection broke"); free(b); done(h); return -1; }
        if (r == 0) {
            if (esp_http_client_is_complete_data_received(h) || len < 0) break;
            snprintf(err, errlen, "the connection broke");
            free(b); done(h); return -1;
        }
        n += r;
    }
    done(h);
    if (len >= 0 && n != len) { snprintf(err, errlen, "only %ld of %lld bytes came", n, (long long)len); free(b); return -1; }
    b[n] = 0;
    *out = b;
    return n;
}

long long net_get_file(const char *url, FILE *f, dsha_t *a, dsha_t *b, long long expect,
                       net_tick_fn tick, int (*cancel)(void *), void *arg, char *err, size_t errlen)
{
    int64_t len = -1;
    esp_http_client_handle_t h = open_get(url, &len, err, errlen);
    if (!h) return -1;
    if (expect >= 0 && len >= 0 && len != expect) {
        snprintf(err, errlen, "error.blue has %lld bytes, the catalog says %lld", (long long)len, expect);
        done(h);
        return -1;
    }
    unsigned char *buf = heap_caps_malloc(BLOCK, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (!buf) { snprintf(err, errlen, "out of memory"); done(h); return -1; }
    long long total = 0, last_tick = 0;
    int fill = 0, bad = 0;
    if (tick) tick(0, arg);
    for (;;) {
        int r = esp_http_client_read(h, (char *)buf + fill, BLOCK - fill);
        if (r < 0) { snprintf(err, errlen, "the connection broke"); bad = 1; break; }
        if (r == 0) {
            if (len >= 0 && total + fill < len) { snprintf(err, errlen, "the connection broke"); bad = 1; }
            break;
        }
        fill += r;
        if (fill == BLOCK) {                       /* whole 16 KB blocks: the card gets whole sectors */
            if (fwrite(buf, 1, BLOCK, f) != BLOCK) { snprintf(err, errlen, "writing to the FunKey failed"); bad = 1; break; }
            if (a) dsha_update(a, buf, BLOCK);
            if (b) dsha_update(b, buf, BLOCK);
            total += BLOCK;
            fill = 0;
            if (tick && total - last_tick >= 65536) { tick(total, arg); last_tick = total; }
            if (cancel && cancel(arg)) { snprintf(err, errlen, "stopped"); bad = 1; break; }
            if (expect >= 0 && total > expect) { snprintf(err, errlen, "more than the catalog says"); bad = 1; break; }
        }
    }
    if (!bad && fill) {
        if (fwrite(buf, 1, (size_t)fill, f) != (size_t)fill) { snprintf(err, errlen, "writing to the FunKey failed"); bad = 1; }
        else {
            if (a) dsha_update(a, buf, (size_t)fill);
            if (b) dsha_update(b, buf, (size_t)fill);
            total += fill;
        }
    }
    free(buf);
    done(h);
    if (bad) { ESP_LOGW(TAG, "%s: %s", url, err); return -1; }
    if (tick) tick(total, arg);
    if (expect >= 0 && total != expect) { snprintf(err, errlen, "%lld bytes came, not %lld", total, expect); return -1; }
    return total;
}
