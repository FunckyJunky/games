/* wifi.c - see wifi.h. The setup page is a captive portal: the dock opens an open WiFi "ERROR-DOCK", answers every
 * name lookup with itself, and sends every web address to its page, so a phone that joins shows the page by itself. */
#include "wifi.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "esp_event.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "nvs.h"
#include "dns_server.h"

static const char *TAG = "wifi";
extern const char portal_start[] asm("_binary_portal_html_start");
extern const char portal_end[] asm("_binary_portal_html_end");

#define AP_NAME "ERROR-DOCK"

typedef enum { C_CONNECT, C_RETRY, C_PORTAL_OPEN, C_GOT_IP } cmd_t;
typedef struct { cmd_t c; int arg; } msg_t;

static QueueHandle_t q;
static SemaphoreHandle_t lock;
static volatile net_state_t st = NET_NONE;
static volatile int portal, fails, reason, scanning, ignore_leave, has_creds;
static char ssid[33], pass[65], ip[16];
static int64_t portal_until;                 /* esp_timer time (us) when it closes; 0: stays open */
static esp_netif_t *sta_if;
static httpd_handle_t httpd;
static dns_server_handle_t dns;
static esp_timer_handle_t retry_t;
static void (*info_cb)(char *, int);
static dock_settings_t set = { 1, 1, 1 };
static wifi_ap_record_t *scan_rec;
static uint16_t scan_n;
static int64_t scan_at;
static int sntp_on;

net_state_t wifi_state(void) { return st; }
int wifi_portal_is_open(void) { return portal; }
void wifi_set_info_cb(void (*cb)(char *, int)) { info_cb = cb; }
void dock_settings(dock_settings_t *out) { *out = set; }

static void post(cmd_t c, int arg) { msg_t m = { c, arg }; xQueueSend(q, &m, 0); }

/* ------------------------------------------------------------------ saved settings (NVS "dock") */

static void load(void)
{
    nvs_handle_t h;
    if (nvs_open("dock", NVS_READONLY, &h) != ESP_OK) return;
    size_t l = sizeof ssid;
    if (nvs_get_str(h, "ssid", ssid, &l) != ESP_OK) ssid[0] = 0;
    l = sizeof pass;
    if (nvs_get_str(h, "pass", pass, &l) != ESP_OK) pass[0] = 0;
    uint8_t v;
    if (nvs_get_u8(h, "apps", &v) == ESP_OK) set.apps = v;
    if (nvs_get_u8(h, "fw", &v) == ESP_OK) set.firmware = v;
    if (nvs_get_u8(h, "news", &v) == ESP_OK) set.news = v;
    nvs_close(h);
    has_creds = ssid[0] != 0;
}

static void save(void)
{
    nvs_handle_t h;
    if (nvs_open("dock", NVS_READWRITE, &h) != ESP_OK) return;
    nvs_set_str(h, "ssid", ssid);
    nvs_set_str(h, "pass", pass);
    nvs_set_u8(h, "apps", (uint8_t)set.apps);
    nvs_set_u8(h, "fw", (uint8_t)set.firmware);
    nvs_set_u8(h, "news", (uint8_t)set.news);
    nvs_commit(h);
    nvs_close(h);
}

static void sta_config(void)
{
    wifi_config_t w = { 0 };
    memcpy(w.sta.ssid, ssid, strlen(ssid));
    memcpy(w.sta.password, pass, strlen(pass));
    w.sta.threshold.authmode = WIFI_AUTH_OPEN;
    w.sta.scan_method = WIFI_ALL_CHANNEL_SCAN;
    w.sta.sort_method = WIFI_CONNECT_AP_BY_SIGNAL;
    w.sta.pmf_cfg.capable = true;
    esp_wifi_set_config(WIFI_IF_STA, &w);
}

static const char *why(void)
{
    switch (reason) {
    case 0: return "";
    case WIFI_REASON_NO_AP_FOUND: return "The network was not found. Is it in reach?";
    case WIFI_REASON_AUTH_FAIL: case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT: case WIFI_REASON_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_AUTH_EXPIRE: case WIFI_REASON_MIC_FAILURE: return "Wrong password? Try again.";
    default: return "Could not join it yet; trying again.";
    }
}

/* ------------------------------------------------------------------ events */

static void schedule_retry(void)
{
    int64_t ms = portal ? 15000 : fails < 3 ? 2000 : fails < 6 ? 10000 : 30000;
    esp_timer_stop(retry_t);
    esp_timer_start_once(retry_t, ms * 1000);
}

static void on_retry(void *arg) { post(C_RETRY, 0); }

