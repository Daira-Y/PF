#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define HISTORY_TEXT_MAX   48
#define HISTORY_NAME_MAX   32
#define HISTORY_ID_MAX     12
#define HISTORY_SAMPLES_MAX 240
#define HISTORY_EVENTS_MAX  120
#define HISTORY_ALARMS_MAX  120

/* Niveles compatibles con diag_level_t (UNKNOWN=0, OK=1, WARN=2, ERROR=3). */
#define HISTORY_LEVEL_INFO  1
#define HISTORY_LEVEL_WARN  2
#define HISTORY_LEVEL_ERROR 3

typedef struct {
    uint32_t epoch;
    uint8_t  sensor;
    bool     valid;
    float    value;
} history_sample_t;

typedef struct {
    uint32_t epoch;
    uint8_t  kind;
    uint8_t  level;
    int32_t  value;
    char     text[HISTORY_TEXT_MAX];
} history_event_t;

typedef struct {
    uint32_t epoch;
    uint8_t  sensor;
    uint8_t  prev_state;
    uint8_t  state;
    bool     valid;
    float    value;
    char     id[HISTORY_ID_MAX];
    char     name[HISTORY_NAME_MAX];
} history_alarm_t;

typedef struct {
    int8_t   sensor;       /* -1 = todos */
    uint32_t since_epoch;  /* 0 = todo */
} history_filter_t;

/** Monta storage (si puede), carga lo ultimo y arranca el escritor. Idempotente. */
esp_err_t history_init(void);

/** Registra una muestra real (no simulada). */
void history_record_sample(uint8_t sensor, float value, bool valid);

/** Registra un evento relevante. kind usa event_kind_t. */
void history_record_event(uint8_t kind, uint8_t level, const char *text, int32_t value);

/** Registra una transicion de alarma. */
void history_record_alarm(const char *id, const char *name, uint8_t sensor,
                          uint8_t prev_state, uint8_t state, float value,
                          bool valid, uint32_t epoch);

/** Registra advertencias/errores de diagnostico solo al cambiar de nivel. */
void history_note_diag(const char *source, int level, const char *text);

/* Consultas: devuelven el numero de registros copiados, del mas nuevo al mas viejo. */
size_t history_samples_query(const history_filter_t *filter, history_sample_t *out, size_t max);
size_t history_events_query(const history_filter_t *filter, history_event_t *out, size_t max);
size_t history_alarms_query(const history_filter_t *filter, history_alarm_t *out, size_t max);

uint32_t history_version(void);
bool history_storage_ready(void);

#ifdef __cplusplus
}
#endif
