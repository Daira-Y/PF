#include "system_status.h"

#include <string.h>
#include <time.h>

#include "esp_heap_caps.h"
#include "esp_system.h"
#include "history.h"
#include "nvs_flash.h"
#include "sensor_hub.h"
#include "wifi_ui.h"

#define SENSOR_COUNT 6

static diag_level_t worst(diag_level_t a, diag_level_t b)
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

esp_err_t system_status_get(diag_snapshot_t *out)
{
    if (!out) {
        return ESP_ERR_INVALID_ARG;
    }

    memset(out, 0, sizeof(*out));
    out->overall = DIAG_UNKNOWN;

    time_t now = time(NULL);
    out->last_check_epoch = now > 0 ? (uint32_t)now : 0;

    uint32_t caps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
    out->heap_total = (uint32_t)heap_caps_get_total_size(caps);
    out->heap_free = (uint32_t)esp_get_free_heap_size();
    out->heap_min = (uint32_t)esp_get_minimum_free_heap_size();

    nvs_stats_t nvs;
    if (nvs_get_stats(NULL, &nvs) == ESP_OK) {
        out->nvs_used = (uint32_t)nvs.used_entries;
        out->nvs_free = (uint32_t)nvs.free_entries;
        out->nvs_total = (uint32_t)nvs.total_entries;
        out->storage_used_bytes = out->nvs_used * 32U;
        out->storage_total_bytes = out->nvs_total * 32U;
    }

    out->wifi_connected = wifi_ui_is_connected();
    if (!wifi_ui_get_ip(out->wifi_ip, sizeof(out->wifi_ip))) {
        out->wifi_ip[0] = '\0';
    }

    /* Sensores reales: pendiente hasta la primera muestra; OK solo si valida. */
    out->sensors_total = sensor_hub_count();
    out->sensors_ok = sensor_hub_valid_count();
    out->sensors_pending = true;
    for (uint8_t i = 0; i < out->sensors_total; i++) {
        const sensor_reading_t *r = sensor_hub_get(i);
        if (r && r->has_sample) {
            out->sensors_pending = false;
            break;
        }
    }

    out->errors_active = 0;
    out->last_error[0] = '\0';

    diag_level_t mem_level = DIAG_OK;
    if (out->heap_total > 0) {
        uint32_t pct_free = (uint32_t)(((uint64_t)out->heap_free * 100ULL) / out->heap_total);
        if (pct_free < 10) {
            mem_level = DIAG_ERROR;
        } else if (pct_free < 20) {
            mem_level = DIAG_WARN;
        }
    }

    diag_level_t storage_level = DIAG_OK;
    if (out->nvs_total > 0) {
        uint32_t pct_free = (uint32_t)(((uint64_t)out->nvs_free * 100ULL) / out->nvs_total);
        if (pct_free < 5) {
            storage_level = DIAG_ERROR;
        } else if (pct_free < 15) {
            storage_level = DIAG_WARN;
        }
    }

    diag_level_t wifi_level = out->wifi_connected ? DIAG_OK : DIAG_WARN;

    out->overall = worst(DIAG_OK, mem_level);
    out->overall = worst(out->overall, storage_level);
    out->overall = worst(out->overall, wifi_level);
    /* Sensores pendientes no convierten el equipo en error. */
    if (out->sensors_total > 0 && !out->sensors_pending && out->sensors_ok == 0) {
        out->overall = worst(out->overall, DIAG_ERROR);
    }

    /* Historial: solo advertencias/errores y solo cuando cambia el nivel. */
    char note[80];
    if (mem_level != DIAG_OK && out->heap_total > 0) {
        unsigned pct = (unsigned)(((uint64_t)out->heap_free * 100ULL) / out->heap_total);
        snprintf(note, sizeof(note), "Memoria baja: %u%% libre", pct);
        history_note_diag("memoria", (int)mem_level, note);
    } else {
        history_note_diag("memoria", (int)mem_level, NULL);
    }
    if (storage_level != DIAG_OK && out->nvs_total > 0) {
        unsigned pct = (unsigned)(((uint64_t)out->nvs_free * 100ULL) / out->nvs_total);
        snprintf(note, sizeof(note), "NVS bajo: %u%% libre", pct);
        history_note_diag("nvs", (int)storage_level, note);
    } else {
        history_note_diag("nvs", (int)storage_level, NULL);
    }
    if (!out->wifi_connected) {
        history_note_diag("wifi", DIAG_WARN, "Wi-Fi desconectado");
    } else {
        snprintf(note, sizeof(note), "Wi-Fi conectado (%s)", out->wifi_ip[0] ? out->wifi_ip : "sin IP");
        history_note_diag("wifi", DIAG_OK, note);
    }
    if (!out->sensors_pending && out->sensors_ok == 0) {
        history_note_diag("sensores", DIAG_ERROR, "Sensores sin respuesta");
    } else {
        history_note_diag("sensores", DIAG_OK, NULL);
    }

    return ESP_OK;
}
