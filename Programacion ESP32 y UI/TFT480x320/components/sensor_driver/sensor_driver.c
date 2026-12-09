#include "sensor_driver.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/ledc.h"
#include "ds18b20.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "onewire_bus.h"
#include "onewire_bus_impl_rmt.h"
#include "sensor_hub.h"

static const char *TAG = "sensor_driver";

/* GPIO PCB rev 1.0 (Sensores.txt). No confundir con SPI display/touch. */
#define PIN_I2C_SDA         GPIO_NUM_8
#define PIN_I2C_SCL         GPIO_NUM_9
#define PIN_DS18B20         GPIO_NUM_10

#define I2C_PORT            I2C_NUM_0
#define I2C_FREQ_HZ         100000
#define ADS1115_ADDR        0x48
#define I2C_TIMEOUT_MS      20

#define CANAL_TURBIDEZ      0
#define CANAL_ORP           1
#define CANAL_EC            2
#define CANAL_PH            3

#define MUESTRAS_ADC        8
#define EC_MV_POR_MS_CM     164.0f
#define EC_ALPHA            0.0185f
#define ORP_ALIMENTACION_MV 5000.0f
#define FACTOR_TDS          0.50f   /* estimacion; ajustar a composicion */

/* Ciclo hidraulico. NO se usa sensor de nivel; tiempos provisionales. */
#define PUMP_GPIO           GPIO_NUM_5   /* ACT2 */
#define VALVE_GPIO          GPIO_NUM_4   /* ACT1 */
#define ACT_EN_GPIO         GPIO_NUM_15
#define T_FILL_MS           5000u
#define T_DRAIN_MS          5000u
#define T_WAIT_MS_DEFAULT   60000u   /* 1 minuto; ajustable por API */
#define T_MEASURE_MS        2000u
#define PUMP_PWM_FREQ_HZ    1000u
#define PUMP_PWM_DUTY_PCT   10u         /* potencia bajita inicial; verificar pump */
#define PUMP_PWM_BITS       10u
#define PUMP_PWM_MAX        ((1u << PUMP_PWM_BITS) - 1u)
#define PUMP_PWM_DUTY       ((PUMP_PWM_MAX * PUMP_PWM_DUTY_PCT) / 100u)
#define PUMP_LEDC_MODE      LEDC_LOW_SPEED_MODE
#define PUMP_LEDC_TIMER     LEDC_TIMER_0
#define PUMP_LEDC_CHANNEL   LEDC_CHANNEL_0

#define TASK_STACK          4096

/* Indices sensor_hub (no se renombran). */
#define IDX_TURBIDEZ   0
#define IDX_PH         1
#define IDX_EC         2
#define IDX_TEMP       3
#define IDX_ORP        4
#define IDX_TDS        5

#define NVS_NAMESPACE  "sensor-drv-v1"

#define CAL_SENSOR_COUNT 5
static const char *const s_cal_keys[CAL_SENSOR_COUNT] = { "turb", "ph", "ec", "temp", "orp" };
static uint32_t s_cal_epoch[CAL_SENSOR_COUNT];

typedef enum {
    EST_OK,
    EST_SIN_CALIBRAR,
    EST_NO_HABILITADO,
    EST_ERROR_I2C,
    EST_TIEMPO_ADC,
    EST_SIN_TEMPERATURA,
    EST_FUERA_DE_RANGO,
    EST_INESTABLE,
    EST_PUNTOS_INVALIDOS,
    EST_ERROR_GUARDADO,
} estado_t;

typedef struct { float a, b; bool valido; } ajuste_t;

typedef struct {
    float valor;
    float mVadc;
    float mVmodulo;
    float temperaturaC;
    int8_t nivelGPIO;
} lectura_t;

static i2c_master_bus_handle_t s_bus;
static i2c_master_dev_handle_t s_adc;
static onewire_bus_handle_t s_ow;
static ds18b20_device_handle_t s_ds18b20;
static nvs_handle_t s_nvs;
static bool s_nvs_ok;
static bool s_escala_ec_alta;
static ajuste_t s_ph, s_ec, s_orp, s_turbidez, s_temperatura;
static SemaphoreHandle_t s_adj_lock;
static TaskHandle_t s_task;
static volatile bool s_run;

