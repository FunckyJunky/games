/* main.c - FunKey dock game installer, on an ESP32-S3-DevKitC-1.
 *
 * The ESP32-S3 is the USB host. When a FunKey in MOUNT USB mode is plugged
 * into the micro-USB cable on GPIO19/20, it mounts the FunKey's card and
 * copies the game built into this firmware (main/game.opk, now BRICKS) to
 * Applications/<GAME_FILE>. To carry another game: replace main/game.opk
 * and change GAME_FILE and GAME_TITLE below.
 *
 * Wiring (a cut micro-USB cable):
 *   red   -> 5V      (the FunKey needs 5 V before it will talk USB)
 *   black -> G
 *   green -> GPIO20  (D+)
 *   white -> GPIO19  (D-)
 * Power the board through its UART port (marked UART or COM). Leave its other
 * USB port (marked USB) empty: it is wired to the same GPIO19/20.
 *
 * The RGB LED shows what it is doing:
 *   blue, blinking   waiting for the FunKey
 *   yellow           copying
 *   green            done: press EJECT USB on the FunKey
 *   red, blinking    something went wrong (the log on the UART port says what)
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

typedef enum { ST_WAIT, ST_COPY, ST_DONE, ST_ERROR } state_t;
static volatile state_t state = ST_WAIT;

typedef struct { int connected; uint8_t address; msc_host_device_handle_t handle; } msg_t;
static QueueHandle_t q;

/* ---- LED ----------------------------------------------------------- */
static void led_task(void *arg)
{
    for (int t = 0;; t++) {
        switch (state) {
        case ST_WAIT:  if (t % 10 < 2) led_set(0, 0, 40); else led_set(0, 0, 0); break;
        case ST_COPY:  led_set(40, 30, 0); break;
        case ST_DONE:  led_set(0, 40, 0); break;
        case ST_ERROR: if (t % 4 < 2) led_set(50, 0, 0); else led_set(0, 0, 0); break;
        }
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

static void msc_event(const msc_host_event_t *e, void *arg)
{
    msg_t m = { 0 };
    if (e->event == MSC_DEVICE_CONNECTED) { m.connected = 1; m.address = e->device.address; }
    else if (e->event == MSC_DEVICE_DISCONNECTED) { m.connected = 0; m.handle = e->device.handle; }
    else return;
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
    q = xQueueCreate(4, sizeof(msg_t));
    xTaskCreate(led_task, "led", 2048, NULL, 2, NULL);

    xTaskCreatePinnedToCore(usb_host_task, "usb_host", 4096, xTaskGetCurrentTaskHandle(), 5, NULL, 0);
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(1000));
    const msc_host_driver_config_t mcfg = {
        .create_backround_task = true,
        .task_priority = 5,
        .stack_size = 4096,
        .core_id = 0,
        .callback = msc_event,
    };
    ESP_ERROR_CHECK(msc_host_install(&mcfg));
    ESP_LOGI(TAG, GAME_TITLE " installer ready (%u-byte OPK). On the FunKey: Menu -> MOUNT USB, then plug it in.",
             (unsigned)(opk_end - opk_start));

    msc_host_device_handle_t dev = NULL;
    msc_host_vfs_handle_t vfs = NULL;
    for (;;) {
        msg_t m;
        xQueueReceive(q, &m, portMAX_DELAY);
        if (m.connected) {
            ESP_LOGI(TAG, "FunKey found (USB address %d)", m.address);
            state = ST_COPY;
            if (msc_host_install_device(m.address, &dev) != ESP_OK) { ESP_LOGE(TAG, "can't open it as a USB drive"); state = ST_ERROR; continue; }
            msc_host_device_info_t info;
            if (msc_host_get_device_info(dev, &info) == ESP_OK)
                ESP_LOGI(TAG, "card: %lu sectors of %lu bytes", (unsigned long)info.sector_count, (unsigned long)info.sector_size);
            const esp_vfs_fat_mount_config_t mc = { .format_if_mount_failed = false, .max_files = 3, .allocation_unit_size = 0 };
            if (msc_host_vfs_register(dev, MNT, &mc, &vfs) != ESP_OK) {
                ESP_LOGE(TAG, "can't read the card's file system (is the FunKey in MOUNT USB?)");
                vfs = NULL; state = ST_ERROR; continue;
            }
            esp_err_t r = copy_game();
            msc_host_vfs_unregister(vfs);      /* writes everything out before the FunKey ejects */
            vfs = NULL;
            state = r == ESP_OK ? ST_DONE : ST_ERROR;
            if (r == ESP_OK) ESP_LOGI(TAG, "done: press EJECT USB on the FunKey, " GAME_TITLE " is in Applications");
        } else {
            ESP_LOGI(TAG, "FunKey unplugged");
            if (vfs) { msc_host_vfs_unregister(vfs); vfs = NULL; }
            if (dev) { msc_host_uninstall_device(dev); dev = NULL; }
            state = ST_WAIT;
        }
    }
}