static void on_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        if (has_creds) { st = NET_CONNECTING; esp_wifi_connect(); }
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        wifi_event_sta_disconnected_t *d = data;
        ip[0] = 0;
        if (ignore_leave && d->reason == WIFI_REASON_ASSOC_LEAVE) { ignore_leave = 0; return; }
        reason = d->reason;
        ESP_LOGW(TAG, "not on %s (reason %d)", ssid, d->reason);
        if (!has_creds) { st = NET_NONE; return; }
        st = NET_CONNECTING;
        fails++;
        if (!portal && fails >= 4) post(C_PORTAL_OPEN, 0);          /* the WiFi is not working: open the setup page too */
        if (!scanning) schedule_retry();
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *e = data;
        snprintf(ip, sizeof ip, IPSTR, IP2STR(&e->ip_info.ip));
        st = NET_UP;
        fails = 0;
        reason = 0;
        ESP_LOGI(TAG, "on %s as %s", ssid, ip);
        post(C_GOT_IP, 0);
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_AP_STACONNECTED) {
        if (portal_until && portal_until - esp_timer_get_time() < 120000000LL) portal_until = esp_timer_get_time() + 120000000LL;
    }
}

/* ------------------------------------------------------------------ the setup page */

static void json_str(char *out, int cap, int *n, const char *s)
{
    *n += snprintf(out + *n, cap - *n, "\"");
    for (; *s && *n < cap - 8; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\') *n += snprintf(out + *n, cap - *n, "\\%c", c);
        else if (c < 0x20) *n += snprintf(out + *n, cap - *n, "\\u%04x", c);
        else out[(*n)++] = (char)c;
    }
    *n += snprintf(out + *n, cap - *n, "\"");
}

static esp_err_t h_root(httpd_req_t *r)
{
    httpd_resp_set_type(r, "text/html; charset=utf-8");
    httpd_resp_set_hdr(r, "Cache-Control", "no-store");
    return httpd_resp_send(r, portal_start, portal_end - portal_start - 1);   /* the embedded text ends in a NUL */
}

static void do_scan(void)
{
    scanning = 1;
    if (st != NET_UP && has_creds) { esp_timer_stop(retry_t); ignore_leave = 1; esp_wifi_disconnect(); vTaskDelay(pdMS_TO_TICKS(200)); }
    wifi_scan_config_t sc = { .show_hidden = false };
    if (esp_wifi_scan_start(&sc, true) == ESP_OK) {
        uint16_t n = 0;
        esp_wifi_scan_get_ap_num(&n);
        if (n > 32) n = 32;
        free(scan_rec);
        scan_rec = calloc(n ? n : 1, sizeof *scan_rec);
        if (scan_rec && n) esp_wifi_scan_get_ap_records(&n, scan_rec); else n = 0;
        scan_n = n;
        scan_at = esp_timer_get_time();
    } else ESP_LOGW(TAG, "scan failed");
    scanning = 0;
    if (has_creds && st != NET_UP) { esp_timer_stop(retry_t); esp_timer_start_once(retry_t, 1500000); }
}

static esp_err_t h_scan(httpd_req_t *r)
{
    char qs[32] = "";
    httpd_req_get_url_query_str(r, qs, sizeof qs);
    xSemaphoreTake(lock, portMAX_DELAY);
    if (!scan_at || strstr(qs, "fresh") || esp_timer_get_time() - scan_at > 20000000LL) do_scan();
    int cap = 64 + scan_n * 120, n = 0;
    char *out = malloc(cap);
    if (!out) { xSemaphoreGive(lock); return httpd_resp_send_500(r); }
    n += snprintf(out + n, cap - n, "[");
    int first = 1;
    for (int i = 0; i < scan_n; i++) {
        const char *s = (const char *)scan_rec[i].ssid;
        if (!s[0]) continue;
        int dup = 0;
        for (int k = 0; k < i; k++) if (!strcmp(s, (const char *)scan_rec[k].ssid)) dup = 1;   /* records come strongest first */
        if (dup) continue;
        n += snprintf(out + n, cap - n, "%s{\"s\":", first ? "" : ",");
        json_str(out, cap, &n, s);
        n += snprintf(out + n, cap - n, ",\"r\":%d,\"l\":%d}", scan_rec[i].rssi, scan_rec[i].authmode != WIFI_AUTH_OPEN);
        first = 0;
    }
    n += snprintf(out + n, cap - n, "]");
    xSemaphoreGive(lock);
    httpd_resp_set_type(r, "application/json");
    httpd_resp_set_hdr(r, "Cache-Control", "no-store");
    esp_err_t e = httpd_resp_send(r, out, n);
    free(out);
    return e;
}

