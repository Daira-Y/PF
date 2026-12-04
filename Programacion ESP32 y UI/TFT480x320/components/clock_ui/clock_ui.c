#include "clock_ui.h"

#include "screens.h"
#include "settings_store.h"
#include "theme_ui.h"


#include "wifi_ui.h"
#include "lvgl.h"

#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>

#include "esp_log.h"
#include "esp_netif_sntp.h"
#include "esp_timer.h"
#include "nvs.h"

static const char *TAG = "clock_ui";

#define CLOCK_NVS_NAMESPACE   "clock_ui"
#define CLOCK_VALID_EPOCH     1700000000
#define CLOCK_TIMER_MS        1000
#define CLOCK_SNTP_RETRY_MS   30000
#define CLOCK_SAVE_PERIOD_MS  (10 * 60 * 1000)
#define CLOCK_YEAR_MIN        2024
#define CLOCK_YEAR_MAX        2040
#define CLOCK_NAV_COUNT       8
#define CLOCK_TIME_X          442
#define CLOCK_TIME_W          36

static bool s_started;
static lv_timer_t *s_timer;
static atomic_bool s_sync_flag;
static bool s_sntp_started;
static bool s_manual_hold;
static uint32_t s_sntp_retry_at;
static uint32_t s_last_save_ms;

static lv_obj_t *s_nav_times[CLOCK_NAV_COUNT];
static char s_last_nav_hm[CLOCK_NAV_COUNT][8];
static char s_last_date[48];
static int s_last_time_valid = -1;
static bool s_diag_active_prev;

/* Dialogo de ajuste manual */
static lv_obj_t *s_dialog_backdrop;
static lv_obj_t *s_dialog_panel;
static lv_obj_t *s_roller_day;
static lv_obj_t *s_roller_month;
static lv_obj_t *s_roller_year;
static lv_obj_t *s_roller_hour;
static lv_obj_t *s_roller_min;
static lv_obj_t *s_dialog_error;

static char s_day_opts[128];
static char s_month_opts[64];
static char s_year_opts[128];
static char s_hour_opts[128];
static char s_min_opts[256];

/* ------------------------------------------------------------------------- */
/* Utilidades                                                                */
/* ------------------------------------------------------------------------- */

static uint32_t now_ms(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000);
}

bool clock_ui_is_valid(void)
{
    return time(NULL) >= CLOCK_VALID_EPOCH;
}

static void set_timezone_local(void)
{
    /* Republica Dominicana: UTC-4 todo el ano (sin horario de verano).
     * En POSIX el offset se suma a la hora local para obtener UTC, por eso
     * UTC-4 se escribe como "UTC+4". */
    setenv("TZ", "UTC+4", 1);
    tzset();
}

static void load_epoch(void)
{
    nvs_handle_t handle;
    if (nvs_open(CLOCK_NVS_NAMESPACE, NVS_READONLY, &handle) != ESP_OK) {
        return;
    }

    int64_t epoch = 0;
    if (nvs_get_i64(handle, "epoch", &epoch) == ESP_OK &&
        epoch >= CLOCK_VALID_EPOCH) {
        struct timeval tv = {
            .tv_sec = (time_t)epoch,
            .tv_usec = 0,
        };
        settimeofday(&tv, NULL);
        ESP_LOGI(TAG, "Hora restaurada de NVS: %lld", (long long)epoch);
    }
    nvs_close(handle);
}

static void use_build_time_if_needed(void)
{
#ifndef CLOCK_BUILD_EPOCH
#define CLOCK_BUILD_EPOCH 0
#endif
    if (CLOCK_BUILD_EPOCH <= 0) {
        return;
    }

    /* Sin RTC, tras un flasheo NVS puede tener una hora vieja. La hora de
     * compilacion es una aproximacion valida hasta que NTP sincronice. */
    if (time(NULL) < (time_t)CLOCK_BUILD_EPOCH) {
        struct timeval tv = {
            .tv_sec = (time_t)CLOCK_BUILD_EPOCH,
            .tv_usec = 0,
        };
        settimeofday(&tv, NULL);
        ESP_LOGI(TAG, "Hora inicializada con la hora de compilacion");
    }
}

static void save_epoch(void)
{
    time_t now = time(NULL);
    if (now < CLOCK_VALID_EPOCH) {
        return;
    }

    nvs_handle_t handle;
    if (nvs_open(CLOCK_NVS_NAMESPACE, NVS_READWRITE, &handle) != ESP_OK) {
        return;
    }

    nvs_set_i64(handle, "epoch", (int64_t)now);
    nvs_commit(handle);
    nvs_close(handle);
}

