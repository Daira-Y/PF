#include "alarm_engine.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "history.h"
#include "sensor_hub.h"

static const char *TAG = "alarm_engine";

#define ENGINE_TASK_STACK 3072
#define ENGINE_TASK_PRIO  3
#define ENGINE_PERIOD_MS  500
#define ENGINE_CHANGE_LEN 16

typedef struct {
    char              id[ALARM_ID_MAX];
    char              name[ALARM_NAME_MAX];
    uint8_t           sensor;
    uint8_t           severity;
    alarm_state_t     state;
    float             last_value;
    float             value;
    bool              valid;
    bool              in_use;
    bool              seen;
    int64_t           since_us;
    uint32_t          epoch;
} engine_rt_t;

static engine_rt_t s_rt[ALARM_MAX_RULES];
static QueueHandle_t s_changes;
static SemaphoreHandle_t s_lock;
static TaskHandle_t s_task;
static bool s_dirty;

static const char *const s_state_names[] = {
    "unknown", "ok", "pending_on", "active", "pending_off", "clearing", "invalid",
};

const char *alarm_state_name(alarm_state_t state)
{
    if ((int)state < 0 || (size_t)state >= sizeof(s_state_names) / sizeof(s_state_names[0])) {
        return "unknown";
    }
    return s_state_names[state];
}

static void set_state(engine_rt_t *rt, alarm_state_t next, bool notify)
{
    if (!rt || rt->state == next) {
        return;
    }
    alarm_state_t prev = rt->state;
    rt->state = next;
    rt->since_us = esp_timer_get_time();
    if (next == ALARM_STATE_ACTIVE) {
        rt->epoch = (uint32_t)time(NULL);
        ESP_LOGI(TAG, "Alarma %s ACTIVA (sensor %u, valor %.3f)",
                 rt->id, (unsigned)rt->sensor, (double)rt->value);
    } else if (next == ALARM_STATE_CLEARING) {
        ESP_LOGI(TAG, "Alarma %s DESPEJADA (sensor %u, valor %.3f)",
                 rt->id, (unsigned)rt->sensor, (double)rt->value);
    }
    s_dirty = true;
    if (notify && s_changes) {
        alarm_change_t ch;
        memset(&ch, 0, sizeof(ch));
        snprintf(ch.id, sizeof(ch.id), "%s", rt->id);
        ch.sensor = rt->sensor;
        ch.prev_state = (uint8_t)prev;
        ch.state = (uint8_t)next;
        ch.value = rt->value;
        ch.valid = rt->valid;
        ch.epoch = rt->epoch ? rt->epoch : (uint32_t)time(NULL);
        history_record_alarm(rt->id, rt->name, rt->sensor, (uint8_t)prev,
                             (uint8_t)next, rt->value, rt->valid, ch.epoch);
        if (xQueueSend(s_changes, &ch, 0) != pdTRUE) {
            ESP_LOGD(TAG, "Cola de cambios llena, se descarta %s", rt->id);
        }
    }
}

static bool rule_triggered(const alarm_rule_t *r, float value, float last_value)
{
    switch (r->condition) {
    case ALARM_COND_ABOVE:
        return value > r->high;
    case ALARM_COND_BELOW:
        return value < r->low;
    case ALARM_COND_RAPID_CHANGE: {
        float threshold = r->high > 0.0f ? r->high : r->low;
        if (threshold <= 0.0f) {
            threshold = 1.0f;
        }
        return fabsf(value - last_value) >= threshold;
    }
    case ALARM_COND_OUT_OF_RANGE:
    default:
        return value < r->low || value > r->high;
    }
}

static bool rule_cleared(const alarm_rule_t *r, float value)
{
    switch (r->condition) {
    case ALARM_COND_ABOVE:
        return value <= r->clear_high;
    case ALARM_COND_BELOW:
        return value >= r->clear_low;
    case ALARM_COND_RAPID_CHANGE:
        return true;
    case ALARM_COND_OUT_OF_RANGE:
    default:
        return value >= r->clear_low && value <= r->clear_high;
    }
}

