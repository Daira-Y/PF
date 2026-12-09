#include "calibration_ui.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "esp_log.h"
#include "lvgl.h"
#include "screens.h"
#include "sensor_driver.h"

#define CAL_SENSORS 5

#define CAL_STABLE_SAMPLES   5      /* 5 x 500 ms ~= 3-4 s rolling window */
#define CAL_STABLE_TICK_MS   500

#define COLOR_OK    0x16a34a
#define COLOR_WARN  0xf69e0b
#define COLOR_GRAY  0x6b7280

/* Referencias que no estan en el repo. Ajustar al estandar REAL usado. */
#ifndef CAL_TEMP_REFERENCE_C
#define CAL_TEMP_REFERENCE_C   25.0f   /* p.ej. referencia 25 C */
#endif
#ifndef CAL_ORP_REFERENCE_MV
#define CAL_ORP_REFERENCE_MV   222.0f  /* solucion ORP de referencia */
#endif

/* pH + Conductividad: referencias impresas por Sensores.txt / fabricante. */
#define CAL_PH_REF1   7.0f
#define CAL_PH_REF2   4.0f
#define CAL_EC_REF1_US 1413.0f
#define CAL_EC_REF2_MS 12.88f

enum cal_sensor_t {
    CAL_TURBIDEZ = 0,
    CAL_PH,
    CAL_EC,
    CAL_TEMPERATURA,
    CAL_ORP,
};

enum view_state_t {
    VIEW_IDLE,
    VIEW_STEP,
    VIEW_DONE,
    VIEW_ERROR,
};

static const char *const s_sensor_names[CAL_SENSORS] = {
    "Turbidez", "pH", "Conductividad", "Temperatura", "ORP",
};
static const uint8_t s_step_counts[CAL_SENSORS] = { 2, 2, 2, 1, 1 };

/* Pasos que requieren tomar un punto/capturar una lectura.
 * Temperatura y ORP son de un solo punto; temperatura tiene menos pasos. */

static uint8_t s_sensor;
static uint8_t s_step;
static bool s_busy;
static bool s_was_calibration;
static enum view_state_t s_view;

static float s_mv_claro;
static float s_mv7;
static float s_mv1413;
static float s_temp1413;

static lv_obj_t *s_sensor_btns[CAL_SENSORS];
static lv_obj_t *s_live;
static float s_live_values[CAL_STABLE_SAMPLES];
static uint8_t s_live_count;
static uint8_t s_live_pos;
static bool s_live_valid;
static bool s_live_stable;
static char s_title[64];
static char s_text[1536];

static void set_label(lv_obj_t *obj, const char *text)
{
    if (!obj || !text) return;
    if (strcmp(lv_label_get_text(obj), text) != 0) lv_label_set_text(obj, text);
}

static void set_color(lv_obj_t *obj, uint32_t color)
{
    if (obj) lv_obj_set_style_text_color(obj, lv_color_hex(color), LV_PART_MAIN | LV_STATE_DEFAULT);
}

static const char *step_text(uint8_t sensor, uint8_t step)
{
    switch (sensor) {
    case CAL_TURBIDEZ:
        return step == 0
            ? "1. Sumerge la sonda en agua clara; espera que se estabilice.\nPulsa Siguiente para capturar V_claro."
            : "2. Sumerge la sonda en la muestra turbida de referencia; espera.\nPulsa Siguiente para capturar V_turbio y calibrar.";
    case CAL_PH:
        return step == 0
            ? "1. Enjuaga con agua destilada; sumerge en buffer pH 7; espera.\nPulsa Siguiente para capturar punto pH 7."
            : "2. Enjuaga; sumerge en buffer pH 4; espera.\nPulsa Siguiente para capturar punto pH 4 y calibrar.";
    case CAL_EC:
        return step == 0
            ? "1. Enjuaga y seca; sumerge en 1413 uS/cm; espera.\nPulsa Siguiente para capturar punto bajo + temperatura."
            : "2. Enjuaga; sumerge en 12.88 mS/cm; espera.\nPulsa Siguiente para capturar punto alto + temperatura y calibrar.";
    case CAL_TEMPERATURA:
        return "1. Coloca la sonda en referencia conocida; espera estabilizacion.\nPulsa Siguiente para calibrar.";
    case CAL_ORP:
        return "1. Sumerge la sonda en solucion ORP de referencia; espera.\nPulsa Siguiente para calibrar.";
    default:
        return "Pulsa Siguiente.";
    }
}

