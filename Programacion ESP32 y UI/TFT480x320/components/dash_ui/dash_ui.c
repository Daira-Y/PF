#include "dash_ui.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "alarm_engine.h"
#include "alarms.h"
#include "esp_timer.h"
#include "history.h"
#include "lvgl.h"
#include "screens.h"
#include "sensor_hub.h"
#include "wifi_ui.h"

#define COLOR_OK     0x16a34a
#define COLOR_WARN   0xd97706
#define COLOR_ALARM  0xdc2626
#define COLOR_GRAY   0x6b7280
#define COLOR_WAIT   0xeab308

typedef struct {
    const char *text;
    lv_color_t color;
} state_view_t;

static uint8_t s_sensor;
static bool s_detail_dirty = true;

static lv_chart_series_t *s_series;
static lv_obj_t *s_unit_label;         /* unidad propia, fuera del tick de EEZ */
static uint32_t s_chart_version;       /* ultima version de historial dibujada */
static int8_t s_chart_sensor = -1;

/* Historial */
static int s_hist_tab;              /* 0 mediciones, 1 eventos, 2 alarmas */
static int s_hist_period;           /* 0 todo, 1 1h, 2 24h, 3 7d */
static int8_t s_hist_sensor = -1;
static lv_obj_t *s_hist_list;
static bool s_was_history;
static bool s_was_details;
static uint32_t s_seen_version;
static uint32_t s_last_rebuild_tick;

/* Filas visibles en el historial: 32 caben de sobra en 320 px y mantienen
 * pequenas las estructuras estaticas, que compiten con MQTT por la RAM. */
#define DASH_QUERY_MAX 16

static history_sample_t s_q_samples[DASH_QUERY_MAX];
static history_event_t s_q_events[DASH_QUERY_MAX];
static history_alarm_t s_q_alarms[DASH_QUERY_MAX];
static history_sample_t s_chart_samples[24];

static const uint8_t s_card_sensor[6] = { 0, 2, 3, 1, 5, 4 };

static const char *const s_filter_params = "Todos\nTurbidez\npH\nConductividad\nTemperatura\nORP\nTDS";
static const char *const s_filter_periods = "Todo\nUltima hora\nUltimas 24 h\n7 dias";

static lv_obj_t *s_cards[6];

/* ------------------------------------------------------------------ */
/* Utilidades                                                          */
/* ------------------------------------------------------------------ */

static bool active_screen(lv_obj_t *screen)
{
    return screen && lv_scr_act() == screen;
}

static void set_label(lv_obj_t *obj, const char *text)
{
    if (!obj || !text) {
        return;
    }
    if (strcmp(lv_label_get_text(obj), text) != 0) {
        lv_label_set_text(obj, text);
    }
}

static lv_color_t contrast_color(lv_color_t bg)
{
    lv_color32_t c;
    c.full = lv_color_to32(bg);
    unsigned r = LV_COLOR_GET_R32(c);
    unsigned g = LV_COLOR_GET_G32(c);
    unsigned b = LV_COLOR_GET_B32(c);
    unsigned lum = (r * 299u + g * 587u + b * 114u) / 1000u;
    return lum > 140u ? lv_color_hex(0x000000) : lv_color_hex(0xFFFFFF);
}

