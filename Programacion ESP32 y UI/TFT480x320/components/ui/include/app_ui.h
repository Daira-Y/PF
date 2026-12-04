#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

/**
 * @brief Arranca LVGL, registra pantalla + touch y muestra la UI de prueba.
 *
 * Debe llamarse despues de display_init() y touch_init().
 * Si el touch no esta calibrado (o lo mantienes pulsado al arrancar),
 * lanza primero la pantalla de calibracion de 2 puntos.
 */
esp_err_t app_ui_start(void);

/** Toma el mutex de LVGL. Usalo si tocas objetos desde otra tarea. */
bool app_ui_lock(uint32_t timeout_ms);
void app_ui_unlock(void);

/** Numero de frames dibujados desde la ultima llamada (para medir FPS). */
uint32_t app_ui_take_frames(void);
