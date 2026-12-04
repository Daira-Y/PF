#include "mqtt_link.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <stdatomic.h>

#include "alarm_engine.h"
#include "alarms.h"
#include "cJSON.h"
#include "esp_event.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "event_bus.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "mqtt_client.h"
#include "nvs.h"
#include "sensor_hub.h"
#include "wifi_ui.h"

static const char *TAG = "mqtt_link";

#define NVS_NAMESPACE       "mqtt_cfg"
#define KEY_BROKER          "broker"
#define KEY_PORT            "port"
#define KEY_PREFIX          "prefix"
#define KEY_TOKEN           "token"
#define KEY_ENABLED         "enabled"
#define KEY_INTERVAL        "intv"

#define MQTT_TOPIC_MAX      96
#define MQTT_CLIENT_ID_MAX  24
#define MQTT_TASK_STACK     4096
#define MQTT_TASK_PRIO      5
#define MQTT_STATUS_PERIOD_S 60
#define MQTT_RULES_PERIOD_S  60
#define MQTT_CMD_MAX        512

/* Fase 4: control de comandos */
#define MQTT_RATE_CAPACITY    8.0f
#define MQTT_RATE_REFILL_S    4.0f
#define MQTT_ACK_CACHE_LEN    8
#define MQTT_ACK_CACHE_TTL_US (60LL * 1000000LL)
#define MQTT_ACK_CACHE_TEXT   384
#define MQTT_ACK_ID_MAX       40
#define MQTT_ACK_CMD_MAX      32
#define MQTT_CMD_QUEUE_LEN    12

#define DEFAULT_BROKER      "test.mosquitto.org"
#define DEFAULT_PORT        1883
#define DEFAULT_INTERVAL    30

typedef enum {
    SIM_RESTORE_INVALID = 0,
    SIM_RESTORE_PREVIOUS,
    SIM_RESTORE_HOLD,
} sim_restore_t;

typedef struct {
    bool           pending;
    int64_t        due_us;
    sim_restore_t  restore;
    float          previous_value;
    bool           previous_valid;
} sim_state_t;

typedef struct {
    bool    used;
    char    id[MQTT_ACK_ID_MAX];
    char    cmd[MQTT_ACK_CMD_MAX];
    char    payload[MQTT_ACK_CACHE_TEXT];
    int64_t ts_us;
} ack_cache_t;

static mqtt_link_config_t s_cfg;
static SemaphoreHandle_t s_lock;
static esp_mqtt_client_handle_t s_client;
static TaskHandle_t s_task;
static atomic_int s_state = MQTT_LINK_DISABLED;
static volatile bool s_restart;
static char s_host[MQTT_LINK_HOST_MAX];
static char s_client_id[MQTT_CLIENT_ID_MAX];
static char s_topic_status[MQTT_TOPIC_MAX];
static char s_topic_telemetry[MQTT_TOPIC_MAX];
static char s_topic_events[MQTT_TOPIC_MAX];
static char s_topic_cmd[MQTT_TOPIC_MAX];
static char s_topic_ack[MQTT_TOPIC_MAX];
static char s_topic_alarm_events[MQTT_TOPIC_MAX];
static char s_topic_alarm_active[MQTT_TOPIC_MAX];
static char s_topic_alarm_rules[MQTT_TOPIC_MAX];
static sim_state_t s_sim[SENSOR_HUB_COUNT];
static ack_cache_t s_ack_cache[MQTT_ACK_CACHE_LEN];
static size_t s_ack_cache_next;
static float s_rate_tokens = MQTT_RATE_CAPACITY;
static int64_t s_rate_last_us;
static QueueHandle_t s_cmd_queue;

/* ------------------------------------------------------------------------- */
/* Utilidades de texto                                                       */
/* ------------------------------------------------------------------------- */

static void copy_trim(char *dst, size_t dst_size, const char *src)
{
    if (!dst || dst_size == 0) {
        return;
    }
    dst[0] = '\0';
    if (!src) {
        return;
    }
    while (*src && isspace((unsigned char)*src)) {
        src++;
    }
    size_t len = strlen(src);
    while (len > 0 && isspace((unsigned char)src[len - 1])) {
        len--;
    }
    if (len >= dst_size) {
        len = dst_size - 1;
    }
    memcpy(dst, src, len);
    dst[len] = '\0';
}

static bool valid_prefix(const char *prefix)
{
    if (!prefix || prefix[0] == '\0' || strlen(prefix) >= MQTT_LINK_PREFIX_MAX) {
        return false;
    }
    if (prefix[0] == '/' || prefix[strlen(prefix) - 1] == '/') {
        return false;
    }
    for (const char *p = prefix; *p; p++) {
        char c = *p;
        if (!(isalnum((unsigned char)c) || c == '-' || c == '_' || c == '/')) {
            return false;
        }
    }
    return true;
}

static void strip_prefix_slashes(char *s)
{
    while (s[0] == '/') {
        memmove(s, s + 1, strlen(s));
    }
    size_t len = strlen(s);
    while (len > 0 && s[len - 1] == '/') {
        s[--len] = '\0';
    }
}

/* Acepta "host", "mqtt://host", "tcp://host:1883", "host:1883". */
static void parse_broker(const char *input, char *host, size_t host_size, uint16_t *port)
{
    char tmp[MQTT_LINK_HOST_MAX * 2];
    copy_trim(tmp, sizeof(tmp), input);

    char *p = tmp;
    const char *scheme = strstr(p, "://");
    if (scheme) {
        p = (char *)scheme + 3;
    }

    char *slash = strchr(p, '/');
    if (slash) {
        *slash = '\0';
    }

    char *colon = strrchr(p, ':');
    if (colon) {
        bool digits = colon[1] != '\0';
        for (char *d = colon + 1; *d; d++) {
            if (!isdigit((unsigned char)*d)) {
                digits = false;
                break;
            }
        }
        if (digits) {
            long v = strtol(colon + 1, NULL, 10);
            if (v > 0 && v <= 65535) {
                *port = (uint16_t)v;
            }
            *colon = '\0';
        }
    }

    copy_trim(host, host_size, p);
}

static bool valid_interval(uint16_t seconds)
{
    switch (seconds) {
    case 30:
    case 60:
    case 300:
    case 600:
        return true;
    default:
        return false;
    }
}

bool mqtt_link_valid_interval(uint16_t seconds)
{
    return valid_interval(seconds);
}

uint16_t mqtt_link_default_interval(void)
{
    return DEFAULT_INTERVAL;
}

/* ------------------------------------------------------------------------- */
/* Configuracion / NVS                                                       */
/* ------------------------------------------------------------------------- */

static void make_device_id(char *mac6, size_t mac6_size, char *client_id, size_t client_size)
{
    uint8_t mac[6] = {0};
    esp_read_mac(mac, ESP_MAC_WIFI_STA);
    snprintf(mac6, mac6_size, "%02x%02x%02x", mac[3], mac[4], mac[5]);
    snprintf(client_id, client_size, "tft-%s", mac6);
}

static void config_defaults(mqtt_link_config_t *cfg)
{
    memset(cfg, 0, sizeof(*cfg));
    char mac6[8];
    make_device_id(mac6, sizeof(mac6), s_client_id, sizeof(s_client_id));
    snprintf(cfg->broker, sizeof(cfg->broker), "%s", DEFAULT_BROKER);
    cfg->port = DEFAULT_PORT;
    snprintf(cfg->prefix, sizeof(cfg->prefix), "tft480x320/%s", mac6);
    cfg->enabled = true;
    cfg->interval_s = DEFAULT_INTERVAL;
}

static bool load_str(nvs_handle_t h, const char *key, char *buf, size_t size)
{
    size_t len = size;
    if (nvs_get_str(h, key, buf, &len) != ESP_OK) {
        buf[0] = '\0';
        return false;
    }
    buf[size - 1] = '\0';
    return true;
}