static void on_sntp_sync(struct timeval *tv)
{
    (void)tv;
    atomic_store(&s_sync_flag, true);
}

static void try_start_sntp(uint32_t now)
{
    if (s_sntp_started || s_manual_hold || !wifi_ui_is_connected()) {
        return;
    }
    if ((int32_t)(now - s_sntp_retry_at) < 0) {
        return;
    }

    esp_sntp_config_t cfg = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
    cfg.wait_for_sync = false;
    cfg.start = true;
    cfg.sync_cb = on_sntp_sync;

    esp_err_t err = esp_netif_sntp_init(&cfg);
    if (err == ESP_OK) {
        s_sntp_started = true;
        ESP_LOGI(TAG, "SNTP iniciado (pool.ntp.org)");
    } else {
        s_sntp_retry_at = now + CLOCK_SNTP_RETRY_MS;
        ESP_LOGW(TAG, "esp_netif_sntp_init: %s", esp_err_to_name(err));
    }
}

/* ------------------------------------------------------------------------- */
/* Etiquetas de hora                                                         */
/* ------------------------------------------------------------------------- */

static void set_label_if_changed(lv_obj_t *label, const char *text,
                                 char *last, size_t last_size)
{
    if (!label || strcmp(text, last) == 0) {
        return;
    }
    lv_label_set_text(label, text);
    snprintf(last, last_size, "%s", text);
}

static lv_obj_t *clock_settings_led(void)
{
    if (!objects.nav_bar_7) return NULL;
    uint32_t cnt = lv_obj_get_child_cnt(objects.nav_bar_7);
    for (uint32_t i = 0; i < cnt; i++) {
        lv_obj_t *child = lv_obj_get_child(objects.nav_bar_7, i);
        if (lv_obj_check_type(child, &lv_led_class)) return child;
    }
    return NULL;
}

static void update_settings_led(bool valid)
{
    if (!clock_settings_led()) {
        return;
    }
    int value = valid ? 1 : 0;
    if (value == s_last_time_valid) {
        return;
    }
    s_last_time_valid = value;
    lv_led_set_color(clock_settings_led(), valid ? lv_color_hex(0x16a34a)
                                          : lv_color_hex(0xf59e0b));
    lv_led_set_brightness(clock_settings_led(), 255);
}

static void update_time_labels(void)
{
    time_t now = time(NULL);
    bool valid = now >= CLOCK_VALID_EPOCH;

    if (!valid) {
        for (int i = 0; i < CLOCK_NAV_COUNT; i++) {
            set_label_if_changed(s_nav_times[i], "--:--",
                                 s_last_nav_hm[i], sizeof(s_last_nav_hm[i]));
        }
        set_label_if_changed(objects.card_unit_12, "--/--/---- - --:--",
                             s_last_date, sizeof(s_last_date));
        update_settings_led(false);
        return;
    }

    struct tm tm;
    localtime_r(&now, &tm);

    char hm[8];
    snprintf(hm, sizeof(hm), "%02d:%02d", tm.tm_hour, tm.tm_min);
    for (int i = 0; i < CLOCK_NAV_COUNT; i++) {
        set_label_if_changed(s_nav_times[i], hm,
                             s_last_nav_hm[i], sizeof(s_last_nav_hm[i]));
    }

    char date[48];
    snprintf(date, sizeof(date), "%02d/%02d/%04d - %s",
             tm.tm_mday, tm.tm_mon + 1, tm.tm_year + 1900, hm);
    set_label_if_changed(objects.card_unit_12, date,
                         s_last_date, sizeof(s_last_date));
    update_settings_led(true);
}

static void update_check_time(void)
{
    if (!objects.diagnostic || !objects.card_unit_7) {
        return;
    }

    bool active = (lv_scr_act() == objects.diagnostic);
    if (active && !s_diag_active_prev) {
        time_t now = time(NULL);
        char buf[48];
        if (now >= CLOCK_VALID_EPOCH) {
            struct tm tm;
            localtime_r(&now, &tm);
            snprintf(buf, sizeof(buf), "Chequeo %02d:%02d", tm.tm_hour, tm.tm_min);
        } else {
            snprintf(buf, sizeof(buf), "Chequeo --:--");
        }
        lv_label_set_text(objects.card_unit_7, buf);
        ESP_LOGI(TAG, "Chequeo actualizado al entrar en Diagnostic: %s", buf);
    }
    s_diag_active_prev = active;
}

/* ------------------------------------------------------------------------- */
/* Dialogo de fecha y hora                                                   */
/* ------------------------------------------------------------------------- */