static void idle_instructions(uint8_t sensor, char *out, size_t len)
{
    switch (sensor) {
    case CAL_TURBIDEZ:
        snprintf(out, len,
            "1. Conecta la sonda turbidez a 5 V + GND; enjuaga.\n"
            "2. Sumerge en agua clara; espera; pulsa Siguiente.\n"
            "3. Sumerge en muestra turbida de referencia; espera; pulsa Siguiente.\n"
            "Calibra escala relativa V_claro/V_turbio, no NTU.");
        break;
    case CAL_PH:
        snprintf(out, len,
            "1. Conecta pH a 3.3 V + GND; enjuaga con agua destilada; seca.\n"
            "2. Sumerge en buffer pH 7; espera; pulsa Siguiente.\n"
            "3. Enjuaga; sumerge en buffer pH 4; espera; pulsa Siguiente.\n"
            "Se calibran dos puntos pH 7 + pH 4.");
        break;
    case CAL_EC:
        snprintf(out, len,
            "1. Conecta Conductividad a 3.3 V + GND; enjuaga y seca.\n"
            "2. Sumerge en 1413 uS/cm; espera; pulsa Siguiente.\n"
            "3. Enjuaga; sumerge en 12.88 mS/cm; espera; pulsa Siguiente.\n"
            "Se calibran dos puntos K=1; temperatura incluida.");
        break;
    case CAL_TEMPERATURA:
        snprintf(out, len,
            "1. Conecta DS18B20 3 hilos; verifica 3.3 V, GND y pull-up.\n"
            "2. Sumerge/coloca la sonda en referencia conocida.\n"
            "3. Espera estabilizacion; pulsa Siguiente.\n"
            "Referencia usada: %.2f C (ajusta CAL_TEMP_REFERENCE_C).", (double)CAL_TEMP_REFERENCE_C);
        break;
    case CAL_ORP:
        snprintf(out, len,
            "1. Conecta ORP a 5 V + GND; enjuaga con agua destilada; seca.\n"
            "2. Sumerge en solucion ORP de referencia conocida.\n"
            "3. Espera estabilizacion; pulsa Siguiente.\n"
            "Referencia usada: %.1f mV.", (double)CAL_ORP_REFERENCE_MV);
        break;
    default:
        snprintf(out, len, "Selecciona un sensor.");
        break;
    }
}

static void render_last_calibration(uint8_t sensor, bool calibrated)
{
    char last[96];
    uint32_t epoch = sensor_driver_calibration_epoch(sensor);
    if (!calibrated) {
        snprintf(last, sizeof(last), "Ultima calibracion: -");
    } else if (epoch == 0) {
        snprintf(last, sizeof(last), "Ultima calibracion: fecha no registrada");
    } else {
        time_t t = (time_t)epoch - 4 * 3600;   /* UTC-4 app */
        struct tm tm;
        gmtime_r(&t, &tm);
        char when[32];
        strftime(when, sizeof(when), "%Y-%m-%d %H:%M", &tm);
        snprintf(last, sizeof(last), "Ultima calibracion: %s", when);
    }
    set_label(objects.lbl_lastcalibration, last);
}

