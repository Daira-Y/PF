#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ALARM_SENSOR_COUNT 6
#define ALARM_MAX_RULES    24
#define ALARM_NAME_MAX     32
#define ALARM_ID_MAX       12   /* "al-000001" + NUL */

typedef enum {
    ALARM_COND_OUT_OF_RANGE = 0,
    ALARM_COND_ABOVE,
    ALARM_COND_BELOW,
    ALARM_COND_RAPID_CHANGE,
} alarm_condition_t;

typedef enum {
    ALARM_SEV_WARN = 0,
    ALARM_SEV_CRITICAL,
} alarm_severity_t;

typedef struct {
    char     id[ALARM_ID_MAX];   /* identificador persistente "al-000001" */
    uint8_t  sensor;
    uint8_t  condition;
    uint8_t  severity;
    bool     enabled;
    float    low;                /* umbral de disparo inferior */
    float    high;               /* umbral de disparo superior */
    float    clear_low;          /* umbral de despeje inferior (histéresis) */
    float    clear_high;         /* umbral de despeje superior (histéresis) */
    uint32_t delay_on_ms;        /* retardo para confirmar la alarma */
    uint32_t delay_off_ms;       /* retardo para confirmar el despeje */
    char     name[ALARM_NAME_MAX];
    uint32_t updated_epoch;
} alarm_rule_t;

typedef struct {
    const char *label;
    const char *unit;
    float physical_min;
    float physical_max;
    float default_low;
    float default_high;
    int decimals;
} alarm_sensor_info_t;

esp_err_t alarm_store_init(void);
size_t alarm_store_count(void);
size_t alarm_store_count_for_sensor(uint8_t sensor);
const alarm_rule_t *alarm_store_get(size_t index);
const alarm_rule_t *alarm_store_get_for_sensor(uint8_t sensor, size_t sensor_index);
esp_err_t alarm_store_add(const alarm_rule_t *rule, size_t *new_index);
esp_err_t alarm_store_update(size_t index, const alarm_rule_t *rule);
esp_err_t alarm_store_remove(size_t index);
esp_err_t alarm_store_set_enabled(size_t index, bool enabled);
esp_err_t alarm_store_reset_sensor_defaults(uint8_t sensor);
const alarm_sensor_info_t *alarm_sensor_info(uint8_t sensor);

/* Acceso seguro (copia) para tareas que no son la de la UI. */
esp_err_t alarm_store_copy(size_t index, alarm_rule_t *out);
const alarm_rule_t *alarm_store_get_by_id(const char *id);
bool alarm_store_contains(const char *id);
esp_err_t alarm_store_copy_by_id(const char *id, alarm_rule_t *out);
esp_err_t alarm_store_update_by_id(const char *id, const alarm_rule_t *rule);
esp_err_t alarm_store_remove_by_id(const char *id);
esp_err_t alarm_store_set_enabled_by_id(const char *id, bool enabled);

#ifdef __cplusplus
}
#endif