static void generate_token(char *token, size_t size)
{
    snprintf(token, size, "%08lx%08lx",
             (unsigned long)esp_random(), (unsigned long)esp_random());
}

static void load_config(void)
{
    config_defaults(&s_cfg);

    nvs_handle_t h;
    if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &h) != ESP_OK) {
        generate_token(s_cfg.token, sizeof(s_cfg.token));
        ESP_LOGW(TAG, "Token nuevo del equipo: %s", s_cfg.token);
        return;
    }

    char broker[MQTT_LINK_HOST_MAX] = {0};
    char prefix[MQTT_LINK_PREFIX_MAX] = {0};
    char token[MQTT_LINK_TOKEN_MAX] = {0};
    uint8_t u8 = 0;
    uint16_t u16 = 0;

    if (load_str(h, KEY_BROKER, broker, sizeof(broker)) && broker[0]) {
        uint16_t port = s_cfg.port;
        parse_broker(broker, s_cfg.broker, sizeof(s_cfg.broker), &port);
        s_cfg.port = port;
    }
    if (nvs_get_u16(h, KEY_PORT, &u16) == ESP_OK && u16 > 0) {
        s_cfg.port = u16;
    }
    if (load_str(h, KEY_PREFIX, prefix, sizeof(prefix)) && valid_prefix(prefix)) {
        snprintf(s_cfg.prefix, sizeof(s_cfg.prefix), "%s", prefix);
    }
    if (load_str(h, KEY_TOKEN, token, sizeof(token)) && token[0]) {
        snprintf(s_cfg.token, sizeof(s_cfg.token), "%s", token);
    }
    if (nvs_get_u8(h, KEY_ENABLED, &u8) == ESP_OK) {
        s_cfg.enabled = u8 != 0;
    }
    if (nvs_get_u16(h, KEY_INTERVAL, &u16) == ESP_OK && valid_interval(u16)) {
        s_cfg.interval_s = u16;
    }
    nvs_close(h);

    if (s_cfg.token[0] == '\0') {
        generate_token(s_cfg.token, sizeof(s_cfg.token));
        ESP_LOGW(TAG, "Token nuevo del equipo: %s", s_cfg.token);
    }
}

static esp_err_t save_config(const mqtt_link_config_t *cfg)
{
    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &h);
    if (err != ESP_OK) {
        return err;
    }
    err = nvs_set_str(h, KEY_BROKER, cfg->broker);
    if (err == ESP_OK) err = nvs_set_u16(h, KEY_PORT, cfg->port);
    if (err == ESP_OK) err = nvs_set_str(h, KEY_PREFIX, cfg->prefix);
    if (err == ESP_OK) err = nvs_set_str(h, KEY_TOKEN, cfg->token);
    if (err == ESP_OK) err = nvs_set_u8(h, KEY_ENABLED, cfg->enabled ? 1 : 0);
    if (err == ESP_OK) err = nvs_set_u16(h, KEY_INTERVAL, cfg->interval_s);
    if (err == ESP_OK) err = nvs_commit(h);
    nvs_close(h);
    return err;
}

void mqtt_link_get_config(mqtt_link_config_t *out)
{
    if (!out) {
        return;
    }
    if (s_lock) {
        xSemaphoreTake(s_lock, portMAX_DELAY);
    }
    *out = s_cfg;
    if (s_lock) {
        xSemaphoreGive(s_lock);
    }
}

esp_err_t mqtt_link_set_config(const mqtt_link_config_t *cfg)
{
    if (!cfg) {
        return ESP_ERR_INVALID_ARG;
    }

    mqtt_link_config_t next = {0};
    uint16_t port = cfg->port ? cfg->port : DEFAULT_PORT;
    parse_broker(cfg->broker, next.broker, sizeof(next.broker), &port);
    next.port = port;

    copy_trim(next.prefix, sizeof(next.prefix), cfg->prefix);
    strip_prefix_slashes(next.prefix);
    if (!valid_prefix(next.prefix)) {
        return ESP_ERR_INVALID_ARG;
    }

    copy_trim(next.token, sizeof(next.token), cfg->token);
    if (strlen(next.token) >= sizeof(next.token)) {
        return ESP_ERR_INVALID_ARG;
    }

    if (next.broker[0] == '\0' || next.port == 0) {
        return ESP_ERR_INVALID_ARG;
    }
    if (!valid_interval(cfg->interval_s)) {
        return ESP_ERR_INVALID_ARG;
    }
    next.enabled = cfg->enabled;
    next.interval_s = cfg->interval_s;
    if (next.token[0] == '\0') {
        generate_token(next.token, sizeof(next.token));
        ESP_LOGW(TAG, "Token generado: %s", next.token);
    }

    if (s_lock) {
        xSemaphoreTake(s_lock, portMAX_DELAY);
    }
    s_cfg = next;
    s_restart = true;
    if (s_lock) {
        xSemaphoreGive(s_lock);
    }

    esp_err_t err = save_config(&next);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "No se pudo guardar la configuracion: %s", esp_err_to_name(err));
    }

    atomic_store(&s_state, next.enabled ? MQTT_LINK_CONNECTING : MQTT_LINK_DISABLED);
    event_bus_post(EVENT_KIND_MQTT, next.enabled ? 1 : 0, "config actualizada");
    return err;
}

/* ------------------------------------------------------------------------- */
/* Estado                                                                    */
/* ------------------------------------------------------------------------- */

mqtt_link_state_t mqtt_link_state(void)
{
    return (mqtt_link_state_t)atomic_load(&s_state);
}

bool mqtt_link_is_connected(void)
{
    return mqtt_link_state() == MQTT_LINK_CONNECTED;
}

const char *mqtt_link_state_text(void)
{
    switch (mqtt_link_state()) {
    case MQTT_LINK_CONNECTED: return "Conectado";
    case MQTT_LINK_CONNECTING: return "Conectando";
    case MQTT_LINK_RETRYING: return "Reintentando";
    case MQTT_LINK_ERROR: return "Error";
    case MQTT_LINK_DISABLED:
    default: return "Desactivado";
    }
}

void mqtt_link_get_detail(char *buffer, size_t buffer_size)
{
    if (!buffer || buffer_size == 0) {
        return;
    }

    mqtt_link_config_t cfg;
    mqtt_link_get_config(&cfg);

    switch (mqtt_link_state()) {
    case MQTT_LINK_CONNECTED:
        snprintf(buffer, buffer_size, "%s:%u", cfg.broker, (unsigned)cfg.port);
        break;
    case MQTT_LINK_CONNECTING:
        snprintf(buffer, buffer_size, "Conectando con el broker");
        break;
    case MQTT_LINK_RETRYING:
        if (!wifi_ui_is_connected()) {
            snprintf(buffer, buffer_size, "Sin conexion WiFi");
        } else {
            snprintf(buffer, buffer_size, "Reintentando conexion");
        }
        break;
    case MQTT_LINK_ERROR:
        snprintf(buffer, buffer_size, "Error de configuracion");
        break;
    case MQTT_LINK_DISABLED:
    default:
        snprintf(buffer, buffer_size, "MQTT desactivado en Ajustes");
        break;
    }
}

/* ------------------------------------------------------------------------- */
/* Publicacion                                                               */
/* ------------------------------------------------------------------------- */

static void publish_text(const char *topic, const char *payload, int qos, int retain)
{
    esp_mqtt_client_handle_t client;
    if (s_lock) {
        xSemaphoreTake(s_lock, portMAX_DELAY);
    }
    client = s_client;
    if (s_lock) {
        xSemaphoreGive(s_lock);
    }
    if (client && topic && payload) {
        esp_mqtt_client_publish(client, topic, payload, 0, qos, retain);
    }
}

static void publish_status(const char *status)
{
    publish_text(s_topic_status, status, 1, 1);
}

