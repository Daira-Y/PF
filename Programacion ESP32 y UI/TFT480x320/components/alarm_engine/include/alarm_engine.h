#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "alarms.h"
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ALARM_STATE_UNKNOWN = 0,
    ALARM_STATE_OK,
    ALARM_STATE_PENDING_ON,
    ALARM_STATE_ACTIVE,
    ALARM_STATE_PENDING_OFF,
    ALARM_STATE_CLEARING,
    ALARM_STATE_INVALID,
} alarm_state_t;

typedef struct {
    char     id[ALARM_ID_MAX];
    uint8_t  sensor;
    uint8_t  prev_state;
    uint8_t  state;
    float    value;
    bool     valid;
    uint32_t epoch;
} alarm_change_t;

typedef struct {
    char     id[ALARM_ID_MAX];
    char     name[ALARM_NAME_MAX];
    uint8_t  sensor;
    uint8_t  severity;
    uint8_t  state;
    float    value;
    bool     valid;
    uint32_t epoch;
} alarm_active_t;

/** Arranca la tarea que evalua periodicamente las reglas. Idempotente. */
esp_err_t alarm_engine_start(void);

alarm_state_t alarm_engine_state_for(const char *id);
const char *alarm_state_name(alarm_state_t state);

/** Cola de transiciones de estado. timeout_ms = 0 no espera. */
bool alarm_engine_pop_change(alarm_change_t *out, uint32_t timeout_ms);

/** Alarmas confirmadas (ACTIVE o PENDING_OFF). */
size_t alarm_engine_active_count(void);
bool alarm_engine_get_active(size_t index, alarm_active_t *out);

/** La UI debe refrescarse cuando algun estado haya cambiado. */
bool alarm_engine_ui_dirty_take(void);

/** Marca la UI como pendiente de refresco (p. ej. tras un CRUD por MQTT). */
void alarm_engine_touch_ui(void);

#ifdef __cplusplus
}
#endif
