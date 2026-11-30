idf_component_register(
    SRCS "app_main.c" "ble_service.c" "sbp_uart_frame.c"
    INCLUDE_DIRS "."
    REQUIRES driver bt nvs_flash
)