static void publish_telemetry(void)
{
    cJSON *root = cJSON_CreateObject();
    if (!root) {
        return;
    }

    mqtt_link_config_t cfg;
    mqtt_link_get_config(&cfg);

    cJSON_AddNumberToObject(root, "ts", (double)time(NULL));
    cJSON_AddNumberToObject(root, "uptime", (double)(esp_timer_get_time() / 1000000LL));
    cJSON_AddNumberToObject(root, "heap", (double)esp_get_free_heap_size());
    cJSON_AddStringToObject(root, "token", cfg.token);

    char ip[16] = {0};
    if (wifi_ui_get_ip(ip, sizeof(ip))) {
        cJSON_AddStringToObject(root, "ip", ip);
    }

    wifi_ap_record_t ap;
    if (wifi_ui_is_connected() && esp_wifi_sta_get_ap_info(&ap) == ESP_OK) {
        cJSON_AddNumberToObject(root, "rssi", ap.rssi);
    }

    cJSON_AddNumberToObject(root, "alarms", (double)alarm_store_count());
    cJSON_AddNumberToObject(root, "active_alarms", (double)alarm_engine_active_count());

    cJSON *sensors = cJSON_CreateArray();
    if (sensors) {
        for (uint8_t i = 0; i < sensor_hub_count(); i++) {
            const sensor_reading_t *r = sensor_hub_get(i);
            if (r && r->valid) {
                char num[24];
                snprintf(num, sizeof(num), "%.*f", r->decimals, (double)r->value);
                cJSON_AddItemToArray(sensors, cJSON_CreateString(num));
            } else {
                cJSON_AddItemToArray(sensors, cJSON_CreateNull());
            }
        }
        cJSON_AddItemToObject(root, "sensors", sensors);
    }

    char *payload = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    if (payload) {
        publish_text(s_topic_telemetry, payload, 0, 0);
        cJSON_free(payload);
    }
}

static void publish_event(const event_record_t *ev)
{
    if (!ev) {
        return;
    }
    cJSON *root = cJSON_CreateObject();
    if (!root) {
        return;
    }
    cJSON_AddNumberToObject(root, "ts", (double)(ev->epoch ? ev->epoch : (uint32_t)time(NULL)));
    cJSON_AddStringToObject(root, "type", event_kind_name(ev->kind));
    cJSON_AddStringToObject(root, "msg", ev->text);
    cJSON_AddNumberToObject(root, "value", ev->value);

    char *payload = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    if (payload) {
        publish_text(s_topic_events, payload, 1, 0);
        cJSON_free(payload);
    }
}

static const char *condition_name(uint8_t condition)
{
    switch (condition) {
    case ALARM_COND_ABOVE: return "above";
    case ALARM_COND_BELOW: return "below";
    case ALARM_COND_RAPID_CHANGE: return "rapid_change";
    case ALARM_COND_OUT_OF_RANGE:
    default: return "out_of_range";
    }
}

static const char *severity_name(uint8_t severity)
{
    return severity == ALARM_SEV_CRITICAL ? "critical" : "warn";
}

static cJSON *rule_to_json(const alarm_rule_t *r)
{
    cJSON *o = cJSON_CreateObject();
    if (!o || !r) {
        return o;
    }
    cJSON_AddStringToObject(o, "id", r->id);
    cJSON_AddStringToObject(o, "name", r->name);
    cJSON_AddNumberToObject(o, "sensor", r->sensor);
    cJSON_AddStringToObject(o, "condition", condition_name(r->condition));
    cJSON_AddStringToObject(o, "severity", severity_name(r->severity));
    cJSON_AddBoolToObject(o, "enabled", r->enabled);
    cJSON_AddNumberToObject(o, "low", r->low);
    cJSON_AddNumberToObject(o, "high", r->high);
    cJSON_AddNumberToObject(o, "clear_low", r->clear_low);
    cJSON_AddNumberToObject(o, "clear_high", r->clear_high);
    cJSON_AddNumberToObject(o, "delay_on_ms", r->delay_on_ms);
    cJSON_AddNumberToObject(o, "delay_off_ms", r->delay_off_ms);
    cJSON_AddNumberToObject(o, "updated_epoch", r->updated_epoch);
    return o;
}

static void publish_alarm_rules(void)
{
    cJSON *arr = cJSON_CreateArray();
    if (!arr) {
        return;
    }
    size_t count = alarm_store_count();
    for (size_t i = 0; i < count; i++) {
        alarm_rule_t r;
        if (alarm_store_copy(i, &r) != ESP_OK) {
            continue;
        }
        cJSON *o = rule_to_json(&r);
        if (o) {
            cJSON_AddItemToArray(arr, o);
        }
    }
    char *payload = cJSON_PrintUnformatted(arr);
    cJSON_Delete(arr);
    if (payload) {
        publish_text(s_topic_alarm_rules, payload, 1, 1);
        cJSON_free(payload);
    }
}

static void publish_alarm_active(void)
{
    cJSON *arr = cJSON_CreateArray();
    if (!arr) {
        return;
    }
    size_t count = alarm_engine_active_count();
    for (size_t i = 0; i < count; i++) {
        alarm_active_t a;
        if (!alarm_engine_get_active(i, &a)) {
            continue;
        }
        cJSON *o = cJSON_CreateObject();
        if (!o) {
            continue;
        }
        cJSON_AddStringToObject(o, "id", a.id);
        cJSON_AddStringToObject(o, "name", a.name);
        cJSON_AddNumberToObject(o, "sensor", a.sensor);
        cJSON_AddStringToObject(o, "severity", severity_name(a.severity));
        cJSON_AddStringToObject(o, "state", alarm_state_name((alarm_state_t)a.state));
        cJSON_AddNumberToObject(o, "value", a.value);
        cJSON_AddBoolToObject(o, "valid", a.valid);
        cJSON_AddNumberToObject(o, "since", a.epoch);
        cJSON_AddItemToArray(arr, o);
    }
    char *payload = cJSON_PrintUnformatted(arr);
    cJSON_Delete(arr);
    if (payload) {
        publish_text(s_topic_alarm_active, payload, 1, 1);
        cJSON_free(payload);
    }
}

static void publish_alarm_change(const alarm_change_t *ch)
{
    if (!ch) {
        return;
    }
    bool was_active = ch->prev_state == ALARM_STATE_ACTIVE || ch->prev_state == ALARM_STATE_PENDING_OFF;
    bool is_active = ch->state == ALARM_STATE_ACTIVE || ch->state == ALARM_STATE_PENDING_OFF;
    const char *event = NULL;
    if (!was_active && ch->state == ALARM_STATE_ACTIVE) {
        event = "raised";
    } else if (was_active && !is_active) {
        event = "cleared";
    }
    if (!event) {
        return;
    }

    cJSON *root = cJSON_CreateObject();
    if (!root) {
        return;
    }
    cJSON_AddNumberToObject(root, "ts", (double)time(NULL));
    cJSON_AddStringToObject(root, "id", ch->id);
    alarm_rule_t rule;
    if (alarm_store_copy_by_id(ch->id, &rule) == ESP_OK) {
        cJSON_AddStringToObject(root, "name", rule.name);
    }
    cJSON_AddStringToObject(root, "event", event);
    cJSON_AddStringToObject(root, "state", alarm_state_name((alarm_state_t)ch->state));
    cJSON_AddNumberToObject(root, "sensor", ch->sensor);
    cJSON_AddNumberToObject(root, "value", ch->value);
    cJSON_AddBoolToObject(root, "valid", ch->valid);

    char *payload = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    if (payload) {
        publish_text(s_topic_alarm_events, payload, 1, 0);
        cJSON_free(payload);
    }
    publish_alarm_active();
}

/* ------------------------------------------------------------------------- */
/* Comandos entrantes                                                        */
/* ------------------------------------------------------------------------- */

