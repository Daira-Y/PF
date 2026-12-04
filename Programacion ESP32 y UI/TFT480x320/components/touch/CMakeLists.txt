idf_component_register(
    SRCS "touch.c"
    INCLUDE_DIRS "include"
    REQUIRES display esp_lcd nvs_flash
)