static esp_err_t h_status(httpd_req_t *r)
{
    char out[1400];
    int n = 0, cap = sizeof out;
    n += snprintf(out + n, cap - n, "{\"wifi\":\"%s\",\"ssid\":", st == NET_UP ? "up" : st == NET_CONNECTING ? "connecting" : "none");
    json_str(out, cap, &n, ssid);
    n += snprintf(out + n, cap - n, ",\"ip\":\"%s\",\"why\":", ip);
    json_str(out, cap, &n, st == NET_UP ? "" : why());
    n += snprintf(out + n, cap - n, ",\"apps\":%d,\"news\":%d,\"fw\":%d", set.apps, set.news, set.firmware);
    if (info_cb) { out[n++] = ','; info_cb(out + n, cap - n - 4); n += strlen(out + n); }
    n += snprintf(out + n, cap - n, "}");
    httpd_resp_set_type(r, "application/json");
    httpd_resp_set_hdr(r, "Cache-Control", "no-store");
    return httpd_resp_send(r, out, n);
}

/* form fields: key=value&..., with + and %XX */
static int field(const char *body, const char *key, char *out, int cap)
{
    size_t kl = strlen(key);
    for (const char *p = body; p && *p; p = strchr(p, '&') ? strchr(p, '&') + 1 : NULL) {
        if (strncmp(p, key, kl) || p[kl] != '=') continue;
        p += kl + 1;
        int n = 0;
        while (*p && *p != '&' && n < cap - 1) {
            if (*p == '+') { out[n++] = ' '; p++; }
            else if (*p == '%' && isxdigit((unsigned char)p[1]) && isxdigit((unsigned char)p[2])) {
                char hx[3] = { p[1], p[2], 0 };
                out[n++] = (char)strtol(hx, NULL, 16);
                p += 3;
            } else out[n++] = *p++;
        }
        out[n] = 0;
        return n;
    }
    out[0] = 0;
    return -1;
}

static int read_body(httpd_req_t *r, char *buf, int cap)
{
    int len = r->content_len, got = 0;
    if (len <= 0 || len >= cap) return -1;
    while (got < len) {
        int k = httpd_req_recv(r, buf + got, len - got);
        if (k <= 0) return -1;
        got += k;
    }
    buf[got] = 0;
    return got;
}

static esp_err_t answer(httpd_req_t *r, const char *json)
{
    httpd_resp_set_type(r, "application/json");
    return httpd_resp_sendstr(r, json);
}

static esp_err_t h_connect(httpd_req_t *r)
{
    char body[400], s[64], p[96];
    if (read_body(r, body, sizeof body) < 0) return answer(r, "{\"ok\":false,\"error\":\"nothing came\"}");
    int sl = field(body, "ssid", s, sizeof s), pl = field(body, "pass", p, sizeof p);
    if (sl < 1 || sl > 32) return answer(r, "{\"ok\":false,\"error\":\"Choose a network first.\"}");
    if (pl > 63 || (pl > 0 && pl < 8)) return answer(r, "{\"ok\":false,\"error\":\"A WiFi password has 8 to 63 characters.\"}");
    xSemaphoreTake(lock, portMAX_DELAY);
    memcpy(ssid, s, (size_t)sl + 1);                  /* lengths checked above */
    memcpy(pass, pl > 0 ? p : "", pl > 0 ? (size_t)pl + 1 : 1);
    has_creds = 1;
    save();
    xSemaphoreGive(lock);
    post(C_CONNECT, 0);
    return answer(r, "{\"ok\":true}");
}

static esp_err_t h_settings(httpd_req_t *r)
{
    char body[100], v[8];
    if (read_body(r, body, sizeof body) < 0) return answer(r, "{\"ok\":false}");
    if (field(body, "apps", v, sizeof v) >= 0) set.apps = atoi(v) != 0;
    if (field(body, "news", v, sizeof v) >= 0) set.news = atoi(v) != 0;
    if (field(body, "fw", v, sizeof v) >= 0) set.firmware = atoi(v) != 0;
    save();
    return answer(r, "{\"ok\":true}");
}

/* every other address (a phone checking for internet) goes to the page */
static esp_err_t h_other(httpd_req_t *r, httpd_err_code_t e)
{
    httpd_resp_set_status(r, "302 Found");
    httpd_resp_set_hdr(r, "Location", "http://192.168.4.1/");
    return httpd_resp_send(r, "Go to http://192.168.4.1/", HTTPD_RESP_USE_STRLEN);
}