static void render(void)
{
    if (!objects.calibration) return;

    bool calibrated = sensor_driver_is_calibrated(s_sensor);
    uint32_t ok_color = COLOR_OK;
    uint32_t warn_color = COLOR_WARN;

    if (calibrated) {
        set_label(objects.lbl_state_calibration, "Calibrado");
        set_color(objects.lbl_state_calibration, ok_color);
        if (objects.led_state_calibration) {
            lv_led_set_color(objects.led_state_calibration, lv_color_hex(ok_color));
            lv_led_set_brightness(objects.led_state_calibration, 255);
        }
    } else {
        set_label(objects.lbl_state_calibration, "No calibrado");
        set_color(objects.lbl_state_calibration, warn_color);
        if (objects.led_state_calibration) {
            lv_led_set_color(objects.led_state_calibration, lv_color_hex(warn_color));
            lv_led_set_brightness(objects.led_state_calibration, 255);
        }
    }
    render_last_calibration(s_sensor, calibrated);

    uint8_t total = s_step_counts[s_sensor];
    if (s_view == VIEW_DONE) {
        snprintf(s_title, sizeof(s_title), "Calibracion completa");
        snprintf(s_text, sizeof(s_text),
                 "%s calibrado.\n1. Puedes pasar al siguiente sensor.\n2. Pulsa Siguiente para repetir.",
                 s_sensor_names[s_sensor]);
    } else if (s_view == VIEW_ERROR) {
        snprintf(s_title, sizeof(s_title), "Calibracion no completada");
        snprintf(s_text, sizeof(s_text),
                 "1. Revisa sonda, alimentacion, GND y solucion.\n"
                 "2. Espera senal estable y dentro de rango.\n"
                 "3. Pulsa Siguiente para reintentar.\n"
                 "No se ha marcado nueva calibracion.");
    } else if (s_view == VIEW_STEP) {
        snprintf(s_title, sizeof(s_title), "Paso %u de %u", (unsigned)(s_step + 1), (unsigned)total);
        snprintf(s_text, sizeof(s_text), "%s", step_text(s_sensor, s_step));
    } else {
        snprintf(s_title, sizeof(s_title), "Instrucciones:");
        idle_instructions(s_sensor, s_text, sizeof(s_text));
    }

    set_label(objects.lbl_title_intr_calib, s_title);
    set_label(objects.lbl_text_instruction, s_text);
    set_label(objects.lbl_btn_calibration_next, "Siguiente");
    /* lbl_title_calibt lo controla EEZ con flow; no competir con su tick. */
}

static esp_err_t read_ph(float *mv);
static esp_err_t read_ec(float *mv);
static esp_err_t read_turb(float *mv);
static esp_err_t read_temp(float *c);

static void reset_live(void)
{
    s_live_count = 0;
    s_live_pos = 0;
    s_live_valid = false;
    s_live_stable = false;
    memset(s_live_values, 0, sizeof(s_live_values));
}

static const char *live_unit(uint8_t sensor)
{
    return sensor == CAL_TEMPERATURA ? "C" : "mV";
}

static float stable_tolerance(uint8_t sensor)
{
    switch (sensor) {
    case CAL_TURBIDEZ:   return 0.02f;   /* mV raw */
    case CAL_PH:         return 0.05f;   /* mV raw */
    case CAL_EC:         return 0.02f;   /* mV raw */
    case CAL_TEMPERATURA:return 0.15f;   /* C */
    case CAL_ORP:        return 5.0f;    /* mVmodulo raw */
    default:             return 0.1f;
    }
}

static esp_err_t read_live(uint8_t sensor, float *value)
{
    switch (sensor) {
    case CAL_TURBIDEZ:   return read_turb(value);
    case CAL_PH:         return read_ph(value);
    case CAL_EC:         return read_ec(value);
    case CAL_TEMPERATURA:return read_temp(value);
    case CAL_ORP:        return sensor_driver_read_orp_mv(value);
    default:             return ESP_ERR_INVALID_ARG;
    }
}

