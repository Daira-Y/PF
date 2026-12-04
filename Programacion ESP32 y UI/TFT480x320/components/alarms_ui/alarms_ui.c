#include "alarms_ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "alarms.h"
#include "alarm_engine.h"
#include "i18n.h"
#include "lvgl.h"
#include "screens.h"

static uint8_t s_selected_sensor;
static size_t s_edit_index;
static bool s_edit_valid;

static lv_obj_t *s_name;
static lv_obj_t *s_cond_dd;
static lv_obj_t *s_sev_dd;
static lv_obj_t *s_low;
static lv_obj_t *s_high;
static lv_obj_t *s_enabled;
static lv_timer_t *s_refresh_timer;

static const char *cond_text(uint8_t cond)
{
    switch (cond) {
    case ALARM_COND_ABOVE: return i18n("alarm.cond.above");
    case ALARM_COND_BELOW: return i18n("alarm.cond.below");
    case ALARM_COND_RAPID_CHANGE: return i18n("alarm.cond.rate");
    default: return i18n("alarm.cond.out");
    }
}

static void set_sensor_style(lv_obj_t *btn, bool selected)
{
    lv_obj_set_style_bg_color(btn, selected ? lv_color_hex(0x2196f3) : lv_color_hex(0xffffff),
                              LV_PART_MAIN | LV_STATE_DEFAULT);
}

static void rebuild_list(void);
static void open_editor(size_t index, bool is_new);

/* -------- Pantalla 1 -------- */
static void select_sensor_cb(lv_event_t *e)
{
    lv_obj_t *target = lv_event_get_target(e);
    uint8_t sensor = (uint8_t)(uintptr_t)lv_obj_get_user_data(target);
    s_selected_sensor = sensor;

    lv_obj_t *buttons[] = { objects.sensor1_1, objects.sensor2_1, objects.sensor3_1,
                            objects.sensor4_1, objects.sensor5_1, objects.sensor6_1 };
    for (uint8_t i = 0; i < ALARM_SENSOR_COUNT; i++)
        if (buttons[i]) set_sensor_style(buttons[i], i == s_selected_sensor);
    rebuild_list();
}

static void edit_item_cb(lv_event_t *e)
{
    size_t idx = (size_t)(uintptr_t)lv_event_get_user_data(e);
    s_edit_index = idx;
    s_edit_valid = true;
    open_editor(idx, false);
}

static void delete_item_cb(lv_event_t *e)
{
    size_t idx = (size_t)(uintptr_t)lv_event_get_user_data(e);
    alarm_store_remove(idx);
    rebuild_list();
}

static void toggle_item_cb(lv_event_t *e)
{
    size_t idx = (size_t)(uintptr_t)lv_event_get_user_data(e);
    const alarm_rule_t *rr = alarm_store_get(idx);
    if (rr) { alarm_store_set_enabled(idx, !rr->enabled); rebuild_list(); }
}

static void add_cb(lv_event_t *e)
{
    (void)e;
    s_edit_valid = false;
    open_editor(0, true);
}

static void reset_cb(lv_event_t *e)
{
    (void)e;
    alarm_store_reset_sensor_defaults(s_selected_sensor);
    rebuild_list();
}

/* -------- Pantalla 2 -------- */
static void back_cb(lv_event_t *e)
{
    (void)e;
    lv_scr_load(objects.limites_alarmas);
    rebuild_list();
}

static void cancel_editor_cb(lv_event_t *e)
{
    back_cb(e);
}

static bool parse_float(lv_obj_t *obj, float *out)
{
    if (!obj || !out) return false;
    const char *txt = lv_textarea_get_text(obj);
    if (!txt || !txt[0]) return false;
    char *end = NULL;
    float v = strtof(txt, &end);
    if (end == txt) return false;
    *out = v;
    return true;
}