static void portal_up(int minutes)
{
    int64_t until = minutes > 0 ? esp_timer_get_time() + (int64_t)minutes * 60000000LL : 0;
    if (portal) {
        if (!until || (portal_until && until > portal_until)) portal_until = until;
        return;
    }
    ESP_LOGI(TAG, "setup page open: WiFi %s, http://192.168.4.1/", AP_NAME);
    esp_wifi_set_mode(WIFI_MODE_APSTA);
    wifi_config_t ap = { 0 };
    memcpy(ap.ap.ssid, AP_NAME, strlen(AP_NAME));
    ap.ap.ssid_len = strlen(AP_NAME);
    ap.ap.channel = 6;
    ap.ap.authmode = WIFI_AUTH_OPEN;
    ap.ap.max_connection = 4;
    esp_wifi_set_config(WIFI_IF_AP, &ap);
    dns_server_config_t dc = DNS_SERVER_CONFIG_SINGLE("*", "WIFI_AP_DEF");
    dns = start_dns_server(&dc);
    httpd_config_t hc = HTTPD_DEFAULT_CONFIG();
    hc.max_open_sockets = 7;
    hc.lru_purge_enable = true;
    hc.stack_size = 8192;
    hc.max_uri_handlers = 8;
    if (httpd_start(&httpd, &hc) == ESP_OK) {
        httpd_uri_t u[] = {
            { .uri = "/", .method = HTTP_GET, .handler = h_root },
            { .uri = "/scan", .method = HTTP_GET, .handler = h_scan },
            { .uri = "/status", .method = HTTP_GET, .handler = h_status },
            { .uri = "/connect", .method = HTTP_POST, .handler = h_connect },
            { .uri = "/settings", .method = HTTP_POST, .handler = h_settings },
        };
        for (int i = 0; i < 5; i++) httpd_register_uri_handler(httpd, &u[i]);
        httpd_register_err_handler(httpd, HTTPD_404_NOT_FOUND, h_other);
    }
    portal = 1;
    portal_until = until;
}

static void portal_down(void)
{
    if (!portal) return;
    ESP_LOGI(TAG, "setup page closed");
    portal = 0;
    if (httpd) { httpd_stop(httpd); httpd = NULL; }
    if (dns) { stop_dns_server(dns); dns = NULL; }
    esp_wifi_set_mode(WIFI_MODE_STA);
}

/* ------------------------------------------------------------------ the WiFi's own task */

static void wifi_task(void *arg)
{
    if (!has_creds) {
        xSemaphoreTake(lock, portMAX_DELAY);
        do_scan();                                   /* the list is ready when the page opens */
        xSemaphoreGive(lock);
    }
    for (;;) {
        msg_t m;
        if (xQueueReceive(q, &m, pdMS_TO_TICKS(1000))) {
            switch (m.c) {
            case C_CONNECT:
                xSemaphoreTake(lock, portMAX_DELAY);
                fails = 0;
                reason = 0;
                st = NET_CONNECTING;
                esp_timer_stop(retry_t);
                ignore_leave = 1;
                esp_wifi_disconnect();
                vTaskDelay(pdMS_TO_TICKS(300));
                sta_config();
                esp_wifi_connect();
                xSemaphoreGive(lock);
                break;
            case C_RETRY:
                if (has_creds && st != NET_UP && !scanning) { st = NET_CONNECTING; esp_wifi_connect(); }
                break;
            case C_PORTAL_OPEN:
                portal_up(m.arg);
                break;
            case C_GOT_IP:
                if (!sntp_on) {                      /* the time, for the file dates on the card */
                    esp_sntp_config_t sc = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
                    esp_netif_sntp_init(&sc);
                    sntp_on = 1;
                }
                if (portal) {                        /* on the WiFi now: the page stays two more minutes */
                    int64_t t = esp_timer_get_time() + 120000000LL;
                    if (!portal_until || portal_until > t) portal_until = t;
                }
                break;
            }
        }
        if (portal && portal_until && esp_timer_get_time() > portal_until) {
            if (st == NET_UP) portal_down();
            else portal_until = 0;                   /* the WiFi does not work: keep the page open */
        }
    }
}

void wifi_portal_open(int minutes) { post(C_PORTAL_OPEN, minutes); }

void wifi_start(void)
{
    q = xQueueCreate(8, sizeof(msg_t));
    lock = xSemaphoreCreateMutex();
    load();
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    sta_if = esp_netif_create_default_wifi_sta();
    esp_netif_create_default_wifi_ap();
    esp_netif_set_hostname(sta_if, "error-dock");
    wifi_init_config_t ic = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&ic));
    esp_wifi_set_storage(WIFI_STORAGE_RAM);
    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_event, NULL);
    esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_event, NULL);
    const esp_timer_create_args_t ta = { .callback = on_retry, .name = "wifi retry" };
    esp_timer_create(&ta, &retry_t);
    esp_wifi_set_mode(WIFI_MODE_STA);
    if (has_creds) { sta_config(); st = NET_CONNECTING; }
    ESP_ERROR_CHECK(esp_wifi_start());
    esp_wifi_set_ps(WIFI_PS_NONE);                   /* full speed for the downloads; the dock is on a charger */
    if (!has_creds) portal_up(0);
    xTaskCreate(wifi_task, "wifi", 6144, NULL, 4, NULL);
    if (has_creds) ESP_LOGI(TAG, "joining %s", ssid);
    else ESP_LOGI(TAG, "no WiFi saved yet: setup page open");
}
