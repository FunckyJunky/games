/* main.c - FunKey dock game installer, on a Seeed XIAO ESP32S3 (build with
 * -DDOCK_BOARD=XIAO) or an ESP32-S3-DevKitC-1 (the default).
 *
 * The ESP32-S3 is the USB host. When a FunKey in MOUNT USB mode is plugged
 * into the micro-USB cable on GPIO19/20, it mounts the FunKey's card and
 * copies the game built into this firmware (main/game.opk, now BRICKS) to
 * Applications/<GAME_FILE>. To carry another game: replace main/game.opk
 * and change GAME_FILE and GAME_TITLE below.
 *
 * XIAO ESP32S3: GPIO19/20 only come out on the USB-C and on the D- and D+
 * test pads underneath. The FunKey's micro-USB cable: red -> 5V pin, black ->
 * GND, green -> D+ pad, white -> D- pad; the USB-C then only brings power (a
 * power-only cable from a charger). The 5V pin is the USB-C's VBUS, so the
 * FunKey gets its 5 V from there. The USER LED (GPIO21) shows:
 *   short blink every 2 s   waiting for the FunKey
 *   fast blinking           copying
 *   on                      done: press EJECT USB on the FunKey
 *   3 quick blinks, pause   something went wrong
 *
 * DevKitC-1, a cut micro-USB cable: red -> 5V, black -> G, green -> GPIO20
 * (D+), white -> GPIO19 (D-); power through its UART port, leave its USB port
 * empty. Its RGB LED: blue = waiting, yellow = copying, green = done, red = error.
 * The log goes to UART0 (the DevKitC's UART port; D6/D7 on the XIAO), 115200.
 */
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "esp_err.h"
#include "esp_intr_alloc.h"
#include "usb/usb_host.h"
#include "usb/msc_host.h"
#include "usb/msc_host_vfs.h"
#include "led.h"

static const char *TAG = "dock";

#define GAME_FILE  "bricks.opk"
#define GAME_TITLE "BRICKS"
#define MNT        "/fk"
#define APP_DIR    MNT "/Applications"
#define APP_FILE   APP_DIR "/" GAME_FILE

extern const uint8_t opk_start[] asm("_binary_game_opk_start");
extern const uint8_t opk_end[]   asm("_binary_game_opk_end");

typedef enum { ST_WAIT, ST_FOUND, ST_COPY, ST_DONE, ST_ERROR } state_t;
static volatile state_t state = ST_WAIT;

/* events for app_main: a USB device came or went (seen by our own USB host client,
 * so it works before the FunKey has a medium), or the MSC driver saw it go */
typedef enum { EV_NEW, EV_GONE, EV_MSC_GONE } ev_t;
typedef struct { ev_t ev; uint8_t address; usb_device_handle_t dev; } msg_t;
static QueueHandle_t q;
static usb_host_client_handle_t watch;

