#include "sensor_hub.h"

#include <string.h>
#include <time.h>

#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "history.h"

static sensor_reading_t s_sensors[SENSOR_HUB_COUNT] = {
    { .label = "Turbidez",     .unit = "%",     .decimals = 1 },
    { .label = "pH",           .unit = "pH",    .decimals = 2 },
    { .label = "Conductividad",.unit = "mS/cm", .decimals = 2 },
    { .label = "Temperatura",  .unit = "C",     .decimals = 1 },
    { .label = "ORP",          .unit = "mV",    .decimals = 0 },
    { .label = "TDS",          .unit = "mg/L",  .decimals = 0 },
};

static SemaphoreHandle_t s_lock;

esp_err_t sensor_hub_init(void)
{
    if (!s_lock) {
        s_lock = xSemaphoreCreateMutex();
        if (!s_lock) {
            return ESP_ERR_NO_MEM;
        }
    }
    for (uint8_t i = 0; i < SENSOR_HUB_COUNT; i++) {
        s_sensors[i].value = 0.0f;
        s_sensors[i].valid = false;
        s_sensors[i].has_sample = false;
        s_sensors[i].updated_epoch = 0;
        s_sensors[i].updated_uptime_s = 0;
    }
    return ESP_OK;
}

uint8_t sensor_hub_count(void)
{
    return SENSOR_HUB_COUNT;
}

uint8_t sensor_hub_valid_count(void)
{
    uint8_t n = 0;
    for (uint8_t i = 0; i < SENSOR_HUB_COUNT; i++) {
        if (s_sensors[i].valid) {
            n++;
        }
    }
    return n;
}

const sensor_reading_t *sensor_hub_get(uint8_t index)
{
    if (index >= SENSOR_HUB_COUNT) {
        return NULL;
    }
    return &s_sensors[index];
}

static void set_reading(uint8_t index, float value, bool valid)
{
    if (index >= SENSOR_HUB_COUNT) {
        return;
    }
    if (s_lock) {
        xSemaphoreTake(s_lock, portMAX_DELAY);
    }
    s_sensors[index].value = value;
    s_sensors[index].valid = valid;
    s_sensors[index].has_sample = true;
    s_sensors[index].updated_epoch = (uint32_t)time(NULL);
    s_sensors[index].updated_uptime_s = (uint32_t)(esp_timer_get_time() / 1000000LL);
    if (s_lock) {
        xSemaphoreGive(s_lock);
    }
}

void sensor_hub_set(uint8_t index, float value, bool valid)
{
    set_reading(index, value, valid);
}

void sensor_hub_set_measurement(uint8_t index, float value, bool valid)
{
    set_reading(index, value, valid);
    history_record_sample(index, value, valid);
}