/* ------------------------ idempotencia / rate limit ---------------------- */

static bool ack_should_cache(bool ok, const char *code)
{
    if (ok) {
        return true;
    }
    if (!code) {
        return false;
    }
    return strcmp(code, "invalid_arg") == 0 || strcmp(code, "unknown_sensor") == 0 ||
           strcmp(code, "unknown_cmd") == 0 || strcmp(code, "not_found") == 0;
}

static void ack_cache_store(const char *id, const char *cmd, const char *payload)
{
    if (!id || !id[0] || !payload) {
        return;
    }
    int64_t now = esp_timer_get_time();
    ack_cache_t *slot = NULL;
    for (size_t i = 0; i < MQTT_ACK_CACHE_LEN; i++) {
        if (s_ack_cache[i].used &&
            strncmp(s_ack_cache[i].id, id, sizeof(s_ack_cache[i].id)) == 0 &&
            strncmp(s_ack_cache[i].cmd, cmd ? cmd : "", sizeof(s_ack_cache[i].cmd)) == 0) {
            slot = &s_ack_cache[i];
            break;
        }
    }
    if (!slot) {
        slot = &s_ack_cache[s_ack_cache_next];
        s_ack_cache_next = (s_ack_cache_next + 1) % MQTT_ACK_CACHE_LEN;
    }
    slot->used = true;
    snprintf(slot->id, sizeof(slot->id), "%s", id);
    snprintf(slot->cmd, sizeof(slot->cmd), "%s", cmd ? cmd : "");
    snprintf(slot->payload, sizeof(slot->payload), "%s", payload);
    slot->ts_us = now;
}

static bool ack_cache_find(const char *id, const char *cmd, char *out, size_t out_size)
{
    if (!id || !id[0] || !out || out_size == 0) {
        return false;
    }
    int64_t now = esp_timer_get_time();
    for (size_t i = 0; i < MQTT_ACK_CACHE_LEN; i++) {
        ack_cache_t *e = &s_ack_cache[i];
        if (!e->used) {
            continue;
        }
        if (now - e->ts_us > MQTT_ACK_CACHE_TTL_US) {
            e->used = false;
            continue;
        }
        if (strncmp(e->id, id, sizeof(e->id)) == 0 &&
            strncmp(e->cmd, cmd ? cmd : "", sizeof(e->cmd)) == 0) {
            snprintf(out, out_size, "%s", e->payload);
            return true;
        }
    }
    return false;
}

/* Token bucket: 4 comandos/s con rafaga de 8. */
static bool rate_allow(void)
{
    int64_t now = esp_timer_get_time();
    if (s_rate_last_us == 0) {
        s_rate_last_us = now;
    }
    float elapsed = (float)(now - s_rate_last_us) / 1000000.0f;
    s_rate_last_us = now;
    s_rate_tokens += elapsed * MQTT_RATE_REFILL_S;
    if (s_rate_tokens > MQTT_RATE_CAPACITY) {
        s_rate_tokens = MQTT_RATE_CAPACITY;
    }
    if (s_rate_tokens >= 1.0f) {
        s_rate_tokens -= 1.0f;
        return true;
    }
    return false;
}

/* ------------------------------ autenticacion ---------------------------- */

static bool token_matches(const char *provided)
{
    if (!provided || !provided[0]) {
        return false;
    }
    mqtt_link_config_t cfg;
    mqtt_link_get_config(&cfg);
    size_t a = strlen(provided);
    size_t b = strlen(cfg.token);
    if (a != b || b == 0) {
        return false;
    }
    unsigned char diff = 0;
    for (size_t i = 0; i < b; i++) {
        diff |= (unsigned char)(provided[i] ^ cfg.token[i]);
    }
    return diff == 0;
}

static const char *json_token(const cJSON *root, const cJSON *payload)
{
    const cJSON *j = cJSON_GetObjectItemCaseSensitive(root, "token");
    if (cJSON_IsString(j) && j->valuestring) {
        return j->valuestring;
    }
    j = cJSON_GetObjectItemCaseSensitive(payload, "token");
    if (cJSON_IsString(j) && j->valuestring) {
        return j->valuestring;
    }
    return NULL;
}

/* ---------------------------------- ack --------------------------------- */

static void publish_ack_full(const char *id, const char *cmd, bool ok,
                             const char *code, const char *msg, bool applied,
                             cJSON *result)
{
    cJSON *root = cJSON_CreateObject();
    if (!root) {
        if (result) {
            cJSON_Delete(result);
        }
        return;
    }
    cJSON_AddStringToObject(root, "id", id ? id : "");
    cJSON_AddStringToObject(root, "cmd", cmd ? cmd : "");
    cJSON_AddBoolToObject(root, "ok", ok);
    cJSON_AddStringToObject(root, "code", code ? code : "ok");
    cJSON_AddStringToObject(root, "msg", msg ? msg : "");
    cJSON_AddBoolToObject(root, "applied", applied);
    if (result) {
        cJSON_AddItemToObject(root, "result", result);
    }

    char *payload = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    if (payload) {
        if (id && id[0] && ack_should_cache(ok, code)) {
            ack_cache_store(id, cmd, payload);
        }
        publish_text(s_topic_ack, payload, 1, 0);
        cJSON_free(payload);
    }
}

static void publish_ack(const char *id, const char *cmd, bool ok,
                        const char *code, const char *msg, bool applied)
{
    publish_ack_full(id, cmd, ok, code, msg, applied, NULL);
}

static sim_restore_t parse_restore(const cJSON *payload)
{
    const cJSON *j = cJSON_GetObjectItemCaseSensitive(payload, "restore");
    if (cJSON_IsString(j) && j->valuestring) {
        if (strcmp(j->valuestring, "previous") == 0) {
            return SIM_RESTORE_PREVIOUS;
        }
        if (strcmp(j->valuestring, "hold") == 0) {
            return SIM_RESTORE_HOLD;
        }
    }
    return SIM_RESTORE_INVALID;
}

static bool command_simulate(const char *id, const cJSON *payload)
{
    if (!cJSON_IsObject(payload)) {
        publish_ack(id, "sensor.simulate", false, "invalid_arg", "payload debe ser un objeto", false);
        return false;
    }

    const cJSON *j_sensor = cJSON_GetObjectItemCaseSensitive(payload, "sensor");
    if (!cJSON_IsNumber(j_sensor)) {
        publish_ack(id, "sensor.simulate", false, "invalid_arg", "falta sensor", false);
        return false;
    }
    int sensor = j_sensor->valueint;
    if (sensor < 0 || sensor >= SENSOR_HUB_COUNT) {
        publish_ack(id, "sensor.simulate", false, "unknown_sensor", "sensor fuera de rango", false);
        return false;
    }

    float value = 0.0f;
    const cJSON *j_value = cJSON_GetObjectItemCaseSensitive(payload, "value");
    if (cJSON_IsNumber(j_value)) {
        value = (float)j_value->valuedouble;
    }

    bool valid = true;
    const cJSON *j_valid = cJSON_GetObjectItemCaseSensitive(payload, "valid");
    if (cJSON_IsBool(j_valid)) {
        valid = cJSON_IsTrue(j_valid);
    } else if (cJSON_IsNumber(j_valid)) {
        valid = j_valid->valueint != 0;
    }

    uint32_t duration_ms = 0;
    const cJSON *j_duration = cJSON_GetObjectItemCaseSensitive(payload, "duration_ms");
    if (cJSON_IsNumber(j_duration) && j_duration->valuedouble > 0) {
        double d = j_duration->valuedouble;
        if (d > 600000.0) {
            d = 600000.0;
        }
        duration_ms = (uint32_t)d;
    }

    sim_restore_t restore = parse_restore(payload);

    const sensor_reading_t *previous = sensor_hub_get((uint8_t)sensor);
    float previous_value = previous ? previous->value : 0.0f;
    bool previous_valid = previous ? previous->valid : false;

    sensor_hub_set((uint8_t)sensor, value, valid);
    event_bus_post(EVENT_KIND_SENSOR, sensor, valid ? "simulado" : "simulado invalido");

    if (s_lock) {
        xSemaphoreTake(s_lock, portMAX_DELAY);
    }
    s_sim[sensor].restore = restore;
    s_sim[sensor].previous_value = previous_value;
    s_sim[sensor].previous_valid = previous_valid;
    if (duration_ms > 0 && restore != SIM_RESTORE_HOLD) {
        s_sim[sensor].pending = true;
        s_sim[sensor].due_us = esp_timer_get_time() + (int64_t)duration_ms * 1000LL;
    } else {
        s_sim[sensor].pending = false;
    }
    if (s_lock) {
        xSemaphoreGive(s_lock);
    }

    char msg[64];
    snprintf(msg, sizeof(msg), "sensor %d %s", sensor, valid ? "simulado" : "invalidado");
    publish_ack(id, "sensor.simulate", true, "ok", msg, true);
    return true;
}