/* ---- LED: one pattern per state, readable on a one-colour LED too ---- */
static void led_task(void *arg)
{
    for (int t = 0;; t++) {
        int on = 0, k = t % 20;
        uint8_t r = 0, g = 0, b = 0;
        switch (state) {
        case ST_WAIT:  on = k < 3; b = 40; break;                          /* one blink every 2 s: no FunKey seen */
        case ST_FOUND: on = k < 2 || (k >= 4 && k < 6); r = 0; g = 20; b = 40; break;   /* two blinks: FunKey seen, waiting for MOUNT USB */
        case ST_COPY:  on = t % 2 == 0; r = 40; g = 30; break;             /* fast blinking */
        case ST_DONE:  on = 1; g = 40; break;                              /* on */
        case ST_ERROR: on = k < 6 && k % 2 == 0; r = 50; break;            /* 3 quick blinks, pause */
        }
        led_show(on, r, g, b);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

/* ---- USB ----------------------------------------------------------- */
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
    if (e->event == USB_HOST_CLIENT_EVENT_NEW_DEV) { m.ev = EV_NEW; m.address = e->new_dev.address; }
    else if (e->event == USB_HOST_CLIENT_EVENT_DEV_GONE) { m.ev = EV_GONE; m.dev = e->dev_gone.dev_hdl; }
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
    if (e->event != MSC_DEVICE_DISCONNECTED) return;     /* connections come from the watch client */
    msg_t m = { .ev = EV_MSC_GONE };
    xQueueSend(q, &m, portMAX_DELAY);
}

/* ---- copy ---------------------------------------------------------- */
static int same_file(const char *path, const uint8_t *data, size_t len)
{
    struct stat st;
    if (stat(path, &st) != 0 || (size_t)st.st_size != len) return 0;
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    static uint8_t buf[4096];
    size_t pos = 0, n;
    int same = 1;
    while (same && (n = fread(buf, 1, sizeof buf, f)) > 0) {
        if (pos + n > len || memcmp(buf, data + pos, n)) same = 0;
        pos += n;
    }
    fclose(f);
    return same && pos == len;
}

static esp_err_t copy_game(void)
{
    const size_t len = opk_end - opk_start;
    if (same_file(APP_FILE, opk_start, len)) {
        ESP_LOGI(TAG, GAME_FILE " is already on the FunKey");
        return ESP_OK;
    }
    if (mkdir(APP_DIR, 0775) != 0 && errno != EEXIST) {
        ESP_LOGE(TAG, "can't make the Applications folder (errno %d)", errno);
        return ESP_FAIL;
    }
    FILE *f = fopen(APP_FILE, "wb");
    if (!f) { ESP_LOGE(TAG, "can't create %s (errno %d)", APP_FILE, errno); return ESP_FAIL; }
    size_t done = 0;
    while (done < len) {
        size_t n = len - done > 4096 ? 4096 : len - done;
        if (fwrite(opk_start + done, 1, n, f) != n) { fclose(f); ESP_LOGE(TAG, "write failed (card full?)"); return ESP_FAIL; }
        done += n;
    }
    fflush(f);
    fsync(fileno(f));
    fclose(f);
    if (!same_file(APP_FILE, opk_start, len)) { ESP_LOGE(TAG, "the copy doesn't match, try again"); return ESP_FAIL; }
    ESP_LOGI(TAG, "copied " GAME_FILE " (%u bytes) to Applications/", (unsigned)len);
    return ESP_OK;
}

void app_main(void)
{
    led_init();
    q = xQueueCreate(8, sizeof(msg_t));
    xTaskCreate(led_task, "led", 2048, NULL, 2, NULL);

    xTaskCreatePinnedToCore(usb_host_task, "usb_host", 4096, xTaskGetCurrentTaskHandle(), 5, NULL, 0);
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(1000));
    xTaskCreatePinnedToCore(watch_task, "usb_watch", 3072, xTaskGetCurrentTaskHandle(), 4, NULL, 0);
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(1000));
    const msc_host_driver_config_t mcfg = {
        .create_backround_task = true,
        .task_priority = 5,
        .stack_size = 4096,
        .core_id = 0,
        .callback = msc_event,
    };
    ESP_ERROR_CHECK(msc_host_install(&mcfg));
    ESP_LOGI(TAG, GAME_TITLE " installer 1.3 ready (%u-byte OPK). Plug in the FunKey, then on it: MOUNT USB.",
             (unsigned)(opk_end - opk_start));

    uint8_t addr = 0;                       /* the FunKey's USB address, 0 = none */
    usb_device_handle_t seen = NULL;        /* our watch client's handle on it */
    msc_host_device_handle_t dev = NULL;
    msc_host_vfs_handle_t vfs = NULL;
    int tries = 0;
    for (;;) {
        msg_t m;
        if (xQueueReceive(q, &m, pdMS_TO_TICKS(addr && state == ST_FOUND ? 300 : 1000))) {
            if (m.ev == EV_NEW) {
                usb_device_desc_t const *d = NULL;
                addr = m.address; tries = 0;
                if (usb_host_device_open(watch, addr, &seen) == ESP_OK && usb_host_get_device_descriptor(seen, &d) == ESP_OK)
                    ESP_LOGI(TAG, "USB device %04x:%04x at address %d (the FunKey is 1d6b:0104)", d->idVendor, d->idProduct, addr);
                state = ST_FOUND;
                ESP_LOGI(TAG, "FunKey seen. On the FunKey: MOUNT USB (pocket.dos: Connect to a PC)");
            } else {                         /* EV_GONE or EV_MSC_GONE */
                if (vfs) { msc_host_vfs_unregister(vfs); vfs = NULL; }
                if (dev) { msc_host_uninstall_device(dev); dev = NULL; }
                if (m.ev == EV_GONE) {
                    if (seen) { usb_host_device_close(watch, seen); seen = NULL; }
                    addr = 0;
                    state = ST_WAIT;
                    ESP_LOGI(TAG, "FunKey unplugged");
                }
            }
            continue;
        }
        if (!addr || state != ST_FOUND) continue;
        /* the FunKey only has a drive once MOUNT USB is chosen: keep asking */
        if (msc_host_install_device(addr, &dev) != ESP_OK) {
            dev = NULL;
            if (++tries == 1) ESP_LOGI(TAG, "no drive yet: waiting for MOUNT USB on the FunKey");
            continue;
        }
        state = ST_COPY;
        msc_host_device_info_t info;
        if (msc_host_get_device_info(dev, &info) == ESP_OK)
            ESP_LOGI(TAG, "card: %lu sectors of %lu bytes", (unsigned long)info.sector_count, (unsigned long)info.sector_size);
        const esp_vfs_fat_mount_config_t mc = { .format_if_mount_failed = false, .max_files = 3, .allocation_unit_size = 0 };
        if (msc_host_vfs_register(dev, MNT, &mc, &vfs) != ESP_OK) {
            ESP_LOGE(TAG, "can't read the card's file system");
            vfs = NULL; state = ST_ERROR; continue;
        }
        esp_err_t r = copy_game();
        msc_host_vfs_unregister(vfs);      /* writes everything out before the FunKey ejects */
        vfs = NULL;
        state = r == ESP_OK ? ST_DONE : ST_ERROR;
        if (r == ESP_OK) ESP_LOGI(TAG, "done: choose EJECT USB on the FunKey, " GAME_TITLE " is in Applications");
    }
}
