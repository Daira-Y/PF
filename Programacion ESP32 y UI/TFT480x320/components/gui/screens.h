#ifndef EEZ_LVGL_UI_SCREENS_H
#define EEZ_LVGL_UI_SCREENS_H

#include <lvgl/lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

// Screens

enum ScreensEnum {
    _SCREEN_ID_FIRST = 1,
    SCREEN_ID_MAIN = 1,
    SCREEN_ID_CALIBRATION = 2,
    SCREEN_ID_DETAILS_PARAMETERS = 3,
    SCREEN_ID_DIAGNOSTIC = 4,
    SCREEN_ID_HISTORY = 5,
    SCREEN_ID_LIMITES_ALARMAS = 6,
    SCREEN_ID_SETTINGS = 7,
    SCREEN_ID_WI_FI_CONFIG = 8,
    SCREEN_ID_LIMITES_ALARMAS2 = 9,
    _SCREEN_ID_LAST = 9
};

typedef struct _objects_t {
    lv_obj_t *main;
    lv_obj_t *calibration;
    lv_obj_t *details_parameters;
    lv_obj_t *diagnostic;
    lv_obj_t *history;
    lv_obj_t *limites_alarmas;
    lv_obj_t *settings;
    lv_obj_t *wi_fi_config;
    lv_obj_t *limites_alarmas2;
    lv_obj_t *nav_bar;
    lv_obj_t *navbar_title;
    lv_obj_t *navbar_state_text;
    lv_obj_t *navbar_time;
    lv_obj_t *led_state_navbar;
    lv_obj_t *navbar_state_text_1;
    lv_obj_t *navbar_menu_icon;
    lv_obj_t *card;
    lv_obj_t *card_parameter_15;
    lv_obj_t *card_parameter;
    lv_obj_t *card_medition;
    lv_obj_t *card_unit;
    lv_obj_t *card_state_parameter;
    lv_obj_t *card_state_text;
    lv_obj_t *card_1;
    lv_obj_t *card_parameter_13;
    lv_obj_t *card_parameter_1;
    lv_obj_t *card_medition_1;
    lv_obj_t *card_unit_1;
    lv_obj_t *card_state_parameter_1;
    lv_obj_t *card_state_text_1;
    lv_obj_t *card_2;
    lv_obj_t *card_parameter_14;
    lv_obj_t *card_parameter_2;
    lv_obj_t *card_medition_2;
    lv_obj_t *card_unit_2;
    lv_obj_t *card_state_parameter_2;
    lv_obj_t *card_state_text_2;
    lv_obj_t *card_3;
    lv_obj_t *obj0;
    lv_obj_t *card_parameter_3;
    lv_obj_t *card_medition_3;
    lv_obj_t *card_state_parameter_3;
    lv_obj_t *card_state_text_3;
    lv_obj_t *card_4;
    lv_obj_t *card_parameter_16;
    lv_obj_t *card_parameter_4;
    lv_obj_t *card_medition_4;
    lv_obj_t *card_unit_4;
    lv_obj_t *card_state_parameter_4;
    lv_obj_t *card_state_text_4;
    lv_obj_t *card_5;
    lv_obj_t *card_parameter_17;
    lv_obj_t *card_parameter_5;
    lv_obj_t *card_medition_5;
    lv_obj_t *card_unit_5;
    lv_obj_t *card_state_parameter_5;
    lv_obj_t *card_state_text_5;
    lv_obj_t *card_sensors;
    lv_obj_t *text_sensor_cs;
    lv_obj_t *text_sensor_cs1;
    lv_obj_t *text_sensor_cs_wifi;
    lv_obj_t *text_sensor_cs_alarms;
    lv_obj_t *text_sensor_cs_wifi1;
    lv_obj_t *footer;
    lv_obj_t *btn_home_main;
    lv_obj_t *btn_home_main_text;
    lv_obj_t *btn_calibration_main;
    lv_obj_t *btn_calibration_main_text;
    lv_obj_t *btn_wifi_main;
    lv_obj_t *btn_wifi_main_text;
    lv_obj_t *dpdwn_main;
    lv_obj_t *nav_bar_1;
    lv_obj_t *navbar_title_1;
    lv_obj_t *navbar_state_text_2;
    lv_obj_t *navbar_time_1;
    lv_obj_t *led_state_navbar1;
    lv_obj_t *navbar_state_text_3;
    lv_obj_t *navbar_menu_icon_1;
    lv_obj_t *sensor_selection;
    lv_obj_t *sensor_selection_title;
    lv_obj_t *sensor1;
    lv_obj_t *lbl_sensor1;
    lv_obj_t *sensor2;
    lv_obj_t *lbl_sensor2;
    lv_obj_t *sensor3;
    lv_obj_t *lbl_sensor3;
    lv_obj_t *sensor4;
    lv_obj_t *lbl_sensor4;
    lv_obj_t *sensor5;
    lv_obj_t *lbl_sensor5;
    lv_obj_t *sensor_calibration;
    lv_obj_t *lbl_title_intr_calib;
    lv_obj_t *top_calibration;
    lv_obj_t *lbl_title_calibt;
    lv_obj_t *lbl_lastcalibration;
    lv_obj_t *lbl_state_calibration;
    lv_obj_t *led_state_calibration;
    lv_obj_t *cont_instr_calib;
    lv_obj_t *lbl_text_instruction;
    lv_obj_t *btn_calibration_next;
    lv_obj_t *ln_btn_calibration_next;
    lv_obj_t *lbl_btn_calibration_next;
    lv_obj_t *nav_bar_3;
    lv_obj_t *navbar_title_3;
    lv_obj_t *navbar_state_text_6;
    lv_obj_t *navbar_time_3;
    lv_obj_t *led_state_navbar2;
    lv_obj_t *navbar_state_text_7;
    lv_obj_t *navbar_menu_icon_2;
    lv_obj_t *selection_sensor;
    lv_obj_t *lbl_details_parameterstitle;
    lv_obj_t *dropdown_details_parameters;
    lv_obj_t *lbl_details_parameters_actu;
    lv_obj_t *card_6;
    lv_obj_t *card_parameter_6;
    lv_obj_t *card_medition_6;
    lv_obj_t *card_unit_3;
    lv_obj_t *card_state_parameter_6;
    lv_obj_t *card_state_text_6;
    lv_obj_t *card_7;
    lv_obj_t *card_parameter_7;
    lv_obj_t *card_medition_7;
    lv_obj_t *card_unit_6;
    lv_obj_t *tendencia_chart;
    lv_obj_t *chart;
    lv_obj_t *chart_title;
    lv_obj_t *info_chart;
    lv_obj_t *info_chart_1;
    lv_obj_t *info_chart_2;
    lv_obj_t *nav_bar_6;
    lv_obj_t *navbar_title_6;
    lv_obj_t *navbar_time_6;
    lv_obj_t *led_state_navbar3;
    lv_obj_t *navbar_state_text_11;
    lv_obj_t *navbar_menu_icon_3;
    lv_obj_t *card_8;
    lv_obj_t *led_statediagnostic;
    lv_obj_t *card_parameter_8;
    lv_obj_t *card_medition_8;
    lv_obj_t *card_unit_7;
    lv_obj_t *card_9;
    lv_obj_t *card_parameter_9;
    lv_obj_t *card_medition_14;
    lv_obj_t *card_unit_8;
    lv_obj_t *card_10;
    lv_obj_t *card_parameter_10;
    lv_obj_t *card_medition_13;
    lv_obj_t *card_unit_9;
    lv_obj_t *card_11;
    lv_obj_t *card_parameter_11;
    lv_obj_t *card_medition_15;
    lv_obj_t *card_unit_10;
    lv_obj_t *card_12;
    lv_obj_t *card_parameter_12;
    lv_obj_t *card_medition_12;
    lv_obj_t *card_unit_11;
    lv_obj_t *card_medition_16;
    lv_obj_t *nav_bar_5;
    lv_obj_t *navbar_title_5;
    lv_obj_t *navbar_time_5;
    lv_obj_t *led_state_navbar4;
    lv_obj_t *navbar_state_text_10;
    lv_obj_t *navbar_menu_icon_4;
    lv_obj_t *btn_medition_history;
    lv_obj_t *btn_events_history;
    lv_obj_t *btn_alarms_history;
    lv_obj_t *selection_sensor_1;
    lv_obj_t *lbl_filter_history;
    lv_obj_t *dpdwn_filter_history1;
    lv_obj_t *lbl_filter_history1;
    lv_obj_t *dpdwn_filter_history;
    lv_obj_t *tabview_history;
    lv_obj_t *btn_history;
    lv_obj_t *nav_bar_4;
    lv_obj_t *navbar_title_4;
    lv_obj_t *navbar_time_4;
    lv_obj_t *led_state_navbar5;
    lv_obj_t *navbar_state_text_9;
    lv_obj_t *navbar_menu_icon_5;
    lv_obj_t *sensor_selection_1;
    lv_obj_t *sensor_selection_title_1;
    lv_obj_t *sensor1_1;
    lv_obj_t *lbl_sensor1_1;
    lv_obj_t *sensor2_1;
    lv_obj_t *lbl_sensor2_1;
    lv_obj_t *sensor3_1;
    lv_obj_t *lbl_sensor3_1;
    lv_obj_t *sensor4_1;
    lv_obj_t *lbl_sensor4_1;
    lv_obj_t *sensor5_1;
    lv_obj_t *lbl_sensor5_1;
    lv_obj_t *sensor6_1;
    lv_obj_t *lbl_sensor6_1;
    lv_obj_t *sensor_calibration_1;
    lv_obj_t *lbl_title_limits_alarms;
    lv_obj_t *list_alarms_limits;
    lv_obj_t *btn_limitsalarms1;
    lv_obj_t *btn_limitsalarms2;
    lv_obj_t *nav_bar_7;
    lv_obj_t *navbar_title_7;
    lv_obj_t *navbar_time_7;
    lv_obj_t *led_state_navbar6;
    lv_obj_t *navbar_state_text_12;
    lv_obj_t *navbar_menu_icon_6;
    lv_obj_t *card_13;
    lv_obj_t *card_medition_9;
    lv_obj_t *card_unit_12;
    lv_obj_t *card_14;
    lv_obj_t *card_medition_10;
    lv_obj_t *card_unit_13;
    lv_obj_t *card_16;
    lv_obj_t *card_medition_17;
    lv_obj_t *card_unit_15;
    lv_obj_t *sw_mode_settings;
    lv_obj_t *card_17;
    lv_obj_t *card_medition_18;
    lv_obj_t *card_unit_16;
    lv_obj_t *card_19;
    lv_obj_t *card_medition_19;
    lv_obj_t *card_unit_17;
    lv_obj_t *card_18;
    lv_obj_t *card_medition_20;
    lv_obj_t *card_unit_18;
    lv_obj_t *panel_mqtt_settings;
    lv_obj_t *lbl_modal_title_mqtt;
    lv_obj_t *lbl_active_mqtt;
    lv_obj_t *tb_broker_mqtt;
    lv_obj_t *dpdwn_intervalo_mqtt;
    lv_obj_t *tb_puerto_mqtt;
    lv_obj_t *tb_prefijo_mqtt;
    lv_obj_t *tb_token_mqtt;
    lv_obj_t *lbl_prefijo_mqtt;
    lv_obj_t *lbl_puerto_mqtt;
    lv_obj_t *lbl_token_mqtt;
    lv_obj_t *sw_active_mqtt;
    lv_obj_t *lbl_intervalo_mqtt;
    lv_obj_t *lbl_broker_mqtt;
    lv_obj_t *kb_mqtt_settings;
    lv_obj_t *obj1;
    lv_obj_t *obj2;
    lv_obj_t *nav_bar_2;
    lv_obj_t *navbar_title_2;
    lv_obj_t *navbar_state_text_4;
    lv_obj_t *navbar_time_2;
    lv_obj_t *led_state_navbar7;
    lv_obj_t *navbar_state_text_5;
    lv_obj_t *navbar_menu_icon_7;
    lv_obj_t *wifi_list;
    lv_obj_t *wi_fi_details;
    lv_obj_t *wifi_details_title;
    lv_obj_t *wifi_details_segu;
    lv_obj_t *wifi_details_segu_answer;
    lv_obj_t *wifi_details_title_pass;
    lv_obj_t *input_wifi_details_pass;
    lv_obj_t *btn_wifi_details;
    lv_obj_t *btn_wifi_details_text;
    lv_obj_t *wi_fi_details_1;
    lv_obj_t *state_wifi_title;
    lv_obj_t *conecction_state_wifi;
    lv_obj_t *state_wifi_ip;
    lv_obj_t *ip_direction_wifi;
    lv_obj_t *wi_fi_details_2;
    lv_obj_t *state_transmision_wifi;
    lv_obj_t *send_dates_state;
    lv_obj_t *lbl_last_transmi;
    lv_obj_t *lastdate_sendinfo_wifi;
    lv_obj_t *wiifi_selection_title;
    lv_obj_t *wifi_keyboard;
    lv_obj_t *nav_bar_8;
    lv_obj_t *navbar_title_8;
    lv_obj_t *navbar_time_8;
    lv_obj_t *led_state_navbar8;
    lv_obj_t *navbar_state_text_13;
    lv_obj_t *navbar_menu_icon_8;
    lv_obj_t *lblsupervision_limits_alarms;
    lv_obj_t *sw_active_limits_alarms;
    lv_obj_t *lbl_inferior_limits_alarms;
    lv_obj_t *txtarea_limits_alarms1;
    lv_obj_t *lbl_units_limits_alarms;
    lv_obj_t *lbl_superior_limits_alarms;
    lv_obj_t *txtarea_limits_alarms2;
    lv_obj_t *lbl_units_limits_alarms1;
    lv_obj_t *lbl_conditions_limits_alarms;
    lv_obj_t *dpdwn_limits_alarms;
    lv_obj_t *lbl_name_limits_alarms;
    lv_obj_t *txtarea_limits_alarms;
    lv_obj_t *lbl_severidad_limits_alarms;
    lv_obj_t *dpdwn_limits_alarms1;
    lv_obj_t *btn_cancel_limits_alarms;
    lv_obj_t *lbl_cancel_limits_alarms;
    lv_obj_t *btn_save_limits_alarms;
    lv_obj_t *lbl_save_limits_alarms;
    lv_obj_t *kb_limitsalarms;
} objects_t;

extern objects_t objects;

void create_screen_main();
void tick_screen_main();

void create_screen_calibration();
void tick_screen_calibration();

void create_screen_details_parameters();
void tick_screen_details_parameters();

void create_screen_diagnostic();
void tick_screen_diagnostic();

void create_screen_history();
void tick_screen_history();

void create_screen_limites_alarmas();
void tick_screen_limites_alarmas();

void create_screen_settings();
void tick_screen_settings();

void create_screen_wi_fi_config();
void tick_screen_wi_fi_config();

void create_screen_limites_alarmas2();
void tick_screen_limites_alarmas2();

void tick_screen_by_id(enum ScreensEnum screenId);
void tick_screen(int screen_index);

void create_screens();

#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_SCREENS_H*/