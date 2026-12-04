#include "event_bus.h"

#include <string.h>
#include <time.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "history.h"

static const char *TAG = "event_bus";

#define EVENT_QUEUE_LEN 16

static QueueHandle_t s_queue;

esp_err_t event_bus_init(void)
{
    if (s_queue) {
        return ESP_OK;
    }
    s_queue = xQueueCreate(EVENT_QUEUE_LEN, sizeof(event_record_t));
    if (!s_queue) {
        ESP_LOGE(TAG, "No hay memoria para la cola de eventos");
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

esp_err_t event_bus_post(event_kind_t kind, int32_t value, const char *text)
{
    if (!s_queue) {
        return ESP_ERR_INVALID_STATE;
    }

    event_record_t ev = {0};
    ev.kind = kind;
    ev.value = value;
    time_t now = time(NULL);
    ev.epoch = now > 0 ? (uint32_t)now : 0;
    if (text) {
        size_t len = strlen(text);
        if (len >= sizeof(ev.text)) {
            len = sizeof(ev.text) - 1;
        }
        memcpy(ev.text, text, len);
        ev.text[len] = '\0';
    }

    /* Historial: los sensores van a Mediciones; las alarmas tienen su pestaña. */
    if (kind != EVENT_KIND_SENSOR && kind != EVENT_KIND_ALARM) {
        history_record_event((uint8_t)kind, HISTORY_LEVEL_INFO, ev.text, ev.value);
    }

    if (xQueueSend(s_queue, &ev, 0) != pdTRUE) {
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

bool event_bus_pop(event_record_t *out, uint32_t timeout_ms)
{
    if (!s_queue || !out) {
        return false;
    }
    return xQueueReceive(s_queue, out, pdMS_TO_TICKS(timeout_ms)) == pdTRUE;
}

const char *event_kind_name(event_kind_t kind)
{
    switch (kind) {
    case EVENT_KIND_WIFI: return "wifi";
    case EVENT_KIND_MQTT: return "mqtt";
    case EVENT_KIND_SENSOR: return "sensor";
    case EVENT_KIND_ALARM: return "alarm";
    case EVENT_KIND_SYSTEM:
    default: return "system";
    }
}