static void build_options(void)
{
    size_t off = 0;
    for (int d = 1; d <= 31; d++) {
        off += (size_t)snprintf(s_day_opts + off, sizeof(s_day_opts) - off,
                                d == 1 ? "%02d" : "\n%02d", d);
    }

    off = 0;
    for (int m = 1; m <= 12; m++) {
        off += (size_t)snprintf(s_month_opts + off, sizeof(s_month_opts) - off,
                                m == 1 ? "%02d" : "\n%02d", m);
    }

    off = 0;
    for (int y = CLOCK_YEAR_MIN; y <= CLOCK_YEAR_MAX; y++) {
        off += (size_t)snprintf(s_year_opts + off, sizeof(s_year_opts) - off,
                                y == CLOCK_YEAR_MIN ? "%04d" : "\n%04d", y);
    }

    off = 0;
    for (int h = 0; h <= 23; h++) {
        off += (size_t)snprintf(s_hour_opts + off, sizeof(s_hour_opts) - off,
                                h == 0 ? "%02d" : "\n%02d", h);
    }

    off = 0;
    for (int m = 0; m <= 59; m++) {
        off += (size_t)snprintf(s_min_opts + off, sizeof(s_min_opts) - off,
                                m == 0 ? "%02d" : "\n%02d", m);
    }
}

static lv_obj_t *create_small_label(lv_obj_t *parent, const char *text,
                                    int x, int y, int w)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_set_pos(label, x, y);
    lv_obj_set_size(label, w, 16);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_10,
                               LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(label, lv_color_hex(0x0f2d4a),
                                LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER,
                                LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_label_set_text(label, text);
    return label;
}

static lv_obj_t *create_roller(lv_obj_t *parent, const char *options,
                               int x, int y, int w, int h)
{
    lv_obj_t *roller = lv_roller_create(parent);
    lv_roller_set_options(roller, options, LV_ROLLER_MODE_NORMAL);
    lv_roller_set_visible_row_count(roller, 3);
    lv_obj_set_pos(roller, x, y);
    lv_obj_set_size(roller, w, h);
    lv_obj_set_style_text_font(roller, &lv_font_montserrat_12,
                               LV_PART_MAIN | LV_STATE_DEFAULT);
    return roller;
}

static lv_obj_t *create_button(lv_obj_t *parent, const char *text,
                               int x, int y, lv_event_cb_t cb)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_pos(btn, x, y);
    lv_obj_set_size(btn, 90, 30);


    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *label = lv_label_create(btn);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_12,
                               LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_label_set_text(label, text);
    lv_obj_center(label);
    return btn;
}

static void hide_dialog(void)
{
    if (s_dialog_backdrop) {
        lv_obj_add_flag(s_dialog_backdrop, LV_OBJ_FLAG_HIDDEN);
    }
    if (s_dialog_panel) {
        lv_obj_add_flag(s_dialog_panel, LV_OBJ_FLAG_HIDDEN);
    }
}

