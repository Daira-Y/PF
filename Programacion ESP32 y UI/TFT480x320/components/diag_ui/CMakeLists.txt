idf_component_register(
    SRCS "diag_ui.c"
    INCLUDE_DIRS "include"
    REQUIRES gui lvgl system_status clock_ui mqtt_link
)
