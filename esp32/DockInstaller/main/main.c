/* main.c - ERROR.SYNC DOCK 2.3 for a Seeed XIAO ESP32S3 (or an ESP32-S3-DevKitC-1, -DDOCK_BOARD=DEVKITC).
 *
 * The dock joins your WiFi, and when a FunKey S is plugged into its USB-C (with MOUNT USB chosen on the FunKey) it
 * syncs it with error.blue like error.sync on a PC does: the news (today's error.blue paper and the weather), the
 * apps of error.blue/funkey (new ones and updates) and a newer error.dos firmware (see sync.c). WiFi network,
 * password and what to sync are set on its setup page: join WiFi "ERROR-DOCK" with a phone (it is open when no WiFi
 * is saved, when the WiFi does not work, or for 10 minutes after holding the B button for 3 seconds).
 *
 * The yellow USER LED (led.h): fades in and out = setup page open; fast flicker = joining the WiFi; slow, slow, fast,
 * pause = on the WiFi, waiting; 2 short blinks = FunKey found, choose MOUNT USB; 3 fast 1 slow = syncing; on = done;
 * 5 very fast = something went wrong (tries again in a minute).
 *
 * Wiring (the XIAO, as on error.blue/dock/flash): the FunKey on the XIAO's USB-C through a USB-C to micro-USB cable,
 * 5 V from a charger on the 5V pin (through a Schottky diode) and GND. The log goes to UART0 (D6/D7), 115200.
 */
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <sys/time.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "esp_err.h"
#include "esp_intr_alloc.h"
#include "esp_timer.h"
#include "esp_netif_sntp.h"
#include "esp_vfs_fat.h"
#include "nvs_flash.h"
#include "driver/gpio.h"
#include "usb/usb_host.h"
#include "usb/msc_host.h"
#include "usb/msc_host_vfs.h"
#include "led.h"
#include "wifi.h"
#include "sync.h"
#include "cable.h"
#include "soc/usb_dwc_struct.h"
#include "soc/usb_wrap_struct.h"

static const char *TAG = "dock";
#define MNT        "/fk"
#define BTN_PIN    0                    /* the B (BOOT) button */
#define RESYNC_S   (30 * 60)            /* while the FunKey stays in MOUNT USB: look again every 30 minutes */
#define RETRY_S    60                   /* after something went wrong */

typedef enum { FK_NONE, FK_FOUND, FK_READY, FK_SYNC, FK_DONE, FK_ERROR } fk_t;
static volatile fk_t fk = FK_NONE;
static volatile int answered;           /* a USB device is there (the cable works) */
static volatile int gone;               /* the FunKey was unplugged: stop the sync */
static char now_txt[120], lines[3][128];

typedef enum { EV_NEW, EV_GONE, EV_MSC_GONE } ev_t;
typedef struct { ev_t ev; uint8_t address; } msg_t;
static QueueHandle_t q;
static usb_host_client_handle_t watch;

/* ------------------------------------------------------------------ the light */

static void show(void)
{
    net_state_t w = wifi_state();
    switch (fk) {
    case FK_SYNC: led_mode(LED_SYNC); return;
    case FK_DONE: led_mode(LED_DONE); return;
    case FK_ERROR: led_mode(LED_ERROR); return;
    case FK_FOUND: led_mode(LED_FUNKEY); return;
    default: break;
    }
    if (w == NET_UP) led_mode(LED_WIFI);
    else if (wifi_portal_is_open()) led_mode(LED_SETUP);
    else if (w == NET_CONNECTING) led_mode(LED_CONNECTING);
    else led_mode(LED_SETUP);
}

/* ------------------------------------------------------------------ the setup page's status */

static void json_str(char *out, int cap, int *n, const char *s)
{
    *n += snprintf(out + *n, cap - *n, "\"");
    for (; *s && *n < cap - 8; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\') *n += snprintf(out + *n, cap - *n, "\\%c", c);
        else if (c >= 0x20) out[(*n)++] = (char)c;
    }
    *n += snprintf(out + *n, cap - *n, "\"");
}

