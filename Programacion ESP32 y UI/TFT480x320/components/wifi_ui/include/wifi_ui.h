#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Arranca la logica WiFi y engancha los widgets de la pantalla WiFi.
 *
 * IMPORTANTE: debe llamarse desde la tarea de LVGL, despues de ui_init(),
 * porque crea un lv_timer y toca objetos de la UI.
 */
esp_err_t wifi_ui_start(void);

/** Fuerza un escaneo en el siguiente tick de la UI. */
void wifi_ui_scan(void);

/** Conecta a una red. Guarda SSID y contrasena en NVS. */
esp_err_t wifi_ui_connect(const char *ssid, const char *password);

/** Desconecta de la red actual sin borrar las credenciales guardadas. */
void wifi_ui_disconnect(void);

/**
 * @brief Desconecta y borra SSID/contrasena de NVS.
 *
 * Se usa con el boton "Desconectar": al reiniciar no se auto-conecta.
 * Debe llamarse desde la tarea de LVGL.
 */
void wifi_ui_forget(void);

/** true si hay conexion y IP asignada. */
bool wifi_ui_is_connected(void);

/**
 * @brief Copia la IP actual en buffer.
 * @return true si hay conexion, false si no.
 */
bool wifi_ui_get_ip(char *buffer, size_t buffer_size);

/** Texto para el label send_dates_state (ej. "Enviado", "Error"). */
void wifi_ui_set_send_status(const char *text);

/** Texto para el label lastdate_sendinfo_wifi (ej. "27/11/2026 10:18"). */
void wifi_ui_set_last_send_time(const char *text);

#ifdef __cplusplus
}
#endif
