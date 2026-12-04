#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    APP_LANG_ES = 0,
    APP_LANG_EN = 1,
} app_lang_t;

typedef enum {
    UPLOAD_15_MIN = 15 * 60,
    UPLOAD_30_MIN = 30 * 60,
    UPLOAD_1_HOUR = 60 * 60,
    UPLOAD_3_HOURS = 3 * 60 * 60,
    UPLOAD_6_HOURS = 6 * 60 * 60,
    UPLOAD_12_HOURS = 12 * 60 * 60,
    UPLOAD_1_DAY = 24 * 60 * 60,
} upload_interval_t;

esp_err_t settings_store_init(void);

app_lang_t settings_get_lang(void);
esp_err_t settings_set_lang(app_lang_t lang);

bool settings_get_night(void);
esp_err_t settings_set_night(bool night);

uint32_t settings_get_upload_interval_s(void);
esp_err_t settings_set_upload_interval_s(uint32_t seconds);

#ifdef __cplusplus
}
#endif