/* ------------------------- tiempo ------------------------- */
static uint32_t instante_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }
static void esperar_ms(uint32_t ms) { vTaskDelay(pdMS_TO_TICKS(ms) + 1); }

/* ------------------------- NVS ---------------------------- */
static void cargar(const char *clave, ajuste_t *destino)
{
    float datos[2];
    size_t longitud = sizeof(datos);
    if (s_nvs_ok &&
        nvs_get_blob(s_nvs, clave, datos, &longitud) == ESP_OK &&
        longitud == sizeof(datos) && isfinite(datos[0]) && isfinite(datos[1])) {
        *destino = (ajuste_t){ datos[0], datos[1], true };
    }
}

static esp_err_t guardar(const char *clave, ajuste_t *destino, float a, float b)
{
    const float datos[2] = { a, b };
    esp_err_t err = ESP_ERR_NVS_NOT_INITIALIZED;
    if (!s_nvs_ok) return err;

    err = nvs_set_blob(s_nvs, clave, datos, sizeof(datos));
    if (err != ESP_OK) return err;

    int cal_sensor = -1;
    for (int i = 0; i < CAL_SENSOR_COUNT; i++) {
        if (strcmp(clave, s_cal_keys[i]) == 0) { cal_sensor = i; break; }
    }

    uint32_t epoch = 0;
    time_t now = time(NULL);
    if (now > 0) epoch = (uint32_t)now;

    char cal_key[16];
    snprintf(cal_key, sizeof(cal_key), "cal_%s", clave);
    err = nvs_set_u32(s_nvs, cal_key, epoch);
    if (err != ESP_OK) return err;
    err = nvs_commit(s_nvs);
    if (err != ESP_OK) return err;

    xSemaphoreTake(s_adj_lock, portMAX_DELAY);
    *destino = (ajuste_t){ a, b, true };
    if (cal_sensor >= 0) s_cal_epoch[cal_sensor] = epoch;
    xSemaphoreGive(s_adj_lock);
    return ESP_OK;
}

static void cargar_cal_epoch(void)
{
    if (!s_nvs_ok) return;
    for (int i = 0; i < CAL_SENSOR_COUNT; i++) {
        char cal_key[16];
        snprintf(cal_key, sizeof(cal_key), "cal_%s", s_cal_keys[i]);
        uint32_t epoch = 0;
        if (nvs_get_u32(s_nvs, cal_key, &epoch) == ESP_OK) s_cal_epoch[i] = epoch;
    }
}

static ajuste_t snapshot(const ajuste_t *a)
{
    ajuste_t copy;
    xSemaphoreTake(s_adj_lock, portMAX_DELAY);
    copy = *a;
    xSemaphoreGive(s_adj_lock);
    return copy;
}

/* --------------------- ADS1115 (I2C) ---------------------- */
static bool leer_registro(uint8_t registro, uint16_t *valor)
{
    uint8_t datos[2];
    if (i2c_master_transmit_receive(s_adc, &registro, 1, datos, sizeof(datos),
                                    I2C_TIMEOUT_MS) != ESP_OK) return false;
    *valor = ((uint16_t)datos[0] << 8) | datos[1];
    return true;
}

static estado_t leer_analogico(uint8_t canal, float divisor, lectura_t *r)
{
    /* OS=1, AINx-GND, PGA +-4.096V, single-shot, 128SPS, comparador off. */
    const uint16_t config = 0xC383 | ((uint16_t)canal << 12);
    int32_t suma = 0;
    for (uint8_t i = 0; i < MUESTRAS_ADC; ++i) {
        const uint8_t datos[3] = { 1, (uint8_t)(config >> 8), (uint8_t)config };
        if (i2c_master_transmit(s_adc, datos, sizeof(datos), I2C_TIMEOUT_MS) != ESP_OK)
            return EST_ERROR_I2C;
        const uint32_t inicio = instante_ms();
        esperar_ms(9);
        uint16_t estado;
        for (;;) {
            if (!leer_registro(1, &estado)) return EST_ERROR_I2C;
            if (estado & 0x8000) break;
            if (instante_ms() - inicio >= 40) return EST_TIEMPO_ADC;
            esperar_ms(1);
        }
        uint16_t dato;
        if (!leer_registro(0, &dato)) return EST_ERROR_I2C;
        suma += (int16_t)dato;
    }
    r->mVadc = (suma * 0.125f) / MUESTRAS_ADC;
    r->mVmodulo = r->mVadc * divisor;
    /* senal pegada a riel => saturacion / falta alimentacion */
    return (r->mVadc > 1.0f && r->mVadc < 3290.0f) ? EST_OK : EST_FUERA_DE_RANGO;
}

