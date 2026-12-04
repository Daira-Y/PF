idf_component_register(
    SRCS "settings_ui.c"
    INCLUDE_DIRS "include"
    REQUIRES gui lvgl settings_store i18n theme_ui esp_system esp_app_format efuse esp_netif wifi_ui nvs_flash alarms_ui mqtt_link
)
