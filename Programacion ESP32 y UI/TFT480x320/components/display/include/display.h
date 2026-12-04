#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "esp_lcd_panel_ops.h"
#include "display_config.h"

/**
 * @brief Callback que se ejecuta cuando el SPI termina de enviar un bloque.
 *
 * Debe devolver true si se ha desbloqueado una tarea de mayor prioridad.
 */
typedef bool (*display_flush_done_cb_t)(void *user_ctx);

/** Inicializa el bus SPI, el panel ST7796 y deja el backlight encendido. */
esp_err_t display_init(void);

/** Handle del panel esp_lcd (por si necesitas comandos directos). */
esp_lcd_panel_handle_t display_panel(void);

/**
 * @brief Envia un rectangulo de pixeles RGB565.
 * @param x2,y2 coordenadas finales EXCLUSIVAS.
 */
esp_err_t display_flush(int x1, int y1, int x2, int y2, const void *pixels);

/** Registra el callback de fin de transferencia (lo usa el port de LVGL). */
void display_on_flush_done(display_flush_done_cb_t cb, void *user_ctx);

/** Enciende/apaga el backlight (no-op si DISPLAY_PIN_BL es -1). */
void display_backlight(bool on);

/**
 * @brief Cambia el pin MISO antes de display_init().
 *
 * El display no usa MISO (solo escribe), asi que este pin queda libre para
 * el touch. Permite autodetectar en que GPIO esta T_DO.
 */
void display_set_miso_pin(int pin);

/**
 * @brief Diagnostico: lee el ID del LCD (comando 0x04) por el pin MISO.
 *
 * Si en MISO hay un ST7796 devuelve algo como 00 77 96. Sirve para saber
 * que esta fisicamente conectado a la linea de datos.
 */
esp_err_t display_read_lcd_id(uint8_t *out, size_t len);

int display_width(void);
int display_height(void);
