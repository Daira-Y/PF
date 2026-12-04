idf_component_register(
    SRCS "alarm_engine.c"
    INCLUDE_DIRS "include"
    REQUIRES alarms sensor_hub esp_timer history
)