/* --------------------- DS18B20 (1-Wire) ------------------- */
static estado_t leer_temperatura(float *cruda)
{
    if (!s_ow) {
        onewire_bus_config_t bc = {0};
        bc.bus_gpio_num = PIN_DS18B20;
        onewire_bus_rmt_config_t rc = {0};
        rc.max_rx_bytes = 10;
        if (onewire_new_bus_rmt(&bc, &rc, &s_ow) != ESP_OK) return EST_SIN_TEMPERATURA;
    }
    if (!s_ds18b20) {
        ds18b20_config_t cfg;
        if (ds18b20_new_device_from_bus(s_ow, &cfg, &s_ds18b20) != ESP_OK) return EST_SIN_TEMPERATURA;
    }
    float lectura;
    if (ds18b20_trigger_temperature_conversion(s_ds18b20) != ESP_OK ||
        ds18b20_get_temperature(s_ds18b20, &lectura) != ESP_OK ||
        !isfinite(lectura) || lectura < -55.0f || lectura > 125.0f) {
        return EST_SIN_TEMPERATURA;
    }
    *cruda = lectura;
    return EST_OK;
}

static bool voltaje_valido(float mv, float maximo)
{
    return isfinite(mv) && mv > 1.0f && mv < maximo;
}
static bool temperatura_ec_valida(float c) { return isfinite(c) && c >= 0.0f && c <= 40.0f; }
static float compensacion_ec(float c) { return 1.0f + EC_ALPHA * (c - 25.0f); }

/* ------------------- actuadores seguros ------------------- */
typedef enum {
    CYCLE_FILL,
    CYCLE_MEASURE,
    CYCLE_DRAIN,
    CYCLE_WAIT,
} cycle_state_t;

static cycle_state_t s_cycle_state = CYCLE_WAIT;
static bool s_outputs_ready;
static volatile uint32_t s_wait_ms = T_WAIT_MS_DEFAULT;

static const char *cycle_state_text(cycle_state_t st)
{
    switch (st) {
    case CYCLE_FILL: return "FILL";
    case CYCLE_MEASURE: return "MEASURE";
    case CYCLE_DRAIN: return "DRAIN";
    case CYCLE_WAIT: return "WAIT";
    default: return "UNKNOWN";
    }
}

static void pump_off(void)
{
    if (!s_outputs_ready) return;
    ledc_set_duty(PUMP_LEDC_MODE, PUMP_LEDC_CHANNEL, 0);
    ledc_update_duty(PUMP_LEDC_MODE, PUMP_LEDC_CHANNEL);
}

static void valve_off(void);

static void pump_on_low(void)
{
    if (!s_outputs_ready) return;
    valve_off();                  /* nunca llenar y vaciar */
    ledc_set_duty(PUMP_LEDC_MODE, PUMP_LEDC_CHANNEL, PUMP_PWM_DUTY);
    ledc_update_duty(PUMP_LEDC_MODE, PUMP_LEDC_CHANNEL);
}

static void valve_off(void)
{
    if (!s_outputs_ready) return;
    gpio_set_level(VALVE_GPIO, 0);
}

static void valve_on(void)
{
    if (!s_outputs_ready) return;
    pump_off();                   /* siempre parar bomba antes de vaciar */
    valve_off();
    /* ON/OFF electroválvula, pin ACT1=HIGH activa; verificar N.C. + sentido. */
    gpio_set_level(VALVE_GPIO, 1);
}

static void cycle_safe_stop(void)
{
    pump_off();
    valve_off();
    if (s_outputs_ready) gpio_set_level(ACT_EN_GPIO, 0);
}

static void enter_cycle(cycle_state_t st)
{
    s_cycle_state = st;
    ESP_LOGI(TAG, "CICLO %s", cycle_state_text(st));
}

