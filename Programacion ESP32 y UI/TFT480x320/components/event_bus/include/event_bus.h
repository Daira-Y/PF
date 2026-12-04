#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    EVENT_KIND_SYSTEM = 0,
    EVENT_KIND_WIFI,
    EVENT_KIND_MQTT,
    EVENT_KIND_SENSOR,
    EVENT_KIND_ALARM,
} event_kind_t;

typedef struct {
    event_kind_t kind;
    int32_t value;
    uint32_t epoch;
    char text[48];
} event_record_t;

/** Crea la cola interna de eventos. Idempotente. */
esp_err_t event_bus_init(void);

/** Encola un evento sin bloquear. Si la cola esta llena se descarta. */
esp_err_t event_bus_post(event_kind_t kind, int32_t value, const char *text);

/** Saca un evento. timeout_ms = 0 no espera. */
bool event_bus_pop(event_record_t *out, uint32_t timeout_ms);

/** Nombre corto en texto (para JSON). */
const char *event_kind_name(event_kind_t kind);

#ifdef __cplusplus
}
#endif
