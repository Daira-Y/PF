string(TIMESTAMP CLOCK_BUILD_EPOCH "%s" UTC)

idf_component_register(
    SRCS "clock_ui.c"
    INCLUDE_DIRS "include"
    REQUIRES gui lvgl wifi_ui esp_netif nvs_flash esp_timer theme_ui settings_store
)

# Hora UTC de compilacion: sirve para que, justo despues de flashear, el reloj
# arranque con una hora aproximada si NVS aun no tiene una hora valida.
target_compile_definitions(${COMPONENT_LIB} PRIVATE
    CLOCK_BUILD_EPOCH=${CLOCK_BUILD_EPOCH}
)
