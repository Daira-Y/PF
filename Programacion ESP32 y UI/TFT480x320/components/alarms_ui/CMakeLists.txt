idf_component_register(
    SRCS "alarms_ui.c"
    INCLUDE_DIRS "include"
    REQUIRES gui lvgl alarms i18n alarm_engine
)