static bool cycle_wait(uint32_t ms)
{
    /* Trocea esperas para poder parar seguro; no hay condicion de nivel. */
    uint32_t chunks = ms / 50u;
    for (uint32_t i = 0; i < chunks; i++) {
        if (!s_run) return false;
        esperar_ms(50u);
    }
    if (ms % 50u && s_run) esperar_ms(ms % 50u);
    return s_run;
}

/* ----------------------- publicar ------------------------- */
static void publish(uint8_t idx, float value, bool valid)
{
    if (!valid) value = 0.0f;      /* no propagar NaN a alarmas/JSON/historial */
    sensor_hub_set_measurement(idx, value, valid);
}

/* ---------------------- medicion -------------------------- */
static void sample_once(void)
{
    /* Temperatura una vez; se usa para publicar T y compensar EC/TDS. */
    ajuste_t temp_cal = snapshot(&s_temperatura);
    float cruda = NAN, tempC = NAN;
    estado_t temp_st = leer_temperatura(&cruda);
    bool temp_ok = (temp_st == EST_OK);
    if (temp_ok) tempC = cruda + (temp_cal.valido ? temp_cal.a : 0.0f);
    ESP_LOGI(TAG, "RAW T st=%d cruda=%.2f comp=%.2f cal=%d", (int)temp_st,
             (double)(temp_ok ? cruda : NAN), (double)tempC, (int)temp_cal.valido);

    /* Temperatura (txt: raw + offset; valido solo si calibrada). */
    publish(IDX_TEMP, tempC, temp_ok && temp_cal.valido);
    /* EC tambien usa temperatura cruda+offset si legible, aunque no calibrada. */

    /* pH */
    {
        lectura_t r = { .valor = NAN, .mVadc = NAN, .mVmodulo = NAN, .temperaturaC = NAN, .nivelGPIO = -1 };
        estado_t st = leer_analogico(CANAL_PH, 1.0f, &r);
        ajuste_t ph = snapshot(&s_ph);
        ESP_LOGI(TAG, "RAW pH st=%d mVadc=%.1f mVmod=%.1f cal=%d",
                 (int)st, (double)r.mVadc, (double)r.mVmodulo, (int)ph.valido);
        if (st == EST_OK && ph.valido) {
            float v = ph.a * r.mVmodulo + ph.b;
            bool ok = (v >= 0.0f && v <= 14.0f);
            publish(IDX_PH, v, ok);
        } else {
            publish(IDX_PH, NAN, false);
        }
    }

    /* ORP */
    {
        lectura_t r = { .valor = NAN, .mVadc = NAN, .mVmodulo = NAN, .temperaturaC = NAN, .nivelGPIO = -1 };
        estado_t st = leer_analogico(CANAL_ORP, 2.0f, &r);
        ajuste_t orp = snapshot(&s_orp);
        ESP_LOGI(TAG, "RAW ORP st=%d mVadc=%.1f mVmod=%.1f cal=%d",
                 (int)st, (double)r.mVadc, (double)r.mVmodulo, (int)orp.valido);
        if (st == EST_OK && !(r.mVmodulo > ORP_ALIMENTACION_MV + 50.0f)) {
            float v = 0.4f * ORP_ALIMENTACION_MV - r.mVmodulo;
            if (orp.valido) v += orp.a;
            publish(IDX_ORP, v, orp.valido);
        } else {
            publish(IDX_ORP, NAN, false);
        }
    }

    /* Turbidez (% relativa). */
    {
        lectura_t r = { .valor = NAN, .mVadc = NAN, .mVmodulo = NAN, .temperaturaC = NAN, .nivelGPIO = -1 };
        estado_t st = leer_analogico(CANAL_TURBIDEZ, 2.0f, &r);
        ajuste_t turb = snapshot(&s_turbidez);
        ESP_LOGI(TAG, "RAW TURB st=%d mVadc=%.1f mVmod=%.1f cal=%d",
                 (int)st, (double)r.mVadc, (double)r.mVmodulo, (int)turb.valido);
        if (st == EST_OK && turb.valido && turb.a != turb.b) {
            float v = 100.0f * (turb.a - r.mVmodulo) / (turb.a - turb.b);
            bool ok = (v >= 0.0f && v <= 100.0f);
            publish(IDX_TURBIDEZ, v, ok);
        } else {
            publish(IDX_TURBIDEZ, NAN, false);
        }
    }

    /* Conductividad (mS/cm a 25C) + TDS (mg/L) de UNA sola lectura EC. */
    {
        lectura_t r = { .valor = NAN, .mVadc = NAN, .mVmodulo = NAN, .temperaturaC = NAN, .nivelGPIO = -1 };
        estado_t st = leer_analogico(CANAL_EC, 1.0f, &r);
        ajuste_t ec = snapshot(&s_ec);
        bool ok = false;
        float ec25 = NAN, tds = NAN;
        ESP_LOGI(TAG, "RAW EC st=%d mVadc=%.1f mVmod=%.1f cal=%d temp_ok=%d",
                 (int)st, (double)r.mVadc, (double)r.mVmodulo, (int)ec.valido, (int)temp_ok);

        if (st == EST_OK && temp_ok && temperatura_ec_valida(tempC)) {
            r.temperaturaC = tempC;
            if (ec.valido) {
                float ec_cruda = r.mVmodulo / EC_MV_POR_MS_CM;
                float previa = ec_cruda * (s_escala_ec_alta ? ec.b : ec.a);
                if (previa > 2.5f) s_escala_ec_alta = true;
                else if (previa < 2.0f) s_escala_ec_alta = false;
                float medida = ec_cruda * (s_escala_ec_alta ? ec.b : ec.a);
                if (medida >= 1.0f && medida <= 15.0f) {
                    ec25 = medida / compensacion_ec(tempC);
                    tds = ec25 * 1000.0f * FACTOR_TDS;   /* mg/L estimado */
                    ok = isfinite(ec25) && isfinite(tds);
                }
            }
        }
        publish(IDX_EC, ec25, ok);
        publish(IDX_TDS, tds, ok);
    }
}

