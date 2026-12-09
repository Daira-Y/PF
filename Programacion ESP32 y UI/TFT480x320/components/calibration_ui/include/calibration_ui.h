#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Pantalla Calibration existente: instrucciones, estado, ultima calibracion.
 *  Calibracion interactiva un sensor a la vez; btn_calibration_next. */
esp_err_t calibration_ui_start(void);

#ifdef __cplusplus
}
#endif