static void evaluate(engine_rt_t *rt, const alarm_rule_t *r, float value, bool valid, int64_t now)
{
    rt->value = value;
    rt->valid = valid;

    if (!r->enabled) {
        bool was_active = rt->state == ALARM_STATE_ACTIVE || rt->state == ALARM_STATE_PENDING_OFF;
        set_state(rt, ALARM_STATE_INVALID, was_active);
        rt->last_value = value;
        return;
    }

    if (!valid) {
        bool was_active = rt->state == ALARM_STATE_ACTIVE || rt->state == ALARM_STATE_PENDING_OFF;
        set_state(rt, ALARM_STATE_UNKNOWN, was_active);
        rt->last_value = value;
        return;
    }

    bool trig = rule_triggered(r, value, rt->last_value);
    bool clr = rule_cleared(r, value);
    int64_t since = now - rt->since_us;

    switch (rt->state) {
    case ALARM_STATE_OK:
        if (trig) {
            if (r->delay_on_ms == 0) {
                set_state(rt, ALARM_STATE_ACTIVE, true);
            } else {
                set_state(rt, ALARM_STATE_PENDING_ON, false);
            }
        }
        break;

    case ALARM_STATE_PENDING_ON:
        if (!trig) {
            set_state(rt, ALARM_STATE_OK, false);
        } else if (since >= (int64_t)r->delay_on_ms * 1000LL) {
            set_state(rt, ALARM_STATE_ACTIVE, true);
        }
        break;

    case ALARM_STATE_ACTIVE:
        if (clr) {
            if (r->delay_off_ms == 0) {
                set_state(rt, ALARM_STATE_CLEARING, true);
            } else {
                set_state(rt, ALARM_STATE_PENDING_OFF, false);
            }
        }
        break;

    case ALARM_STATE_PENDING_OFF:
        if (trig) {
            set_state(rt, ALARM_STATE_ACTIVE, false);
        } else if (clr && since >= (int64_t)r->delay_off_ms * 1000LL) {
            set_state(rt, ALARM_STATE_CLEARING, true);
        }
        break;

    case ALARM_STATE_CLEARING:
        set_state(rt, ALARM_STATE_OK, false);
        break;

    case ALARM_STATE_UNKNOWN:
    case ALARM_STATE_INVALID:
    default:
        if (trig) {
            if (r->delay_on_ms == 0) {
                set_state(rt, ALARM_STATE_ACTIVE, true);
            } else {
                set_state(rt, ALARM_STATE_PENDING_ON, false);
            }
        } else {
            set_state(rt, ALARM_STATE_OK, false);
        }
        break;
    }

    rt->last_value = value;
}

static engine_rt_t *find_rt(const char *id)
{
    for (size_t i = 0; i < ALARM_MAX_RULES; i++) {
        if (s_rt[i].in_use && strncmp(s_rt[i].id, id, sizeof(s_rt[i].id)) == 0) {
            return &s_rt[i];
        }
    }
    return NULL;
}

static engine_rt_t *alloc_rt(void)
{
    for (size_t i = 0; i < ALARM_MAX_RULES; i++) {
        if (!s_rt[i].in_use) {
            memset(&s_rt[i], 0, sizeof(s_rt[i]));
            s_rt[i].in_use = true;
            s_rt[i].state = ALARM_STATE_UNKNOWN;
            s_rt[i].since_us = esp_timer_get_time();
            return &s_rt[i];
        }
    }
    return NULL;
}

static void tick(void)
{
    int64_t now = esp_timer_get_time();
    size_t rules = alarm_store_count();

    xSemaphoreTake(s_lock, portMAX_DELAY);
    for (size_t i = 0; i < ALARM_MAX_RULES; i++) {
        s_rt[i].seen = false;
    }

    for (size_t i = 0; i < rules; i++) {
        alarm_rule_t r;
        if (alarm_store_copy(i, &r) != ESP_OK) {
            continue;
        }
        engine_rt_t *rt = find_rt(r.id);
        if (!rt) {
            rt = alloc_rt();
            if (!rt) {
                break;
            }
            snprintf(rt->id, sizeof(rt->id), "%s", r.id);
            rt->state = ALARM_STATE_UNKNOWN;
        }
        rt->seen = true;
        rt->sensor = r.sensor;
        rt->severity = r.severity;
        snprintf(rt->name, sizeof(rt->name), "%s", r.name);

        const sensor_reading_t *reading = sensor_hub_get(r.sensor);
        float value = reading ? reading->value : 0.0f;
        bool valid = reading && reading->valid;
        evaluate(rt, &r, value, valid, now);
    }

    for (size_t i = 0; i < ALARM_MAX_RULES; i++) {
        if (s_rt[i].in_use && !s_rt[i].seen) {
            if (s_rt[i].state == ALARM_STATE_ACTIVE || s_rt[i].state == ALARM_STATE_PENDING_OFF) {
                set_state(&s_rt[i], ALARM_STATE_CLEARING, true);
            }
            s_rt[i].in_use = false;
            s_dirty = true;
        }
    }
    xSemaphoreGive(s_lock);
}

