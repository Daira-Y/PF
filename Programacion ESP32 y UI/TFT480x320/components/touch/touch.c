#include "touch.h"

#include <stdlib.h>
#include <string.h>

#include "esp_check.h"
#include "esp_lcd_panel_io.h"
#include "esp_log.h"
#include "nvs.h"

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "touch";

/* Comandos del XPT2046 con el ADC siempre alimentado (PD1..PD0 = 01) */
#define XPT_CMD_X   0xD1   /* 1 101 0 0 01 : posicion X */
#define XPT_CMD_Y   0x91   /* 1 001 0 0 01 : posicion Y */
#define XPT_CMD_Z1  0xB1   /* 1 011 0 0 01 : Z1 */
#define XPT_CMD_Z2  0xC1   /* 1 100 0 0 01 : Z2 */

#define XPT_ADC_MAX 4096

static esp_lcd_panel_io_handle_t s_io;
static touch_calibration_t s_cal;
static touch_point_t s_last;

/* Pines efectivos: por defecto los de touch_config.h, pero touch_autodetect()
 * puede cambiarlos si encuentra el chip en otro sitio. */
static int s_miso_pin = DISPLAY_PIN_MISO;
static int s_cs_pin = TOUCH_PIN_CS;

int touch_get_miso(void)
{
    return s_miso_pin;
}

int touch_get_cs(void)
{
    return s_cs_pin;
}

/* ------------------------------------------------------------------------- */

static esp_err_t xpt_read_cmd(uint8_t cmd, uint16_t *value)
{
    uint8_t buf[2] = {0, 0};
    ESP_RETURN_ON_ERROR(esp_lcd_panel_io_rx_param(s_io, cmd, buf, sizeof(buf)),
                        TAG, "XPT2046 SPI");
    /* La respuesta de 12 bits viene desplazada 3 posiciones */
    *value = (uint16_t)(((buf[0] << 8) | buf[1]) >> 3);
    return ESP_OK;
}

static void map_raw(uint16_t raw_x, uint16_t raw_y, int16_t *px, int16_t *py)
{
    int32_t ax = s_cal.swap_xy ? raw_y : raw_x;
    int32_t ay = s_cal.swap_xy ? raw_x : raw_y;

    int32_t dx = (int32_t)s_cal.x_max - s_cal.x_min;
    int32_t dy = (int32_t)s_cal.y_max - s_cal.y_min;

    int32_t x = dx ? ((ax - s_cal.x_min) * (DISPLAY_WIDTH - 1) / dx) : 0;
    int32_t y = dy ? ((ay - s_cal.y_min) * (DISPLAY_HEIGHT - 1) / dy) : 0;

    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x > DISPLAY_WIDTH - 1) x = DISPLAY_WIDTH - 1;
    if (y > DISPLAY_HEIGHT - 1) y = DISPLAY_HEIGHT - 1;

    *px = (int16_t)x;
    *py = (int16_t)y;
}

/* ------------------------------------------------------------------------- */

static void load_defaults(void)
{
    s_cal.x_min = TOUCH_RAW_MIN;
    s_cal.x_max = TOUCH_RAW_MAX;
    s_cal.y_min = TOUCH_RAW_MIN;
    s_cal.y_max = TOUCH_RAW_MAX;
    s_cal.swap_xy = TOUCH_DEFAULT_SWAP;
    s_cal.calibrated = 0;
}

static esp_err_t calibration_load(void)
{
    load_defaults();

    nvs_handle_t nvs;
    esp_err_t err = nvs_open(TOUCH_NVS_NAMESPACE, NVS_READONLY, &nvs);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        return ESP_OK;
    }
    ESP_RETURN_ON_ERROR(err, TAG, "nvs_open");

    touch_calibration_t stored;
    size_t len = sizeof(stored);
    err = nvs_get_blob(nvs, TOUCH_NVS_KEY, &stored, &len);
    nvs_close(nvs);

    if (err == ESP_OK && len == sizeof(stored) && stored.calibrated) {
        s_cal = stored;
        ESP_LOGI(TAG, "Calibracion cargada: x[%d..%d] y[%d..%d] swap=%d",
                 s_cal.x_min, s_cal.x_max, s_cal.y_min, s_cal.y_max, s_cal.swap_xy);
    }
    return ESP_OK;
}

