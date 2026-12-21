idf_component_register(SRCS "main.c" "led.c"
                       INCLUDE_DIRS "."
                       EMBED_FILES "snake.opk"
                       REQUIRES usb usb_host_msc fatfs vfs esp_driver_rmt)
