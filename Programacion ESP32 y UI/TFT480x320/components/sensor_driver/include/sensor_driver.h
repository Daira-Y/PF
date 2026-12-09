#pragma once

#include <stdbool.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Sensores reales ADS1115 + DS18B20 (Sensores.txt, PCB rev 1.0).
 *  Alimenta sensor_hub_set_measurement(); no toca EEZ ni eventos. */

esp_err_t sensor_driver_start(void);
void sensor_driver_stop(void);

/* Calibracion persistente NVS. Las funciones leen la sonda estabilizada.
 * Devuelven ESP_OK o ESP_ERR_INVALID_ARG; la persistencia puede fallar
 * (ESP_ERR_NVS_*). Equivalentes a calibrar* del Sensores.txt. */
esp_err_t sensor_driver_cal_ph(float mv7, float ph7, float mv4, float ph4);
esp_err_t sensor_driver_cal_ec(float mv1413, float temp1413, float mv12880, float temp12880);
esp_err_t sensor_driver_cal_orp(float referencia_mv);
esp_err_t sensor_driver_cal_turbidez(float mv_claro, float mv_turbio);
esp_err_t sensor_driver_cal_temperatura(float referencia_c);

#ifdef __cplusplus
}
#endif
