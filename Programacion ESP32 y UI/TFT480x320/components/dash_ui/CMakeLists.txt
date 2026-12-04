idf_component_register(
    SRCS "dash_ui.c"
    INCLUDE_DIRS "include"
    REQUIRES gui lvgl sensor_hub alarm_engine alarms history wifi_ui esp_timer
)
