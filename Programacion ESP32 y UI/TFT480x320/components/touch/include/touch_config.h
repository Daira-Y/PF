#pragma once

#include "display_config.h"
#include "driver/spi_master.h"

/* ==========================================================================
 *  Touch resistivo XPT2046  -  comparte el bus SPI con la pantalla
 * ========================================================================== */

/* Chip select propio del touch. CLK/DIN/DO son los mismos pines del display:
 *   T_CLK -> 12 (DISPLAY_PIN_SCK)
 *   T_DIN -> 11 (DISPLAY_PIN_MOSI)
 *   T_DO  -> 13 (DISPLAY_PIN_MISO)
 */
#define TOUCH_PIN_CS        40
#define TOUCH_SPI_HOST      SPI2_HOST          /* mismo bus que la pantalla */
#define TOUCH_SPI_CLOCK_HZ  (2 * 1000 * 1000)  /* el XPT2046 no pasa de 2.5 MHz */

/* Muestras que se promedian por eje (mas = mas estable, mas lento) */
#define TOUCH_SAMPLES       5

/* Umbral de presion (0..8190). Sube si se "auto-toca", baja si cuesta. */
#define TOUCH_Z_THRESHOLD   400

/* Calibracion por defecto (solo se usa si no hay nada guardado en NVS
 * y decides NO calibrar al arrancar). */
#define TOUCH_RAW_MIN       200
#define TOUCH_RAW_MAX       3900
#define TOUCH_DEFAULT_SWAP  0

/* NVS donde se guarda la calibracion */
#define TOUCH_NVS_NAMESPACE "touch"
#define TOUCH_NVS_KEY       "cal"
