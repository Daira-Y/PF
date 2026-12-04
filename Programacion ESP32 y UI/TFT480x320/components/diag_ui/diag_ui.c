#include "diag_ui.h"

#include <stdio.h>
#include <string.h>

#include "clock_ui.h"
#include "lvgl.h"
#include "mqtt_link.h"
#include "screens.h"
#include "system_status.h"

static lv_timer_t *s_timer;
static bool s_active_prev;
static char s_last_overall[32];
static char s_last_mem[32];
static char s_last_mem_unit[48];
static char s_last_mqtt[32];
static char s_last_mqtt_detail[48];
static char s_last_sensors[32];
static char s_last_sensors_unit[48];
static char s_last_error[96];

static diag_level_t worst_level(diag_level_t a, diag_level_t b)
{
    if (a == DIAG_ERROR || b == DIAG_ERROR) {
        return DIAG_ERROR;
    }
    if (a == DIAG_WARN || b == DIAG_WARN) {
        return DIAG_WARN;
    }
    if (a == DIAG_OK && b == DIAG_OK) {
        return DIAG_OK;
    }
    if (a == DIAG_OK) {
        return DIAG_OK;
    }
    if (b == DIAG_OK) {
        return DIAG_OK;
    }
    return DIAG_UNKNOWN;
}

static diag_level_t mqtt_level(void)
{
    switch (mqtt_link_state()) {
    case MQTT_LINK_CONNECTED: return DIAG_OK;
    case MQTT_LINK_CONNECTING:
    case MQTT_LINK_RETRYING: return DIAG_WARN;
    case MQTT_LINK_ERROR: return DIAG_ERROR;
    case MQTT_LINK_DISABLED:
    default: return DIAG_UNKNOWN;
    }
}


static lv_color_t level_color(diag_level_t level)
{
    switch (level) {
    case DIAG_OK: return lv_color_hex(0x16a34a);
    case DIAG_WARN: return lv_color_hex(0xf59e0b);
    case DIAG_ERROR: return lv_color_hex(0xdc2626);
    default: return lv_color_hex(0x6b7280);
    }
}

static const char *level_text(diag_level_t level)
{
    switch (level) {
    case DIAG_OK: return "OK";
    case DIAG_WARN: return "Con advertencias";
    case DIAG_ERROR: return "Con errores";
    default: return "Sin datos";
    }
}

static void set_text_if_changed(lv_obj_t *obj, const char *text, char *cache, size_t cache_size)
{
    if (!obj || !text) {
        return;
    }
    if (strcmp(cache, text) != 0) {
        if (cache_size > 0) {
            size_t len = strlen(text);
            if (len >= cache_size) {
                len = cache_size - 1;
            }
            memcpy(cache, text, len);
            cache[len] = '\0';
        }
        lv_label_set_text(obj, text);
    }
}

static void set_color(lv_obj_t *obj, lv_color_t color)
{
    if (obj) {
        lv_obj_set_style_text_color(obj, color, LV_PART_MAIN | LV_STATE_DEFAULT);
    }
}

static bool active_screen(void)
{
    return objects.diagnostic && lv_scr_act() == objects.diagnostic;
}