static esp_err_t calibration_store(void)
{
    nvs_handle_t nvs;
    ESP_RETURN_ON_ERROR(nvs_open(TOUCH_NVS_NAMESPACE, NVS_READWRITE, &nvs),
                        TAG, "nvs_open");
    esp_err_t err = nvs_set_blob(nvs, TOUCH_NVS_KEY, &s_cal, sizeof(s_cal));
    if (err == ESP_OK) {
        err = nvs_commit(nvs);
    }
    nvs_close(nvs);
    return err;
}

/* ------------------------------------------------------------------------- */
/*  Banco de pruebas crudo (sin esp_lcd, para comparar con Arduino)          */
/* ------------------------------------------------------------------------- */

static uint32_t raw_xfer(spi_device_handle_t dev, uint8_t cmd)
{
    uint8_t tx[3] = {cmd, 0x00, 0x00};
    uint8_t rx[3] = {0x00, 0x00, 0x00};
    spi_transaction_t t = {
        .length = 24, /* comando + 16 bits de datos en la MISMA transaccion */
        .tx_buffer = tx,
        .rx_buffer = rx,
    };
    esp_err_t e = spi_device_polling_transmit(dev, &t);
    if (e != ESP_OK) {
        ESP_LOGW(TAG, "  transferencia 0x%02X fallo: %s", cmd, esp_err_to_name(e));
        return 0xFFFFFFFFu;
    }
    return ((uint32_t)rx[1] << 8) | rx[2];
}

bool touch_raw_probe(void)
{
    static const struct {
        int hz;
        int mode;
    } tests[] = {
        {TOUCH_SPI_CLOCK_HZ, 0},
        {TOUCH_SPI_CLOCK_HZ, 1},
        {TOUCH_SPI_CLOCK_HZ, 3},
        {1000000, 0},
        {500000, 0},
    };
    const uint8_t cmds[4] = {XPT_CMD_Z1, XPT_CMD_Z2, XPT_CMD_X, XPT_CMD_Y};
    bool ok = false;

    ESP_LOGI(TAG, "SPI crudo: CS=%d DO=%d (comando+datos en una sola transaccion)",
             s_cs_pin, s_miso_pin);

    for (size_t i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
        spi_device_interface_config_t devcfg = {
            .clock_speed_hz = tests[i].hz,
            .mode = tests[i].mode,
            .spics_io_num = s_cs_pin,
            .queue_size = 1,
        };
        spi_device_handle_t dev = NULL;
        esp_err_t e = spi_bus_add_device(TOUCH_SPI_HOST, &devcfg, &dev);
        if (e != ESP_OK) {
            ESP_LOGW(TAG, "  %4d kHz modo %d: add_device fallo (%s)",
                     tests[i].hz / 1000, tests[i].mode, esp_err_to_name(e));
            continue;
        }

        uint32_t v[4];
        for (int k = 0; k < 4; k++) {
            v[k] = raw_xfer(dev, cmds[k]);
        }
        ESP_LOGI(TAG, "  %4d kHz modo %d: Z1=0x%06X Z2=0x%06X X=0x%06X Y=0x%06X",
                 tests[i].hz / 1000, tests[i].mode,
                 (unsigned)(v[0] & 0xFFFFFF), (unsigned)(v[1] & 0xFFFFFF),
                 (unsigned)(v[2] & 0xFFFFFF), (unsigned)(v[3] & 0xFFFFFF));

        for (int k = 0; k < 4; k++) {
            uint32_t r = v[k] & 0xFFFFFF;
            if (r != 0x000000 && r != 0xFFFFFF) {
                ok = true;
            }
        }

        spi_bus_remove_device(dev);
    }

    /* Segunda pasada con pull-up interno en DO: si la linea esta al aire se
     * vera 0x1FFF/0xFFFF; si algo la hunde, seguira a cero. */
    gpio_set_pull_mode(s_miso_pin, GPIO_PULLUP_ONLY);
    spi_device_interface_config_t up_cfg = {
        .clock_speed_hz = 1000000,
        .mode = 0,
        .spics_io_num = s_cs_pin,
        .queue_size = 1,
    };
    spi_device_handle_t up_dev = NULL;
    if (spi_bus_add_device(TOUCH_SPI_HOST, &up_cfg, &up_dev) == ESP_OK) {
        uint32_t u[4];
        for (int k = 0; k < 4; k++) {
            u[k] = raw_xfer(up_dev, cmds[k]);
        }
        ESP_LOGI(TAG, "  pull-up en DO: Z1=0x%06X Z2=0x%06X X=0x%06X Y=0x%06X",
                 (unsigned)(u[0] & 0xFFFFFF), (unsigned)(u[1] & 0xFFFFFF),
                 (unsigned)(u[2] & 0xFFFFFF), (unsigned)(u[3] & 0xFFFFFF));
        spi_bus_remove_device(up_dev);
    }
    gpio_set_pull_mode(s_miso_pin, GPIO_FLOATING);

    return ok;
}

