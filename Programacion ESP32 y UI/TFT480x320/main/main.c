#include "app_ui.h"
#include "display.h"
#include "history.h"
#include "touch.h"

#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"

static const char *TAG = "app";

/* 1 = al arrancar se muestrean 6 segundos de touch y se resume en el log.
 * Util para comprobar el cableado sin pasar por la UI. Ponlo a 0 cuando
 * ya no lo necesites. */
#define TOUCH_SELFTEST_ENABLE 0
#define TOUCH_SELFTEST_MS     6000

/* 1 = al arrancar se busca en que GPIO esta el T_DO/T_CS del XPT2046.
 * 0 = pines fijos de touch_config.h (T_DO=13, T_CS=40). */
#define TOUCH_AUTODETECT      0

static void touch_selftest(void)
{
#if TOUCH_SELFTEST_ENABLE
    ESP_LOGI(TAG, "Auto-test touch %d s: TOCA LA PANTALLA ahora", TOUCH_SELFTEST_MS / 1000);

    uint16_t max_z = 0;
    int touches = 0;
    int errors = 0;

    for (int i = 0; i < TOUCH_SELFTEST_MS / 50; i++) {
        touch_point_t p = {0};
        if (touch_read(&p) != ESP_OK) {
            errors++;
        } else {
            if (p.pressure > max_z) {
                max_z = p.pressure;
            }
            if (p.pressed) {
                touches++;
                ESP_LOGI(TAG, "  toque: raw=%4u,%4u z=%4u -> %3d,%3d",
                         (unsigned)p.raw_x, (unsigned)p.raw_y, (unsigned)p.pressure,
                         p.x, p.y);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }

    ESP_LOGI(TAG, "Auto-test fin: presion_max=%u umbral=400 lecturas_pulsadas=%d errores=%d",
             (unsigned)max_z, touches, errors);
#else
    touch_point_t p = {0};
    esp_err_t terr = touch_read(&p);
    ESP_LOGI(TAG, "Auto-test touch: err=%d pressed=%d raw=%u,%u z=%u", terr, p.pressed,
             (unsigned)p.raw_x, (unsigned)p.raw_y, (unsigned)p.pressure);
#endif
}

void app_main(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    /* Historial persistente: monta storage y recupera los ultimos 7 dias. */
    history_init();

    ESP_LOGI(TAG, "Iniciando pantalla ST7796S...");
    touch_bb_focus();
    touch_pin_probe();
    touch_bb_scan();
    if (TOUCH_AUTODETECT) {
        if (touch_autodetect()) {
            display_set_miso_pin(touch_get_miso());
            ESP_LOGW(TAG, "Touch autodetectado: DO=GPIO%d CS=GPIO%d",
                     touch_get_miso(), touch_get_cs());
        }
    }
    ESP_ERROR_CHECK(display_init());

    uint8_t lcd_id[3] = {0, 0, 0};
    esp_err_t id_err = display_read_lcd_id(lcd_id, sizeof(lcd_id));
    ESP_LOGI(TAG, "ID del LCD por MISO=GPIO%d: %02X %02X %02X (err=%s)",
             touch_get_miso(), lcd_id[0], lcd_id[1], lcd_id[2], esp_err_to_name(id_err));

    touch_raw_probe();

    ESP_LOGI(TAG, "Iniciando touch XPT2046...");
    ESP_ERROR_CHECK(touch_init());

    touch_selftest();

    ESP_LOGI(TAG, "Arrancando LVGL...");
    ESP_ERROR_CHECK(app_ui_start());

    ESP_LOGI(TAG, "Todo listo. Si mantienes pulsada la pantalla al reiniciar,");
    ESP_LOGI(TAG, "vuelve a abrir la calibracion del touch.");
}