static void info(char *out, int cap)
{
    static const char *names[] = { "none", "found", "ready", "syncing", "synced", "error" };
    const char *txt = fk == FK_NONE ? "not plugged in" : fk == FK_FOUND ? "plugged in: choose MOUNT USB on it" :
                      fk == FK_READY ? (wifi_state() == NET_UP ? "ready" : "waiting for the WiFi") : now_txt;
    int n = snprintf(out, cap, "\"fk\":\"%s\",\"fktxt\":", names[fk]);
    json_str(out, cap, &n, txt);
    n += snprintf(out + n, cap - n, ",\"lines\":[");
    int first = 1;
    for (int i = 0; i < 3; i++) if (lines[i][0]) { if (!first) out[n++] = ','; json_str(out, cap, &n, lines[i]); first = 0; }
    snprintf(out + n, cap - n, "]");
}

/* ------------------------------------------------------------------ sync glue */

static long long free_space(void *arg)
{
    uint64_t total = 0, fr = 0;
    return esp_vfs_fat_info(MNT, &total, &fr) == ESP_OK ? (long long)fr : -1;
}

static void status(const char *line, void *arg)
{
    ESP_LOGI(TAG, "%s", line);
    if (fk == FK_SYNC) snprintf(now_txt, sizeof now_txt, "syncing: %s", line);
}

static int cancel(void *arg) { return gone; }

static int run_sync(msc_host_device_handle_t dev)
{
    msc_host_vfs_handle_t vfs = NULL;
    const esp_vfs_fat_mount_config_t mc = { .format_if_mount_failed = false, .max_files = 6, .allocation_unit_size = 0 };
    if (msc_host_vfs_register(dev, MNT, &mc, &vfs) != ESP_OK) {
        snprintf(lines[0], sizeof lines[0], "The FunKey's card could not be read");
        lines[1][0] = lines[2][0] = 0;
        return 0;
    }
    if (time(NULL) < 1700000000) esp_netif_sntp_sync_wait(pdMS_TO_TICKS(5000));   /* dates for the files */
    dock_settings_t ds;
    dock_settings(&ds);
    sync_cfg_t cfg = { .root = MNT, .base = "https://error.blue", .apps = ds.apps, .firmware = ds.firmware, .news = ds.news,
                       .free_space = free_space, .status = status, .cancel = cancel };
    static sync_result_t r;
    snprintf(now_txt, sizeof now_txt, "syncing with error.blue");
    sync_run(&cfg, &r);
    msc_host_vfs_unregister(vfs);                     /* everything written before the FunKey takes its card back */
    for (int i = 0; i < 3; i++) snprintf(lines[i], sizeof lines[i], "%s", r.line[i]);
    if (!r.ok && r.error[0] && !gone) {
        for (int i = 0; i < 3; i++) if (!lines[i][0]) { snprintf(lines[i], sizeof lines[i], "Went wrong: %.100s", r.error); break; }
    }
    snprintf(now_txt, sizeof now_txt, r.ok ? "synced: press A Done (or EJECT USB) on the FunKey" : "not all synced: tries again in a minute");
    ESP_LOGI(TAG, "sync %s, %lld bytes written", r.ok ? "done" : "NOT all", r.bytes);
    return r.ok;
}

/* ------------------------------------------------------------------ USB */

static void usb_host_task(void *arg)
{
    const usb_host_config_t cfg = { .intr_flags = ESP_INTR_FLAG_LEVEL1 };
    ESP_ERROR_CHECK(usb_host_install(&cfg));
    xTaskNotifyGive((TaskHandle_t)arg);
    for (;;) {
        uint32_t flags;
        usb_host_lib_handle_events(portMAX_DELAY, &flags);
        if (flags & USB_HOST_LIB_EVENT_FLAGS_NO_CLIENTS) usb_host_device_free_all();
    }
}

