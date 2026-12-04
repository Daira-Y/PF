#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    DIAG_UNKNOWN = 0,
    DIAG_OK,
    DIAG_WARN,
    DIAG_ERROR,
} diag_level_t;

typedef struct {
    diag_level_t overall;
    uint32_t last_check_epoch;

    uint32_t heap_free;
    uint32_t heap_total;
    uint32_t heap_min;

    uint32_t nvs_used;
    uint32_t nvs_free;
    uint32_t nvs_total;
    uint32_t storage_total_bytes;
    uint32_t storage_used_bytes;

    bool wifi_connected;
    char wifi_ip[16];

    uint8_t sensors_total;
    uint8_t sensors_ok;
    bool sensors_pending;

    uint16_t errors_active;
    char last_error[64];
} diag_snapshot_t;

esp_err_t system_status_get(diag_snapshot_t *out);

#ifdef __cplusplus
}
#endif
