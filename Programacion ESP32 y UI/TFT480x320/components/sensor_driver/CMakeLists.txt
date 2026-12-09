idf_component_register(
    SRCS "sensor_driver.c"
    INCLUDE_DIRS "include"
    REQUIRES
        esp_driver_gpio
        esp_driver_i2c
        esp_driver_ledc
        esp_timer
        nvs_flash
        sensor_hub
        ds18b20
        onewire_bus
)