/* ------------------------------- CRUD alarmas ---------------------------- */

static bool parse_condition(const cJSON *j, uint8_t *out)
{
    if (cJSON_IsNumber(j)) {
        int v = j->valueint;
        if (v < 0 || v > ALARM_COND_RAPID_CHANGE) {
            return false;
        }
        *out = (uint8_t)v;
        return true;
    }
    if (cJSON_IsString(j) && j->valuestring) {
        if (strcmp(j->valuestring, "out_of_range") == 0) {
            *out = ALARM_COND_OUT_OF_RANGE;
        } else if (strcmp(j->valuestring, "above") == 0) {
            *out = ALARM_COND_ABOVE;
        } else if (strcmp(j->valuestring, "below") == 0) {
            *out = ALARM_COND_BELOW;
        } else if (strcmp(j->valuestring, "rapid_change") == 0) {
            *out = ALARM_COND_RAPID_CHANGE;
        } else {
            return false;
        }
        return true;
    }
    return false;
}

static bool parse_severity(const cJSON *j, uint8_t *out)
{
    if (cJSON_IsNumber(j)) {
        int v = j->valueint;
        if (v < 0 || v > ALARM_SEV_CRITICAL) {
            return false;
        }
        *out = (uint8_t)v;
        return true;
    }
    if (cJSON_IsString(j) && j->valuestring) {
        if (strcmp(j->valuestring, "warn") == 0) {
            *out = ALARM_SEV_WARN;
        } else if (strcmp(j->valuestring, "critical") == 0) {
            *out = ALARM_SEV_CRITICAL;
        } else {
            return false;
        }
        return true;
    }
    return false;
}

static void default_rule_for_sensor(alarm_rule_t *r, uint8_t sensor)
{
    memset(r, 0, sizeof(*r));
    r->sensor = sensor;
    r->condition = ALARM_COND_OUT_OF_RANGE;
    r->severity = ALARM_SEV_WARN;
    r->enabled = true;
    const alarm_sensor_info_t *info = alarm_sensor_info(sensor);
    if (info) {
        r->low = info->default_low;
        r->high = info->default_high;
        snprintf(r->name, sizeof(r->name), "%s fuera de rango", info->label);
    }
}

static uint32_t json_delay_ms(const cJSON *j)
{
    if (!cJSON_IsNumber(j)) {
        return 0;
    }
    double d = j->valuedouble;
    if (d < 0) {
        d = 0;
    }
    if (d > 3600000.0) {
        d = 3600000.0;
    }
    return (uint32_t)d;
}

/* Aplica los campos presentes en payload sobre r. Devuelve un codigo de error
 * ("invalid_arg"/"unknown_sensor") o NULL si todo fue correcto. */
static const char *fill_rule_from_payload(alarm_rule_t *r, const cJSON *payload)
{
    if (!r || !cJSON_IsObject(payload)) {
        return "invalid_arg";
    }
    const cJSON *j;

    j = cJSON_GetObjectItemCaseSensitive(payload, "sensor");
    if (cJSON_IsNumber(j)) {
        int s = j->valueint;
        if (s < 0 || s >= ALARM_SENSOR_COUNT) {
            return "unknown_sensor";
        }
        r->sensor = (uint8_t)s;
    } else if (j) {
        return "invalid_arg";
    }

    j = cJSON_GetObjectItemCaseSensitive(payload, "name");
    if (cJSON_IsString(j) && j->valuestring) {
        snprintf(r->name, sizeof(r->name), "%s", j->valuestring);
    }

    j = cJSON_GetObjectItemCaseSensitive(payload, "condition");
    if (j && !parse_condition(j, &r->condition)) {
        return "invalid_arg";
    }

    j = cJSON_GetObjectItemCaseSensitive(payload, "severity");
    if (j && !parse_severity(j, &r->severity)) {
        return "invalid_arg";
    }

    j = cJSON_GetObjectItemCaseSensitive(payload, "enabled");
    if (cJSON_IsBool(j)) {
        r->enabled = cJSON_IsTrue(j);
    } else if (cJSON_IsNumber(j)) {
        r->enabled = j->valueint != 0;
    } else if (j) {
        return "invalid_arg";
    }

    j = cJSON_GetObjectItemCaseSensitive(payload, "low");
    if (cJSON_IsNumber(j)) {
        r->low = (float)j->valuedouble;
    }
    j = cJSON_GetObjectItemCaseSensitive(payload, "high");
    if (cJSON_IsNumber(j)) {
        r->high = (float)j->valuedouble;
    }
    j = cJSON_GetObjectItemCaseSensitive(payload, "clear_low");
    if (cJSON_IsNumber(j)) {
        r->clear_low = (float)j->valuedouble;
    }
    j = cJSON_GetObjectItemCaseSensitive(payload, "clear_high");
    if (cJSON_IsNumber(j)) {
        r->clear_high = (float)j->valuedouble;
    }
    j = cJSON_GetObjectItemCaseSensitive(payload, "delay_on_ms");
    if (j) {
        r->delay_on_ms = json_delay_ms(j);
    }
    j = cJSON_GetObjectItemCaseSensitive(payload, "delay_off_ms");
    if (j) {
        r->delay_off_ms = json_delay_ms(j);
    }
    return NULL;
}

static bool payload_rule_id(const cJSON *payload, char *out, size_t size)
{
    const cJSON *j = cJSON_GetObjectItemCaseSensitive(payload, "id");
    if (!cJSON_IsString(j) || !j->valuestring || !j->valuestring[0]) {
        return false;
    }
    snprintf(out, size, "%s", j->valuestring);
    return true;
}

static cJSON *result_with_rule(const alarm_rule_t *r)
{
    cJSON *res = cJSON_CreateObject();
    if (!res) {
        return NULL;
    }
    cJSON_AddStringToObject(res, "id", r->id);
    cJSON *rule = rule_to_json(r);
    if (rule) {
        cJSON_AddItemToObject(res, "rule", rule);
    }
    return res;
}

