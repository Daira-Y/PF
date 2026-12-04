idf_component_register(
    SRCS "wifi_ui.c"
    INCLUDE_DIRS "include"
    REQUIRES gui lvgl esp_wifi esp_netif esp_event nvs_flash esp_timer
)
