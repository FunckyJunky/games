idf_component_register(SRCS "main.c" "led.c" "wifi.c" "net.c" "sync.c"
                       INCLUDE_DIRS "."
                       EMBED_TXTFILES "portal.html"
                       REQUIRES esp_driver_i2c usb usb_host_msc fatfs vfs esp_driver_rmt esp_driver_gpio esp_driver_ledc esp_wifi esp_netif
                                esp_event nvs_flash esp_http_server esp_http_client esp-tls mbedtls json esp_timer lwip dns_server)
# the board: XIAO (Seeed XIAO ESP32S3, the default) DEVKITC (ESP32-S3-DevKitC-1) or S3OLED (01Space ESP32-S3
# 0.42" OLED: also give sdkconfig.s3oled, see README.md)
if(NOT DEFINED DOCK_BOARD OR DOCK_BOARD STREQUAL "XIAO")
    target_compile_definitions(${COMPONENT_LIB} PRIVATE DOCK_XIAO=1)
elseif(DOCK_BOARD STREQUAL "S3OLED")
    target_compile_definitions(${COMPONENT_LIB} PRIVATE DOCK_S3OLED=1)
endif()
# every snprintf here is bounded on purpose (long names are cut, or skipped where a path must be whole)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-format-truncation)