static void command_alarms_add(const char *id, const cJSON *payload)
{
    const cJSON *j_sensor = cJSON_GetObjectItemCaseSensitive(payload, "sensor");
    if (!cJSON_IsNumber(j_sensor)) {
        publish_ack(id, "alarms.add", false, "invalid_arg", "falta sensor", false);
        return;
    }
    int sensor = j_sensor->valueint;
    if (sensor < 0 || sensor >= ALARM_SENSOR_COUNT) {
        publish_ack(id, "alarms.add", false, "unknown_sensor", "sensor fuera de rango", false);
        return;
    }

    alarm_rule_t r;
    default_rule_for_sensor(&r, (uint8_t)sensor);
    const char *err = fill_rule_from_payload(&r, payload);
    if (err) {
        publish_ack(id, "alarms.add", false, err, "campos invalidos", false);
        return;
    }
    if (r.condition != ALARM_COND_RAPID_CHANGE && r.high <= r.low) {
        publish_ack(id, "alarms.add", false, "invalid_arg", "low debe ser menor que high", false);
        return;
    }

    size_t index = 0;
    esp_err_t e = alarm_store_add(&r, &index);
    if (e != ESP_OK) {
        publish_ack(id, "alarms.add", false, "storage_error", "no se pudo guardar", false);
        return;
    }
    alarm_rule_t saved;
    if (alarm_store_copy(index, &saved) != ESP_OK) {
        saved = r;
    }
    publish_alarm_rules();
    publish_alarm_active();
    alarm_engine_touch_ui();
    publish_ack_full(id, "alarms.add", true, "ok", "regla creada", true, result_with_rule(&saved));
}

static void command_alarms_update(const char *id, const cJSON *payload)
{
    char rule_id[ALARM_ID_MAX];
    if (!payload_rule_id(payload, rule_id, sizeof(rule_id))) {
        publish_ack(id, "alarms.update", false, "invalid_arg", "falta id", false);
        return;
    }
    alarm_rule_t r;
    if (alarm_store_copy_by_id(rule_id, &r) != ESP_OK) {
        publish_ack(id, "alarms.update", false, "not_found", "regla no encontrada", false);
        return;
    }
    const char *err = fill_rule_from_payload(&r, payload);
    if (err) {
        publish_ack(id, "alarms.update", false, err, "campos invalidos", false);
        return;
    }
    if (r.condition != ALARM_COND_RAPID_CHANGE && r.high <= r.low) {
        publish_ack(id, "alarms.update", false, "invalid_arg", "low debe ser menor que high", false);
        return;
    }
    esp_err_t e = alarm_store_update_by_id(rule_id, &r);
    if (e == ESP_ERR_NOT_FOUND) {
        publish_ack(id, "alarms.update", false, "not_found", "regla no encontrada", false);
        return;
    }
    if (e != ESP_OK) {
        publish_ack(id, "alarms.update", false, "storage_error", "no se pudo guardar", false);
        return;
    }
    alarm_rule_t saved;
    if (alarm_store_copy_by_id(rule_id, &saved) != ESP_OK) {
        saved = r;
    }
    publish_alarm_rules();
    publish_alarm_active();
    alarm_engine_touch_ui();
    publish_ack_full(id, "alarms.update", true, "ok", "regla actualizada", true, result_with_rule(&saved));
}

static void command_alarms_remove(const char *id, const cJSON *payload)
{
    char rule_id[ALARM_ID_MAX];
    if (!payload_rule_id(payload, rule_id, sizeof(rule_id))) {
        publish_ack(id, "alarms.remove", false, "invalid_arg", "falta id", false);
        return;
    }
    esp_err_t e = alarm_store_remove_by_id(rule_id);
    if (e == ESP_ERR_NOT_FOUND) {
        publish_ack(id, "alarms.remove", false, "not_found", "regla no encontrada", false);
        return;
    }
    if (e != ESP_OK) {
        publish_ack(id, "alarms.remove", false, "storage_error", "no se pudo guardar", false);
        return;
    }
    publish_alarm_rules();
    publish_alarm_active();
    alarm_engine_touch_ui();
    cJSON *res = cJSON_CreateObject();
    if (res) {
        cJSON_AddStringToObject(res, "id", rule_id);
        cJSON_AddBoolToObject(res, "removed", true);
    }
    publish_ack_full(id, "alarms.remove", true, "ok", "regla eliminada", true, res);
}

static void command_alarms_get(const char *id, const cJSON *payload)
{
    char rule_id[ALARM_ID_MAX];
    if (!payload_rule_id(payload, rule_id, sizeof(rule_id))) {
        publish_ack(id, "alarms.get", false, "invalid_arg", "falta id", false);
        return;
    }
    alarm_rule_t r;
    if (alarm_store_copy_by_id(rule_id, &r) != ESP_OK) {
        publish_ack(id, "alarms.get", false, "not_found", "regla no encontrada", false);
        return;
    }
    publish_ack_full(id, "alarms.get", true, "ok", "regla encontrada", true, result_with_rule(&r));
}

static void command_alarms_set_enabled(const char *id, const cJSON *payload, bool enabled)
{
    char rule_id[ALARM_ID_MAX];
    if (!payload_rule_id(payload, rule_id, sizeof(rule_id))) {
        publish_ack(id, enabled ? "alarms.enable" : "alarms.disable",
                    false, "invalid_arg", "falta id", false);
        return;
    }
    esp_err_t e = alarm_store_set_enabled_by_id(rule_id, enabled);
    if (e == ESP_ERR_NOT_FOUND) {
        publish_ack(id, enabled ? "alarms.enable" : "alarms.disable",
                    false, "not_found", "regla no encontrada", false);
        return;
    }
    if (e != ESP_OK) {
        publish_ack(id, enabled ? "alarms.enable" : "alarms.disable",
                    false, "storage_error", "no se pudo guardar", false);
        return;
    }
    publish_alarm_rules();
    publish_alarm_active();
    alarm_engine_touch_ui();
    cJSON *res = cJSON_CreateObject();
    if (res) {
        cJSON_AddStringToObject(res, "id", rule_id);
        cJSON_AddBoolToObject(res, "enabled", enabled);
    }
    publish_ack_full(id, enabled ? "alarms.enable" : "alarms.disable", true, "ok",
                     enabled ? "regla habilitada" : "regla deshabilitada", true, res);
}

static void command_alarms_reset(const char *id, const cJSON *payload)
{
    const cJSON *j_sensor = cJSON_GetObjectItemCaseSensitive(payload, "sensor");
    if (!cJSON_IsNumber(j_sensor)) {
        publish_ack(id, "alarms.reset", false, "invalid_arg", "falta sensor", false);
        return;
    }
    int sensor = j_sensor->valueint;
    if (sensor < 0 || sensor >= ALARM_SENSOR_COUNT) {
        publish_ack(id, "alarms.reset", false, "unknown_sensor", "sensor fuera de rango", false);
        return;
    }
    esp_err_t e = alarm_store_reset_sensor_defaults((uint8_t)sensor);
    if (e != ESP_OK) {
        publish_ack(id, "alarms.reset", false, "storage_error", "no se pudo guardar", false);
        return;
    }
    publish_alarm_rules();
    publish_alarm_active();
    alarm_engine_touch_ui();
    cJSON *res = cJSON_CreateObject();
    if (res) {
        cJSON_AddNumberToObject(res, "sensor", sensor);
        cJSON_AddNumberToObject(res, "count", (double)alarm_store_count_for_sensor((uint8_t)sensor));
    }
    publish_ack_full(id, "alarms.reset", true, "ok", "limites restablecidos", true, res);
}

static void command_alarms_list(const char *id, const char *cmd)
{
    publish_alarm_rules();
    publish_alarm_active();
    cJSON *res = cJSON_CreateObject();
    if (res) {
        cJSON_AddNumberToObject(res, "count", (double)alarm_store_count());
        cJSON_AddNumberToObject(res, "active", (double)alarm_engine_active_count());
    }
    publish_ack_full(id, cmd, true, "ok", "snapshot publicado", true, res);
}

