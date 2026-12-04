#include "alarms.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "nvs.h"
#include "nvs_flash.h"

#define NVS_NAMESPACE "alarms"
#define KEY_CFG       "cfg"
#define CFG_MAGIC     0xA1A2A3A4U
#define CFG_VERSION   2

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t count;
    uint32_t next_id;
    alarm_rule_t rules[ALARM_MAX_RULES];
    uint32_t crc;
} alarm_blob_t;

static alarm_rule_t s_rules[ALARM_MAX_RULES];
static size_t s_count;
static uint32_t s_next_id = 1;
static SemaphoreHandle_t s_lock;

static const alarm_sensor_info_t s_sensors[ALARM_SENSOR_COUNT] = {
    { "Turbidez",     "NTU",     0.0f,   100.0f,  0.0f,  5.0f,   2 },
    { "pH",           "pH",      0.0f,    14.0f,  6.5f,  8.5f,   2 },
    { "Conductividad","uS/cm",   0.0f, 5000.0f, 200.0f, 800.0f, 0 },
    { "Temperatura",  "C",       0.0f,   100.0f, 15.0f, 30.0f,  1 },
    { "ORP",          "mV",   -500.0f,  1000.0f, 200.0f,600.0f, 0 },
    { "TDS",          "ppm",     0.0f, 5000.0f,  0.0f, 500.0f, 0 },
};

static void lock(void)
{
    if (s_lock) {
        xSemaphoreTake(s_lock, portMAX_DELAY);
    }
}

static void unlock(void)
{
    if (s_lock) {
        xSemaphoreGive(s_lock);
    }
}

static uint32_t crc32_simple(const void *data, size_t len)
{
    const uint8_t *p = (const uint8_t *)data;
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; i++) {
        crc ^= p[i];
        for (int k = 0; k < 8; k++) {
            crc = (crc >> 1) ^ (0xEDB88320u & (uint32_t)-(int)(crc & 1u));
        }
    }
    return ~crc;
}

static void make_id(char *dst, size_t size, uint32_t seq)
{
    snprintf(dst, size, "al-%06lu", (unsigned long)seq);
}

/* Rellena los umbrales de despeje y los retardos si vienen sin definir.
 * Asi las reglas creadas desde la UI (solo low/high) tienen histeresis. */
static void normalize_rule(alarm_rule_t *r)
{
    if (!r) {
        return;
    }
    if (r->sensor >= ALARM_SENSOR_COUNT) {
        r->sensor = 0;
    }
    if (r->condition > ALARM_COND_RAPID_CHANGE) {
        r->condition = ALARM_COND_OUT_OF_RANGE;
    }
    if (r->severity > ALARM_SEV_CRITICAL) {
        r->severity = ALARM_SEV_WARN;
    }
    if (r->delay_on_ms > 3600000u) {
        r->delay_on_ms = 3600000u;
    }
    if (r->delay_off_ms > 3600000u) {
        r->delay_off_ms = 3600000u;
    }
    if (r->name[0] == '\0') {
        const alarm_sensor_info_t *info = &s_sensors[r->sensor];
        snprintf(r->name, sizeof(r->name), "%s fuera de rango", info->label);
        r->name[sizeof(r->name) - 1] = '\0';
    }

    if (r->condition == ALARM_COND_RAPID_CHANGE) {
        r->clear_low = 0.0f;
        r->clear_high = 0.0f;
        if (r->high <= 0.0f && r->low > 0.0f) {
            r->high = r->low;
        }
        if (r->high <= 0.0f) {
            r->high = 1.0f;
        }
        return;
    }

    if (r->high < r->low) {
        float t = r->low;
        r->low = r->high;
        r->high = t;
    }

    float span = r->high - r->low;
    if (span <= 0.0f) {
        span = fabsf(r->high) * 0.1f + 1.0f;
    }
    float hyst = span * 0.05f;
    if (hyst <= 0.0f) {
        hyst = 0.01f;
    }

    if (!(r->clear_low > r->low && r->clear_low < r->high)) {
        r->clear_low = r->low + hyst;
    }
    if (!(r->clear_high > r->low && r->clear_high < r->high)) {
        r->clear_high = r->high - hyst;
    }
    if (r->clear_low >= r->clear_high) {
        float mid = (r->low + r->high) * 0.5f;
        r->clear_low = mid;
        r->clear_high = mid;
    }
}

static esp_err_t save(void)
{
    alarm_blob_t blob;
    memset(&blob, 0, sizeof(blob));
    blob.magic = CFG_MAGIC;
    blob.version = CFG_VERSION;
    blob.count = (uint32_t)s_count;
    blob.next_id = s_next_id;
    memcpy(blob.rules, s_rules, sizeof(s_rules));
    blob.crc = 0;
    blob.crc = crc32_simple(&blob, sizeof(blob));

    nvs_handle_t h;
    if (nvs_open(NVS_NAMESPACE, NVS_READWRITE, &h) != ESP_OK) {
        return ESP_FAIL;
    }
    esp_err_t err = nvs_set_blob(h, KEY_CFG, &blob, sizeof(blob));
    if (err == ESP_OK) {
        err = nvs_commit(h);
    }
    nvs_close(h);
    return err;
}