/* ------------------------------------------------------------------------- */

esp_err_t touch_init(void)
{
    esp_lcd_panel_io_spi_config_t io_cfg = {
        .cs_gpio_num = s_cs_pin,
        .dc_gpio_num = -1,
        .pclk_hz = TOUCH_SPI_CLOCK_HZ,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
        .spi_mode = 0,
        .trans_queue_depth = 1,
    };
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)TOUCH_SPI_HOST,
                                                 &io_cfg, &s_io),
                        TAG, "touch io");

    ESP_RETURN_ON_ERROR(calibration_load(), TAG, "cargar calibracion");

    memset(&s_last, 0, sizeof(s_last));
    ESP_LOGI(TAG, "XPT2046 listo en CS=%d (%d kHz)", s_cs_pin,
             TOUCH_SPI_CLOCK_HZ / 1000);
    return ESP_OK;
}

/* ------------------------------------------------------------------------- */

esp_err_t touch_read(touch_point_t *point)
{
    uint16_t z1 = 0, z2 = 0;

    /* Presion: Z = Z1 + 4095 - Z2  (0 = sin tocar) */
    ESP_RETURN_ON_ERROR(xpt_read_cmd(XPT_CMD_Z1, &z1), TAG, "Z1");
    ESP_RETURN_ON_ERROR(xpt_read_cmd(XPT_CMD_Z2, &z2), TAG, "Z2");

    int32_t z = (int32_t)z1 + (XPT_ADC_MAX - 1) - (int32_t)z2;
    if (z < 0) {
        z = 0;
    }

    point->pressure = (uint16_t)z;
    point->pressed = (z >= TOUCH_Z_THRESHOLD);
    point->x = s_last.x;
    point->y = s_last.y;
    point->raw_x = s_last.raw_x;
    point->raw_y = s_last.raw_y;

    if (!point->pressed) {
        s_last = *point;
        return ESP_OK;
    }

    /* Primera lectura tras cambiar de canal: se descarta */
    uint16_t dummy;
    ESP_RETURN_ON_ERROR(xpt_read_cmd(XPT_CMD_X, &dummy), TAG, "X dump");

    int32_t sum_x = 0, sum_y = 0;
    int samples = 0;
    for (int i = 0; i < TOUCH_SAMPLES; i++) {
        uint16_t rx = 0, ry = 0;
        ESP_RETURN_ON_ERROR(xpt_read_cmd(XPT_CMD_X, &rx), TAG, "X");
        ESP_RETURN_ON_ERROR(xpt_read_cmd(XPT_CMD_Y, &ry), TAG, "Y");
        if (rx > 50 && rx < XPT_ADC_MAX - 50 && ry > 50 && ry < XPT_ADC_MAX - 50) {
            sum_x += rx;
            sum_y += ry;
            samples++;
        }
    }

    if (samples == 0) {
        point->pressed = false;
        point->pressure = 0;
        s_last = *point;
        return ESP_OK;
    }

    point->raw_x = (uint16_t)(sum_x / samples);
    point->raw_y = (uint16_t)(sum_y / samples);
    map_raw(point->raw_x, point->raw_y, &point->x, &point->y);

    s_last = *point;
    return ESP_OK;
}

void touch_get_last(touch_point_t *point)
{
    *point = s_last;
}

void touch_debug_read(uint16_t *z1, uint16_t *z2, uint16_t *x, uint16_t *y)
{
    uint16_t v = 0;
    if (z1) {
        xpt_read_cmd(XPT_CMD_Z1, &v);
        *z1 = v;
    }
    if (z2) {
        xpt_read_cmd(XPT_CMD_Z2, &v);
        *z2 = v;
    }
    if (x) {
        xpt_read_cmd(XPT_CMD_X, &v);
        *x = v;
    }
    if (y) {
        xpt_read_cmd(XPT_CMD_Y, &v);
        *y = v;
    }
}

/* ------------------------------------------------------------------------- */

