#include "settings_ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_app_desc.h"
#include "esp_chip_info.h"
#include "esp_efuse.h"
#include "esp_mac.h"
#include "esp_system.h"
#include "i18n.h"
#include "alarms_ui.h"
#include "lvgl.h"
#include "mqtt_link.h"
#include "screens.h"
#include "settings_store.h"
#include "theme_ui.h"
#include "wifi_ui.h"

static lv_obj_t *s_overlay;
static lv_obj_t *s_lang_dd;
static lv_obj_t *s_interval_dd;
static bool s_applying_night;

/* Panel MQTT de Settings (objetos generados por EEZ Studio). */
static bool s_mqtt_bound;
static bool s_mqtt_visible_prev;
static bool s_mqtt_theme_night;

static void mqtt_theme(bool night);

static const uint32_t s_intervals[] = {
    UPLOAD_15_MIN, UPLOAD_30_MIN, UPLOAD_1_HOUR, UPLOAD_3_HOURS,
    UPLOAD_6_HOURS, UPLOAD_12_HOURS, UPLOAD_1_DAY,
};
static const char *s_interval_opts =
    "15 min\n30 min\n1 hora\n3 horas\n6 horas\n12 horas\n1 dia";
static const char *s_interval_opts_en =
    "15 min\n30 min\n1 hour\n3 hours\n6 hours\n12 hours\n1 day";

static void close_overlay(void)
{
    if (s_overlay) {
        lv_obj_del(s_overlay);
        s_overlay = NULL;
    }
}

static void cancel_cb(lv_event_t *e)
{
    (void)e;
    close_overlay();
}

static lv_obj_t *make_btn(lv_obj_t *parent, const char *text, int w, lv_event_cb_t cb)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, w, 34);

    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, text);
    lv_obj_align(label, LV_ALIGN_CENTER, 0, 0);

    if (cb) {
        lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);
    }
    return btn;
}

static lv_obj_t *find_switch(lv_obj_t *parent)
{
    if (!parent) {
        return NULL;
    }
    uint32_t cnt = lv_obj_get_child_cnt(parent);
    for (uint32_t i = 0; i < cnt; i++) {
        lv_obj_t *child = lv_obj_get_child(parent, i);
        if (child && lv_obj_check_type(child, &lv_switch_class)) {
            return child;
        }
    }
    return NULL;
}