static void engine_task(void *arg)
{
    (void)arg;
    while (1) {
        tick();
        vTaskDelay(pdMS_TO_TICKS(ENGINE_PERIOD_MS));
    }
}

esp_err_t alarm_engine_start(void)
{
    if (s_task) {
        return ESP_OK;
    }
    if (!s_lock) {
        s_lock = xSemaphoreCreateMutex();
        if (!s_lock) {
            return ESP_ERR_NO_MEM;
        }
    }
    if (!s_changes) {
        s_changes = xQueueCreate(ENGINE_CHANGE_LEN, sizeof(alarm_change_t));
        if (!s_changes) {
            return ESP_ERR_NO_MEM;
        }
    }
    BaseType_t ok = xTaskCreate(engine_task, "alarm_engine", ENGINE_TASK_STACK, NULL,
                                ENGINE_TASK_PRIO, &s_task);
    if (ok != pdPASS) {
        s_task = NULL;
        return ESP_ERR_NO_MEM;
    }
    ESP_LOGI(TAG, "Motor de alarmas arrancado");
    return ESP_OK;
}

alarm_state_t alarm_engine_state_for(const char *id)
{
    if (!id || !s_lock) {
        return ALARM_STATE_UNKNOWN;
    }
    xSemaphoreTake(s_lock, portMAX_DELAY);
    engine_rt_t *rt = find_rt(id);
    alarm_state_t st = rt ? rt->state : ALARM_STATE_UNKNOWN;
    xSemaphoreGive(s_lock);
    return st;
}

bool alarm_engine_pop_change(alarm_change_t *out, uint32_t timeout_ms)
{
    if (!s_changes || !out) {
        return false;
    }
    return xQueueReceive(s_changes, out, pdMS_TO_TICKS(timeout_ms)) == pdTRUE;
}

size_t alarm_engine_active_count(void)
{
    if (!s_lock) {
        return 0;
    }
    size_t n = 0;
    xSemaphoreTake(s_lock, portMAX_DELAY);
    for (size_t i = 0; i < ALARM_MAX_RULES; i++) {
        if (s_rt[i].in_use &&
            (s_rt[i].state == ALARM_STATE_ACTIVE || s_rt[i].state == ALARM_STATE_PENDING_OFF)) {
            n++;
        }
    }
    xSemaphoreGive(s_lock);
    return n;
}

bool alarm_engine_get_active(size_t index, alarm_active_t *out)
{
    if (!s_lock || !out) {
        return false;
    }
    bool found = false;
    size_t n = 0;
    xSemaphoreTake(s_lock, portMAX_DELAY);
    for (size_t i = 0; i < ALARM_MAX_RULES; i++) {
        if (s_rt[i].in_use &&
            (s_rt[i].state == ALARM_STATE_ACTIVE || s_rt[i].state == ALARM_STATE_PENDING_OFF)) {
            if (n == index) {
                memset(out, 0, sizeof(*out));
                snprintf(out->id, sizeof(out->id), "%s", s_rt[i].id);
                snprintf(out->name, sizeof(out->name), "%s", s_rt[i].name);
                out->sensor = s_rt[i].sensor;
                out->severity = s_rt[i].severity;
                out->state = (uint8_t)s_rt[i].state;
                out->value = s_rt[i].value;
                out->valid = s_rt[i].valid;
                out->epoch = s_rt[i].epoch;
                found = true;
                break;
            }
            n++;
        }
    }
    xSemaphoreGive(s_lock);
    return found;
}

bool alarm_engine_ui_dirty_take(void)
{
    if (!s_lock) {
        return false;
    }
    xSemaphoreTake(s_lock, portMAX_DELAY);
    bool dirty = s_dirty;
    s_dirty = false;
    xSemaphoreGive(s_lock);
    return dirty;
}

void alarm_engine_touch_ui(void)
{
    if (!s_lock) {
        return;
    }
    xSemaphoreTake(s_lock, portMAX_DELAY);
    s_dirty = true;
    xSemaphoreGive(s_lock);
}