static void handle_command(const char *json)
{
    cJSON *root = cJSON_Parse(json);
    if (!root) {
        publish_ack("", "", false, "invalid_json", "JSON invalido", false);
        return;
    }

    char id[MQTT_ACK_ID_MAX] = {0};
    const cJSON *j_id = cJSON_GetObjectItemCaseSensitive(root, "id");
    if (cJSON_IsString(j_id) && j_id->valuestring) {
        snprintf(id, sizeof(id), "%s", j_id->valuestring);
    }

    const cJSON *j_cmd = cJSON_GetObjectItemCaseSensitive(root, "cmd");
    if (!cJSON_IsString(j_cmd) || !j_cmd->valuestring || j_cmd->valuestring[0] == '\0') {
        publish_ack(id, "", false, "invalid_arg", "falta cmd", false);
        cJSON_Delete(root);
        return;
    }
    const char *cmd = j_cmd->valuestring;
    const cJSON *payload = cJSON_GetObjectItemCaseSensitive(root, "payload");

    /* Idempotencia: repetir el mismo id+cmd devuelve el ack anterior. */
    static char cached[MQTT_ACK_CACHE_TEXT];
    if (id[0] && ack_cache_find(id, cmd, cached, sizeof(cached))) {
        ESP_LOGI(TAG, "Replay idempotente id=%s cmd=%s", id, cmd);
        publish_text(s_topic_ack, cached, 1, 0);
        cJSON_Delete(root);
        return;
    }

    if (!rate_allow()) {
        publish_ack(id, cmd, false, "rate_limited", "demasiados comandos", false);
        cJSON_Delete(root);
        return;
    }

    /* ping queda abierto para diagnostico; el resto exige token. */
    if (strcmp(cmd, "ping") != 0) {
        const char *token = json_token(root, payload);
        if (!token_matches(token)) {
            publish_ack(id, cmd, false, "unauthorized", "token invalido o ausente", false);
            cJSON_Delete(root);
            return;
        }
    }

    if (strcmp(cmd, "sensor.simulate") == 0) {
        command_simulate(id, payload);
    } else if (strcmp(cmd, "ping") == 0) {
        publish_ack(id, cmd, true, "ok", "pong", true);
    } else if (strcmp(cmd, "alarms.list") == 0) {
        command_alarms_list(id, cmd);
    } else if (strcmp(cmd, "alarms.add") == 0) {
        command_alarms_add(id, payload);
    } else if (strcmp(cmd, "alarms.update") == 0) {
        command_alarms_update(id, payload);
    } else if (strcmp(cmd, "alarms.remove") == 0) {
        command_alarms_remove(id, payload);
    } else if (strcmp(cmd, "alarms.get") == 0) {
        command_alarms_get(id, payload);
    } else if (strcmp(cmd, "alarms.enable") == 0) {
        command_alarms_set_enabled(id, payload, true);
    } else if (strcmp(cmd, "alarms.disable") == 0) {
        command_alarms_set_enabled(id, payload, false);
    } else if (strcmp(cmd, "alarms.reset") == 0) {
        command_alarms_reset(id, payload);
    } else {
        publish_ack(id, cmd, false, "unknown_cmd", "comando no soportado", false);
    }

    cJSON_Delete(root);
}

static void apply_simulation_restores(void)
{
    int64_t now = esp_timer_get_time();
    for (uint8_t i = 0; i < SENSOR_HUB_COUNT; i++) {
        bool do_restore = false;
        sim_restore_t restore = SIM_RESTORE_INVALID;
        float value = 0.0f;
        bool valid = false;

        if (s_lock) {
            xSemaphoreTake(s_lock, portMAX_DELAY);
        }
        if (s_sim[i].pending && now >= s_sim[i].due_us) {
            s_sim[i].pending = false;
            do_restore = true;
            restore = s_sim[i].restore;
            value = s_sim[i].previous_value;
            valid = s_sim[i].previous_valid;
        }
        if (s_lock) {
            xSemaphoreGive(s_lock);
        }

        if (do_restore) {
            if (restore == SIM_RESTORE_PREVIOUS) {
                sensor_hub_set(i, value, valid);
            } else if (restore == SIM_RESTORE_INVALID) {
                sensor_hub_set(i, 0.0f, false);
            }
            event_bus_post(EVENT_KIND_SENSOR, i, "simulacion finalizada");
        }
    }
}

/* ------------------------------------------------------------------------- */
/* Cliente MQTT                                                              */
/* ------------------------------------------------------------------------- */

static void build_topics(const mqtt_link_config_t *cfg)
{
    snprintf(s_topic_status, sizeof(s_topic_status), "%s/status", cfg->prefix);
    snprintf(s_topic_telemetry, sizeof(s_topic_telemetry), "%s/telemetry", cfg->prefix);
    snprintf(s_topic_events, sizeof(s_topic_events), "%s/events/system", cfg->prefix);
    snprintf(s_topic_cmd, sizeof(s_topic_cmd), "%s/cmd", cfg->prefix);
    snprintf(s_topic_ack, sizeof(s_topic_ack), "%s/ack", cfg->prefix);
    snprintf(s_topic_alarm_events, sizeof(s_topic_alarm_events), "%s/events/alarm", cfg->prefix);
    snprintf(s_topic_alarm_active, sizeof(s_topic_alarm_active), "%s/alarms/active", cfg->prefix);
    snprintf(s_topic_alarm_rules, sizeof(s_topic_alarm_rules), "%s/alarms/rules", cfg->prefix);
}

static void handle_data(esp_mqtt_event_handle_t event)
{
    if (!event || !event->data || event->data_len <= 0) {
        return;
    }
    if (event->topic_len <= 0 || !event->topic) {
        return;
    }

    size_t cmd_len = strlen(s_topic_cmd);
    if ((size_t)event->topic_len != cmd_len ||
        strncmp(event->topic, s_topic_cmd, cmd_len) != 0) {
        return;
    }

    if (event->total_data_len != event->data_len) {
        publish_ack("", "", false, "invalid_arg", "mensaje fragmentado", false);
        return;
    }
    if (event->data_len >= MQTT_CMD_MAX) {
        publish_ack("", "", false, "invalid_arg", "comando demasiado grande", false);
        return;
    }

    char buffer[MQTT_CMD_MAX];
    memcpy(buffer, event->data, event->data_len);
    buffer[event->data_len] = '\0';

    /* No ejecutar comandos dentro del callback del cliente MQTT: publicar
     * snapshots grandes desde aqui bloquea el cliente. Se encola y lo procesa
     * la tarea mqtt_link. */
    if (!s_cmd_queue || xQueueSend(s_cmd_queue, buffer, 0) != pdTRUE) {
        ESP_LOGW(TAG, "Cola de comandos llena; comando descartado");
        publish_ack("", "", false, "busy", "cola de comandos llena", false);
    }
}

static void mqtt_event_handler(void *handler_args, esp_event_base_t base,
                               int32_t event_id, void *event_data)
{
    (void)handler_args;
    (void)base;
    esp_mqtt_event_handle_t event = (esp_mqtt_event_handle_t)event_data;

    switch ((esp_mqtt_event_id_t)event_id) {
    case MQTT_EVENT_BEFORE_CONNECT:
        if (mqtt_link_state() != MQTT_LINK_DISABLED) {
            atomic_store(&s_state, MQTT_LINK_CONNECTING);
        }
        break;
    case MQTT_EVENT_CONNECTED:
        atomic_store(&s_state, MQTT_LINK_CONNECTED);
        ESP_LOGI(TAG, "Conectado a %s:%u", s_host, (unsigned)s_cfg.port);
        event_bus_post(EVENT_KIND_MQTT, 1, "conectado");
        publish_status("online");
        if (event && event->client && s_topic_cmd[0]) {
            int msg_id = esp_mqtt_client_subscribe(event->client, s_topic_cmd, 1);
            ESP_LOGI(TAG, "Suscrito a %s (msg_id=%d)", s_topic_cmd, msg_id);
        }
        publish_alarm_rules();
        publish_alarm_active();
        break;
    case MQTT_EVENT_DISCONNECTED:
        if (mqtt_link_state() != MQTT_LINK_DISABLED) {
            atomic_store(&s_state, MQTT_LINK_RETRYING);
        }
        ESP_LOGW(TAG, "Desconectado del broker");
        event_bus_post(EVENT_KIND_MQTT, 0, "desconectado");
        break;
    case MQTT_EVENT_DATA:
        handle_data(event);
        break;
    case MQTT_EVENT_ERROR:
        if (mqtt_link_state() != MQTT_LINK_DISABLED) {
            atomic_store(&s_state, MQTT_LINK_RETRYING);
        }
        if (event && event->error_handle) {
            ESP_LOGW(TAG, "Error MQTT tipo 0x%x", (unsigned)event->error_handle->error_type);
        }
        break;
    default:
        break;
    }
}

