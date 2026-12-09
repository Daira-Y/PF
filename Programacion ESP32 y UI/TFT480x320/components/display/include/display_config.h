#pragma once

#include "driver/spi_master.h"
#include "hal/lcd_types.h"

/* ==========================================================================
 *  TFT 4.0" 480x320  -  ST7796S por SPI
 *  Todos los ajustes "de hardware" viven en este archivo.
 * ========================================================================== */

/* ------------------------------ Pines ------------------------------------ */
#define DISPLAY_PIN_SCK     12
#define DISPLAY_PIN_MOSI    11
#define DISPLAY_PIN_MISO    13   /* solo lo usa el touch (T_DO) */
#define DISPLAY_PIN_CS      14
#define DISPLAY_PIN_DC      21
#define DISPLAY_PIN_RST      2
#define DISPLAY_PIN_BL      (-1) /* LED cableado a 3V3: sin control de brillo */

/* Nivel que enciende el backlight (solo si DISPLAY_PIN_BL >= 0) */
#define DISPLAY_BL_ON_LEVEL 1

/* ------------------------------- SPI ------------------------------------ */
#define DISPLAY_SPI_HOST    SPI2_HOST   /* compartido con el touch */
#define DISPLAY_SPI_CLOCK_HZ (40 * 1000 * 1000)  /* si hay ruido, baja a 20 MHz */
#define DISPLAY_SPI_MODE    0

/* Lineas que se envian por transaccion (buffer parcial de LVGL).
 * 20 lineas = 480*20*2 = 19.2 KB por buffer. */
#define DISPLAY_BUF_LINES   20

/* -------------------- Panel / orientacion / color ----------------------- */
/* Resolucion nativa del panel (vertical, tal como sale de fabrica) */
#define DISPLAY_NATIVE_WIDTH   320
#define DISPLAY_NATIVE_HEIGHT  480

/* 1 = apaisado 480x320 (como lo quieres), 0 = vertical 320x480 */
#define DISPLAY_SWAP_XY        1
#define DISPLAY_MIRROR_X       0
#define DISPLAY_MIRROR_Y       0

/* Colores invertidos? cambia a 1 si ves el negativo de la imagen */
#define DISPLAY_INVERT_COLOR   0

/* Orden de subpixeles. Si el rojo y el azul salen cambiados, usa _RGB */
#define DISPLAY_RGB_ORDER      LCD_RGB_ELEMENT_ORDER_BGR

/* Desplazamiento del area visible (0 para la mayoria de modulos) */
#define DISPLAY_GAP_X          0
#define DISPLAY_GAP_Y          0

/* Resolucion logica (ya con la rotacion aplicada) */
#if DISPLAY_SWAP_XY
#define DISPLAY_WIDTH   DISPLAY_NATIVE_HEIGHT
#define DISPLAY_HEIGHT  DISPLAY_NATIVE_WIDTH
#else
#define DISPLAY_WIDTH   DISPLAY_NATIVE_WIDTH
#define DISPLAY_HEIGHT  DISPLAY_NATIVE_HEIGHT
#endif
