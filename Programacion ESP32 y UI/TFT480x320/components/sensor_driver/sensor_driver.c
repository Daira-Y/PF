#include "sensor_driver.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "driver/gpio.h"
#include "driver/i2c_master.h"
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
#define SAMPLE_PERIOD_MS    2000
#define TASK_STACK          4096

/* Indices sensor_hub (no se renombran). */
#define IDX_TURBIDEZ   0
#define IDX_PH         1
#define IDX_EC         2
#define IDX_TEMP       3
#define IDX_ORP        4
#define IDX_TDS        5

#define NVS_NAMESPACE  "sensor-driver-v1"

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
    if (s_nvs_ok) {
        err = nvs_set_blob(s_nvs, clave, datos, sizeof(datos));
        if (err == ESP_OK) err = nvs_commit(s_nvs);
    }
    if (err != ESP_OK) return err;
    xSemaphoreTake(s_adj_lock, portMAX_DELAY);
    *destino = (ajuste_t){ a, b, true };
    xSemaphoreGive(s_adj_lock);
    return ESP_OK;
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
    bool temp_ok = (leer_temperatura(&cruda) == EST_OK);
    if (temp_ok) tempC = cruda + (temp_cal.valido ? temp_cal.a : 0.0f);

    /* Temperatura (txt: raw + offset; valido solo si calibrada). */
    publish(IDX_TEMP, tempC, temp_ok && temp_cal.valido);
    /* EC tambien usa temperatura cruda+offset si legible, aunque no calibrada. */

    /* pH */
    {
        lectura_t r = { .valor = NAN, .mVadc = NAN, .mVmodulo = NAN, .temperaturaC = NAN, .nivelGPIO = -1 };
        estado_t st = leer_analogico(CANAL_PH, 1.0f, &r);
        ajuste_t ph = snapshot(&s_ph);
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

static void sensor_task(void *arg)
{
    (void)arg;
    while (s_run) {
        esperar_ms(SAMPLE_PERIOD_MS);     /* deja que MQTT arranque tras nosotros */
        if (!s_run) break;
        sample_once();
    }
    vTaskDelete(NULL);
}

/* --------------------- hardware init ---------------------- */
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

/* -------------------------- API --------------------------- */
esp_err_t sensor_driver_start(void)
{
    if (s_task) return ESP_OK;

    s_adj_lock = xSemaphoreCreateMutex();
    if (!s_adj_lock) return ESP_ERR_NO_MEM;

    esp_err_t err = sensor_hub_init();
    if (err != ESP_OK) return err;

    /* NVS ya inicializado en app_main; NO nvs_flash_init aqui. */
    if (nvs_open(NVS_NAMESPACE, NVS_READWRITE, &s_nvs) == ESP_OK) {
        s_nvs_ok = true;
        cargar("ph", &s_ph);
        cargar("ec", &s_ec);
        cargar("orp", &s_orp);
        cargar("turb", &s_turbidez);
        cargar("temp", &s_temperatura);
    } else {
        s_nvs_ok = false;
        ESP_LOGW(TAG, "NVS calibracion no disponible");
    }

    err = iniciar_i2c();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2C init %s", esp_err_to_name(err));
        return err;
    }

    s_run = true;
    if (xTaskCreate(sensor_task, "sensor_driver", TASK_STACK, NULL, 1, &s_task) != pdPASS) {
        s_task = NULL; s_run = false;
        ESP_LOGE(TAG, "No se pudo crear sensor_task");
        return ESP_ERR_NO_MEM;
    }
    ESP_LOGI(TAG, "Sensor driver arrancado (ADS1115@0x48 SDA=%d SCL=%d DS18B20=%d)",
             (int)PIN_I2C_SDA, (int)PIN_I2C_SCL, (int)PIN_DS18B20);
    return ESP_OK;
}

void sensor_driver_stop(void)
{
    s_run = false;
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
