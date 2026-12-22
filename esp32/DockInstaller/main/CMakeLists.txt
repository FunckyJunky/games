idf_component_register(SRCS "main.c" "led.c"
                       INCLUDE_DIRS "."
                       EMBED_FILES "game.opk"
                       REQUIRES usb usb_host_msc fatfs vfs esp_driver_rmt esp_driver_gpio)
# idf.py -DDOCK_BOARD=XIAO build  -> Seeed XIAO ESP32S3 (USER LED on GPIO21); default: ESP32-S3-DevKitC-1
if(DOCK_BOARD STREQUAL "XIAO")
    target_compile_definitions(${COMPONENT_LIB} PRIVATE DOCK_XIAO=1)
endif()