static void show_dialog(void)
{
    if (!s_dialog_backdrop || !s_dialog_panel) {
        return;
    }
    lv_obj_clear_flag(s_dialog_backdrop, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(s_dialog_panel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(s_dialog_backdrop);
    lv_obj_move_foreground(s_dialog_panel);
    theme_apply(settings_get_night());
}

static void on_backdrop_clicked(lv_event_t *e)
{
    (void)e;
    hide_dialog();
}

static void on_cancel_clicked(lv_event_t *e)
{
    (void)e;
    hide_dialog();
}

static int roller_value(lv_obj_t *roller)
{
    char buf[8] = { 0 };
    lv_roller_get_selected_str(roller, buf, sizeof(buf));
    return atoi(buf);
}

static bool is_leap_year(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

static int days_in_month(int year, int month)
{
    static const int days[12] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    if (month < 1 || month > 12) {
        return 0;
    }
    if (month == 2 && is_leap_year(year)) {
        return 29;
    }
    return days[month - 1];
}

static void on_save_clicked(lv_event_t *e)
{
    (void)e;

    int day = roller_value(s_roller_day);
    int month = roller_value(s_roller_month);
    int year = roller_value(s_roller_year);
    int hour = roller_value(s_roller_hour);
    int minute = roller_value(s_roller_min);

    if (day < 1 || day > days_in_month(year, month)) {
        if (s_dialog_error) {
            lv_label_set_text(s_dialog_error, "Fecha no valida");
        }
        return;
    }

    struct tm tm = { 0 };
    tm.tm_year = year - 1900;
    tm.tm_mon = month - 1;
    tm.tm_mday = day;
    tm.tm_hour = hour;
    tm.tm_min = minute;
    tm.tm_sec = 0;
    tm.tm_isdst = 0;

    time_t epoch = mktime(&tm);
    if (epoch < CLOCK_VALID_EPOCH) {
        if (s_dialog_error) {
            lv_label_set_text(s_dialog_error, "Fecha no valida");
        }
        return;
    }

    struct timeval tv = {
        .tv_sec = epoch,
        .tv_usec = 0,
    };
    if (settimeofday(&tv, NULL) != 0) {
        if (s_dialog_error) {
            lv_label_set_text(s_dialog_error, "No se pudo ajustar");
        }
        return;
    }

    /* El ajuste manual manda durante esta sesion; NTP vuelve al reiniciar. */
    s_manual_hold = true;
    atomic_store(&s_sync_flag, false);
    if (s_sntp_started) {
        esp_netif_sntp_deinit();
        s_sntp_started = false;
    }
    save_epoch();
    s_last_save_ms = now_ms();
    hide_dialog();
    update_time_labels();

    ESP_LOGI(TAG, "Hora ajustada manualmente: %04d-%02d-%02d %02d:%02d",
             year, month, day, hour, minute);
}

static void on_time_card_clicked(lv_event_t *e)
{
    (void)e;

    time_t now = time(NULL);
    struct tm tm;
    if (now >= CLOCK_VALID_EPOCH) {
        localtime_r(&now, &tm);
    } else {
        memset(&tm, 0, sizeof(tm));
        tm.tm_year = 2026 - 1900;
        tm.tm_mon = 0;
        tm.tm_mday = 1;
    }

    int year = tm.tm_year + 1900;
    if (year < CLOCK_YEAR_MIN) {
        year = CLOCK_YEAR_MIN;
    } else if (year > CLOCK_YEAR_MAX) {
        year = CLOCK_YEAR_MAX;
    }

    lv_roller_set_selected(s_roller_day, tm.tm_mday - 1, LV_ANIM_OFF);
    lv_roller_set_selected(s_roller_month, tm.tm_mon, LV_ANIM_OFF);
    lv_roller_set_selected(s_roller_year, year - CLOCK_YEAR_MIN, LV_ANIM_OFF);
    lv_roller_set_selected(s_roller_hour, tm.tm_hour, LV_ANIM_OFF);
    lv_roller_set_selected(s_roller_min, tm.tm_min, LV_ANIM_OFF);

    if (s_dialog_error) {
        lv_label_set_text(s_dialog_error, "");
    }
    show_dialog();
}

static void create_dialog(void)
{
    s_dialog_backdrop = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(s_dialog_backdrop);
    lv_obj_set_pos(s_dialog_backdrop, 0, 0);
    lv_obj_set_size(s_dialog_backdrop, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(s_dialog_backdrop, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(s_dialog_backdrop, LV_OPA_50, 0);
    lv_obj_add_flag(s_dialog_backdrop, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(s_dialog_backdrop, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(s_dialog_backdrop, on_backdrop_clicked,
                        LV_EVENT_CLICKED, NULL);
    lv_obj_add_flag(s_dialog_backdrop, LV_OBJ_FLAG_HIDDEN);

    s_dialog_panel = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(s_dialog_panel);
    lv_obj_set_size(s_dialog_panel, 460, 220);
    lv_obj_center(s_dialog_panel);
    lv_obj_set_style_bg_color(s_dialog_panel, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(s_dialog_panel, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(s_dialog_panel, 10, 0);
    lv_obj_set_style_border_width(s_dialog_panel, 1, 0);
    lv_obj_set_style_border_color(s_dialog_panel, lv_color_hex(0x9e9e9e), 0);
    lv_obj_set_style_pad_all(s_dialog_panel, 0, 0);


    lv_obj_add_flag(s_dialog_panel, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(s_dialog_panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(s_dialog_panel, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *title = lv_label_create(s_dialog_panel);
    lv_obj_set_pos(title, 12, 8);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_12,
                               LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(title, lv_color_hex(0x0f2d4a),
                                LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_label_set_text(title, "Fecha y hora (UTC-4)");

    create_small_label(s_dialog_panel, "Dia", 10, 32, 80);
    create_small_label(s_dialog_panel, "Mes", 100, 32, 80);
    create_small_label(s_dialog_panel, "Ano", 190, 32, 80);
    create_small_label(s_dialog_panel, "Hora", 280, 32, 80);
    create_small_label(s_dialog_panel, "Min", 370, 32, 80);

    s_roller_day = create_roller(s_dialog_panel, s_day_opts, 10, 50, 80, 100);
    s_roller_month = create_roller(s_dialog_panel, s_month_opts, 100, 50, 80, 100);
    s_roller_year = create_roller(s_dialog_panel, s_year_opts, 190, 50, 80, 100);
    s_roller_hour = create_roller(s_dialog_panel, s_hour_opts, 280, 50, 80, 100);
    s_roller_min = create_roller(s_dialog_panel, s_min_opts, 370, 50, 80, 100);

    s_dialog_error = lv_label_create(s_dialog_panel);
    lv_obj_set_pos(s_dialog_error, 12, 155);
    lv_obj_set_size(s_dialog_error, 300, 20);
    lv_obj_set_style_text_font(s_dialog_error, &lv_font_montserrat_10,
                               LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(s_dialog_error, lv_color_hex(0xdc2626),
                                LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_label_set_text(s_dialog_error, "");

    create_button(s_dialog_panel, "Cancelar", 250, 180, on_cancel_clicked);
    create_button(s_dialog_panel, "Guardar", 350, 180, on_save_clicked);


}

/* ------------------------------------------------------------------------- */
/* Timer                                                                     */
/* ------------------------------------------------------------------------- */

static void clock_timer_cb(lv_timer_t *timer)
{
    (void)timer;

    uint32_t now = now_ms();
    try_start_sntp(now);

    if (atomic_exchange(&s_sync_flag, false)) {
        if (!s_manual_hold) {
            save_epoch();
            s_last_save_ms = now;
            ESP_LOGI(TAG, "Hora sincronizada por NTP");
        }
    }

    /* Guarda la hora cada 10 min para que un reinicio sin NTP no vuelva a una
     * hora demasiado antigua. */
    if (clock_ui_is_valid() &&
        (uint32_t)(now - s_last_save_ms) >= CLOCK_SAVE_PERIOD_MS) {
        s_last_save_ms = now;
        save_epoch();
    }

    update_time_labels();
    update_check_time();
}

/* ------------------------------------------------------------------------- */
/* API publica                                                               */
/* ------------------------------------------------------------------------- */

esp_err_t clock_ui_start(void)
{
    if (s_started) {
        return ESP_OK;
    }

    if (!objects.card_13 || !objects.card_unit_12) {
        ESP_LOGE(TAG, "La pantalla Settings aun no existe");
        return ESP_ERR_INVALID_STATE;
    }

    set_timezone_local();
    load_epoch();
    use_build_time_if_needed();
    s_last_save_ms = now_ms();

    if (clock_ui_is_valid()) {
        time_t now = time(NULL);
        struct tm tm;
        localtime_r(&now, &tm);
        ESP_LOGI(TAG, "Hora local inicial: %04d-%02d-%02d %02d:%02d",
                 tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
                 tm.tm_hour, tm.tm_min);
    }

    s_nav_times[0] = objects.navbar_time;
    s_nav_times[1] = objects.navbar_time_1;
    s_nav_times[2] = objects.navbar_time_3;
    s_nav_times[3] = objects.navbar_time_6;
    s_nav_times[4] = objects.navbar_time_5;
    s_nav_times[5] = objects.navbar_time_4;
    s_nav_times[6] = objects.navbar_time_7;
    s_nav_times[7] = objects.navbar_time_2;

    for (int i = 0; i < CLOCK_NAV_COUNT; i++) {
        s_last_nav_hm[i][0] = '\0';
        if (s_nav_times[i]) {
            /* Deja sitio al texto WiFi y evita que la hora se salga del navbar */
            lv_obj_set_x(s_nav_times[i], CLOCK_TIME_X);
            lv_obj_set_width(s_nav_times[i], CLOCK_TIME_W);
            lv_obj_set_style_text_align(s_nav_times[i], LV_TEXT_ALIGN_RIGHT,
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        }
    }
    s_last_date[0] = '\0';
    s_last_time_valid = -1;
    s_diag_active_prev = false;

    build_options();
    create_dialog();

    lv_obj_add_flag(objects.card_13, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(objects.card_13, on_time_card_clicked,
                        LV_EVENT_CLICKED, NULL);
    /* El LED es el unico hijo que captura el clic; se deja pasar a la fila */
    if (clock_settings_led()) {
        lv_obj_clear_flag(clock_settings_led(), LV_OBJ_FLAG_CLICKABLE);
    }

    update_time_labels();

    s_timer = lv_timer_create(clock_timer_cb, CLOCK_TIMER_MS, NULL);
    if (!s_timer) {
        ESP_LOGE(TAG, "No se pudo crear el timer del reloj");
        return ESP_ERR_NO_MEM;
    }

    s_started = true;
    ESP_LOGI(TAG, "Clock UI lista (UTC-4)");
    return ESP_OK;
}