static void update_diagnostic(void)
{
    diag_snapshot_t s;
    if (system_status_get(&s) != ESP_OK) {
        return;
    }

    char buf[96];

    diag_level_t mqtt = mqtt_level();
    diag_level_t overall = s.overall;
    if (mqtt != DIAG_UNKNOWN) {
        overall = worst_level(overall, mqtt);
    }

    snprintf(buf, sizeof(buf), "%s", level_text(overall));
    set_text_if_changed(objects.card_medition_8, buf, s_last_overall, sizeof(s_last_overall));
    set_color(objects.card_medition_8, level_color(overall));
    if (objects.led_statediagnostic) {
        lv_led_set_color(objects.led_statediagnostic, level_color(overall));
        lv_led_set_brightness(objects.led_statediagnostic, 255);
    }

    char mem_val[32];
    if (s.heap_total > 0) {
        unsigned pct = (unsigned)(((uint64_t)s.heap_free * 100ULL) / s.heap_total);
        snprintf(mem_val, sizeof(mem_val), "%u%% libre", pct);
    } else {
        snprintf(mem_val, sizeof(mem_val), "%u KB libres", (unsigned)(s.heap_free / 1024));
    }
    set_text_if_changed(objects.card_medition_14, mem_val, s_last_mem, sizeof(s_last_mem));
    snprintf(buf, sizeof(buf), "%u KB libres / %u KB min", (unsigned)(s.heap_free / 1024), (unsigned)(s.heap_min / 1024));
    set_text_if_changed(objects.card_unit_8, buf, s_last_mem_unit, sizeof(s_last_mem_unit));

    set_text_if_changed(objects.card_medition_15, mqtt_link_state_text(),
                        s_last_mqtt, sizeof(s_last_mqtt));
    if (mqtt == DIAG_UNKNOWN) {
        set_color(objects.card_medition_15, lv_color_hex(0x6b7280));
    } else {
        set_color(objects.card_medition_15, level_color(mqtt));
    }
    char mqtt_detail[48];
    mqtt_link_get_detail(mqtt_detail, sizeof(mqtt_detail));
    set_text_if_changed(objects.card_unit_10, mqtt_detail,
                        s_last_mqtt_detail, sizeof(s_last_mqtt_detail));

    char sensors_val[32];
    if (s.sensors_pending) {
        snprintf(sensors_val, sizeof(sensors_val), "Pendiente");
    } else {
        snprintf(sensors_val, sizeof(sensors_val), "%u / %u activos", s.sensors_ok, s.sensors_total);
    }
    set_text_if_changed(objects.card_medition_12, sensors_val, s_last_sensors, sizeof(s_last_sensors));
    set_text_if_changed(objects.card_unit_11,
                        s.sensors_pending ? "Sin datos de sensores" : "Todos responden",
                        s_last_sensors_unit, sizeof(s_last_sensors_unit));

    if (s.errors_active > 0) {
        snprintf(buf, sizeof(buf), "%u errores activos - %s", s.errors_active,
                 s.last_error[0] ? s.last_error : "Consulte eventos");
    } else if (overall == DIAG_OK) {
        snprintf(buf, sizeof(buf), "Sin errores activos - Consulte eventos para mas informacion");
    } else {
        /* La linea inferior debe ser coherente con el estado global que se
         * muestra arriba: si hay advertencia/error, no puede decir "sin
         * errores". */
        const char *detail = NULL;
        if (!s.wifi_connected) {
            detail = "Wi-Fi desconectado";
        } else if (mqtt == DIAG_ERROR) {
            detail = "MQTT con error";
        } else if (mqtt == DIAG_WARN) {
            detail = "MQTT reconectando";
        } else if (s.heap_total > 0 &&
                   (uint32_t)(((uint64_t)s.heap_free * 100ULL) / s.heap_total) < 10U) {
            detail = "Memoria baja";
        } else if (s.nvs_total > 0 &&
                   (uint32_t)(((uint64_t)s.nvs_free * 100ULL) / s.nvs_total) < 5U) {
            detail = "Almacenamiento bajo";
        } else {
            detail = "Consulte eventos";
        }
        snprintf(buf, sizeof(buf), "%s - %s", level_text(overall), detail);
    }
    set_text_if_changed(objects.card_medition_16, buf, s_last_error, sizeof(s_last_error));
    set_color(objects.card_medition_16, level_color(overall));
}

static void timer_cb(lv_timer_t *timer)
{
    (void)timer;
    bool active = active_screen();
    if (active) {
        update_diagnostic();
    }
    if (active && !s_active_prev) {
        update_diagnostic();
    }
    s_active_prev = active;
}

esp_err_t diag_ui_start(void)
{
    if (!objects.diagnostic || !objects.card_8 || !objects.card_9 ||
        !objects.card_11 || !objects.card_12) {
        return ESP_ERR_INVALID_STATE;
    }

    s_last_overall[0] = '\0';
    s_last_mem[0] = '\0';
    s_last_mem_unit[0] = '\0';
    s_last_mqtt[0] = '\0';
    s_last_mqtt_detail[0] = '\0';
    s_last_sensors[0] = '\0';
    s_last_sensors_unit[0] = '\0';
    s_last_error[0] = '\0';

    if (objects.card_parameter_11) {
        lv_label_set_text(objects.card_parameter_11, "MQTT");
    }

    update_diagnostic();
    s_timer = lv_timer_create(timer_cb, 1000, NULL);
    return s_timer ? ESP_OK : ESP_FAIL;
}
