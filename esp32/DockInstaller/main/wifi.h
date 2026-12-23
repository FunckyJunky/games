/* wifi.h - the dock's WiFi: joins the network saved in NVS; the setup page (its own WiFi "ERROR-DOCK" with a
 * page that opens by itself on a phone) chooses the network, the password and what to sync. */
#pragma once

typedef enum { NET_NONE, NET_CONNECTING, NET_UP } net_state_t;

typedef struct { int apps, firmware, news; } dock_settings_t;

void wifi_start(void);                    /* after nvs_flash_init */
net_state_t wifi_state(void);
int wifi_portal_is_open(void);
void wifi_portal_open(int minutes);       /* the B button */
void dock_settings(dock_settings_t *out);

/* main.c fills in the FunKey and sync part of the page's status (a JSON object's members, no braces) */
void wifi_set_info_cb(void (*cb)(char *buf, int len));