static void style_state(lv_obj_t *box, lv_obj_t *text, lv_color_t color)
{
    if (box) {
        lv_obj_set_style_bg_color(box, color, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_opa(box, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
    }
    if (text) {
        lv_obj_set_style_text_color(text, contrast_color(color), LV_PART_MAIN | LV_STATE_DEFAULT);
    }
}

static const alarm_sensor_info_t *sensor_info(uint8_t sensor)
{
    return alarm_sensor_info(sensor);
}

static void format_value(const sensor_reading_t *r, char *out, size_t len)
{
    int dec = r ? (int)r->decimals : 1;
    snprintf(out, len, "%.*f", dec, (double)(r ? r->value : 0.0f));
}

static void format_value_sensor(uint8_t sensor, const sensor_reading_t *r, char *out, size_t len)
{
    const alarm_sensor_info_t *info = sensor_info(sensor);
    int dec = info ? info->decimals : (r ? (int)r->decimals : 1);
    snprintf(out, len, "%.*f", dec, (double)(r ? r->value : 0.0f));
}

typedef struct {
    bool active;
    bool waiting;
    bool invalid;
} alarm_agg_t;

static void alarm_aggregate(uint8_t sensor, alarm_agg_t *agg)
{
    memset(agg, 0, sizeof(*agg));
    size_t n = alarm_store_count_for_sensor(sensor);
    for (size_t i = 0; i < n; i++) {
        const alarm_rule_t *r = alarm_store_get_for_sensor(sensor, i);
        if (!r || !r->enabled) {
            continue;
        }
        alarm_state_t st = alarm_engine_state_for(r->id);
        switch (st) {
        case ALARM_STATE_ACTIVE:
        case ALARM_STATE_PENDING_OFF:
            agg->active = true;
            break;
        case ALARM_STATE_PENDING_ON:
        case ALARM_STATE_CLEARING:
            agg->waiting = true;
            break;
        case ALARM_STATE_INVALID:
            agg->invalid = true;
            break;
        default:
            break;
        }
    }
}

static void sensor_limits(uint8_t sensor, bool *has_low, float *low,
                          bool *has_high, float *high)
{
    *has_low = false;
    *has_high = false;
    *low = 0.0f;
    *high = 0.0f;

    size_t n = alarm_store_count_for_sensor(sensor);
    for (size_t i = 0; i < n; i++) {
        const alarm_rule_t *r = alarm_store_get_for_sensor(sensor, i);
        if (!r || !r->enabled) {
            continue;
        }
        if (r->condition == ALARM_COND_OUT_OF_RANGE || r->condition == ALARM_COND_BELOW) {
            if (!*has_low || r->low < *low) {
                *low = r->low;
            }
            *has_low = true;
        }
        if (r->condition == ALARM_COND_OUT_OF_RANGE || r->condition == ALARM_COND_ABOVE) {
            if (!*has_high || r->high > *high) {
                *high = r->high;
            }
            *has_high = true;
        }
    }
}

static state_view_t state_for(uint8_t sensor, const sensor_reading_t *r)
{
    if (!r || !r->has_sample) {
        return (state_view_t){ "No conectado", lv_color_hex(COLOR_GRAY) };
    }
    if (!r->valid) {
        return (state_view_t){ "Invalida", lv_color_hex(COLOR_GRAY) };
    }

    alarm_agg_t agg;
    alarm_aggregate(sensor, &agg);
    if (agg.active) {
        return (state_view_t){ "Alarma", lv_color_hex(COLOR_ALARM) };
    }
    if (agg.invalid) {
        return (state_view_t){ "Invalida", lv_color_hex(COLOR_GRAY) };
    }
    if (agg.waiting) {
        return (state_view_t){ "Espera", lv_color_hex(COLOR_WAIT) };
    }

    bool has_low, has_high;
    float low, high;
    sensor_limits(sensor, &has_low, &low, &has_high, &high);
    if (has_low && r->value < low) {
        return (state_view_t){ "Baja", lv_color_hex(COLOR_WARN) };
    }
    if (has_high && r->value > high) {
        return (state_view_t){ "Alta", lv_color_hex(COLOR_WARN) };
    }
    return (state_view_t){ "Normal", lv_color_hex(COLOR_OK) };
}

/* ------------------------------------------------------------------ */
/* Dashboard                                                           */
/* ------------------------------------------------------------------ */

static void init_dashboard(void)
{
    lv_obj_t *const names[6] = {
        objects.card_parameter, objects.card_parameter_1, objects.card_parameter_2,
        objects.card_parameter_3, objects.card_parameter_4, objects.card_parameter_5,
    };
    lv_obj_t *const units[6] = {
        objects.card_unit, objects.card_unit_1, objects.card_unit_2,
        NULL, objects.card_unit_4, objects.card_unit_5,
    };

    for (uint8_t card = 0; card < 6; card++) {
        uint8_t sensor = s_card_sensor[card];
        const alarm_sensor_info_t *info = sensor_info(sensor);
        if (!info) {
            continue;
        }
        set_label(names[card], info->label);
        if (units[card]) {
            set_label(units[card], info->unit);
        }
    }

    /* Los estados cortos ("No conectado") necesitan algo mas de ancho. */
    lv_obj_t *const boxes[6] = {
        objects.card_state_parameter, objects.card_state_parameter_1, objects.card_state_parameter_2,
        objects.card_state_parameter_3, objects.card_state_parameter_4, objects.card_state_parameter_5,
    };
    lv_obj_t *const states[6] = {
        objects.card_state_text, objects.card_state_text_1, objects.card_state_text_2,
        objects.card_state_text_3, objects.card_state_text_4, objects.card_state_text_5,
    };
    for (uint8_t card = 0; card < 6; card++) {
        if (boxes[card]) {
            lv_obj_set_pos(boxes[card], 140, 37);
            lv_obj_set_size(boxes[card], 64, 14);
        }
        if (states[card]) {
            lv_obj_set_style_text_font(states[card], &lv_font_montserrat_8,
                                       LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_center(states[card]);
        }
    }
}

static void render_dashboard(void)
{
    lv_obj_t *const values[6] = {
        objects.card_medition, objects.card_medition_1, objects.card_medition_2,
        objects.card_medition_3, objects.card_medition_4, objects.card_medition_5,
    };
    lv_obj_t *const states[6] = {
        objects.card_state_text, objects.card_state_text_1, objects.card_state_text_2,
        objects.card_state_text_3, objects.card_state_text_4, objects.card_state_text_5,
    };
    lv_obj_t *const boxes[6] = {
        objects.card_state_parameter, objects.card_state_parameter_1, objects.card_state_parameter_2,
        objects.card_state_parameter_3, objects.card_state_parameter_4, objects.card_state_parameter_5,
    };

    char buf[32];
    for (uint8_t card = 0; card < 6; card++) {
        uint8_t sensor = s_card_sensor[card];
        const sensor_reading_t *r = sensor_hub_get(sensor);

        if (!r || !r->has_sample) {
            set_label(values[card], "Sin dato");
        } else if (!r->valid) {
            set_label(values[card], "-");
        } else {
            format_value_sensor(sensor, r, buf, sizeof(buf));
            set_label(values[card], buf);
        }

        state_view_t st = state_for(sensor, r);
        set_label(states[card], st.text);
        style_state(boxes[card], states[card], st.color);
    }

    char aux[32];
    snprintf(aux, sizeof(aux), "%u/%u activos", (unsigned)sensor_hub_valid_count(),
             (unsigned)sensor_hub_count());
    set_label(objects.text_sensor_cs1, aux);
    set_label(objects.text_sensor_cs_wifi1, wifi_ui_is_connected() ? "Conectado" : "Desconectado");

    size_t alarms = alarm_engine_active_count();
    if (alarms == 0) {
        set_label(objects.text_sensor_cs_alarms, "Sin alarmas");
    } else {
        snprintf(aux, sizeof(aux), "%u alarmas", (unsigned)alarms);
        set_label(objects.text_sensor_cs_alarms, aux);
    }
}

/* ------------------------------------------------------------------ */
/* Detalle                                                             */
/* ------------------------------------------------------------------ */

static void ensure_chart(void)
{
    if (s_series || !objects.chart) {
        return;
    }
    lv_chart_set_type(objects.chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(objects.chart, 24);
    lv_chart_set_div_line_count(objects.chart, 4, 5);
    s_series = lv_chart_add_series(objects.chart, lv_palette_main(LV_PALETTE_BLUE),
                                   LV_CHART_AXIS_PRIMARY_Y);
}

static void format_age(const sensor_reading_t *r, char *out, size_t len)
{
    if (!r || !r->has_sample) {
        snprintf(out, len, "Actualizacion: sin muestra");
        return;
    }
    uint32_t now = (uint32_t)(esp_timer_get_time() / 1000000LL);
    uint32_t age = now >= r->updated_uptime_s ? (now - r->updated_uptime_s) : 0;
    if (age < 60) {
        snprintf(out, len, "Actualizacion: hace %us", (unsigned)age);
    } else if (age < 3600) {
        snprintf(out, len, "Actualizacion: hace %u min", (unsigned)(age / 60));
    } else if (age < 86400) {
        snprintf(out, len, "Actualizacion: hace %u h", (unsigned)(age / 3600));
    } else {
        snprintf(out, len, "Actualizacion: hace %u d", (unsigned)(age / 86400));
    }
}

static void render_chart(uint8_t sensor)
{
    ensure_chart();
    if (!s_series || !objects.chart) {
        return;
    }

    /* Redibujar solo cuando hay muestras nuevas o cambia el parametro;
     * asi el refresco periodico no provoca parpadeo en la grafica. */
    uint32_t version = history_version();
    if (sensor == s_chart_sensor && version == s_chart_version) {
        return;
    }
    s_chart_sensor = (int8_t)sensor;
    s_chart_version = version;

    const alarm_sensor_info_t *info = sensor_info(sensor);
    int dec = info ? info->decimals : 2;
    int scale = dec >= 2 ? 100 : (dec == 1 ? 10 : 1);

    history_filter_t filter = { .sensor = (int8_t)sensor, .since_epoch = 0 };
    size_t n = history_samples_query(&filter, s_chart_samples, 24);

    lv_chart_set_all_value(objects.chart, s_series, LV_CHART_POINT_NONE);

    bool have = false;
    float min = 0.0f, max = 0.0f;
    for (size_t i = 0; i < n; i++) {
        const history_sample_t *s = &s_chart_samples[i];
        if (!s->valid) {
            continue;
        }
        if (!have || s->value < min) {
            min = s->value;
        }
        if (!have || s->value > max) {
            max = s->value;
        }
        have = true;
    }

    float lo = info ? info->physical_min : -100.0f;
    float hi = info ? info->physical_max : 100.0f;
    bool has_low, has_high;
    float lim_low, lim_high;
    sensor_limits(sensor, &has_low, &lim_low, &has_high, &lim_high);
    if (have) {
        if (min < lo) lo = min;
        if (max > hi) hi = max;
    }
    if (lo >= hi) {
        hi = lo + 1.0f;
    }
    lv_chart_set_range(objects.chart, LV_CHART_AXIS_PRIMARY_Y,
                       (lv_coord_t)(lo * scale), (lv_coord_t)(hi * scale));

    for (size_t i = n; i > 0; i--) {
        const history_sample_t *s = &s_chart_samples[i - 1];
        if (!s->valid) {
            lv_chart_set_next_value(objects.chart, s_series, LV_CHART_POINT_NONE);
        } else {
            lv_chart_set_next_value(objects.chart, s_series,
                                    (lv_coord_t)lroundf(s->value * (float)scale));
        }
    }

    char buf[64];
    if (have) {
        snprintf(buf, sizeof(buf), "Rango %.*f..%.*f", dec, (double)min, dec, (double)max);
    } else {
        snprintf(buf, sizeof(buf), "Rango: sin muestras");
    }
    set_label(objects.info_chart, buf);

    if (has_low) {
        snprintf(buf, sizeof(buf), "Lim. min %.*f", dec, (double)lim_low);
    } else {
        snprintf(buf, sizeof(buf), "Lim. min --");
    }
    set_label(objects.info_chart_1, buf);

    if (has_high) {
        snprintf(buf, sizeof(buf), "Lim. max %.*f", dec, (double)lim_high);
    } else {
        snprintf(buf, sizeof(buf), "Lim. max --");
    }
    set_label(objects.info_chart_2, buf);

    if (info) {
        snprintf(buf, sizeof(buf), "Tendencia - %s", info->label);
        set_label(objects.chart_title, buf);
    }
}

static void init_details(void)
{
    if (objects.card_medition_6) {
        lv_obj_set_pos(objects.card_medition_6, 15, 27);
        lv_obj_set_style_text_font(objects.card_medition_6, &lv_font_montserrat_16,
                                   LV_PART_MAIN | LV_STATE_DEFAULT);
    }
    if (objects.card_state_parameter_6) {
        lv_obj_set_pos(objects.card_state_parameter_6, 118, 30);
        lv_obj_set_size(objects.card_state_parameter_6, 74, 18);
    }
    if (objects.card_state_text_6) {
        lv_obj_set_style_text_font(objects.card_state_text_6, &lv_font_montserrat_8,
                                   LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_center(objects.card_state_text_6);
    }

    /* El tick de EEZ reescribe la unidad desde una variable de flujo y eso
     * hacia que la etiqueta parpadeara. Se oculta la de EEZ y se usa una
     * propia, dibujada debajo del valor para que no se solapen. */
    if (objects.card_unit_3) {
        lv_obj_add_flag(objects.card_unit_3, LV_OBJ_FLAG_HIDDEN);
    }
    if (!s_unit_label && objects.card_6) {
        s_unit_label = lv_label_create(objects.card_6);
        lv_obj_set_pos(s_unit_label, 15, 46);
        lv_obj_set_size(s_unit_label, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
        lv_obj_set_style_text_font(s_unit_label, &lv_font_montserrat_10,
                                   LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_color(s_unit_label, lv_color_hex(0x6b7280),
                                    LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_label_set_text(s_unit_label, "");
    }

    /* El contenedor del dropdown tiene "Actualizacion: ..." a la derecha.
     * Se le fija un ancho y se alinea a la derecha para que no se salga del
     * contenedor aunque el texto crezca ("hace 59 min", "sin muestra"...). */
    if (objects.selection_sensor) {
        lv_obj_update_layout(objects.selection_sensor);
    }
    if (objects.lbl_details_parameters_actu) {
        lv_coord_t w = objects.selection_sensor
                           ? lv_obj_get_width(objects.selection_sensor)
                           : 441;
        if (w <= 0) {
            w = 441;
        }
        lv_coord_t lw = 150;
        lv_obj_set_pos(objects.lbl_details_parameters_actu, w - lw - 6, 14);
        lv_obj_set_width(objects.lbl_details_parameters_actu, lw);
        lv_label_set_long_mode(objects.lbl_details_parameters_actu, LV_LABEL_LONG_CLIP);
        lv_obj_set_style_text_align(objects.lbl_details_parameters_actu,
                                    LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_font(objects.lbl_details_parameters_actu,
                                   &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
    }
}

static void render_details(void)
{
    if (!objects.details_parameters) {
        return;
    }
    uint8_t sensor = s_sensor;
    const sensor_reading_t *r = sensor_hub_get(sensor);
    const alarm_sensor_info_t *info = sensor_info(sensor);

    char buf[64];
    if (info) {
        set_label(s_unit_label, info->unit);
    }

    if (!r || !r->has_sample) {
        set_label(objects.card_medition_6, "Sin dato");
    } else if (!r->valid) {
        set_label(objects.card_medition_6, "-");
    } else {
        format_value(r, buf, sizeof(buf));
        set_label(objects.card_medition_6, buf);
    }

    state_view_t st = state_for(sensor, r);
    set_label(objects.card_state_text_6, st.text);
    style_state(objects.card_state_parameter_6, objects.card_state_text_6, st.color);

    if (!r || !r->has_sample) {
        set_label(objects.card_medition_7, "Sin muestra");
    } else if (!r->valid) {
        set_label(objects.card_medition_7, "Invalida");
    } else {
        set_label(objects.card_medition_7, "Valida - Actual");
    }

    format_age(r, buf, sizeof(buf));
    set_label(objects.lbl_details_parameters_actu, buf);

    render_chart(sensor);
}

/* ------------------------------------------------------------------ */
/* Historial                                                           */
/* ------------------------------------------------------------------ */

static void fmt_time(uint32_t epoch, char *out, size_t len)
{
    if (epoch == 0) {
        snprintf(out, len, "--:--:--");
        return;
    }
    time_t t = (time_t)epoch - 4 * 3600; /* UTC-4 */
    struct tm tm;
    gmtime_r(&t, &tm);
    strftime(out, len, "%H:%M:%S", &tm);
}

static void add_row(const char *text, lv_color_t color)
{
    if (!s_hist_list) {
        return;
    }
    lv_obj_t *lbl = lv_label_create(s_hist_list);
    lv_label_set_text(lbl, text);
    lv_obj_set_width(lbl, LV_PCT(100));
    lv_label_set_long_mode(lbl, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(lbl, color, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(lbl, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
}

static const char *event_level_text(uint8_t level)
{
    if (level >= HISTORY_LEVEL_ERROR) return "ERROR";
    if (level >= HISTORY_LEVEL_WARN) return "WARN";
    return "INFO";
}

static const char *event_kind_text(uint8_t kind)
{
    switch (kind) {
    case 1: return "WIFI"; /* EVENT_KIND_WIFI */
    case 2: return "MQTT"; /* EVENT_KIND_MQTT */
    case 4: return "ALARM";/* EVENT_KIND_ALARM */
    default: return "SIS";
    }
}

static void style_tab_buttons(void)
{
    lv_obj_t *buttons[3] = {
        objects.btn_medition_history, objects.btn_events_history, objects.btn_alarms_history,
    };
    for (int i = 0; i < 3; i++) {
        lv_obj_t *btn = buttons[i];
        if (!btn) {
            continue;
        }
        bool active = (i == s_hist_tab);
        lv_color_t bg = active ? lv_color_hex(0x2196f3) : lv_color_hex(0xffffff);
        lv_color_t fg = active ? lv_color_hex(0xffffff) : lv_color_hex(0x2196f3);
        lv_obj_set_style_bg_color(btn, bg, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_color(btn, fg, LV_PART_MAIN | LV_STATE_DEFAULT);
        uint32_t cnt = lv_obj_get_child_cnt(btn);
        for (uint32_t c = 0; c < cnt; c++) {
            lv_obj_t *child = lv_obj_get_child(btn, c);
            if (child && lv_obj_check_type(child, &lv_label_class)) {
                lv_obj_set_style_text_color(child, fg, LV_PART_MAIN | LV_STATE_DEFAULT);
            }
        }
    }
}

static void rebuild_history(void)
{
    if (!s_hist_list) {
        return;
    }

    lv_obj_clean(s_hist_list);
    style_tab_buttons();

    if (objects.dpdwn_filter_history) {
        if (s_hist_tab == 0 || s_hist_tab == 2) {
            lv_obj_clear_state(objects.dpdwn_filter_history, LV_STATE_DISABLED);
        } else {
            lv_obj_add_state(objects.dpdwn_filter_history, LV_STATE_DISABLED);
        }
    }

    time_t now = time(NULL);
    history_filter_t filter;
    filter.sensor = (s_hist_sensor >= 0) ? s_hist_sensor : -1;
    filter.since_epoch = 0;
    if (now > 0) {
        uint32_t t = (uint32_t)now;
        if (s_hist_period == 1) filter.since_epoch = t > 3600u ? t - 3600u : 1u;
        else if (s_hist_period == 2) filter.since_epoch = t > 86400u ? t - 86400u : 1u;
        else if (s_hist_period == 3) filter.since_epoch = t > 604800u ? t - 604800u : 1u;
    }

    char line[160];
    char ts[16];

    if (s_hist_tab == 0) {
        size_t n = history_samples_query(&filter, s_q_samples, DASH_QUERY_MAX);
        if (n == 0) {
            add_row("Sin mediciones registradas", lv_color_hex(COLOR_GRAY));
            return;
        }
        for (size_t i = 0; i < n; i++) {
            const history_sample_t *s = &s_q_samples[i];
            const alarm_sensor_info_t *info = sensor_info(s->sensor);
            fmt_time(s->epoch, ts, sizeof(ts));
            char val[24];
            if (!s->valid) {
                snprintf(val, sizeof(val), "-");
            } else {
                int dec = info ? info->decimals : 1;
                snprintf(val, sizeof(val), "%.*f", dec, (double)s->value);
            }
            snprintf(line, sizeof(line), "%s  %-13s %s %s  %s", ts,
                     info ? info->label : "Sensor", val,
                     info ? info->unit : "", s->valid ? "Valida" : "Invalida");
            add_row(line, s->valid ? lv_color_hex(0x111827) : lv_color_hex(COLOR_GRAY));
        }
    } else if (s_hist_tab == 1) {
        size_t n = history_events_query(&filter, s_q_events, DASH_QUERY_MAX);
        if (n == 0) {
            add_row("Sin eventos registrados", lv_color_hex(COLOR_GRAY));
            return;
        }
        for (size_t i = 0; i < n; i++) {
            const history_event_t *e = &s_q_events[i];
            fmt_time(e->epoch, ts, sizeof(ts));
            snprintf(line, sizeof(line), "%s  %-4s %-5s %s", ts,
                     event_kind_text(e->kind), event_level_text(e->level), e->text);
            lv_color_t color = e->level >= HISTORY_LEVEL_ERROR ? lv_color_hex(COLOR_ALARM)
                             : e->level >= HISTORY_LEVEL_WARN ? lv_color_hex(COLOR_WARN)
                             : lv_color_hex(0x111827);
            add_row(line, color);
        }
    } else {
        size_t n = history_alarms_query(&filter, s_q_alarms, DASH_QUERY_MAX);
        if (n == 0) {
            add_row("Sin alarmas registradas", lv_color_hex(COLOR_GRAY));
            return;
        }
        for (size_t i = 0; i < n; i++) {
            const history_alarm_t *a = &s_q_alarms[i];
            const alarm_sensor_info_t *info = sensor_info(a->sensor);
            fmt_time(a->epoch, ts, sizeof(ts));
            const char *state = a->state == ALARM_STATE_ACTIVE ? "ACTIVA"
                              : a->state == ALARM_STATE_CLEARING ? "DESPEJADA"
                              : alarm_state_name((alarm_state_t)a->state);
            int dec = info ? info->decimals : 1;
            snprintf(line, sizeof(line), "%s  %s  %s  %s %.*f", ts,
                     a->name[0] ? a->name : (info ? info->label : a->id),
                     state, info ? info->label : "", dec, (double)a->value);
            lv_color_t color = a->state == ALARM_STATE_ACTIVE ? lv_color_hex(COLOR_ALARM)
                             : a->state == ALARM_STATE_CLEARING ? lv_color_hex(COLOR_OK)
                             : lv_color_hex(0x111827);
            add_row(line, color);
        }
    }
}

static void history_tab_cb(lv_event_t *e)
{
    s_hist_tab = (int)(intptr_t)lv_event_get_user_data(e);
    rebuild_history();
    s_last_rebuild_tick = lv_tick_get();
}

static void history_filter_cb(lv_event_t *e)
{
    (void)e;
    if (objects.dpdwn_filter_history1) {
        s_hist_period = (int)lv_dropdown_get_selected(objects.dpdwn_filter_history1);
        if (s_hist_period < 0 || s_hist_period > 3) s_hist_period = 0;
    }
    if (objects.dpdwn_filter_history) {
        int sel = (int)lv_dropdown_get_selected(objects.dpdwn_filter_history);
        s_hist_sensor = (sel <= 0) ? -1 : (int8_t)(sel - 1);
    }
    rebuild_history();
    s_last_rebuild_tick = lv_tick_get();
}

static void history_consult_cb(lv_event_t *e)
{
    (void)e;
    history_filter_cb(e);
}

static void init_history(void)
{
    if (objects.dpdwn_filter_history1) {
        lv_dropdown_set_options(objects.dpdwn_filter_history1, s_filter_periods);
        lv_dropdown_set_selected(objects.dpdwn_filter_history1, 0);
    }
    if (objects.dpdwn_filter_history) {
        lv_dropdown_set_options(objects.dpdwn_filter_history, s_filter_params);
        lv_dropdown_set_selected(objects.dpdwn_filter_history, 0);
    }

    if (objects.tabview_history) {
        lv_obj_t *btns = lv_tabview_get_tab_btns(objects.tabview_history);
        if (btns) {
            lv_obj_add_flag(btns, LV_OBJ_FLAG_HIDDEN);
        }
        lv_obj_t *content = lv_tabview_get_content(objects.tabview_history);
        if (content) {
            s_hist_list = lv_obj_create(content);
            lv_obj_set_size(s_hist_list, LV_PCT(100), LV_PCT(100));
            lv_obj_set_pos(s_hist_list, 0, 0);
            lv_obj_set_style_bg_opa(s_hist_list, LV_OPA_TRANSP, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(s_hist_list, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_all(s_hist_list, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_flex_flow(s_hist_list, LV_FLEX_FLOW_COLUMN);
            lv_obj_set_scroll_dir(s_hist_list, LV_DIR_VER);
        }
    }

    if (objects.btn_medition_history) {
        lv_obj_add_event_cb(objects.btn_medition_history, history_tab_cb, LV_EVENT_CLICKED, (void *)(intptr_t)0);
    }
    if (objects.btn_events_history) {
        lv_obj_add_event_cb(objects.btn_events_history, history_tab_cb, LV_EVENT_CLICKED, (void *)(intptr_t)1);
    }
    if (objects.btn_alarms_history) {
        lv_obj_add_event_cb(objects.btn_alarms_history, history_tab_cb, LV_EVENT_CLICKED, (void *)(intptr_t)2);
    }
    if (objects.btn_history) {
        lv_obj_add_event_cb(objects.btn_history, history_consult_cb, LV_EVENT_CLICKED, NULL);
    }
    if (objects.dpdwn_filter_history1) {
        lv_obj_add_event_cb(objects.dpdwn_filter_history1, history_filter_cb, LV_EVENT_VALUE_CHANGED, NULL);
    }
    if (objects.dpdwn_filter_history) {
        lv_obj_add_event_cb(objects.dpdwn_filter_history, history_filter_cb, LV_EVENT_VALUE_CHANGED, NULL);
    }
}

/* ------------------------------------------------------------------ */
/* Arranque                                                            */
/* ------------------------------------------------------------------ */

static void card_click_cb(lv_event_t *e)
{
    s_sensor = (uint8_t)(uintptr_t)lv_event_get_user_data(e);
    s_detail_dirty = true;
}

static void detail_dropdown_cb(lv_event_t *e)
{
    (void)e;
    if (!objects.dropdown_details_parameters) {
        return;
    }
    uint16_t sel = lv_dropdown_get_selected(objects.dropdown_details_parameters);
    if (sel < SENSOR_HUB_COUNT) {
        s_sensor = (uint8_t)sel;
        s_detail_dirty = true;
    }
}

static void timer_cb(lv_timer_t *timer)
{
    (void)timer;

    render_dashboard();

    bool on_details = active_screen(objects.details_parameters);
    if (on_details) {
        render_details();
        s_was_details = true;
    } else {
        s_was_details = false;
        s_detail_dirty = false;
    }

    bool on_history = active_screen(objects.history);
    if (on_history) {
        uint32_t version = history_version();
        bool enter = !s_was_history;
        bool changed = version != s_seen_version;
        uint32_t elapsed = lv_tick_elaps(s_last_rebuild_tick);
        if (enter || (changed && elapsed >= 1000)) {
            rebuild_history();
            s_seen_version = version;
            s_last_rebuild_tick = lv_tick_get();
        }
    }
    s_was_history = on_history;
}

void dash_ui_sync_details(void)
{
    if (!objects.details_parameters || lv_scr_act() != objects.details_parameters) {
        return;
    }

    /* Se ejecuta despues de ui_tick(): el tick de EEZ puede reescribir el
     * dropdown con su variable de flujo. Aqui se reaplica el parametro
     * seleccionado para que no alterne (parpadeo) y para que el flow lo
     * adopte como valor bueno. */
    if (objects.dropdown_details_parameters) {
        uint16_t cur = lv_dropdown_get_selected(objects.dropdown_details_parameters);
        if (cur != s_sensor) {
            lv_dropdown_set_selected(objects.dropdown_details_parameters, s_sensor);
        }
    }

    const alarm_sensor_info_t *info = sensor_info(s_sensor);
    if (info) {
        set_label(s_unit_label, info->unit);
    }
}

esp_err_t dash_ui_start(void)
{
    if (!objects.main || !objects.details_parameters || !objects.history) {
        return ESP_ERR_INVALID_STATE;
    }

    history_init();
    init_dashboard();
    init_details();
    init_history();

    s_cards[0] = objects.card;
    s_cards[1] = objects.card_1;
    s_cards[2] = objects.card_2;
    s_cards[3] = objects.card_3;
    s_cards[4] = objects.card_4;
    s_cards[5] = objects.card_5;
    for (uint8_t i = 0; i < 6; i++) {
        if (s_cards[i]) {
            lv_obj_add_event_cb(s_cards[i], card_click_cb, LV_EVENT_CLICKED,
                                (void *)(uintptr_t)s_card_sensor[i]);
        }
    }
    if (objects.dropdown_details_parameters) {
        lv_obj_add_event_cb(objects.dropdown_details_parameters, detail_dropdown_cb,
                            LV_EVENT_VALUE_CHANGED, NULL);
    }

    render_dashboard();
    if (s_hist_list) {
        rebuild_history();
    }
    s_seen_version = history_version();
    s_last_rebuild_tick = lv_tick_get();

    lv_timer_t *timer = lv_timer_create(timer_cb, 500, NULL);
    return timer ? ESP_OK : ESP_ERR_NO_MEM;
}