static void add_default_for_sensor(uint8_t sensor)
{
    if (sensor >= ALARM_SENSOR_COUNT || s_count >= ALARM_MAX_RULES) {
        return;
    }
    const alarm_sensor_info_t *info = &s_sensors[sensor];
    alarm_rule_t *r = &s_rules[s_count];
    memset(r, 0, sizeof(*r));
    make_id(r->id, sizeof(r->id), s_next_id++);
    r->sensor = sensor;
    r->condition = ALARM_COND_OUT_OF_RANGE;
    r->severity = ALARM_SEV_WARN;
    r->enabled = true;
    r->low = info->default_low;
    r->high = info->default_high;
    snprintf(r->name, sizeof(r->name), "%s fuera de rango", info->label);
    r->updated_epoch = (uint32_t)time(NULL);
    normalize_rule(r);
    s_count++;
}

esp_err_t alarm_store_init(void)
{
    if (!s_lock) {
        s_lock = xSemaphoreCreateMutex();
        if (!s_lock) {
            return ESP_ERR_NO_MEM;
        }
    }

    lock();
    s_count = 0;
    s_next_id = 1;
    memset(s_rules, 0, sizeof(s_rules));

    nvs_handle_t h;
    if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &h) == ESP_OK) {
        alarm_blob_t blob;
        size_t len = sizeof(blob);
        esp_err_t err = nvs_get_blob(h, KEY_CFG, &blob, &len);
        nvs_close(h);
        if (err == ESP_OK && len == sizeof(blob) && blob.magic == CFG_MAGIC &&
            blob.version == CFG_VERSION && blob.count <= ALARM_MAX_RULES) {
            uint32_t saved_crc = blob.crc;
            blob.crc = 0;
            if (saved_crc == crc32_simple(&blob, sizeof(blob))) {
                s_count = blob.count;
                s_next_id = blob.next_id ? blob.next_id : 1;
                memcpy(s_rules, blob.rules, sizeof(s_rules));
                for (size_t i = 0; i < s_count; i++) {
                    normalize_rule(&s_rules[i]);
                }
                unlock();
                return ESP_OK;
            }
        }
    }

    /* Por defecto una regla por sensor, lista para guardar y luego editar. */
    for (uint8_t i = 0; i < ALARM_SENSOR_COUNT; i++) {
        add_default_for_sensor(i);
    }
    if (s_next_id < 1) {
        s_next_id = 1;
    }
    save();
    unlock();
    return ESP_OK;
}

size_t alarm_store_count(void)
{
    lock();
    size_t n = s_count;
    unlock();
    return n;
}

size_t alarm_store_count_for_sensor(uint8_t sensor)
{
    lock();
    size_t n = 0;
    for (size_t i = 0; i < s_count; i++) {
        if (s_rules[i].sensor == sensor) {
            n++;
        }
    }
    unlock();
    return n;
}

const alarm_rule_t *alarm_store_get(size_t index)
{
    if (index >= s_count) {
        return NULL;
    }
    return &s_rules[index];
}

const alarm_rule_t *alarm_store_get_for_sensor(uint8_t sensor, size_t sensor_index)
{
    size_t n = 0;
    for (size_t i = 0; i < s_count; i++) {
        if (s_rules[i].sensor == sensor) {
            if (n == sensor_index) {
                return &s_rules[i];
            }
            n++;
        }
    }
    return NULL;
}

esp_err_t alarm_store_copy(size_t index, alarm_rule_t *out)
{
    if (!out) {
        return ESP_ERR_INVALID_ARG;
    }
    lock();
    if (index >= s_count) {
        unlock();
        return ESP_ERR_INVALID_ARG;
    }
    *out = s_rules[index];
    unlock();
    return ESP_OK;
}

static int find_index_by_id(const char *id)
{
    if (!id) {
        return -1;
    }
    for (size_t i = 0; i < s_count; i++) {
        if (strncmp(s_rules[i].id, id, sizeof(s_rules[i].id)) == 0) {
            return (int)i;
        }
    }
    return -1;
}

const alarm_rule_t *alarm_store_get_by_id(const char *id)
{
    int idx = find_index_by_id(id);
    return idx < 0 ? NULL : &s_rules[idx];
}

bool alarm_store_contains(const char *id)
{
    lock();
    bool found = find_index_by_id(id) >= 0;
    unlock();
    return found;
}