static lv_obj_t *overlay_panel(const char *title)
{
    s_overlay = lv_obj_create(lv_disp_get_layer_top(lv_disp_get_default()));
    lv_obj_set_size(s_overlay, 480, 320);
    lv_obj_set_pos(s_overlay, 0, 0);
    lv_obj_set_style_bg_opa(s_overlay, LV_OPA_70, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(s_overlay, lv_color_hex(0x000000), LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_t *panel = lv_obj_create(s_overlay);
    lv_obj_set_size(panel, 456, 290);
    lv_obj_set_pos(panel, 10, 12);

    lv_obj_t *lbl = lv_label_create(panel);
    lv_label_set_text(lbl, title);
    lv_obj_set_pos(lbl, 14, 12);

    return panel;
}

static void apply_interval_text(void)
{
    uint32_t secs = settings_get_upload_interval_s();
    bool en = i18n_lang() == APP_LANG_EN;

    const char *unit = "min";
    uint32_t value = 15;

    if (secs == UPLOAD_1_DAY) {
        value = 1;
        unit = en ? "day" : "dia";
    } else if (secs == UPLOAD_12_HOURS) {
        value = 12;
        unit = en ? "hours" : "horas";
    } else if (secs == UPLOAD_6_HOURS) {
        value = 6;
        unit = en ? "hours" : "horas";
    } else if (secs == UPLOAD_3_HOURS) {
        value = 3;
        unit = en ? "hours" : "horas";
    } else if (secs == UPLOAD_1_HOUR) {
        value = 1;
        unit = en ? "hour" : "hora";
    } else if (secs == UPLOAD_30_MIN) {
        value = 30;
    }

    char buf[40];
    snprintf(buf, sizeof(buf), "%s %u %s", i18n("settings.update.value"),
             (unsigned)value, unit);
    lv_label_set_text(objects.card_unit_16, buf);
}

void settings_ui_apply_translations(void)
{
    bool night = settings_get_night();

    if (objects.navbar_title_7) lv_label_set_text(objects.navbar_title_7, i18n("settings.title"));
    if (objects.card_medition_9) lv_label_set_text(objects.card_medition_9, i18n("settings.datetime"));
    if (objects.card_medition_10) lv_label_set_text(objects.card_medition_10, i18n("settings.language"));
    if (objects.card_medition_17) lv_label_set_text(objects.card_medition_17, i18n("settings.night"));
    if (objects.card_medition_18) lv_label_set_text(objects.card_medition_18, i18n("settings.update"));
    if (objects.card_18) {
        lv_obj_t *title = lv_obj_get_child(objects.card_18, 0);
        if (title) lv_label_set_text(title, i18n("settings.info"));
        lv_obj_t *value = lv_obj_get_child(objects.card_18, 1);
        if (value) lv_label_set_text(value, i18n("settings.info.value"));
    }
    if (objects.card_unit_13) lv_label_set_text(objects.card_unit_13, i18n("settings.language.value"));
    if (objects.card_unit_15) {
        lv_label_set_text(objects.card_unit_15,
                          night ? i18n("settings.night.on") : i18n("settings.night.off"));
    }
    apply_interval_text();
    mqtt_theme(settings_get_night());
}

static void lang_save_cb(lv_event_t *e)
{
    (void)e;
    uint16_t sel = s_lang_dd ? lv_dropdown_get_selected(s_lang_dd) : 0;
    app_lang_t lang = (sel == 1) ? APP_LANG_EN : APP_LANG_ES;

    settings_set_lang(lang);
    settings_ui_apply_translations();
    i18n_apply_all();
    settings_ui_apply_translations();
    alarms_ui_refresh();
    theme_apply(settings_get_night());
    close_overlay();
}

static void lang_card_cb(lv_event_t *e)
{
    (void)e;
    if (s_overlay) {
        return;
    }

    lv_obj_t *panel = overlay_panel(i18n("settings.language"));

    s_lang_dd = lv_dropdown_create(panel);
    lv_obj_set_pos(s_lang_dd, 14, 54);
    lv_obj_set_size(s_lang_dd, 240, 38);
    lv_dropdown_set_options(s_lang_dd, "Espanol\nEnglish");
    lv_dropdown_set_selected(s_lang_dd, i18n_lang() == APP_LANG_EN ? 1 : 0);

    lv_obj_t *save = make_btn(panel, i18n("alarm.save"), 110, lang_save_cb);
    lv_obj_set_pos(save, 14, 160);

    lv_obj_t *cancel = make_btn(panel, i18n("alarm.cancel"), 110, cancel_cb);
    lv_obj_set_pos(cancel, 140, 160);

    theme_apply(settings_get_night());
}

static void interval_save_cb(lv_event_t *e)
{
    (void)e;
    uint16_t sel = s_interval_dd ? lv_dropdown_get_selected(s_interval_dd) : 0;
    uint32_t secs = (sel < 7) ? s_intervals[sel] : UPLOAD_15_MIN;

    settings_set_upload_interval_s(secs);
    if (objects.card_unit_16) {
        apply_interval_text();
    }
    close_overlay();
}

static void interval_card_cb(lv_event_t *e)
{
    (void)e;
    if (s_overlay) {
        return;
    }

    lv_obj_t *panel = overlay_panel(i18n("settings.update"));

    s_interval_dd = lv_dropdown_create(panel);
    lv_obj_set_pos(s_interval_dd, 14, 54);
    lv_obj_set_size(s_interval_dd, 280, 38);
    lv_dropdown_set_options(s_interval_dd,
                            i18n_lang() == APP_LANG_EN ? s_interval_opts_en : s_interval_opts);

    uint32_t cur = settings_get_upload_interval_s();
    uint16_t selected = 0;
    for (uint16_t i = 0; i < 7; i++) {
        if (s_intervals[i] == cur) {
            selected = i;
            break;
        }
    }
    lv_dropdown_set_selected(s_interval_dd, selected);

    lv_obj_t *save = make_btn(panel, i18n("alarm.save"), 110, interval_save_cb);
    lv_obj_set_pos(save, 14, 160);

    lv_obj_t *cancel = make_btn(panel, i18n("alarm.cancel"), 110, cancel_cb);
    lv_obj_set_pos(cancel, 140, 160);

    theme_apply(settings_get_night());
}

static void info_card_cb(lv_event_t *e)
{
    (void)e;
    if (s_overlay) {
        return;
    }

    lv_obj_t *panel = overlay_panel(i18n("settings.info"));

    esp_chip_info_t chip;
    esp_chip_info(&chip);

    uint8_t mac[6] = {0};
    esp_efuse_mac_get_default(mac);

    const esp_app_desc_t *app = esp_app_get_description();

    char ip[16] = {0};
    if (!wifi_ui_get_ip(ip, sizeof(ip))) {
        snprintf(ip, sizeof(ip), "--");
    }

    const char *model = (chip.model == CHIP_ESP32S3) ? "esp32s3" : "?";

    char buf[512];
    snprintf(buf, sizeof(buf),
             "Chip: %s rev %d\n"
             "MAC: %02X:%02X:%02X:%02X:%02X:%02X\n"
             "IDF: %s\n"
             "App: %s %s\n"
             "IP: %s\n"
             "Heap libre: %u KB",
             model, chip.revision,
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5],
             esp_get_idf_version(),
             app ? app->project_name : "?", app ? app->version : "?",
             ip, (unsigned)(esp_get_free_heap_size() / 1024));

    lv_obj_t *scroll = lv_obj_create(panel);
    lv_obj_set_size(scroll, 360, 175);
    lv_obj_set_pos(scroll, 14, 52);
    lv_obj_set_scroll_dir(scroll, LV_DIR_VER);

    lv_obj_t *txt = lv_label_create(scroll);
    lv_label_set_text(txt, buf);
    lv_obj_set_width(txt, 340);

    lv_obj_t *cancel = make_btn(panel, i18n("alarm.cancel"), 110, cancel_cb);
    lv_obj_set_pos(cancel, 140, 205);

    theme_apply(settings_get_night());
}

static void night_switch_cb(lv_event_t *e)
{
    lv_obj_t *sw = lv_event_get_target(e);
    bool on = lv_obj_has_state(sw, LV_STATE_CHECKED);

    if (s_applying_night) {
        return;
    }
    s_applying_night = true;
    settings_set_night(on);
    theme_apply(on);
    settings_ui_apply_translations();
    s_applying_night = false;
}

/* ------------------------------------------------------------------------- */
/* Panel MQTT de Settings                                                    */
/* ------------------------------------------------------------------------- */

static void mqtt_toast_timer_cb(lv_timer_t *t)
{
    lv_obj_t *lbl = (lv_obj_t *)t->user_data;
    if (lbl && lv_obj_is_valid(lbl)) {
        lv_obj_del(lbl);
    }
}
static void mqtt_toast(const char *text)
{
    lv_obj_t *lbl = lv_label_create(lv_layer_top());
    lv_label_set_text(lbl, text);
    lv_obj_set_style_bg_color(lbl, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(lbl, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(lbl, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(lbl, 8, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(lbl, 6, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_align(lbl, LV_ALIGN_TOP_MID, 0, 8);

    lv_timer_t *t = lv_timer_create(mqtt_toast_timer_cb, 2200, lbl);
    if (t) {
        lv_timer_set_repeat_count(t, 1);
    }
}

static bool is_button(lv_obj_t *o)
{
    return o && lv_obj_check_type(o, &lv_btn_class);
}

static void mqtt_hide_keyboard(void)
{
    if (objects.kb_mqtt_settings) {
        lv_keyboard_set_textarea(objects.kb_mqtt_settings, NULL);
        lv_obj_add_flag(objects.kb_mqtt_settings, LV_OBJ_FLAG_HIDDEN);
    }
}

static void mqtt_kb_done_cb(lv_event_t *e)
{
    (void)e;
    mqtt_hide_keyboard();
}

static void mqtt_ta_focus_cb(lv_event_t *e)
{
    lv_obj_t *ta = lv_event_get_target(e);
    if (!objects.kb_mqtt_settings || !ta) {
        return;
    }
    lv_obj_clear_flag(objects.kb_mqtt_settings, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(objects.kb_mqtt_settings);
    lv_keyboard_set_textarea(objects.kb_mqtt_settings, ta);
}

static void mqtt_theme_widgets(lv_obj_t *o, bool night, int depth)
{
    if (!o || !lv_obj_is_valid(o) || depth > 6) return;

    lv_color_t fg = lv_color_hex(night ? 0xf8fafc : 0x0f2d4a);
    lv_color_t field = lv_color_hex(night ? 0x273549 : 0xffffff);
    lv_color_t border = lv_color_hex(night ? 0x475569 : 0xd1d5db);

    lv_obj_t *parent = lv_obj_get_parent(o);
    bool inside_button = parent && is_button(parent);

    if (lv_obj_check_type(o, &lv_label_class)) {
        if (!inside_button) {
            lv_obj_set_style_text_color(o, fg, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
    } else if (lv_obj_check_type(o, &lv_textarea_class)) {
        lv_obj_set_style_bg_color(o, field, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_opa(o, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_color(o, fg, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_border_color(o, border, LV_PART_MAIN | LV_STATE_DEFAULT);
    } else if (lv_obj_check_type(o, &lv_dropdown_class)) {
        lv_obj_set_style_bg_color(o, field, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_opa(o, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_color(o, fg, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_border_color(o, border, LV_PART_MAIN | LV_STATE_DEFAULT);
    }

    uint32_t cnt = lv_obj_get_child_cnt(o);
    for (uint32_t i = 0; i < cnt; i++) {
        mqtt_theme_widgets(lv_obj_get_child(o, i), night, depth + 1);
    }
}

static void mqtt_theme(bool night)
{
    lv_color_t bg = lv_color_hex(night ? 0x1e293b : 0xffffff);
    lv_color_t fg = lv_color_hex(night ? 0xf8fafc : 0x0f2d4a);
    lv_color_t value_fg = lv_color_hex(night ? 0xcbd5e1 : 0x6b7280);
    lv_color_t border = lv_color_hex(night ? 0x475569 : 0xd1d5db);

    if (objects.card_19) {
        lv_obj_set_style_bg_color(objects.card_19, bg, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_opa(objects.card_19, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_outline_color(objects.card_19, border, LV_PART_MAIN | LV_STATE_DEFAULT);
        if (objects.card_medition_19) {
            lv_obj_set_style_text_color(objects.card_medition_19, fg, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        if (objects.card_unit_17) {
            lv_obj_set_style_text_color(objects.card_unit_17, value_fg, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
    }

    if (objects.panel_mqtt_settings) {
        lv_obj_set_style_bg_color(objects.panel_mqtt_settings, bg, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_opa(objects.panel_mqtt_settings, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_border_color(objects.panel_mqtt_settings, border, LV_PART_MAIN | LV_STATE_DEFAULT);
        mqtt_theme_widgets(objects.panel_mqtt_settings, night, 0);
    }
}

static void textarea_copy(char *dst, size_t size, lv_obj_t *ta)
{
    const char *t = ta ? lv_textarea_get_text(ta) : NULL;
    snprintf(dst, size, "%s", t ? t : "");
}

static void mqtt_populate(void)
{
    mqtt_link_config_t cfg;
    mqtt_link_get_config(&cfg);

    if (objects.tb_broker_mqtt) lv_textarea_set_text(objects.tb_broker_mqtt, cfg.broker);
    if (objects.tb_puerto_mqtt) {
        char port[8];
        snprintf(port, sizeof(port), "%u", (unsigned)cfg.port);
        lv_textarea_set_text(objects.tb_puerto_mqtt, port);
    }
    if (objects.tb_prefijo_mqtt) lv_textarea_set_text(objects.tb_prefijo_mqtt, cfg.prefix);
    if (objects.tb_token_mqtt) lv_textarea_set_text(objects.tb_token_mqtt, cfg.token);

    if (objects.sw_active_mqtt) {
        if (cfg.enabled) lv_obj_add_state(objects.sw_active_mqtt, LV_STATE_CHECKED);
        else lv_obj_clear_state(objects.sw_active_mqtt, LV_STATE_CHECKED);
    }

    if (objects.dpdwn_intervalo_mqtt) {
        uint16_t sel = 0;
        switch (cfg.interval_s) {
        case 60: sel = 1; break;
        case 300: sel = 2; break;
        case 600: sel = 3; break;
        default: sel = 0; break;
        }
        lv_dropdown_set_selected(objects.dpdwn_intervalo_mqtt, sel);
    }
}

static void mqtt_save_cb(lv_event_t *e)
{
    (void)e;

    mqtt_link_config_t cfg;
    mqtt_link_get_config(&cfg);

    textarea_copy(cfg.broker, sizeof(cfg.broker), objects.tb_broker_mqtt);
    textarea_copy(cfg.prefix, sizeof(cfg.prefix), objects.tb_prefijo_mqtt);
    textarea_copy(cfg.token, sizeof(cfg.token), objects.tb_token_mqtt);

    const char *port_txt = objects.tb_puerto_mqtt ? lv_textarea_get_text(objects.tb_puerto_mqtt) : "";
    long port = strtol(port_txt ? port_txt : "", NULL, 10);
    if (port < 1 || port > 65535) {
        mqtt_toast("Puerto MQTT invalido");
        return;
    }
    cfg.port = (uint16_t)port;

    static const uint16_t intervals[] = { 30, 60, 300, 600 };
    uint16_t sel = objects.dpdwn_intervalo_mqtt ? lv_dropdown_get_selected(objects.dpdwn_intervalo_mqtt) : 0;
    if (sel >= sizeof(intervals) / sizeof(intervals[0])) sel = 0;
    cfg.interval_s = intervals[sel];

    cfg.enabled = objects.sw_active_mqtt &&
                  lv_obj_has_state(objects.sw_active_mqtt, LV_STATE_CHECKED);

    esp_err_t err = mqtt_link_set_config(&cfg);
    if (err == ESP_OK) {
        mqtt_toast(cfg.enabled ? "MQTT guardado y activado" : "MQTT guardado (desactivado)");
    } else {
        mqtt_toast("Datos MQTT invalidos");
    }

    mqtt_hide_keyboard();
}

static void mqtt_cancel_cb(lv_event_t *e)
{
    (void)e;
    mqtt_hide_keyboard();
}

/* Guardar/Cancelar no tienen identificador en EEZ: se buscan por la etiqueta
 * de su hijo (ES o EN, porque i18n ya pudo traducirla). */
static void mqtt_bind_buttons(void)
{
    lv_obj_t *save_btn = NULL;
    lv_obj_t *cancel_btn = NULL;

    uint32_t cnt = lv_obj_get_child_cnt(objects.panel_mqtt_settings);
    for (uint32_t i = 0; i < cnt; i++) {
        lv_obj_t *child = lv_obj_get_child(objects.panel_mqtt_settings, i);
        if (!is_button(child)) continue;
        lv_obj_t *lbl = lv_obj_get_child(child, 0);
        const char *txt = (lbl && lv_obj_check_type(lbl, &lv_label_class))
                              ? lv_label_get_text(lbl)
                              : NULL;
        if (!txt) continue;
        if (strcmp(txt, "Guardar") == 0 || strcmp(txt, "Save") == 0) save_btn = child;
        else if (strcmp(txt, "Cancelar") == 0 || strcmp(txt, "Cancel") == 0) cancel_btn = child;
    }

    if (!save_btn) save_btn = objects.obj2;
    if (!cancel_btn) cancel_btn = objects.obj1;

    if (save_btn) lv_obj_add_event_cb(save_btn, mqtt_save_cb, LV_EVENT_CLICKED, NULL);
    if (cancel_btn) lv_obj_add_event_cb(cancel_btn, mqtt_cancel_cb, LV_EVENT_CLICKED, NULL);
}

static void mqtt_bind(void)
{
    if (s_mqtt_bound || !objects.panel_mqtt_settings) return;
    s_mqtt_bound = true;

    lv_obj_t *tas[] = {
        objects.tb_broker_mqtt,
        objects.tb_puerto_mqtt,
        objects.tb_prefijo_mqtt,
        objects.tb_token_mqtt,
    };
    for (size_t i = 0; i < sizeof(tas) / sizeof(tas[0]); i++) {
        if (!tas[i]) continue;
        lv_obj_add_event_cb(tas[i], mqtt_ta_focus_cb, LV_EVENT_FOCUSED, NULL);
        lv_obj_add_event_cb(tas[i], mqtt_ta_focus_cb, LV_EVENT_CLICKED, NULL);
    }

    if (objects.kb_mqtt_settings) {
        lv_obj_add_event_cb(objects.kb_mqtt_settings, mqtt_kb_done_cb, LV_EVENT_READY, NULL);
        lv_obj_add_event_cb(objects.kb_mqtt_settings, mqtt_kb_done_cb, LV_EVENT_CANCEL, NULL);
    }

    mqtt_bind_buttons();

    s_mqtt_theme_night = settings_get_night();
    mqtt_theme(s_mqtt_theme_night);
}

static void mqtt_poll_cb(lv_timer_t *t)
{
    (void)t;
    if (!s_mqtt_bound) {
        mqtt_bind();
        if (!s_mqtt_bound) {
            return;
        }
    }

    bool night = settings_get_night();
    if (night != s_mqtt_theme_night) {
        s_mqtt_theme_night = night;
        mqtt_theme(night);
    }

    bool visible = !lv_obj_has_flag(objects.panel_mqtt_settings, LV_OBJ_FLAG_HIDDEN);
    if (visible && !s_mqtt_visible_prev) {
        mqtt_populate();
        mqtt_theme(night);
    }
    s_mqtt_visible_prev = visible;
}

esp_err_t settings_ui_start(void)
{
    if (!objects.settings) return ESP_ERR_INVALID_STATE;

    settings_store_init();
    i18n_init();

    lv_obj_t *cards[] = { objects.card_14, objects.card_17, objects.card_18 };
    lv_event_cb_t cbs[] = { lang_card_cb, interval_card_cb, info_card_cb };
    for (size_t i = 0; i < 3; i++) {
        if (!cards[i]) continue;
        lv_obj_add_flag(cards[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(cards[i], cbs[i], LV_EVENT_CLICKED, NULL);
    }

    lv_obj_t *night_sw = find_switch(objects.card_16);
    if (night_sw) {
        if (settings_get_night()) lv_obj_add_state(night_sw, LV_STATE_CHECKED);
        lv_obj_add_event_cb(night_sw, night_switch_cb, LV_EVENT_VALUE_CHANGED, NULL);
    }

    settings_ui_apply_translations();
    i18n_apply_all();
    settings_ui_apply_translations();
    theme_apply(settings_get_night());
    mqtt_bind();
    lv_timer_create(mqtt_poll_cb, 400, NULL);
    return ESP_OK;
}
