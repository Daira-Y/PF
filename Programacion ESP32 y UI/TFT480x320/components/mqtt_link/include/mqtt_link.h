#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MQTT_LINK_HOST_MAX   64
#define MQTT_LINK_PREFIX_MAX 48
#define MQTT_LINK_TOKEN_MAX  32

typedef enum {
    MQTT_LINK_DISABLED = 0,
    MQTT_LINK_CONNECTING,
    MQTT_LINK_CONNECTED,
    MQTT_LINK_RETRYING,
    MQTT_LINK_ERROR,
} mqtt_link_state_t;

typedef struct {
    char broker[MQTT_LINK_HOST_MAX];
    uint16_t port;
    char prefix[MQTT_LINK_PREFIX_MAX];
    char token[MQTT_LINK_TOKEN_MAX];
    bool enabled;
    uint16_t interval_s;
} mqtt_link_config_t;

/**
 * @brief Arranca el enlace MQTT (Fase 1 + Fase 2).
 *
 * Carga la configuracion de NVS, crea el token del equipo si es la primera
 * vez, arranca esp-mqtt con LWT y publica estado/telemetria/eventos.
 * No toca la UI: se puede llamar desde la tarea de LVGL.
 */
esp_err_t mqtt_link_start(void);

void mqtt_link_get_config(mqtt_link_config_t *out);

/** Valida, guarda en NVS y aplica la configuracion (reinicia el cliente). */
esp_err_t mqtt_link_set_config(const mqtt_link_config_t *cfg);

mqtt_link_state_t mqtt_link_state(void);
const char *mqtt_link_state_text(void);
bool mqtt_link_is_connected(void);

/** Texto corto para la tarjeta de Diagnostico (broker, WiFi, reintento...). */
void mqtt_link_get_detail(char *buffer, size_t buffer_size);

bool mqtt_link_valid_interval(uint16_t seconds);
uint16_t mqtt_link_default_interval(void);

#ifdef __cplusplus
}
#endif