static void bb_delay(void)
{
    for (volatile int i = 0; i < 30; i++) {
        /* ~1 us a 160 MHz */
    }
}

/* Lee 3 bytes del XPT2046 a mano (SCK ~100 kHz), sin driver ni DMA. */
static uint32_t bb_xfer(int cs, int sck, int mosi, int miso, uint8_t cmd)
{
    uint32_t v = 0;

    gpio_set_level(cs, 0);
    bb_delay();

    for (int i = 7; i >= 0; i--) {
        gpio_set_level(mosi, (cmd >> i) & 1);
        bb_delay();
        gpio_set_level(sck, 1);
        bb_delay();
        gpio_set_level(sck, 0);
        bb_delay();
    }

    for (int i = 0; i < 24; i++) {
        gpio_set_level(sck, 1);
        bb_delay();
        v = (v << 1) | (uint32_t)(gpio_get_level(miso) & 1);
        gpio_set_level(sck, 0);
        bb_delay();
    }

    gpio_set_level(cs, 1);
    bb_delay();
    return v;
}

bool touch_bb_scan(void)
{
    /* Candidatos: se incluyen los supuestos (12/11) primero. */
    static const int pins[] = {
        12, 11, 1, 3, 4, 5, 6, 7, 8, 9, 10, 15, 16, 17, 18, 38, 39, 41, 42, 47, 48,
    };

    gpio_config_t out = {
        .pin_bit_mask = 1ULL << s_cs_pin,
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_config(&out);
    gpio_set_level(s_cs_pin, 1);

    gpio_config_t in = {
        .pin_bit_mask = 1ULL << s_miso_pin,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    gpio_config(&in);

    ESP_LOGI(TAG, "Bit-bang: barriendo SCK x MOSI (CS=%d fijo, DO=%d fijo)...",
             s_cs_pin, s_miso_pin);

    int hits = 0;
    const size_t n = sizeof(pins) / sizeof(pins[0]);

    for (size_t a = 0; a < n; a++) {
        int sck = pins[a];
        for (size_t b = 0; b < n; b++) {
            int mosi = pins[b];
            if (sck == mosi || sck == s_cs_pin || sck == s_miso_pin ||
                mosi == s_cs_pin || mosi == s_miso_pin) {
                continue;
            }

            gpio_config_t o = {
                .pin_bit_mask = (1ULL << sck) | (1ULL << mosi),
                .mode = GPIO_MODE_OUTPUT,
            };
            if (gpio_config(&o) != ESP_OK) {
                continue;
            }
            gpio_set_level(sck, 0);
            gpio_set_level(mosi, 0);

            /* Tres lecturas: el chip real da valores estables. El ruido, no. */
            uint16_t z1[3];
            uint16_t z2[3];
            for (int k = 0; k < 3; k++) {
                z1[k] = (uint16_t)((bb_xfer(s_cs_pin, sck, mosi, s_miso_pin, XPT_CMD_Z1) >> 11) & 0xFFF);
                z2[k] = (uint16_t)((bb_xfer(s_cs_pin, sck, mosi, s_miso_pin, XPT_CMD_Z2) >> 11) & 0xFFF);
            }

            int z1_min = z1[0], z1_max = z1[0], z2_min = z2[0], z2_max = z2[0];
            for (int k = 1; k < 3; k++) {
                if (z1[k] < z1_min) z1_min = z1[k];
                if (z1[k] > z1_max) z1_max = z1[k];
                if (z2[k] < z2_min) z2_min = z2[k];
                if (z2[k] > z2_max) z2_max = z2[k];
            }

            bool stable = (z1_max - z1_min) < 80 && (z2_max - z2_min) < 80;
            if (!stable) {
                continue;
            }

            /* Firma del XPT2046 sin tocar: Z1 casi 0 y Z2 casi 4095. */
            if (z1_max > 400 || z2_min < 3400) {
                continue;
            }

            ESP_LOGW(TAG, "  >>> SCK=%2d MOSI=%2d -> Z1=%4u Z2=%4u (estable)",
                     sck, mosi, (unsigned)z1[0], (unsigned)z2[0]);
            hits++;
            if (hits >= 10) {
                goto done;
            }
        }
    }

done:
    for (size_t i = 0; i < n; i++) {
        gpio_reset_pin(pins[i]);
    }
    gpio_reset_pin(s_cs_pin);
    gpio_reset_pin(s_miso_pin);
    ESP_LOGI(TAG, "Bit-bang terminado: %d parejas SCK/MOSI validas", hits);
    return hits > 0;
}

static void bb_report(const char *label, int cs, int sck, int mosi, int miso, int pull)
{
    gpio_config_t o = {
        .pin_bit_mask = (1ULL << cs) | (1ULL << sck) | (1ULL << mosi),
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_config(&o);
    gpio_set_level(cs, 1);
    gpio_set_level(sck, 0);
    gpio_set_level(mosi, 0);

    gpio_config_t i = {
        .pin_bit_mask = 1ULL << miso,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = (pull > 0) ? GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE,
        .pull_down_en = (pull < 0) ? GPIO_PULLDOWN_ENABLE : GPIO_PULLDOWN_DISABLE,
    };
    gpio_config(&i);

    const uint8_t cmds[4] = {XPT_CMD_Z1, XPT_CMD_Z2, XPT_CMD_X, XPT_CMD_Y};
    const char *names[4] = {"Z1", "Z2", "X ", "Y "};

    for (int k = 0; k < 4; k++) {
        uint32_t a = bb_xfer(cs, sck, mosi, miso, cmds[k]) & 0xFFFFFF;
        uint32_t b = bb_xfer(cs, sck, mosi, miso, cmds[k]) & 0xFFFFFF;
        ESP_LOGI(TAG, "  %s %s: 0x%06X / 0x%06X  ->  %4u / %4u", label, names[k],
                 (unsigned)a, (unsigned)b, (unsigned)((a >> 11) & 0xFFF),
                 (unsigned)((b >> 11) & 0xFFF));
    }
}

void touch_bb_focus(void)
{
    ESP_LOGI(TAG, "Enfoque bit-bang: CS=%d SCK=%d MOSI=%d DO=%d",
             s_cs_pin, DISPLAY_PIN_SCK, DISPLAY_PIN_MOSI, s_miso_pin);

    bb_report("normal  ", s_cs_pin, DISPLAY_PIN_SCK, DISPLAY_PIN_MOSI, s_miso_pin, 0);
    bb_report("pull-up ", s_cs_pin, DISPLAY_PIN_SCK, DISPLAY_PIN_MOSI, s_miso_pin, +1);
    bb_report("pull-dn ", s_cs_pin, DISPLAY_PIN_SCK, DISPLAY_PIN_MOSI, s_miso_pin, -1);
    /* Por si T_CLK y T_DIN estan intercambiados */
    bb_report("swap clk", s_cs_pin, DISPLAY_PIN_MOSI, DISPLAY_PIN_SCK, s_miso_pin, +1);

    gpio_reset_pin(s_cs_pin);
    gpio_reset_pin(DISPLAY_PIN_SCK);
    gpio_reset_pin(DISPLAY_PIN_MOSI);
    gpio_reset_pin(s_miso_pin);
}

void touch_pin_health(void)
{
    static const int pins[] = {
        1, 3, 4, 5, 6, 7, 8, 9, 10, 13, 15, 16, 17, 18, 38, 39, 40, 41, 42, 47, 48,
    };

    ESP_LOGI(TAG, "Salud de GPIOs (up=1 = pin libre):");

    for (size_t i = 0; i < sizeof(pins) / sizeof(pins[0]); i++) {
        int pin = pins[i];

        gpio_config_t in = {
            .pin_bit_mask = 1ULL << pin,
            .mode = GPIO_MODE_INPUT,
            .pull_up_en = GPIO_PULLUP_ENABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
        };
        gpio_config(&in);
        vTaskDelay(pdMS_TO_TICKS(1));
        int up = gpio_get_level(pin);

        in.pull_up_en = GPIO_PULLUP_DISABLE;
        in.pull_down_en = GPIO_PULLDOWN_ENABLE;
        gpio_config(&in);
        vTaskDelay(pdMS_TO_TICKS(1));
        int dn = gpio_get_level(pin);

        gpio_reset_pin(pin);

        const char *st = (!up && !dn) ? "EN BAJO (corto / ocupado)"
                        : (up && !dn) ? "libre"
                        : (!up && dn) ? "en alto"
                                      : "extrano";
        ESP_LOGI(TAG, "  GPIO%2d: up=%d down=%d -> %s", pin, up, dn, st);
    }
}

void touch_pin_probe(void)
{
    gpio_config_t cfg = {
        .pin_bit_mask = 1ULL << DISPLAY_PIN_MISO,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
    };
    gpio_config(&cfg);
    vTaskDelay(pdMS_TO_TICKS(2));
    int up = gpio_get_level(DISPLAY_PIN_MISO);

    cfg.pull_up_en = GPIO_PULLUP_DISABLE;
    cfg.pull_down_en = GPIO_PULLDOWN_ENABLE;
    gpio_config(&cfg);
    vTaskDelay(pdMS_TO_TICKS(2));
    int down = gpio_get_level(DISPLAY_PIN_MISO);

    const char *diag;
    if (up && !down) {
        diag = "pin libre (nada lo esta sosteniendo)";
    } else if (!up && down) {
        diag = "sostenido en ALTO";
    } else if (!up && !down) {
        diag = "sostenido en BAJO -> corto a GND o MISO mal conectado";
    } else {
        diag = "con pull fuerte (posible divisor)";
    }

    ESP_LOGI(TAG, "MISO (GPIO%d): pull-up=%d pull-down=%d -> %s",
             DISPLAY_PIN_MISO, up, down, diag);

    /* Prueba de corto: forzamos la salida a 1 y leemos el pad. Si sigue a 0,
     * hay un corto a masa (o algo lo esta hundiendo con fuerza). */
    gpio_config_t out = {
        .pin_bit_mask = 1ULL << DISPLAY_PIN_MISO,
        .mode = GPIO_MODE_INPUT_OUTPUT, /* entrada habilitada para poder leer el pad */
    };
    gpio_config(&out);
    gpio_set_level(DISPLAY_PIN_MISO, 1);
    vTaskDelay(pdMS_TO_TICKS(2));
    int forced_hi = gpio_get_level(DISPLAY_PIN_MISO);
    gpio_set_level(DISPLAY_PIN_MISO, 0);
    vTaskDelay(pdMS_TO_TICKS(2));
    int forced_lo = gpio_get_level(DISPLAY_PIN_MISO);
    ESP_LOGI(TAG, "MISO forzado a 1 -> lee %d | forzado a 0 -> lee %d (%s)",
             forced_hi, forced_lo,
             forced_hi ? "no hay corto" : "CORTO A GND o linea dominada");

    /* Lectura bit-bang del XPT2046 (sin driver, sin DMA). */
    gpio_config_t bb_out = {
        .pin_bit_mask = (1ULL << DISPLAY_PIN_SCK) | (1ULL << DISPLAY_PIN_MOSI) | (1ULL << TOUCH_PIN_CS),
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_config(&bb_out);
    gpio_config_t bb_in = {
        .pin_bit_mask = 1ULL << DISPLAY_PIN_MISO,
        .mode = GPIO_MODE_INPUT,
    };
    gpio_config(&bb_in);
    gpio_set_level(DISPLAY_PIN_SCK, 0);
    gpio_set_level(DISPLAY_PIN_CS, 1);

    uint32_t bz1 = bb_xfer(TOUCH_PIN_CS, DISPLAY_PIN_SCK, DISPLAY_PIN_MOSI, DISPLAY_PIN_MISO, XPT_CMD_Z1);
    uint32_t bz2 = bb_xfer(TOUCH_PIN_CS, DISPLAY_PIN_SCK, DISPLAY_PIN_MOSI, DISPLAY_PIN_MISO, XPT_CMD_Z2);
    uint32_t bx = bb_xfer(TOUCH_PIN_CS, DISPLAY_PIN_SCK, DISPLAY_PIN_MOSI, DISPLAY_PIN_MISO, XPT_CMD_X);

    ESP_LOGI(TAG, "bit-bang CS=%d: Z1=0x%06x Z2=0x%06x X=0x%06x",
             TOUCH_PIN_CS, (unsigned)bz1, (unsigned)bz2, (unsigned)bx);

    gpio_reset_pin(DISPLAY_PIN_SCK);
    gpio_reset_pin(DISPLAY_PIN_MOSI);
    gpio_reset_pin(DISPLAY_PIN_MISO);
    gpio_reset_pin(TOUCH_PIN_CS);
}

int touch_scan_cs(void)
{
    static const int pins[] = {
        40, 1, 3, 4, 5, 6, 7, 8, 9, 10, 15, 16, 17, 18, 38, 39, 41, 42, 47, 48,
    };
    int found = -1;

    ESP_LOGI(TAG, "Escaneando CS candidatos del XPT2046...");

    for (size_t i = 0; i < sizeof(pins) / sizeof(pins[0]); i++) {
        int pin = pins[i];
        esp_lcd_panel_io_handle_t io = NULL;
        esp_lcd_panel_io_spi_config_t cfg = {
            .cs_gpio_num = pin,
            .dc_gpio_num = -1,
            .pclk_hz = TOUCH_SPI_CLOCK_HZ,
            .lcd_cmd_bits = 8,
            .lcd_param_bits = 8,
            .spi_mode = 0,
            .trans_queue_depth = 1,
        };
        if (esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)TOUCH_SPI_HOST, &cfg, &io) != ESP_OK) {
            continue;
        }

        const uint8_t cmds[4] = {XPT_CMD_Z1, XPT_CMD_Z2, XPT_CMD_X, XPT_CMD_Y};
        uint16_t v[4] = {0, 0, 0, 0};
        for (int k = 0; k < 4; k++) {
            uint8_t b[2] = {0, 0};
            esp_lcd_panel_io_rx_param(io, cmds[k], b, 2);
            v[k] = (uint16_t)(((b[0] << 8) | b[1]) >> 3);
        }
        esp_lcd_panel_io_del(io);

        if ((v[0] | v[1] | v[2] | v[3]) == 0) {
            continue; /* todo cero = nada conectado ahi, no ensuciamos el log */
        }

        ESP_LOGI(TAG, "CS %2d -> Z1=%4u Z2=%4u X=%4u Y=%4u  <-- RESPONDE",
                 pin, v[0], v[1], v[2], v[3]);
        if (found < 0) {
            found = pin;
        }
    }

    if (found < 0) {
        ESP_LOGW(TAG, "Ningun CS respondio: el problema esta en MISO/T_DO o en T_CLK/T_DIN");
    }
    return found;
}

/* ------------------------------------------------------------------------- */

bool touch_autodetect(void)
{
    static const int miso_pins[] = {
        13, 15, 16, 17, 18, 38, 39, 40, 41, 42, 47, 48, 1, 3, 4, 5, 6, 7, 8, 9, 10,
    };
    static const int cs_pins[] = {
        40, 15, 16, 17, 18, 38, 39, 41, 42, 47, 48, 1, 3, 4, 5, 6, 7, 8, 9, 10,
    };

    ESP_LOGI(TAG, "Buscando el XPT2046 (%u DO x %u CS)...",
             (unsigned)(sizeof(miso_pins) / sizeof(miso_pins[0])),
             (unsigned)(sizeof(cs_pins) / sizeof(cs_pins[0])));

    int found_miso = -1;
    int found_cs = -1;

    for (size_t m = 0; m < sizeof(miso_pins) / sizeof(miso_pins[0]) && found_miso < 0; m++) {
        int miso = miso_pins[m];

        spi_bus_config_t bus_cfg = {
            .sclk_io_num = DISPLAY_PIN_SCK,
            .mosi_io_num = DISPLAY_PIN_MOSI,
            .miso_io_num = miso,
            .quadwp_io_num = -1,
            .quadhd_io_num = -1,
            .max_transfer_sz = 4096,
        };
        if (spi_bus_initialize(TOUCH_SPI_HOST, &bus_cfg, SPI_DMA_CH_AUTO) != ESP_OK) {
            continue;
        }

        for (size_t c = 0; c < sizeof(cs_pins) / sizeof(cs_pins[0]); c++) {
            int cs = cs_pins[c];
            if (cs == miso) {
                continue;
            }

            esp_lcd_panel_io_handle_t io = NULL;
            esp_lcd_panel_io_spi_config_t cfg = {
                .cs_gpio_num = cs,
                .dc_gpio_num = -1,
                .pclk_hz = TOUCH_SPI_CLOCK_HZ,
                .lcd_cmd_bits = 8,
                .lcd_param_bits = 8,
                .spi_mode = 0,
                .trans_queue_depth = 1,
            };
            if (esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)TOUCH_SPI_HOST, &cfg, &io) != ESP_OK) {
                continue;
            }

            const uint8_t cmds[4] = {XPT_CMD_Z1, XPT_CMD_Z2, XPT_CMD_X, XPT_CMD_Y};
            uint16_t v[4] = {0, 0, 0, 0};
            for (int k = 0; k < 4; k++) {
                uint8_t b[2] = {0, 0};
                esp_lcd_panel_io_rx_param(io, cmds[k], b, 2);
                v[k] = (uint16_t)(((b[0] << 8) | b[1]) >> 3);
            }
            esp_lcd_panel_io_del(io);

            /* Patron real del XPT2046: DO nunca da 8191 (eso es linea al aire).
             * Sin tocar, Z1 ~ 0 y Z2 ~ 4095. Tocando, Z1 sube y Z2 baja. */
            if (v[0] == 8191 || v[1] == 8191) {
                continue;
            }
            bool plausible = (v[1] >= 3600 && v[0] <= 600) || (v[0] >= 500 && v[1] <= 3500);
            if (!plausible) {
                continue;
            }

            ESP_LOGW(TAG, ">>> XPT2046 encontrado: DO=GPIO%d  CS=GPIO%d  (Z1=%4u Z2=%4u)",
                     miso, cs, v[0], v[1]);
            found_miso = miso;
            found_cs = cs;
            break;
        }

        spi_bus_free(TOUCH_SPI_HOST);
    }

    if (found_miso < 0) {
        ESP_LOGE(TAG, "NADA responde. El XPT2046 no esta conectado o no tiene alimentacion.");
        return false;
    }

    s_miso_pin = found_miso;
    s_cs_pin = found_cs;
    return true;
}

