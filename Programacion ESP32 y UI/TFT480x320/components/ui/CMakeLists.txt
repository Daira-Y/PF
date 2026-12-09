idf_component_register(
    SRCS "lvgl_port.c" "ui_calibration.c"
    INCLUDE_DIRS "include"
    REQUIRES display touch gui wifi_ui clock_ui
             system_status diag_ui settings_store i18n theme_ui
             alarms alarms_ui settings_ui mqtt_link alarm_engine dash_ui sensor_driver calibration_ui
)
