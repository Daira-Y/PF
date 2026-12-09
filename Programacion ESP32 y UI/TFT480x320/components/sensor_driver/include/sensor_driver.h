#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Sensores reales ADS1115 + DS18B20 (Sensores.txt, PCB rev 1.0).
 *  Alimenta sensor_hub_set_measurement(); no toca EEZ ni eventos.
 *
 *  Ciclo hidraulico automatico (sin sensor de nivel):
 *    FILL 5 s: PUMP=ACT2/GPIO5 PWM 10%, VALVE=ACT1/GPIO4 OFF
 *    MEASURE 2 s provisional: PUMP OFF, VALVE OFF, leer todos; T invalido no bloquea
 *    DRAIN 5 s: PUMP OFF, VALVE ON
 *    WAIT 60 s provisional (ajustable): outputs OFF; repetir
 *  ACT_EN=GPIO15. Todo output inicia LOW; pump PWM duty=0; VALVE OFF;
 *  ACT_EN se habilita con outputs inactivos. ACTIVE-HIGH con pull-down hardware.
 *  ACT1/ACT2: pin1 +12V, pin2 retorno conmutado a GND; no output +12V por GPIO.
 *  Tiempos y PWM son provisionales; verificar pump, electrovalvula, tanque, hidraulica. */

esp_err_t sensor_driver_start(void);
void sensor_driver_stop(void);

/** WAIT despues de DRAIN antes del siguiente FILL.
 *  Por defecto 60000 ms (1 min); valores mayores para periodo definido.
 *  Con el ciclo en marcha se aplica cuando comience el siguiente WAIT;
 *  no acorta una espera WAIT que ya este en curso. */
void sensor_driver_set_wait_ms(uint32_t wait_ms);

/* Calibracion persistente NVS. La sonda debe estar estabilizada en el
 * estandar correspondiente. Las funciones leen la sonda actual; si el ciclo
 * hidraulico puede interferir, detenerlo/proteger el tanque antes de calibrar.
 * Devuelven ESP_OK o ESP_ERR_INVALID_ARG; la persistencia puede fallar
 * (ESP_ERR_NVS_*). Equivalentes a calibrar* del Sensores.txt. */

/* Consulta + pausa/reanuda para calibrar un sensor a la vez. */
bool sensor_driver_is_calibrated(uint8_t sensor);
uint32_t sensor_driver_calibration_epoch(uint8_t sensor);   /* UTC epoch; 0=no */
void sensor_driver_calibration_enter(void);                 /* outputs OFF; pausa ciclo */
void sensor_driver_calibration_leave(void);                 /* reanuda ciclo */

/* Lecturas raw para calibracion. */
esp_err_t sensor_driver_read_ph_mv(float *mv_module);
esp_err_t sensor_driver_read_ec_mv(float *mv_module);
esp_err_t sensor_driver_read_orp_mv(float *mv_module);
esp_err_t sensor_driver_read_turbidez_mv(float *mv_module);
esp_err_t sensor_driver_read_temperature_c(float *temperature_c);
esp_err_t sensor_driver_cal_ph(float mv7, float ph7, float mv4, float ph4);
esp_err_t sensor_driver_cal_ec(float mv1413, float temp1413, float mv12880, float temp12880);
esp_err_t sensor_driver_cal_orp(float referencia_mv);
esp_err_t sensor_driver_cal_turbidez(float mv_claro, float mv_turbio);
esp_err_t sensor_driver_cal_temperatura(float referencia_c);

#ifdef __cplusplus
}
#endif