static void cycle_task(void *arg)
{
    (void)arg;

    /* FILL -> MEASURE -> DRAIN -> WAIT -> FILL ... */
    while (s_run) {
        /* ---------- FILL: bomba ON/PWM_LOW; valvula OFF ---------- */
        pump_off(); valve_off();
        enter_cycle(CYCLE_FILL);
        pump_on_low();                /* internamente vuelve a dejar valvula OFF */
        if (!cycle_wait(T_FILL_MS)) break;
        pump_off();                    /* PUMP OFF antes de medir */

        /* ---------- MEASURE: pump OFF; valvula OFF; leer TODOS ---------- */
        pump_off(); valve_off();
        enter_cycle(CYCLE_MEASURE);
        uint32_t measure_start = instante_ms();
        sample_once();                 /* invalidos se registran; no bloquea indefinidamente */
        uint32_t elapsed = instante_ms() - measure_start;
        if (s_run && elapsed < T_MEASURE_MS && !cycle_wait(T_MEASURE_MS - elapsed)) break;
        pump_off(); valve_off();

        /* ---------- DRAIN: pump OFF; valvula ON despues de TODOS ---------- */
        enter_cycle(CYCLE_DRAIN);
        valve_on();                    /* internamente vuelve a dejar pump OFF */
        if (!cycle_wait(T_DRAIN_MS)) break;
        valve_off();                    /* valvula OFF tras T_DRAIN */
        pump_off();

        /* ---------- WAIT: outputs OFF; repetir tras T_WAIT ---------- */
        pump_off(); valve_off();
        enter_cycle(CYCLE_WAIT);
        if (!cycle_wait(s_wait_ms)) break;
    }

    cycle_safe_stop();
    s_cycle_state = CYCLE_WAIT;
    s_task = NULL;
    vTaskDelete(NULL);
}