static void watch_cb(const usb_host_client_event_msg_t *e, void *arg)
{
    msg_t m = { 0 };
    if (e->event == USB_HOST_CLIENT_EVENT_NEW_DEV) { m.ev = EV_NEW; m.address = e->new_dev.address; answered = 1; }
    else if (e->event == USB_HOST_CLIENT_EVENT_DEV_GONE) { m.ev = EV_GONE; gone = 1; answered = 0; }
    else return;
    xQueueSend(q, &m, portMAX_DELAY);
}

static void watch_task(void *arg)
{
    const usb_host_client_config_t cfg = {
        .is_synchronous = false,
        .max_num_event_msg = 5,
        .async = { .client_event_callback = watch_cb, .callback_arg = NULL },
    };
    ESP_ERROR_CHECK(usb_host_client_register(&cfg, &watch));
    xTaskNotifyGive((TaskHandle_t)arg);
    for (;;) usb_host_client_handle_events(watch, portMAX_DELAY);
}

static void msc_event(const msc_host_event_t *e, void *arg)
{
    if (e->event != MSC_DEVICE_DISCONNECTED) return;
    gone = 1;
    msg_t m = { .ev = EV_MSC_GONE };
    xQueueSend(q, &m, portMAX_DELAY);
}

/* ------------------------------------------------------------------ the data wires: see cable.h */

