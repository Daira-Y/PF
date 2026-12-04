#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "touch_config.h"

/** Calibracion: valor crudo del ADC en los bordes de la pantalla.
 *  x_min/x_max = raw cuando tocas en x=0 / x=DISPLAY_WIDTH-1 (puede ser
 *  x_min > x_max si el panel esta espejado). Igual para y. */
typedef struct {
    int16_t x_min;
    int16_t x_max;
    int16_t y_min;
    int16_t y_max;
    uint8_t swap_xy;
    uint8_t calibrated;
} touch_calibration_t;

/** Estado de un toque */
typedef struct {
    bool pressed;
    int16_t x;        /* coordenada de pantalla (px) */
    int16_t y;
    uint16_t raw_x;   /* valor crudo promediado (12 bits) */
    uint16_t raw_y;
    uint16_t pressure; /* Z calculado (0..8190) */
} touch_point_t;

/**
 * @brief Crea el dispositivo SPI del touch y carga la calibracion de NVS.
 * @note  display_init() debe haberse llamado antes (mismo bus SPI).
 */
esp_err_t touch_init(void);

/** Lee el panel: presion, crudos y coordenadas ya calibradas. */
esp_err_t touch_read(touch_point_t *point);

/** Ultimo toque leido (no vuelve a hablar con el SPI). */
void touch_get_last(touch_point_t *point);

/** true si hay calibracion guardada en NVS. */
bool touch_is_calibrated(void);

/**
 * @brief Diagnostico: lee Z1, Z2, X e Y crudos del XPT2046 sin filtrar.
 *
 * Cualquier puntero puede ser NULL. Sirve para ver en el log si el panel
 * responde y con que valores (Z1~0 y Z2~4095 = sin tocar).
 */
void touch_debug_read(uint16_t *z1, uint16_t *z2, uint16_t *x, uint16_t *y);

/**
 * @brief Diagnostico de cableado: mide MISO con pull-up y pull-down.
 *
 * Debe llamarse ANTES de display_init() (aun no hay bus SPI).
 */
void touch_pin_probe(void);

/**
 * @brief Diagnostico: prueba varios GPIO como CS del XPT2046.
 *
 * Debe llamarse DESPUES de display_init() (necesita el bus SPI).
 * Devuelve el primer pin que devuelva datos distintos de cero, o -1.
 */
int touch_scan_cs(void);

/**
 * @brief Diagnostico: mide el estado de varios GPIO (con pull-up y pull-down).
 *
 * Sirve para encontrar pines en corto a masa o ya ocupados. Debe llamarse
 * ANTES de display_init().
 */
void touch_pin_health(void);

/**
 * @brief Diagnostico: lectura SPI cruda del XPT2046 en una sola transaccion.
 *
 * Prueba modos SPI 0/1/3 y varias velocidades, ademas de un pull-up en DO.
 * Debe llamarse DESPUES de display_init() y ANTES de touch_init().
 * Devuelve true si alguna lectura parece valida (ni 0x000000 ni 0xFFFFFF).
 */
bool touch_raw_probe(void);

/**
 * @brief Bit-bang enfocado en los pines configurados, con valores crudos.
 *
 * Debe llamarse ANTES de display_init() y de touch_pin_probe().
 */
void touch_bb_focus(void);

/**
 * @brief Bit-bang: barre que GPIO hace de SCK y de MOSI del XPT2046.
 *
 * Debe llamarse ANTES de display_init(). Deja los pines en reset.
 */
bool touch_bb_scan(void);

/**
 * @brief Diagnostico de cableado: busca el XPT2046 probando combinaciones MISO x CS.
 *
 * Debe llamarse ANTES de display_init(): inicializa y libera el bus SPI
 * el mismo para cada combinacion. Si encuentra el patron tipico del chip
 * (Z1~0 y Z2~4095 sin tocar) guarda los pines y devuelve true.
 */
bool touch_autodetect(void);

/** Pin MISO (T_DO) en uso, resuelto por touch_autodetect(). */
int touch_get_miso(void);

/** Pin CS del touch en uso, resuelto por touch_autodetect(). */
int touch_get_cs(void);

/** Calibracion actual. */
const touch_calibration_t *touch_get_calibration(void);

/**
 * @brief Calcula, aplica y guarda la calibracion a partir de 2 puntos.
 *
 * @param x1,y1     coordenadas de pantalla del primer punto (ej. 60,60)
 * @param rx1,ry1   valores crudos medidos en ese punto
 * @param x2,y2     coordenadas de pantalla del segundo punto (ej. 420,260)
 * @param rx2,ry2   valores crudos medidos en ese punto
 *
 * Detecta automaticamente si los ejes estan cruzados y la direccion.
 */
esp_err_t touch_calibration_apply_points(int x1, int y1, uint16_t rx1, uint16_t ry1,
                                         int x2, int y2, uint16_t rx2, uint16_t ry2);

/** Borra la calibracion guardada (vuelve a los valores por defecto). */
esp_err_t touch_calibration_reset(void);