/* Valor actual + estabilidad en ventana movil. */
static void render_live(void)
{
    if (!s_live) return;

    float value = NAN;
    esp_err_t err = read_live(s_sensor, &value);
    if (err != ESP_OK || !isfinite(value)) {
        s_live_valid = false;
        s_live_stable = false;
        s_live_count = 0;
        s_live_pos = 0;
        set_label(s_live, "Actual: sin lectura");
        return;
    }

    s_live_valid = true;
    s_live_values[s_live_pos] = value;
    s_live_pos = (uint8_t)((s_live_pos + 1u) % CAL_STABLE_SAMPLES);
    if (s_live_count < CAL_STABLE_SAMPLES) s_live_count++;

    float lo = value, hi = value;
    for (uint8_t i = 0; i < s_live_count; i++) {
        if (s_live_values[i] < lo) lo = s_live_values[i];
        if (s_live_values[i] > hi) hi = s_live_values[i];
    }
    float span = hi - lo;
    s_live_stable = (s_live_count >= CAL_STABLE_SAMPLES) && (span <= stable_tolerance(s_sensor));

    char value_buf[24];
    snprintf(value_buf, sizeof(value_buf), s_sensor == CAL_TEMPERATURA ? "%.2f" : "%.1f", (double)value);

    char out[96];
    snprintf(out, sizeof(out), "Actual %s %s | %s", value_buf, live_unit(s_sensor),
             s_live_stable ? "Estable" : "Inestable");
    set_label(s_live, out);
}

/* EEZ actualiza lbl_title_calibt; no hay sync desde calibration_ui. */
static esp_err_t read_ph(float *mv) { return sensor_driver_read_ph_mv(mv); }
static esp_err_t read_ec(float *mv) { return sensor_driver_read_ec_mv(mv); }
static esp_err_t read_turb(float *mv) { return sensor_driver_read_turbidez_mv(mv); }
static esp_err_t read_temp(float *c) { return sensor_driver_read_temperature_c(c); }

static esp_err_t process_point(uint8_t sensor, uint8_t step)
{
    switch (sensor) {
    case CAL_TURBIDEZ: {
        float mv = NAN;
        esp_err_t err = read_turb(&mv);
        if (err != ESP_OK) return err;
        if (step == 0) { s_mv_claro = mv; return ESP_OK; }
        return sensor_driver_cal_turbidez(s_mv_claro, mv);
    }
    case CAL_PH: {
        float mv = NAN;
        esp_err_t err = read_ph(&mv);
        if (err != ESP_OK) return err;
        if (step == 0) { s_mv7 = mv; return ESP_OK; }
        return sensor_driver_cal_ph(s_mv7, CAL_PH_REF1, mv, CAL_PH_REF2);
    }
    case CAL_EC: {
        float mv = NAN, temp = NAN;
        esp_err_t err = read_ec(&mv);
        if (err == ESP_OK) err = read_temp(&temp);
        if (err != ESP_OK) return err;
        if (step == 0) { s_mv1413 = mv; s_temp1413 = temp; return ESP_OK; }
        return sensor_driver_cal_ec(s_mv1413, s_temp1413, mv, temp);
    }
    case CAL_TEMPERATURA:
        return sensor_driver_cal_temperatura(CAL_TEMP_REFERENCE_C);
    case CAL_ORP:
        return sensor_driver_cal_orp(CAL_ORP_REFERENCE_MV);
    default:
        return ESP_ERR_INVALID_ARG;
    }
}

static void calibration_cb(lv_event_t *e)
{
    (void)e;
    uint8_t total = s_step_counts[s_sensor];

    if (!s_busy) {
        sensor_driver_calibration_enter();
        s_busy = true;
    }

    esp_err_t err = process_point(s_sensor, s_step);
    if (err != ESP_OK) {
        ESP_LOGW("calibration_ui", "%s paso %u: %s",
                 s_sensor_names[s_sensor], (unsigned)(s_step + 1), esp_err_to_name(err));
        s_view = VIEW_ERROR;
        render();
        return;
    }

    s_step++;
    reset_live();
    s_view = VIEW_STEP;
    if (s_step >= total) {
        s_step = 0;
        s_view = VIEW_DONE;
        reset_live();                 /* ver valor actual ya calibrado */
    }
    render();
}

