#include "ui_calibration.h"

#include <string.h>

#include "app_ui.h"
#include "display_config.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "lvgl.h"
#include "touch.h"

#define CAL_P1_X  60
#define CAL_P1_Y  60
#define CAL_P2_X  (DISPLAY_WIDTH - 60)
#define CAL_P2_Y  (DISPLAY_HEIGHT - 60)
#define CAL_TIMEOUT_MS 40000

typedef enum {
    CAL_WAIT_P1,
    CAL_WAIT_P2,
    CAL_DONE,
    CAL_FAIL,
} cal_state_t;

static struct {
    cal_state_t state;
    int32_t sum_x;
    int32_t sum_y;
    int samples;
    bool was_pressed;
    int rx1;
    int ry1;
    uint32_t start_tick;
    uint32_t state_tick;
    uint32_t dbg_tick;
    uint32_t dead_seconds;
    lv_obj_t *marker;
    lv_obj_t *msg;
    SemaphoreHandle_t done;
} s_cal;

/* ------------------------------------------------------------------------- */

static lv_obj_t *build_target(lv_obj_t *parent, int x, int y)
{
    lv_obj_t *t = lv_obj_create(parent);
    lv_obj_remove_style_all(t);
    lv_obj_set_size(t, 76, 76);
    lv_obj_set_pos(t, x - 38, y - 38);
    lv_obj_set_style_radius(t, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(t, 3, 0);
    lv_obj_set_style_border_color(t, lv_color_hex(0x00E676), 0);
    lv_obj_set_style_bg_opa(t, LV_OPA_TRANSP, 0);
    lv_obj_clear_flag(t, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(t, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *h = lv_obj_create(t);
    lv_obj_remove_style_all(h);
    lv_obj_set_pos(h, 8, 36);
    lv_obj_set_size(h, 56, 2);
    lv_obj_set_style_bg_color(h, lv_color_hex(0x00E676), 0);
    lv_obj_set_style_bg_opa(h, LV_OPA_COVER, 0);
    lv_obj_clear_flag(h, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *v = lv_obj_create(t);
    lv_obj_remove_style_all(v);
    lv_obj_set_pos(v, 36, 8);
    lv_obj_set_size(v, 2, 56);
    lv_obj_set_style_bg_color(v, lv_color_hex(0x00E676), 0);
    lv_obj_set_style_bg_opa(v, LV_OPA_COVER, 0);
    lv_obj_clear_flag(v, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *dot = lv_obj_create(t);
    lv_obj_remove_style_all(dot);
    lv_obj_set_pos(dot, 32, 32);
    lv_obj_set_size(dot, 8, 8);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(dot, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    lv_obj_clear_flag(dot, LV_OBJ_FLAG_CLICKABLE);

    return t;
}

/* ------------------------------------------------------------------------- */

static void cal_timer_cb(lv_timer_t *timer)
{
    if (s_cal.state == CAL_DONE || s_cal.state == CAL_FAIL) {
        if (lv_tick_elaps(s_cal.state_tick) > 1200) {
            lv_timer_pause(timer);
            xSemaphoreGive(s_cal.done);
        }
        return;
    }

    /* El primer punto no tiene limite de tiempo: esperamos lo que haga falta.
     * Entre el punto 1 y el 2 si hay timeout, para no quedarse colgado. */
    if (s_cal.state == CAL_WAIT_P2 && lv_tick_elaps(s_cal.state_tick) > CAL_TIMEOUT_MS) {
        s_cal.state = CAL_FAIL;
        s_cal.state_tick = lv_tick_get();
        lv_label_set_text(s_cal.msg, "Sin respuesta del touch.\nUso la calibracion por defecto.");
        return;
    }

    touch_point_t p;
    if (touch_read(&p) != ESP_OK) {
        return;
    }

    /* Traza de diagnostico: cada segundo muestra los valores crudos del chip
     * (Z1~0 y Z2~4095 = sin tocar; al pulsar Z1 sube y Z2 baja). */
    if (lv_tick_elaps(s_cal.dbg_tick) > 1000) {
        s_cal.dbg_tick = lv_tick_get();
        uint16_t z1 = 0, z2 = 0, xr = 0, yr = 0;
        touch_debug_read(&z1, &z2, &xr, &yr);
        ESP_LOGI("cal", "Z1=%4u Z2=%4u X=%4u Y=%4u | z=%u raw=%u,%u %s",
                 (unsigned)z1, (unsigned)z2, (unsigned)xr, (unsigned)yr,
                 (unsigned)p.pressure, (unsigned)p.raw_x, (unsigned)p.raw_y,
                 p.pressed ? "TOQUE" : "-");

        /* Si el chip no devuelve NADA (todo cero) durante varios segundos,
         * no tiene sentido seguir esperando: pasamos a la pantalla normal. */
        if ((z1 | z2 | xr | yr) == 0) {
            s_cal.dead_seconds++;
            if (s_cal.dead_seconds >= 5) {
                s_cal.state = CAL_FAIL;
                s_cal.state_tick = lv_tick_get();
                lv_label_set_text(s_cal.msg, "El touch no responde (todo 0).\nRevisa T_DO / alimentacion.");
                ESP_LOGW("cal", "Touch mudo: continúo sin calibracion");
                return;
            }
        } else {
            s_cal.dead_seconds = 0;
        }
    }

    if (p.pressed) {
        s_cal.sum_x += p.raw_x;
        s_cal.sum_y += p.raw_y;
        s_cal.samples++;
        s_cal.was_pressed = true;
        return;
    }

    if (!s_cal.was_pressed) {
        return;
    }
    s_cal.was_pressed = false;

    if (s_cal.samples < 2) {
        s_cal.sum_x = 0;
        s_cal.sum_y = 0;
        s_cal.samples = 0;
        return;
    }

    int rx = (int)(s_cal.sum_x / s_cal.samples);
    int ry = (int)(s_cal.sum_y / s_cal.samples);
    s_cal.sum_x = 0;
    s_cal.sum_y = 0;
    s_cal.samples = 0;

    if (s_cal.state == CAL_WAIT_P1) {
        s_cal.rx1 = rx;
        s_cal.ry1 = ry;
        s_cal.state = CAL_WAIT_P2;
        s_cal.state_tick = lv_tick_get();
        lv_obj_set_pos(s_cal.marker, CAL_P2_X - 38, CAL_P2_Y - 38);
        lv_label_set_text(s_cal.msg, "Punto 2 de 2:  toca el circulo verde");
        return;
    }

    esp_err_t err = touch_calibration_apply_points(CAL_P1_X, CAL_P1_Y, (uint16_t)s_cal.rx1,
                                                   (uint16_t)s_cal.ry1, CAL_P2_X, CAL_P2_Y,
                                                   (uint16_t)rx, (uint16_t)ry);
    if (err == ESP_OK) {
        s_cal.state = CAL_DONE;
        lv_label_set_text(s_cal.msg, "Calibracion guardada correctamente");
    } else {
        s_cal.state = CAL_FAIL;
        lv_label_set_text(s_cal.msg, "No pude calibrar.\nReinicia manteniendo pulsada la pantalla.");
    }
    lv_obj_add_flag(s_cal.marker, LV_OBJ_FLAG_HIDDEN);
    s_cal.state_tick = lv_tick_get();
}

/* ------------------------------------------------------------------------- */

void ui_calibration_run(void)
{
    app_ui_lock(portMAX_DELAY);

    lv_obj_t *scr = lv_scr_act();
    lv_obj_clean(scr);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x000000), 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "Calibracion del touch");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_26, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 24);

    s_cal.msg = lv_label_create(scr);
    lv_label_set_text(s_cal.msg, "Punto 1 de 2:  toca el circulo verde\n(sin prisa, espero lo que haga falta)");
    lv_obj_set_style_text_font(s_cal.msg, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(s_cal.msg, lv_color_hex(0x90CAF9), 0);
    lv_obj_set_style_text_align(s_cal.msg, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_cal.msg, LV_ALIGN_TOP_MID, 0, 74);

    s_cal.marker = build_target(scr, CAL_P1_X, CAL_P1_Y);

    s_cal.done = xSemaphoreCreateBinary();
    if (!s_cal.done) {
        app_ui_unlock();
        return;
    }

    s_cal.state = CAL_WAIT_P1;
    s_cal.sum_x = 0;
    s_cal.sum_y = 0;
    s_cal.samples = 0;
    s_cal.was_pressed = false;
    s_cal.start_tick = lv_tick_get();
    s_cal.state_tick = s_cal.start_tick;
    s_cal.dbg_tick = s_cal.start_tick;
    s_cal.dead_seconds = 0;

    lv_timer_t *timer = lv_timer_create(cal_timer_cb, 25, NULL);

    app_ui_unlock();

    xSemaphoreTake(s_cal.done, portMAX_DELAY);

    app_ui_lock(portMAX_DELAY);
    lv_timer_del(timer);
    lv_obj_clean(scr);
    app_ui_unlock();

    vSemaphoreDelete(s_cal.done);
    s_cal.done = NULL;
    s_cal.marker = NULL;
    s_cal.msg = NULL;
}