/* --------------------- hardware init ---------------------- */
static esp_err_t iniciar_actuadores(void)
{
    /* ACTIVE-HIGH con pull-down hardware; iniciar seguro: outputs LOW. */
    gpio_reset_pin(PUMP_GPIO);
    gpio_reset_pin(VALVE_GPIO);
    gpio_reset_pin(ACT_EN_GPIO);
    gpio_set_level(PUMP_GPIO, 0);
    gpio_set_level(VALVE_GPIO, 0);
    gpio_set_level(ACT_EN_GPIO, 0);
    gpio_set_direction(PUMP_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_direction(VALVE_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_direction(ACT_EN_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(PUMP_GPIO, 0);
    gpio_set_level(VALVE_GPIO, 0);
    gpio_set_level(ACT_EN_GPIO, 0);

    ledc_timer_config_t timer = {0};
    timer.speed_mode = PUMP_LEDC_MODE;
    timer.timer_num = PUMP_LEDC_TIMER;
    timer.duty_resolution = LEDC_TIMER_10_BIT;
    timer.freq_hz = PUMP_PWM_FREQ_HZ;
    timer.clk_cfg = LEDC_AUTO_CLK;
    esp_err_t err = ledc_timer_config(&timer);
    if (err != ESP_OK) return err;

    ledc_channel_config_t ch = {0};
    ch.gpio_num = PUMP_GPIO;
    ch.speed_mode = PUMP_LEDC_MODE;
    ch.channel = PUMP_LEDC_CHANNEL;
    ch.intr_type = LEDC_INTR_DISABLE;
    ch.timer_sel = PUMP_LEDC_TIMER;
    ch.duty = 0;
    ch.hpoint = 0;
    err = ledc_channel_config(&ch);
    if (err != ESP_OK) return err;

    s_outputs_ready = true;
    pump_off();
    valve_off();
    gpio_set_level(ACT_EN_GPIO, 0);
    return ESP_OK;
}

static esp_err_t iniciar_i2c(void)
{
    i2c_master_bus_config_t bc = {0};
    bc.i2c_port = I2C_PORT;
    bc.sda_io_num = PIN_I2C_SDA;
    bc.scl_io_num = PIN_I2C_SCL;
    bc.clk_source = I2C_CLK_SRC_DEFAULT;
    bc.glitch_ignore_cnt = 7;
    esp_err_t err = i2c_new_master_bus(&bc, &s_bus);
    if (err != ESP_OK) return err;
    i2c_device_config_t dc = {0};
    dc.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dc.device_address = ADS1115_ADDR;
    dc.scl_speed_hz = I2C_FREQ_HZ;
    err = i2c_master_bus_add_device(s_bus, &dc, &s_adc);
    if (err != ESP_OK) { i2c_del_master_bus(s_bus); s_bus = NULL; return err; }
    return ESP_OK;
}

static esp_err_t cycle_task_create(void)
{
    if (s_task) return ESP_OK;
    if (xTaskCreate(cycle_task, "sensor_cycle", TASK_STACK, NULL, 1, &s_task) != pdPASS) {
        s_task = NULL;
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

/* -------------------------- API --------------------------- */
esp_err_t sensor_driver_start(void)
{
    if (s_task) return ESP_OK;

    s_adj_lock = xSemaphoreCreateMutex();
    if (!s_adj_lock) return ESP_ERR_NO_MEM;

    esp_err_t err = sensor_hub_init();
    if (err != ESP_OK) return err;

    /* NVS ya inicializado en app_main; NO nvs_flash_init aqui. */
    esp_err_t nvs_err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &s_nvs);
    if (nvs_err == ESP_OK) {
        s_nvs_ok = true;
        cargar("ph", &s_ph);
        cargar("ec", &s_ec);
        cargar("orp", &s_orp);
        cargar("turb", &s_turbidez);
        cargar("temp", &s_temperatura);
        cargar_cal_epoch();
    } else {
        s_nvs_ok = false;
        ESP_LOGW(TAG, "NVS calibracion no disponible: %s", esp_err_to_name(nvs_err));
    }

    err = iniciar_actuadores();
    if (err != ESP_OK) {
        cycle_safe_stop();
        ESP_LOGE(TAG, "ACT init %s", esp_err_to_name(err));
        return err;
    }

    err = iniciar_i2c();
    if (err != ESP_OK) {
        cycle_safe_stop();
        ESP_LOGE(TAG, "I2C init %s", esp_err_to_name(err));
        return err;
    }

    /* Con outputs ya inactivos, habilitar drivers. Ciclo comienza en FILL. */
    gpio_set_level(ACT_EN_GPIO, 1);
    s_run = true;
    s_cycle_state = CYCLE_WAIT;
    err = cycle_task_create();
    if (err != ESP_OK) {
        s_run = false;
        cycle_safe_stop();
        ESP_LOGE(TAG, "No se pudo crear sensor_cycle");
        return err;
    }
    ESP_LOGI(TAG, "Sensor driver + CICLO arrancado (FILL=%u MEASURE=%u DRAIN=%u WAIT=%u; PWM=%u%%)",
             (unsigned)T_FILL_MS, (unsigned)T_MEASURE_MS, (unsigned)T_DRAIN_MS,
             (unsigned)s_wait_ms, (unsigned)PUMP_PWM_DUTY_PCT);
    ESP_LOGI(TAG, "I2C SDA=%d SCL=%d DS18B20=%d; PUMP=ACT2/GPIO5 VALVE=ACT1/GPIO4 ACT_EN=GPIO15",
             (int)PIN_I2C_SDA, (int)PIN_I2C_SCL, (int)PIN_DS18B20);
    return ESP_OK;
}

void sensor_driver_set_wait_ms(uint32_t wait_ms)
{
    /* Con ciclo en marcha; se aplica cuando comience el siguiente WAIT.
     * No acorta una espera WAIT que ya este en curso.
     * wait_ms=60000 = 1 min; valores mayores para periodo definido. */
    s_wait_ms = wait_ms;
}

/* ----------------- calibracion interactiva ---------------- */
bool sensor_driver_is_calibrated(uint8_t sensor)
{
    bool calibrated = false;
    if (!s_adj_lock) return false;
    xSemaphoreTake(s_adj_lock, portMAX_DELAY);
    switch (sensor) {
    case IDX_TURBIDEZ: calibrated = s_turbidez.valido; break;
    case IDX_PH:       calibrated = s_ph.valido; break;
    case IDX_EC:
    case IDX_TDS:      calibrated = s_ec.valido; break;
    case IDX_TEMP:     calibrated = s_temperatura.valido; break;
    case IDX_ORP:      calibrated = s_orp.valido; break;
    default: break;
    }
    xSemaphoreGive(s_adj_lock);
    return calibrated;
}

uint32_t sensor_driver_calibration_epoch(uint8_t sensor)
{
    uint32_t epoch = 0;
    if (!s_adj_lock || sensor >= CAL_SENSOR_COUNT) return 0;
    xSemaphoreTake(s_adj_lock, portMAX_DELAY);
    epoch = s_cal_epoch[sensor];
    xSemaphoreGive(s_adj_lock);
    return epoch;
}

void sensor_driver_calibration_enter(void)
{
    if (!s_outputs_ready) return;
    s_run = false;
    cycle_safe_stop();                  /* valvula/bomba OFF; ACT_EN low */
    uint32_t inicio = instante_ms();
    while (s_task && (instante_ms() - inicio) < 2000u) esperar_ms(50u);
    cycle_safe_stop();
}

void sensor_driver_calibration_leave(void)
{
    if (!s_outputs_ready || !s_adc) return;
    pump_off(); valve_off();
    gpio_set_level(ACT_EN_GPIO, 1);
    s_run = true;
    esp_err_t err = cycle_task_create();
    if (err != ESP_OK) {
        s_run = false;
        cycle_safe_stop();
        ESP_LOGE(TAG, "Calibracion: no reanuda ciclo %s", esp_err_to_name(err));
    }
}

static esp_err_t read_analog_mv(uint8_t canal, float divisor, float *mv_module)
{
    if (!mv_module || !s_adc) return ESP_ERR_INVALID_STATE;
    lectura_t r = { .valor = NAN, .mVadc = NAN, .mVmodulo = NAN, .temperaturaC = NAN, .nivelGPIO = -1 };
    if (leer_analogico(canal, divisor, &r) != EST_OK) return ESP_FAIL;
    *mv_module = r.mVmodulo;
    return ESP_OK;
}

esp_err_t sensor_driver_read_ph_mv(float *mv_module)
{
    return read_analog_mv(CANAL_PH, 1.0f, mv_module);
}

esp_err_t sensor_driver_read_ec_mv(float *mv_module)
{
    return read_analog_mv(CANAL_EC, 1.0f, mv_module);
}

esp_err_t sensor_driver_read_orp_mv(float *mv_module)
{
    return read_analog_mv(CANAL_ORP, 2.0f, mv_module);
}

esp_err_t sensor_driver_read_turbidez_mv(float *mv_module)
{
    return read_analog_mv(CANAL_TURBIDEZ, 2.0f, mv_module);
}

esp_err_t sensor_driver_read_temperature_c(float *temperature_c)
{
    if (!temperature_c) return ESP_ERR_INVALID_ARG;
    float cruda;
    if (leer_temperatura(&cruda) != EST_OK) return ESP_FAIL;
    ajuste_t cal = snapshot(&s_temperatura);
    *temperature_c = cruda + (cal.valido ? cal.a : 0.0f);
    return ESP_OK;
}

void sensor_driver_stop(void)
{
    s_run = false;
    cycle_safe_stop();
    if (s_adc) { i2c_master_bus_rm_device(s_adc); s_adc = NULL; }
    if (s_bus) { i2c_del_master_bus(s_bus); s_bus = NULL; }
    if (s_nvs_ok) { nvs_close(s_nvs); s_nvs_ok = false; }
}

/* -------------------- calibracion ------------------------- */
esp_err_t sensor_driver_cal_ph(float mv7, float ph7, float mv4, float ph4)
{
    if (!voltaje_valido(mv7, 3010.0f) || !voltaje_valido(mv4, 3010.0f) ||
        !isfinite(ph7) || ph7 < 6.5f || ph7 > 7.5f ||
        !isfinite(ph4) || ph4 < 3.5f || ph4 > 4.5f || mv4 - mv7 < 30.0f)
        return ESP_ERR_INVALID_ARG;
    float pendiente = (ph4 - ph7) / (mv4 - mv7);
    float intercepto = ph7 - pendiente * mv7;
    return guardar("ph", &s_ph, pendiente, intercepto);
}

esp_err_t sensor_driver_cal_ec(float mv1413, float temp1413, float mv12880, float temp12880)
{
    if (!voltaje_valido(mv1413, 3290.0f) || !voltaje_valido(mv12880, 3290.0f) ||
        !temperatura_ec_valida(temp1413) || !temperatura_ec_valida(temp12880) || mv12880 <= mv1413)
        return ESP_ERR_INVALID_ARG;
    float k_baja = EC_MV_POR_MS_CM * 1.413f * compensacion_ec(temp1413) / mv1413;
    float k_alta = EC_MV_POR_MS_CM * 12.88f * compensacion_ec(temp12880) / mv12880;
    if (k_baja <= 0.5f || k_baja >= 1.5f || k_alta <= 0.5f || k_alta >= 1.5f) return ESP_ERR_INVALID_ARG;
    esp_err_t err = guardar("ec", &s_ec, k_baja, k_alta);
    if (err != ESP_OK) return err;
    s_escala_ec_alta = false;
    return ESP_OK;
}

esp_err_t sensor_driver_cal_orp(float referencia_mv)
{
    if (!isfinite(referencia_mv) || fabsf(referencia_mv) > 2000.0f) return ESP_ERR_INVALID_ARG;
    lectura_t r = { .valor = NAN, .mVadc = NAN, .mVmodulo = NAN, .temperaturaC = NAN, .nivelGPIO = -1 };
    estado_t st = leer_analogico(CANAL_ORP, 2.0f, &r);
    if (st != EST_OK) return ESP_FAIL;
    float nominal = 0.4f * ORP_ALIMENTACION_MV - r.mVmodulo;
    return guardar("orp", &s_orp, referencia_mv - nominal, 0.0f);
}

esp_err_t sensor_driver_cal_turbidez(float mv_claro, float mv_turbio)
{
    if (!voltaje_valido(mv_claro, 5050.0f) || !voltaje_valido(mv_turbio, 5050.0f) ||
        mv_claro - mv_turbio < 10.0f) return ESP_ERR_INVALID_ARG;
    return guardar("turb", &s_turbidez, mv_claro, mv_turbio);
}

esp_err_t sensor_driver_cal_temperatura(float referencia_c)
{
    if (!isfinite(referencia_c) || referencia_c < -55.0f || referencia_c > 125.0f) return ESP_ERR_INVALID_ARG;
    float cruda;
    if (leer_temperatura(&cruda) != EST_OK) return ESP_FAIL;
    return guardar("temp", &s_temperatura, referencia_c - cruda, 0.0f);
}