static void select_sensor(uint8_t sensor)
{
    if (sensor >= CAL_SENSORS) return;
    s_sensor = sensor;
    s_step = 0;
    s_view = VIEW_IDLE;
    reset_live();
    render();
}

#define SENSOR_CB(name, idx)                                      \
    static void name(lv_event_t *e) { (void)e; select_sensor(idx); }

SENSOR_CB(sensor1_cb, CAL_TURBIDEZ)
SENSOR_CB(sensor2_cb, CAL_PH)
SENSOR_CB(sensor3_cb, CAL_EC)
SENSOR_CB(sensor4_cb, CAL_TEMPERATURA)
SENSOR_CB(sensor5_cb, CAL_ORP)

static void timer_cb(lv_timer_t *timer)
{
    (void)timer;
    bool active = objects.calibration && lv_scr_act() == objects.calibration;
    if (active) {
        if (!s_was_calibration) {
            if (!s_busy) { sensor_driver_calibration_enter(); s_busy = true; }
            s_step = 0;
            s_view = VIEW_IDLE;
            reset_live();
            render();
        }
        render_live();
        /* lbl_title_calibt no se toca; evita parpadeo contra el tick EEZ. */
    } else {
        if (s_was_calibration && s_busy) { sensor_driver_calibration_leave(); s_busy = false; }
    }
    s_was_calibration = active;
}

esp_err_t calibration_ui_start(void)
{
    if (!objects.calibration || !objects.btn_calibration_next) return ESP_ERR_INVALID_STATE;
    if (!objects.lbl_title_intr_calib || !objects.lbl_text_instruction ||
        !objects.lbl_lastcalibration || !objects.lbl_state_calibration ||
        !objects.led_state_calibration || !objects.cont_instr_calib) return ESP_ERR_INVALID_STATE;

    if (objects.cont_instr_calib) {
        if (objects.lbl_text_instruction) {
            lv_obj_set_style_text_font(objects.lbl_text_instruction, &lv_font_montserrat_8,
                                       LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_height(objects.lbl_text_instruction, 58);
            lv_label_set_long_mode(objects.lbl_text_instruction, LV_LABEL_LONG_WRAP);
        }
        s_live = lv_label_create(objects.cont_instr_calib);
        lv_obj_set_pos(s_live, 15, 74);
        lv_obj_set_size(s_live, 270, 14);
        lv_obj_set_style_text_font(s_live, &lv_font_montserrat_8, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_color(s_live, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_align(s_live, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_label_set_long_mode(s_live, LV_LABEL_LONG_CLIP);
        lv_label_set_text(s_live, "Actual: sin lectura");
    }

    s_sensor_btns[0] = objects.sensor1;
    s_sensor_btns[1] = objects.sensor2;
    s_sensor_btns[2] = objects.sensor3;
    s_sensor_btns[3] = objects.sensor4;
    s_sensor_btns[4] = objects.sensor5;

    static const lv_event_cb_t sensor_cbs[CAL_SENSORS] = {
        sensor1_cb, sensor2_cb, sensor3_cb, sensor4_cb, sensor5_cb,
    };
    for (int i = 0; i < CAL_SENSORS; i++) {
        if (s_sensor_btns[i]) lv_obj_add_event_cb(s_sensor_btns[i], sensor_cbs[i], LV_EVENT_CLICKED, NULL);
    }
    lv_obj_add_event_cb(objects.btn_calibration_next, calibration_cb, LV_EVENT_CLICKED, NULL);

    s_sensor = CAL_TURBIDEZ;
    s_step = 0;
    s_view = VIEW_IDLE;
    render();

    lv_timer_t *timer = lv_timer_create(timer_cb, CAL_STABLE_TICK_MS, NULL);
    return timer ? ESP_OK : ESP_ERR_NO_MEM;
}
