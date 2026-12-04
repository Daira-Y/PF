#pragma once

#include <stdbool.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Arranca el reloj de la UI y engancha la fila "Fecha y hora".
 *
 * Debe llamarse desde la tarea de LVGL, despues de ui_init() y de
 * wifi_ui_start(), porque crea widgets y un lv_timer.
 */
esp_err_t clock_ui_start(void);

/** true si la hora del sistema es valida (NTP o ajuste manual). */
bool clock_ui_is_valid(void);

#ifdef __cplusplus
}
#endif
