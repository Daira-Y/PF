idf_component_register(
    SRCS "calibration_ui.c"
    INCLUDE_DIRS "include"
    REQUIRES lvgl gui sensor_driver esp_timer
)
