#include "settings_store.h"

#include "nvs.h"
#include "nvs_flash.h"

#define NVS_NAMESPACE "settings"
#define KEY_LANG      "lang"
#define KEY_NIGHT     "night"
#define KEY_INTERVAL  "interval_s"

static app_lang_t s_lang = APP_LANG_ES;
static bool s_night;
static uint32_t s_interval = UPLOAD_15_MIN;

static nvs_handle_t open_rw(void)
{
    nvs_handle_t h;
    if (nvs_open(NVS_NAMESPACE, NVS_READWRITE, &h) != ESP_OK) {
        return 0;
    }
    return h;
}

static bool valid_interval(uint32_t seconds)
{
    switch (seconds) {
    case UPLOAD_15_MIN:
    case UPLOAD_30_MIN:
    case UPLOAD_1_HOUR:
    case UPLOAD_3_HOURS:
    case UPLOAD_6_HOURS:
    case UPLOAD_12_HOURS:
    case UPLOAD_1_DAY:
        return true;
    default:
        return false;
    }
}

esp_err_t settings_store_init(void)
{
    nvs_handle_t h;
    if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &h) == ESP_OK) {
        uint8_t u8 = 0;
        uint32_t u32 = 0;
        if (nvs_get_u8(h, KEY_LANG, &u8) == ESP_OK && u8 <= APP_LANG_EN) {
            s_lang = (app_lang_t)u8;
        }
        if (nvs_get_u8(h, KEY_NIGHT, &u8) == ESP_OK) {
            s_night = u8 != 0;
        }
        if (nvs_get_u32(h, KEY_INTERVAL, &u32) == ESP_OK && valid_interval(u32)) {
            s_interval = u32;
        }
        nvs_close(h);
    }
    return ESP_OK;
}

app_lang_t settings_get_lang(void)
{
    return s_lang;
}

esp_err_t settings_set_lang(app_lang_t lang)
{
    if (lang != APP_LANG_ES && lang != APP_LANG_EN) {
        return ESP_ERR_INVALID_ARG;
    }
    s_lang = lang;
    nvs_handle_t h = open_rw();
    if (!h) {
        return ESP_FAIL;
    }
    esp_err_t err = nvs_set_u8(h, KEY_LANG, (uint8_t)lang);
    if (err == ESP_OK) {
        err = nvs_commit(h);
    }
    nvs_close(h);
    return err;
}

bool settings_get_night(void)
{
    return s_night;
}

esp_err_t settings_set_night(bool night)
{
    s_night = night;
    nvs_handle_t h = open_rw();
    if (!h) {
        return ESP_FAIL;
    }
    esp_err_t err = nvs_set_u8(h, KEY_NIGHT, night ? 1 : 0);
    if (err == ESP_OK) {
        err = nvs_commit(h);
    }
    nvs_close(h);
    return err;
}

uint32_t settings_get_upload_interval_s(void)
{
    return s_interval;
}

esp_err_t settings_set_upload_interval_s(uint32_t seconds)
{
    if (!valid_interval(seconds)) {
        return ESP_ERR_INVALID_ARG;
    }
    s_interval = seconds;
    nvs_handle_t h = open_rw();
    if (!h) {
        return ESP_FAIL;
    }
    esp_err_t err = nvs_set_u32(h, KEY_INTERVAL, seconds);
    if (err == ESP_OK) {
        err = nvs_commit(h);
    }
    nvs_close(h);
    return err;
}