bool touch_is_calibrated(void)
{
    return s_cal.calibrated != 0;
}

const touch_calibration_t *touch_get_calibration(void)
{
    return &s_cal;
}

/* ------------------------------------------------------------------------- */

esp_err_t touch_calibration_apply_points(int x1, int y1, uint16_t rx1, uint16_t ry1,
                                         int x2, int y2, uint16_t rx2, uint16_t ry2)
{
    int dxr = (int)rx2 - (int)rx1;
    int dyr = (int)ry2 - (int)ry1;
    int dxs = x2 - x1;
    int dys = y2 - y1;

    ESP_RETURN_ON_FALSE(dxs != 0 && dys != 0, ESP_ERR_INVALID_ARG, TAG, "puntos iguales");
    ESP_RETURN_ON_FALSE(abs(dxr) > 100 || abs(dyr) > 100, ESP_ERR_INVALID_ARG, TAG,
                        "muestras demasiado parecidas");

    /* Si el eje horizontal de la pantalla se mueve mas en el raw Y que en el
     * raw X, el panel tiene los ejes cruzados. */
    bool swap = abs(dxr) < abs(dyr);

    int ax1 = swap ? (int)ry1 : (int)rx1;
    int ax2 = swap ? (int)ry2 : (int)rx2;
    int ay1 = swap ? (int)rx1 : (int)ry1;
    int ay2 = swap ? (int)rx2 : (int)ry2;
    int adx = ax2 - ax1;
    int ady = ay2 - ay1;

    touch_calibration_t cal;
    cal.swap_xy = swap ? 1 : 0;
    cal.calibrated = 1;

    /* Extrapola el raw hasta los bordes de la pantalla */
    cal.x_min = (int16_t)(ax1 + (0 - x1) * adx / dxs);
    cal.x_max = (int16_t)(ax1 + ((DISPLAY_WIDTH - 1) - x1) * adx / dxs);
    cal.y_min = (int16_t)(ay1 + (0 - y1) * ady / dys);
    cal.y_max = (int16_t)(ay1 + ((DISPLAY_HEIGHT - 1) - y1) * ady / dys);

    ESP_RETURN_ON_FALSE(abs(cal.x_max - cal.x_min) > 500 && abs(cal.y_max - cal.y_min) > 500,
                        ESP_ERR_INVALID_ARG, TAG, "calibracion fuera de rango (repitela)");

    s_cal = cal;
    ESP_RETURN_ON_ERROR(calibration_store(), TAG, "guardar calibracion");

    ESP_LOGI(TAG, "Calibrado: x[%d..%d] y[%d..%d] swap=%d",
             s_cal.x_min, s_cal.x_max, s_cal.y_min, s_cal.y_max, s_cal.swap_xy);
    return ESP_OK;
}

esp_err_t touch_calibration_reset(void)
{
    nvs_handle_t nvs;
    esp_err_t err = nvs_open(TOUCH_NVS_NAMESPACE, NVS_READWRITE, &nvs);
    if (err == ESP_OK) {
        nvs_erase_key(nvs, TOUCH_NVS_KEY);
        nvs_commit(nvs);
        nvs_close(nvs);
    }
    load_defaults();
    ESP_LOGW(TAG, "Calibracion borrada");
    return ESP_OK;
}