static void cable_task(void *arg)
{
    cable_s c = { 0 };
    int up = 0, down = 0, tick = 0;
    USB_WRAP.otg_conf.exchg_pins = 0;
    USB_WRAP.otg_conf.exchg_pins_override = 1;
    for (;;) {
        int line = (int)USB_DWC.hprt_reg.prtlnsts;
        up += line & 1;
        down += line >> 1 & 1;
        if (cable_step(&c, line, answered)) {
            ESP_LOGI(TAG, "cable: a signal and no answer, so D+ and D- are %s now", c.swapped ? "swapped" : "as usual");
            usb_host_lib_set_root_port_power(false);
            vTaskDelay(pdMS_TO_TICKS(150));
            USB_WRAP.otg_conf.exchg_pins = (uint32_t)c.swapped;
            vTaskDelay(pdMS_TO_TICKS(150));
            usb_host_lib_set_root_port_power(true);
        }
        led_cable = c.v;
        led_swapped = c.swapped;
        if (++tick % 100 == 0) { ESP_LOGI(TAG, "cable: D+ up %d%%, D- up %d%%, state %d, swapped %d", up, down, c.v, c.swapped); up = down = 0; }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

/* ------------------------------------------------------------------ the B button: hold 3 s for the setup page */

static void button_task(void *arg)
{
    gpio_config_t g = { .pin_bit_mask = 1ULL << BTN_PIN, .mode = GPIO_MODE_INPUT, .pull_up_en = 1 };
    gpio_config(&g);
    int held = 0, test = 0;
    for (;;) {
        if (gpio_get_level(BTN_PIN) && held > 1 && held < 20) test = test ? 0 : 2400;       /* a tap: the cable test for 2 minutes, a tap again: off */
        if (test) test--;
        led_test = test > 0;
        held = gpio_get_level(BTN_PIN) == 0 ? held + 1 : 0;
        if (held == 60) { ESP_LOGI(TAG, "B held: setup page for 10 minutes"); wifi_portal_open(10); }
        show();
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

/* ------------------------------------------------------------------ */

void app_main(void)
{
    esp_err_t e = nvs_flash_init();
    if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) { nvs_flash_erase(); nvs_flash_init(); }
    led_init();
    q = xQueueCreate(8, sizeof(msg_t));
    wifi_set_info_cb(info);
    wifi_start();
    xTaskCreate(button_task, "button", 3072, NULL, 3, NULL);

    xTaskCreatePinnedToCore(usb_host_task, "usb_host", 4096, xTaskGetCurrentTaskHandle(), 5, NULL, 0);
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(1000));
    xTaskCreatePinnedToCore(watch_task, "usb_watch", 3072, xTaskGetCurrentTaskHandle(), 4, NULL, 0);
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(1000));
    const msc_host_driver_config_t mcfg = {
        .create_backround_task = true, .task_priority = 5, .stack_size = 4096, .core_id = 0, .callback = msc_event,
    };
    ESP_ERROR_CHECK(msc_host_install(&mcfg));
    xTaskCreate(cable_task, "cable", 3072, NULL, 3, NULL);
    ESP_LOGI(TAG, "ERROR.SYNC DOCK 2.3 ready");

    uint8_t addr = 0;                         /* the FunKey's USB address, 0 = none */
    msc_host_device_handle_t dev = NULL;      /* its drive, while MOUNT USB is on */
    int64_t next_sync = 0, next_try = 0, last_ok = -1;
    static uint8_t sector[4096];
    for (;;) {
        msg_t m;
        if (xQueueReceive(q, &m, pdMS_TO_TICKS(250))) {
            if (m.ev == EV_NEW) {
                addr = m.address;
                gone = 0;
                /* the FunKey comes back on the USB after A Done: that sync is still the last word */
                fk = last_ok >= 0 && esp_timer_get_time() - last_ok < 120000000LL ? FK_DONE : FK_FOUND;
                next_sync = next_try = 0;
                ESP_LOGI(TAG, "a USB device came (address %d): waiting for MOUNT USB", addr);
            } else {
                if (dev) { msc_host_uninstall_device(dev); dev = NULL; }
                if (m.ev == EV_GONE) { addr = 0; fk = FK_NONE; ESP_LOGI(TAG, "FunKey unplugged"); }
            }
            continue;
        }
        if (!addr) continue;
        int64_t now = esp_timer_get_time();
        if (!dev) {
            /* the FunKey's drive only appears after MOUNT USB: keep asking (each try waits up to 5 s) */
            if (now < next_try) continue;
            next_try = now + 1000000;
            if (msc_host_install_device(addr, &dev) != ESP_OK) { dev = NULL; continue; }
            msc_host_device_info_t di;
            if (msc_host_get_device_info(dev, &di) == ESP_OK)
                ESP_LOGI(TAG, "MOUNT USB: card of %lu sectors", (unsigned long)di.sector_count);
            fk = FK_READY;
            next_sync = now;                  /* a new MOUNT USB: sync now */
        }
        /* still in MOUNT USB? (after A Done the drive has no card any more) */
        if (fk == FK_DONE || fk == FK_ERROR) {
            if (now >= next_try) {
                next_try = now + 3000000;
                msc_host_device_info_t di;
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
                esp_err_t rd = msc_host_get_device_info(dev, &di) != ESP_OK || di.sector_size > sizeof sector ? ESP_FAIL :
                               msc_host_read_sector(dev, 0, sector, di.sector_size);
#pragma GCC diagnostic pop
                if (rd != ESP_OK) {
                    ESP_LOGI(TAG, "the FunKey took its card back");
                    msc_host_uninstall_device(dev);
                    dev = NULL;
                    next_try = now + 2000000;
                    if (fk == FK_ERROR) fk = FK_FOUND;
                    continue;
                }
            }
        }
        if (now < next_sync || wifi_state() != NET_UP) {
            if (fk == FK_ERROR && now >= next_sync) fk = FK_READY;     /* waiting for the WiFi to come back */
            continue;
        }
        dock_settings_t ds;
        dock_settings(&ds);
        if (!ds.apps && !ds.news && !ds.firmware) { fk = FK_DONE; next_sync = now + (int64_t)RESYNC_S * 1000000; continue; }
        fk = FK_SYNC;
        int ok = run_sync(dev);
        if (gone) continue;                   /* unplugged: the next message tidies up */
        fk = ok ? FK_DONE : FK_ERROR;
        if (ok) last_ok = esp_timer_get_time();
        next_sync = esp_timer_get_time() + (int64_t)(ok ? RESYNC_S : RETRY_S) * 1000000;
        next_try = esp_timer_get_time() + 3000000;
    }
}