static void save_editor_cb(lv_event_t *e)
{
    (void)e;
    const alarm_sensor_info_t *info = alarm_sensor_info(s_selected_sensor);
    if (!info) return;

    float low = 0.0f, high = 0.0f;
    parse_float(s_low, &low);
    parse_float(s_high, &high);
    if (low >= high) return;

    alarm_rule_t r;
    memset(&r, 0, sizeof(r));
    r.sensor = s_selected_sensor;
    r.condition = s_cond_dd ? (uint8_t)lv_dropdown_get_selected(s_cond_dd) : 0;
    r.severity = s_sev_dd ? (uint8_t)lv_dropdown_get_selected(s_sev_dd) : 0;
    r.enabled = s_enabled ? lv_obj_has_state(s_enabled, LV_STATE_CHECKED) : true;
    r.low = low;
    r.high = high;

    const char *name = s_name ? lv_textarea_get_text(s_name) : "";
    snprintf(r.name, sizeof(r.name), "%s", (name && name[0]) ? name : info->label);

    if (s_edit_valid) alarm_store_update(s_edit_index, &r);
    else alarm_store_add(&r, NULL);

    lv_scr_load(objects.limites_alarmas);
    rebuild_list();
}

static void set_button_label(lv_obj_t *btn, const char *text)
{
    if (!btn || !text) return;
    lv_obj_t *lab = lv_obj_get_child(btn, 0);
    if (lab && lv_obj_check_type(lab, &lv_label_class)) lv_label_set_text(lab, text);
}

/* ---------- lista ---------- */
static lv_obj_t *make_row_btn(lv_obj_t *parent, const char *text, int w, int h, lv_event_cb_t cb, void *user)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, w, h);
    lv_obj_set_style_pad_all(btn, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(btn, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_center(label);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, user);
    return btn;
}

