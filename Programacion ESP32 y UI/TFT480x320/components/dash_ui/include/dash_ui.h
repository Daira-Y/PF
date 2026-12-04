#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Arranca los refrescos de Dashboard, Detalle e Historial. */
esp_err_t dash_ui_start(void);

/** Reaplica el estado del detalle despues de ui_tick(), para que el tick de
 * EEZ no haga alternar el dropdown ni la unidad seleccionada. */
void dash_ui_sync_details(void);

#ifdef __cplusplus
}
#endif
