idf_component_register(
    SRCS "system_status.c"
    INCLUDE_DIRS "include"
    REQUIRES wifi_ui nvs_flash heap esp_system esp_netif history sensor_hub
)