esp_err_t alarm_store_copy_by_id(const char *id, alarm_rule_t *out)
{
    if (!out) {
        return ESP_ERR_INVALID_ARG;
    }
    lock();
    int idx = find_index_by_id(id);
    if (idx < 0) {
        unlock();
        return ESP_ERR_NOT_FOUND;
    }
    *out = s_rules[idx];
    unlock();
    return ESP_OK;
}

esp_err_t alarm_store_add(const alarm_rule_t *rule, size_t *new_index)
{
    if (!rule) {
        return ESP_ERR_INVALID_ARG;
    }
    lock();
    if (s_count >= ALARM_MAX_RULES) {
        unlock();
        return ESP_ERR_INVALID_ARG;
    }
    alarm_rule_t r = *rule;
    make_id(r.id, sizeof(r.id), s_next_id++);
    r.updated_epoch = (uint32_t)time(NULL);
    normalize_rule(&r);
    s_rules[s_count] = r;
    if (new_index) {
        *new_index = s_count;
    }
    s_count++;
    esp_err_t err = save();
    unlock();
    return err;
}

esp_err_t alarm_store_update(size_t index, const alarm_rule_t *rule)
{
    if (!rule) {
        return ESP_ERR_INVALID_ARG;
    }
    lock();
    if (index >= s_count) {
        unlock();
        return ESP_ERR_INVALID_ARG;
    }
    alarm_rule_t r = *rule;
    snprintf(r.id, sizeof(r.id), "%s", s_rules[index].id);
    r.updated_epoch = (uint32_t)time(NULL);
    normalize_rule(&r);
    s_rules[index] = r;
    esp_err_t err = save();
    unlock();
    return err;
}

esp_err_t alarm_store_update_by_id(const char *id, const alarm_rule_t *rule)
{
    if (!rule) {
        return ESP_ERR_INVALID_ARG;
    }
    lock();
    int idx = find_index_by_id(id);
    if (idx < 0) {
        unlock();
        return ESP_ERR_NOT_FOUND;
    }
    alarm_rule_t r = *rule;
    snprintf(r.id, sizeof(r.id), "%s", s_rules[idx].id);
    r.updated_epoch = (uint32_t)time(NULL);
    normalize_rule(&r);
    s_rules[idx] = r;
    esp_err_t err = save();
    unlock();
    return err;
}

esp_err_t alarm_store_remove(size_t index)
{
    lock();
    if (index >= s_count) {
        unlock();
        return ESP_ERR_INVALID_ARG;
    }
    for (size_t i = index; i + 1 < s_count; i++) {
        s_rules[i] = s_rules[i + 1];
    }
    s_count--;
    memset(&s_rules[s_count], 0, sizeof(s_rules[s_count]));
    esp_err_t err = save();
    unlock();
    return err;
}

esp_err_t alarm_store_remove_by_id(const char *id)
{
    lock();
    int idx = find_index_by_id(id);
    if (idx < 0) {
        unlock();
        return ESP_ERR_NOT_FOUND;
    }
    for (size_t i = (size_t)idx; i + 1 < s_count; i++) {
        s_rules[i] = s_rules[i + 1];
    }
    s_count--;
    memset(&s_rules[s_count], 0, sizeof(s_rules[s_count]));
    esp_err_t err = save();
    unlock();
    return err;
}

esp_err_t alarm_store_set_enabled(size_t index, bool enabled)
{
    lock();
    if (index >= s_count) {
        unlock();
        return ESP_ERR_INVALID_ARG;
    }
    s_rules[index].enabled = enabled;
    s_rules[index].updated_epoch = (uint32_t)time(NULL);
    esp_err_t err = save();
    unlock();
    return err;
}

esp_err_t alarm_store_set_enabled_by_id(const char *id, bool enabled)
{
    lock();
    int idx = find_index_by_id(id);
    if (idx < 0) {
        unlock();
        return ESP_ERR_NOT_FOUND;
    }
    s_rules[idx].enabled = enabled;
    s_rules[idx].updated_epoch = (uint32_t)time(NULL);
    esp_err_t err = save();
    unlock();
    return err;
}

esp_err_t alarm_store_reset_sensor_defaults(uint8_t sensor)
{
    if (sensor >= ALARM_SENSOR_COUNT) {
        return ESP_ERR_INVALID_ARG;
    }
    lock();
    /* Elimina reglas del sensor y crea una regla por defecto. */
    size_t write = 0;
    for (size_t i = 0; i < s_count; i++) {
        if (s_rules[i].sensor != sensor) {
            s_rules[write++] = s_rules[i];
        }
    }
    s_count = write;
    add_default_for_sensor(sensor);
    esp_err_t err = save();
    unlock();
    return err;
}

const alarm_sensor_info_t *alarm_sensor_info(uint8_t sensor)
{
    if (sensor >= ALARM_SENSOR_COUNT) {
        return NULL;
    }
    return &s_sensors[sensor];
}
