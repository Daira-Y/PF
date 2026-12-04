#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SENSOR_HUB_COUNT 6

typedef struct {
    const char *label;
    const char *unit;
    float value;
    uint8_t decimals;
    bool valid;
    bool has_sample;
    uint32_t updated_epoch;
    uint32_t updated_uptime_s;
} sensor_reading_t;

/** Deja los 6 sensores declarados como invalidos (sin hardware aun). */
esp_err_t sensor_hub_init(void);

uint8_t sensor_hub_count(void);
uint8_t sensor_hub_valid_count(void);

const sensor_reading_t *sensor_hub_get(uint8_t index);

/** Actualiza una lectura sin registrarla en el historial (simulacion/sistema).
 *  valid=false la marca como no disponible. */
void sensor_hub_set(uint8_t index, float value, bool valid);

/** Actualiza una muestra real: ademas la registra en el historial. */
void sensor_hub_set_measurement(uint8_t index, float value, bool valid);

#ifdef __cplusplus
}
#endif