static void rebuild_list(void)
{
    if (!objects.list_alarms_limits) return;
    lv_obj_t *list = objects.list_alarms_limits;
    lv_obj_clean(list);

    /* lista vertical; las filas no se salen horizontalmente */
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(list, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(list, 6, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_scroll_dir(list, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_AUTO);

    size_t shown = 0;
    for (size_t i = 0; i < alarm_store_count(); i++) {
        const alarm_rule_t *r = alarm_store_get(i);
        if (!r || r->sensor != s_selected_sensor) continue;
        shown++;

        const alarm_sensor_info_t *info = alarm_sensor_info(r->sensor);
        char range[64];
        snprintf(range, sizeof(range), "%s %.*f - %.*f %s", cond_text(r->condition),
                 info ? info->decimals : 1, r->low, info ? info->decimals : 1, r->high, info ? info->unit : "");

        /* fila apilada: nombre/estado arriba, condicion+rango en medio, botones abajo */
        lv_obj_t *row = lv_obj_create(list);
        lv_obj_set_width(row, LV_PCT(100));
        lv_obj_set_height(row, LV_SIZE_CONTENT);
        lv_obj_set_style_min_height(row, 88, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_pad_all(row, 8, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_pad_row(row, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_radius(row, 6, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_border_width(row, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_flex_flow(row, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(row, edit_item_cb, LV_EVENT_CLICKED, (void *)(uintptr_t)i);

        /* cabecera */
        lv_obj_t *header = lv_obj_create(row);
        lv_obj_set_width(header, LV_PCT(100));
        lv_obj_set_height(header, LV_SIZE_CONTENT);
        lv_obj_set_style_pad_all(header, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_opa(header, LV_OPA_TRANSP, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_border_width(header, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_flex_flow(header, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(header, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_clear_flag(header, LV_OBJ_FLAG_CLICKABLE);

        lv_obj_t *name = lv_label_create(header);
        lv_label_set_text(name, r->name);
        lv_obj_set_style_text_font(name, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_label_set_long_mode(name, LV_LABEL_LONG_DOT);
        lv_obj_set_flex_grow(name, 1);
        lv_obj_set_width(name, 1);

        lv_obj_t *state = lv_label_create(header);
        if (r->enabled) {
            lv_label_set_text(state, alarm_state_name(alarm_engine_state_for(r->id)));
        } else {
            lv_label_set_text(state, "OFF");
        }
        lv_obj_set_style_text_font(state, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);

        /* condicion + rango */
        lv_obj_t *detail = lv_label_create(row);
        lv_label_set_text(detail, range);
        lv_obj_set_width(detail, LV_PCT(100));
        lv_obj_set_style_text_font(detail, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_label_set_long_mode(detail, LV_LABEL_LONG_WRAP);
        lv_obj_clear_flag(detail, LV_OBJ_FLAG_CLICKABLE);

        /* acciones abajo, alineadas a la derecha */
        lv_obj_t *actions = lv_obj_create(row);
        lv_obj_set_width(actions, LV_PCT(100));
        lv_obj_set_height(actions, LV_SIZE_CONTENT);
        lv_obj_set_style_pad_all(actions, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_pad_column(actions, 6, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_opa(actions, LV_OPA_TRANSP, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_border_width(actions, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_flex_flow(actions, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(actions, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_clear_flag(actions, LV_OBJ_FLAG_CLICKABLE);

        make_row_btn(actions, r->enabled ? "ON" : "OFF", 72, 28, toggle_item_cb, (void *)(uintptr_t)i);
        make_row_btn(actions, i18n("alarm.delete"), 78, 28, delete_item_cb, (void *)(uintptr_t)i);
    }

    if (shown == 0) {
        lv_obj_t *empty = lv_label_create(list);
        lv_obj_set_width(empty, LV_PCT(100));
        lv_obj_set_style_pad_all(empty, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_label_set_long_mode(empty, LV_LABEL_LONG_WRAP);
        lv_obj_set_style_text_align(empty, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_label_set_text(empty, "Agregue los limites o las alarmas");
    }
}

/* ---------- abrir LimitesAlarmas2 ---------- */
static void open_editor(size_t index, bool is_new)
{
    s_edit_index = index;
    s_edit_valid = !is_new;

    alarm_rule_t r;
    memset(&r, 0, sizeof(r));
    r.sensor = s_selected_sensor;
    r.condition = ALARM_COND_OUT_OF_RANGE;
    r.severity = ALARM_SEV_WARN;
    r.enabled = true;

    const alarm_sensor_info_t *info = alarm_sensor_info(s_selected_sensor);
    if (info) { r.low = info->default_low; r.high = info->default_high; snprintf(r.name, sizeof(r.name), "%s", info->label); }
    if (!is_new) { const alarm_rule_t *existing = alarm_store_get(index); if (existing) r = *existing; }

    lv_obj_t *screen = objects.limites_alarmas2;
    if (!screen) return;

    /* nombres EEZ actuales */
    s_name = objects.txtarea_limits_alarms;
    s_low = objects.txtarea_limits_alarms1;
    s_high = objects.txtarea_limits_alarms2;
    s_enabled = objects.sw_active_limits_alarms;
    s_cond_dd = objects.dpdwn_limits_alarms;
    s_sev_dd = objects.dpdwn_limits_alarms1;

    if (objects.lblsupervision_limits_alarms) lv_label_set_text(objects.lblsupervision_limits_alarms, i18n("alarm.enabled"));
    if (objects.lbl_inferior_limits_alarms) lv_label_set_text(objects.lbl_inferior_limits_alarms, i18n("alarm.lower"));
    if (objects.lbl_superior_limits_alarms) lv_label_set_text(objects.lbl_superior_limits_alarms, i18n("alarm.upper"));
    if (objects.lbl_conditions_limits_alarms) lv_label_set_text(objects.lbl_conditions_limits_alarms, i18n("alarm.condition"));
    if (objects.lbl_name_limits_alarms) lv_label_set_text(objects.lbl_name_limits_alarms, i18n("alarm.name"));
    if (objects.lbl_severidad_limits_alarms) lv_label_set_text(objects.lbl_severidad_limits_alarms, i18n("alarm.severity"));

    if (s_name) { lv_textarea_set_max_length(s_name, ALARM_NAME_MAX - 1); lv_textarea_set_text(s_name, r.name); }
    if (s_enabled) { if (r.enabled) lv_obj_add_state(s_enabled, LV_STATE_CHECKED); else lv_obj_clear_state(s_enabled, LV_STATE_CHECKED); }

    char num[24];
    if (s_low) { snprintf(num, sizeof(num), "%.2f", r.low); lv_textarea_set_text(s_low, num); }
    if (s_high) { snprintf(num, sizeof(num), "%.2f", r.high); lv_textarea_set_text(s_high, num); }

    if (s_cond_dd) {
        char cond_opts[128];
        snprintf(cond_opts, sizeof(cond_opts), "%s\n%s\n%s\n%s",
                 i18n("alarm.cond.out"), i18n("alarm.cond.above"), i18n("alarm.cond.below"), i18n("alarm.cond.rate"));
        lv_dropdown_set_options(s_cond_dd, cond_opts);
        lv_dropdown_set_selected(s_cond_dd, r.condition);
    }
    if (s_sev_dd) {
        char sev_opts[64];
        snprintf(sev_opts, sizeof(sev_opts), "%s\n%s", i18n("alarm.sev.warn"), i18n("alarm.sev.crit"));
        lv_dropdown_set_options(s_sev_dd, sev_opts);
        lv_dropdown_set_selected(s_sev_dd, r.severity);
    }

    if (info) {
        if (objects.lbl_units_limits_alarms) lv_label_set_text(objects.lbl_units_limits_alarms, info->unit);
        if (objects.lbl_units_limits_alarms1) lv_label_set_text(objects.lbl_units_limits_alarms1, info->unit);
    }

    /* navbar LimitesAlarmas2: volver atras */
    if (objects.navbar_menu_icon_8) {
        lv_obj_t *icon = objects.navbar_menu_icon_8;
        lv_label_set_text(icon, LV_SYMBOL_LEFT);
        lv_obj_set_style_text_color(icon, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_add_flag(icon, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(icon, back_cb, LV_EVENT_CLICKED, NULL);
    }

    /* botones */
    if (objects.btn_cancel_limits_alarms) {
        set_button_label(objects.btn_cancel_limits_alarms, i18n("alarm.cancel"));
        lv_obj_add_event_cb(objects.btn_cancel_limits_alarms, cancel_editor_cb, LV_EVENT_CLICKED, NULL);
    }
    if (objects.btn_save_limits_alarms) {
        set_button_label(objects.btn_save_limits_alarms, i18n("alarm.save"));
        lv_obj_add_event_cb(objects.btn_save_limits_alarms, save_editor_cb, LV_EVENT_CLICKED, NULL);
    }

    lv_scr_load(screen);
}

void alarms_ui_refresh(void) { rebuild_list(); }

static void refresh_timer_cb(lv_timer_t *timer)
{
    (void)timer;
    if (alarm_engine_ui_dirty_take()) {
        rebuild_list();
    }
}

esp_err_t alarms_ui_start(void)
{
    if (!objects.limites_alarmas || !objects.sensor_selection_1 || !objects.limites_alarmas2) return ESP_ERR_INVALID_STATE;

    alarm_store_init();
    s_selected_sensor = 0;

    /* pagina 1 */
    if (objects.lbl_title_limits_alarms) lv_label_set_text(objects.lbl_title_limits_alarms, i18n("alarm.list"));

    /* btn_limitsalarms1 = Nuevo, btn_limitsalarms2 = Restablecer */
    if (objects.btn_limitsalarms1) {
        set_button_label(objects.btn_limitsalarms1, i18n("alarm.new"));
        lv_obj_add_event_cb(objects.btn_limitsalarms1, add_cb, LV_EVENT_CLICKED, NULL);
    }
    if (objects.btn_limitsalarms2) {
        set_button_label(objects.btn_limitsalarms2, i18n("alarm.reset"));
        lv_obj_add_event_cb(objects.btn_limitsalarms2, reset_cb, LV_EVENT_CLICKED, NULL);
    }

    lv_obj_t *buttons[] = { objects.sensor1_1, objects.sensor2_1, objects.sensor3_1,
                            objects.sensor4_1, objects.sensor5_1, objects.sensor6_1 };
    for (uint8_t i = 0; i < ALARM_SENSOR_COUNT; i++) {
        if (!buttons[i]) continue;
        lv_obj_set_user_data(buttons[i], (void *)(uintptr_t)i);
        lv_obj_add_event_cb(buttons[i], select_sensor_cb, LV_EVENT_CLICKED, NULL);
        set_sensor_style(buttons[i], i == s_selected_sensor);
    }

    rebuild_list();

    if (!s_refresh_timer) {
        s_refresh_timer = lv_timer_create(refresh_timer_cb, 1000, NULL);
    }
    return ESP_OK;
}
