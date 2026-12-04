idf_component_register(
    SRCS "mqtt_link.c"
    INCLUDE_DIRS "include"
    REQUIRES mqtt json nvs_flash esp_wifi esp_event esp_timer
             wifi_ui event_bus sensor_hub alarms alarm_engine
)