static void stop_client(void)
{
    esp_mqtt_client_handle_t client = NULL;
    if (s_lock) {
        xSemaphoreTake(s_lock, portMAX_DELAY);
    }
    client = s_client;
    s_client = NULL;
    if (s_lock) {
        xSemaphoreGive(s_lock);
    }
    if (client) {
        esp_mqtt_client_stop(client);
        esp_mqtt_client_destroy(client);
    }
}

static esp_err_t start_client(void)
{
    mqtt_link_config_t cfg;
    mqtt_link_get_config(&cfg);

    build_topics(&cfg);
    copy_trim(s_host, sizeof(s_host), cfg.broker);
    char mac6[8];
    make_device_id(mac6, sizeof(mac6), s_client_id, sizeof(s_client_id));

    esp_mqtt_client_config_t mc = {0};
    mc.broker.address.hostname = s_host;
    mc.broker.address.port = cfg.port;
    mc.broker.address.transport = MQTT_TRANSPORT_OVER_TCP;
    mc.credentials.client_id = s_client_id;
    mc.session.protocol_ver = MQTT_PROTOCOL_V_3_1_1;
    mc.session.keepalive = 60;
    mc.session.last_will.topic = s_topic_status;
    mc.session.last_will.msg = "offline";
    mc.session.last_will.msg_len = 7;
    mc.session.last_will.qos = 1;
    mc.session.last_will.retain = 1;
    mc.network.reconnect_timeout_ms = 5000;
    mc.network.timeout_ms = 10000;
    mc.task.stack_size = MQTT_TASK_STACK;
    mc.task.priority = MQTT_TASK_PRIO;
    mc.buffer.size = 1024;
    mc.buffer.out_size = 4096;

    esp_mqtt_client_handle_t client = esp_mqtt_client_init(&mc);
    if (!client) {
        atomic_store(&s_state, MQTT_LINK_ERROR);
        return ESP_ERR_NO_MEM;
    }
    esp_mqtt_client_register_event(client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);

    if (s_lock) {
        xSemaphoreTake(s_lock, portMAX_DELAY);
    }
    s_client = client;
    if (s_lock) {
        xSemaphoreGive(s_lock);
    }

    atomic_store(&s_state, MQTT_LINK_CONNECTING);
    esp_err_t err = esp_mqtt_client_start(client);
    if (err != ESP_OK) {
        atomic_store(&s_state, MQTT_LINK_ERROR);
        ESP_LOGE(TAG, "esp_mqtt_client_start: %s", esp_err_to_name(err));
        stop_client();
    }
    return err;
}

static void apply_restart(void)
{
    if (mqtt_link_is_connected()) {
        publish_status("offline");
    }
    stop_client();

    mqtt_link_config_t cfg;
    mqtt_link_get_config(&cfg);
    if (!cfg.enabled) {
        atomic_store(&s_state, MQTT_LINK_DISABLED);
        return;
    }
    start_client();
}

/* ------------------------------------------------------------------------- */
/* Tarea de fondo                                                            */
/* ------------------------------------------------------------------------- */

static void mqtt_task(void *arg)
{
    (void)arg;
    int64_t last_status = 0;
    int64_t last_telemetry = 0;
    int64_t last_rules = 0;

    while (1) {
        static char command[MQTT_CMD_MAX];
        int processed = 0;
        while (processed < MQTT_CMD_QUEUE_LEN && xQueueReceive(s_cmd_queue, command, 0) == pdTRUE) {
            handle_command(command);
            processed++;
        }

        bool restart = false;
        if (s_lock) {
            xSemaphoreTake(s_lock, portMAX_DELAY);
            restart = s_restart;
            s_restart = false;
            if (s_lock) {
                xSemaphoreGive(s_lock);
            }
        }

        if (restart) {
            apply_restart();
            last_status = 0;
            last_telemetry = 0;
            last_rules = 0;
        }

        apply_simulation_restores();

        if (mqtt_link_is_connected()) {
            int64_t now = esp_timer_get_time();
            mqtt_link_config_t cfg;
            mqtt_link_get_config(&cfg);

            if (last_status == 0 ||
                now - last_status >= (int64_t)MQTT_STATUS_PERIOD_S * 1000000LL) {
                publish_status("online");
                last_status = now;
            }
            if (last_telemetry == 0 ||
                now - last_telemetry >= (int64_t)cfg.interval_s * 1000000LL) {
                publish_telemetry();
                last_telemetry = now;
            }
            if (last_rules == 0 ||
                now - last_rules >= (int64_t)MQTT_RULES_PERIOD_S * 1000000LL) {
                publish_alarm_rules();
                last_rules = now;
            }

            alarm_change_t change;
            while (alarm_engine_pop_change(&change, 0)) {
                publish_alarm_change(&change);
            }

            event_record_t ev;
            for (int i = 0; i < 4 && event_bus_pop(&ev, 0); i++) {
                publish_event(&ev);
            }
        } else if (mqtt_link_state() != MQTT_LINK_DISABLED) {
            alarm_change_t change;
            while (alarm_engine_pop_change(&change, 0)) {
                /* Sin conexion no se puede publicar; se descarta. */
            }
            event_record_t ev;
            while (event_bus_pop(&ev, 0)) {
                /* Sin conexion no se puede publicar; se descarta. */
            }
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

/* ------------------------------------------------------------------------- */
/* Arranque                                                                  */
/* ------------------------------------------------------------------------- */

esp_err_t mqtt_link_start(void)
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

    if (!s_cmd_queue) {
        s_cmd_queue = xQueueCreate(MQTT_CMD_QUEUE_LEN, MQTT_CMD_MAX);
        if (!s_cmd_queue) {
            return ESP_ERR_NO_MEM;
        }
    }

    esp_err_t err = event_bus_init();
    if (err != ESP_OK) {
        return err;
    }
    err = sensor_hub_init();
    if (err != ESP_OK) {
        return err;
    }

    load_config();

    /* Si el token era nuevo, guardarlo para que sea estable. */
    save_config(&s_cfg);

    ESP_LOGI(TAG, "Broker %s:%u prefijo '%s' intervalo %u s activo=%d token=%s",
             s_cfg.broker, (unsigned)s_cfg.port, s_cfg.prefix,
             (unsigned)s_cfg.interval_s, s_cfg.enabled, s_cfg.token);

    event_bus_post(EVENT_KIND_SYSTEM, 0, "arranque");

    if (s_cfg.enabled) {
        ESP_LOGI(TAG, "heap antes de MQTT: libre=%u mayor_interno=%u",
                 (unsigned)esp_get_free_heap_size(),
                 (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
        err = start_client();
        if (err != ESP_OK) {
            ESP_LOGW(TAG, "El cliente MQTT no arranco: %s", esp_err_to_name(err));
        }
    } else {
        atomic_store(&s_state, MQTT_LINK_DISABLED);
    }

    BaseType_t ok = xTaskCreate(mqtt_task, "mqtt_link", MQTT_TASK_STACK, NULL,
                                MQTT_TASK_PRIO, &s_task);
    if (ok != pdPASS) {
        s_task = NULL;
        /* No dejar un cliente MQTT vivo sin su tarea de trabajo. */
        stop_client();
        atomic_store(&s_state, MQTT_LINK_ERROR);
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}
