#include <string.h>

#include "screens.h"
#include "images.h"
#include "fonts.h"
#include "actions.h"
#include "vars.h"
#include "styles.h"
#include "ui.h"

#include <string.h>

objects_t objects;

static const char *screen_names[] = { "Main", "Calibration", "Details_Parameters", "Diagnostic", "History", "LimitesAlarmas", "Settings", "WiFiConfig", "LimitesAlarmas2" };
static const char *object_names[] = { "main", "calibration", "details_parameters", "diagnostic", "history", "limites_alarmas", "settings", "wi_fi_config", "limites_alarmas2", "nav_bar", "navbar_title", "navbar_state_text", "navbar_time", "led_state_navbar", "navbar_state_text_1", "navbar_menu_icon", "card", "card_parameter_15", "card_parameter", "card_medition", "card_unit", "card_state_parameter", "card_state_text", "card_1", "card_parameter_13", "card_parameter_1", "card_medition_1", "card_unit_1", "card_state_parameter_1", "card_state_text_1", "card_2", "card_parameter_14", "card_parameter_2", "card_medition_2", "card_unit_2", "card_state_parameter_2", "card_state_text_2", "card_3", "obj0", "card_parameter_3", "card_medition_3", "card_state_parameter_3", "card_state_text_3", "card_4", "card_parameter_16", "card_parameter_4", "card_medition_4", "card_unit_4", "card_state_parameter_4", "card_state_text_4", "card_5", "card_parameter_17", "card_parameter_5", "card_medition_5", "card_unit_5", "card_state_parameter_5", "card_state_text_5", "card_sensors", "text_sensor_cs", "text_sensor_cs1", "text_sensor_cs_wifi", "text_sensor_cs_alarms", "text_sensor_cs_wifi1", "footer", "btn_home_main", "btn_home_main_text", "btn_calibration_main", "btn_calibration_main_text", "btn_wifi_main", "btn_wifi_main_text", "dpdwn_main", "nav_bar_1", "navbar_title_1", "navbar_state_text_2", "navbar_time_1", "led_state_navbar1", "navbar_state_text_3", "navbar_menu_icon_1", "sensor_selection", "sensor_selection_title", "sensor1", "lbl_sensor1", "sensor2", "lbl_sensor2", "sensor3", "lbl_sensor3", "sensor4", "lbl_sensor4", "sensor5", "lbl_sensor5", "sensor_calibration", "lbl_title_intr_calib", "top_calibration", "lbl_title_calibt", "lbl_lastcalibration", "lbl_state_calibration", "led_state_calibration", "cont_instr_calib", "lbl_text_instruction", "btn_calibration_next", "ln_btn_calibration_next", "lbl_btn_calibration_next", "nav_bar_3", "navbar_title_3", "navbar_state_text_6", "navbar_time_3", "led_state_navbar2", "navbar_state_text_7", "navbar_menu_icon_2", "selection_sensor", "lbl_details_parameterstitle", "dropdown_details_parameters", "lbl_details_parameters_actu", "card_6", "card_parameter_6", "card_medition_6", "card_unit_3", "card_state_parameter_6", "card_state_text_6", "card_7", "card_parameter_7", "card_medition_7", "card_unit_6", "tendencia_chart", "chart", "chart_title", "info_chart", "info_chart_1", "info_chart_2", "nav_bar_6", "navbar_title_6", "navbar_time_6", "led_state_navbar3", "navbar_state_text_11", "navbar_menu_icon_3", "card_8", "led_statediagnostic", "card_parameter_8", "card_medition_8", "card_unit_7", "card_9", "card_parameter_9", "card_medition_14", "card_unit_8", "card_10", "card_parameter_10", "card_medition_13", "card_unit_9", "card_11", "card_parameter_11", "card_medition_15", "card_unit_10", "card_12", "card_parameter_12", "card_medition_12", "card_unit_11", "card_medition_16", "nav_bar_5", "navbar_title_5", "navbar_time_5", "led_state_navbar4", "navbar_state_text_10", "navbar_menu_icon_4", "btn_medition_history", "btn_events_history", "btn_alarms_history", "selection_sensor_1", "lbl_filter_history", "dpdwn_filter_history1", "lbl_filter_history1", "dpdwn_filter_history", "tabview_history", "btn_history", "nav_bar_4", "navbar_title_4", "navbar_time_4", "led_state_navbar5", "navbar_state_text_9", "navbar_menu_icon_5", "sensor_selection_1", "sensor_selection_title_1", "sensor1_1", "lbl_sensor1_1", "sensor2_1", "lbl_sensor2_1", "sensor3_1", "lbl_sensor3_1", "sensor4_1", "lbl_sensor4_1", "sensor5_1", "lbl_sensor5_1", "sensor6_1", "lbl_sensor6_1", "sensor_calibration_1", "lbl_title_limits_alarms", "list_alarms_limits", "btn_limitsalarms1", "btn_limitsalarms2", "nav_bar_7", "navbar_title_7", "navbar_time_7", "led_state_navbar6", "navbar_state_text_12", "navbar_menu_icon_6", "card_13", "card_medition_9", "card_unit_12", "card_14", "card_medition_10", "card_unit_13", "card_16", "card_medition_17", "card_unit_15", "sw_mode_settings", "card_17", "card_medition_18", "card_unit_16", "card_19", "card_medition_19", "card_unit_17", "card_18", "card_medition_20", "card_unit_18", "panel_mqtt_settings", "lbl_modal_title_mqtt", "lbl_active_mqtt", "tb_broker_mqtt", "dpdwn_intervalo_mqtt", "tb_puerto_mqtt", "tb_prefijo_mqtt", "tb_token_mqtt", "lbl_prefijo_mqtt", "lbl_puerto_mqtt", "lbl_token_mqtt", "sw_active_mqtt", "lbl_intervalo_mqtt", "lbl_broker_mqtt", "kb_mqtt_settings", "obj1", "obj2", "nav_bar_2", "navbar_title_2", "navbar_state_text_4", "navbar_time_2", "led_state_navbar7", "navbar_state_text_5", "navbar_menu_icon_7", "wifi_list", "wi_fi_details", "wifi_details_title", "wifi_details_segu", "wifi_details_segu_answer", "wifi_details_title_pass", "input_wifi_details_pass", "btn_wifi_details", "btn_wifi_details_text", "wi_fi_details_1", "state_wifi_title", "conecction_state_wifi", "state_wifi_ip", "ip_direction_wifi", "wi_fi_details_2", "state_transmision_wifi", "send_dates_state", "lbl_last_transmi", "lastdate_sendinfo_wifi", "wiifi_selection_title", "wifi_keyboard", "nav_bar_8", "navbar_title_8", "navbar_time_8", "led_state_navbar8", "navbar_state_text_13", "navbar_menu_icon_8", "lblsupervision_limits_alarms", "sw_active_limits_alarms", "lbl_inferior_limits_alarms", "txtarea_limits_alarms1", "lbl_units_limits_alarms", "lbl_superior_limits_alarms", "txtarea_limits_alarms2", "lbl_units_limits_alarms1", "lbl_conditions_limits_alarms", "dpdwn_limits_alarms", "lbl_name_limits_alarms", "txtarea_limits_alarms", "lbl_severidad_limits_alarms", "dpdwn_limits_alarms1", "btn_cancel_limits_alarms", "lbl_cancel_limits_alarms", "btn_save_limits_alarms", "lbl_save_limits_alarms", "kb_limitsalarms" };

//
// Event handlers
//

lv_obj_t *tick_value_change_obj;

static void event_handler_cb_main_card(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 8, 0, e);
    }
}

static void event_handler_cb_main_card_1(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 15, 0, e);
    }
}

static void event_handler_cb_main_card_2(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 22, 0, e);
    }
}

static void event_handler_cb_main_card_3(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 29, 0, e);
    }
}

static void event_handler_cb_main_card_4(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 35, 0, e);
    }
}

static void event_handler_cb_main_card_5(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 42, 0, e);
    }
}

static void event_handler_cb_main_btn_calibration_main(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 58, 0, e);
    }
}

static void event_handler_cb_main_btn_wifi_main(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 60, 0, e);
    }
}

static void event_handler_cb_main_dpdwn_main(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            int32_t value = lv_dropdown_get_selected(ta);
            assignIntegerProperty(flowState, 62, 3, value, "Failed to assign Selected in Dropdown widget");
        }
    }
    if (event == LV_EVENT_VALUE_CHANGED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 62, 0, e);
    }
}

static void event_handler_cb_calibration_navbar_menu_icon_1(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 7, 0, e);
    }
}

static void event_handler_cb_calibration_sensor1(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 10, 0, e);
    }
}

static void event_handler_cb_calibration_sensor2(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 12, 0, e);
    }
}

static void event_handler_cb_calibration_sensor3(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 14, 0, e);
    }
}

static void event_handler_cb_calibration_sensor4(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 16, 0, e);
    }
}

static void event_handler_cb_calibration_sensor5(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 18, 0, e);
    }
}

static void event_handler_cb_calibration_btn_calibration_next(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 29, 0, e);
    }
}

static void event_handler_cb_details_parameters_navbar_menu_icon_2(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 7, 0, e);
    }
}

static void event_handler_cb_details_parameters_dropdown_details_parameters(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_VALUE_CHANGED) {
        lv_obj_t *ta = lv_event_get_target(e);
        if (tick_value_change_obj != ta) {
            int32_t value = lv_dropdown_get_selected(ta);
            assignIntegerProperty(flowState, 10, 3, value, "Failed to assign Selected in Dropdown widget");
        }
    }
}

static void event_handler_cb_diagnostic_navbar_menu_icon_3(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 6, 0, e);
    }
}

static void event_handler_cb_history_navbar_menu_icon_4(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 6, 0, e);
    }
}

static void event_handler_cb_limites_alarmas_navbar_menu_icon_5(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 6, 0, e);
    }
}

static void event_handler_cb_limites_alarmas_sensor1_1(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 9, 0, e);
    }
}

static void event_handler_cb_limites_alarmas_sensor2_1(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 11, 0, e);
    }
}

static void event_handler_cb_limites_alarmas_sensor3_1(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 13, 0, e);
    }
}

static void event_handler_cb_limites_alarmas_sensor4_1(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 15, 0, e);
    }
}

static void event_handler_cb_limites_alarmas_sensor5_1(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 17, 0, e);
    }
}

static void event_handler_cb_limites_alarmas_sensor6_1(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 19, 0, e);
    }
}

static void event_handler_cb_limites_alarmas_btn_limitsalarms1(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 24, 0, e);
    }
}

static void event_handler_cb_settings_navbar_menu_icon_6(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 6, 0, e);
    }
}

static void event_handler_cb_settings_card_unit_17(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 22, 0, e);
    }
}

static void event_handler_cb_settings_tb_broker_mqtt(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_FOCUSED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 29, 0, e);
    }
}

static void event_handler_cb_settings_tb_puerto_mqtt(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_FOCUSED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 31, 0, e);
    }
}

static void event_handler_cb_settings_tb_prefijo_mqtt(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_FOCUSED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 32, 0, e);
    }
}

static void event_handler_cb_settings_tb_token_mqtt(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_FOCUSED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 33, 0, e);
    }
}

static void event_handler_cb_settings_kb_mqtt_settings(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_READY) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 40, 0, e);
    }
}

static void event_handler_cb_settings_obj1(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 41, 0, e);
    }
}

static void event_handler_cb_settings_obj2(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 43, 0, e);
    }
}

static void event_handler_cb_wi_fi_config_navbar_menu_icon_7(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 7, 0, e);
    }
}

static void event_handler_cb_wi_fi_config_input_wifi_details_pass(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_FOCUSED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 14, 0, e);
    }
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 14, 1, e);
    }
}

static void event_handler_cb_wi_fi_config_wifi_keyboard(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_READY) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 28, 0, e);
    }
}

static void event_handler_cb_limites_alarmas2_limites_alarmas2(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 1, 0, e);
    }
}

static void event_handler_cb_limites_alarmas2_navbar_menu_icon_8(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 6, 0, e);
    }
}

static void event_handler_cb_limites_alarmas2_txtarea_limits_alarms1(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_FOCUSED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 10, 0, e);
    }
}

static void event_handler_cb_limites_alarmas2_txtarea_limits_alarms2(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_FOCUSED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 13, 0, e);
    }
}

static void event_handler_cb_limites_alarmas2_txtarea_limits_alarms(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_FOCUSED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 18, 0, e);
    }
}

static void event_handler_cb_limites_alarmas2_kb_limitsalarms(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_READY) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 25, 0, e);
    }
}

//
// Screens
//

void create_screen_main() {
    void *flowState = getFlowState(0, 0);
    (void)flowState;
    lv_obj_t *obj = lv_obj_create(0);
    objects.main = obj;
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_size(obj, 480, 320);
    lv_obj_set_style_bg_color(obj, lv_color_hex(0xfbfcff), LV_PART_MAIN | LV_STATE_DEFAULT);
    {
        lv_obj_t *parent_obj = obj;
        {
            // NavBar
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.nav_bar = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, LV_PCT(100), LV_PCT(10));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // NavbarTitle
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_title = obj;
                    lv_obj_set_pos(obj, 60, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Analizador de Agua Farmaceutica");
                }
                {
                    // NavbarStateText
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_state_text = obj;
                    lv_obj_set_pos(obj, 400, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "OK");
                }
                {
                    // NavbarTime
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_time = obj;
                    lv_obj_set_pos(obj, 435, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "10:50");
                }
                {
                    // ledStateNavbar
                    lv_obj_t *obj = lv_led_create(parent_obj);
                    objects.led_state_navbar = obj;
                    lv_obj_set_pos(obj, 345, 12);
                    lv_obj_set_size(obj, LV_PCT(2), LV_PCT(30));
                    lv_led_set_color(obj, lv_color_hex(0x16a34a));
                    lv_led_set_brightness(obj, 255);
                }
                {
                    // NavbarStateText_1
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_state_text_1 = obj;
                    lv_obj_set_pos(obj, 360, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "WiFi");
                }
                {
                    // NavbarMenuIcon
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_menu_icon = obj;
                    lv_obj_set_pos(obj, 10, 3);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text(obj, "");
                }
            }
        }
        {
            // Card
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.card = obj;
            lv_obj_set_pos(obj, 20, 40);
            lv_obj_set_size(obj, 210, 60);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_add_event_cb(obj, event_handler_cb_main_card, LV_EVENT_ALL, flowState);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xf1f1f1), LV_PART_MAIN | LV_STATE_PRESSED);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // CardParameter_15
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_parameter_15 = obj;
                    lv_obj_set_pos(obj, 12, 12);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_34, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x00457b), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text(obj, "");
                }
                {
                    // CardParameter
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_parameter = obj;
                    lv_obj_set_pos(obj, 65, 6);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Turbidez");
                }
                {
                    // CardMedition
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_medition = obj;
                    lv_obj_set_pos(obj, 65, 20);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "0.42");
                }
                {
                    // CardUnit
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_unit = obj;
                    lv_obj_set_pos(obj, 65, 45);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "NTU");
                }
                {
                    // CardStateParameter
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.card_state_parameter = obj;
                    lv_obj_set_pos(obj, 170, 35);
                    lv_obj_set_size(obj, 30, 20);
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 50, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // CardStateText
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.card_state_text = obj;
                            lv_obj_set_pos(obj, 8, 5);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "OK");
                        }
                    }
                }
            }
        }
        {
            // Card_1
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.card_1 = obj;
            lv_obj_set_pos(obj, 20, 105);
            lv_obj_set_size(obj, 210, 60);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_add_event_cb(obj, event_handler_cb_main_card_1, LV_EVENT_ALL, flowState);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xf1f1f1), LV_PART_MAIN | LV_STATE_PRESSED);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // CardParameter_13
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_parameter_13 = obj;
                    lv_obj_set_pos(obj, 22, 12);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_34, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x00457b), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text(obj, "");
                }
                {
                    // CardParameter_1
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_parameter_1 = obj;
                    lv_obj_set_pos(obj, 65, 6);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Conductividad");
                }
                {
                    // CardMedition_1
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_medition_1 = obj;
                    lv_obj_set_pos(obj, 65, 20);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "1200");
                }
                {
                    // CardUnit_1
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_unit_1 = obj;
                    lv_obj_set_pos(obj, 65, 45);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "uS/cm");
                }
                {
                    // CardStateParameter_1
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.card_state_parameter_1 = obj;
                    lv_obj_set_pos(obj, 170, 35);
                    lv_obj_set_size(obj, 30, 20);
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 50, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // CardStateText_1
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.card_state_text_1 = obj;
                            lv_obj_set_pos(obj, 8, 5);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "OK");
                        }
                    }
                }
            }
        }
        {
            // Card_2
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.card_2 = obj;
            lv_obj_set_pos(obj, 20, 170);
            lv_obj_set_size(obj, 210, 60);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_add_event_cb(obj, event_handler_cb_main_card_2, LV_EVENT_ALL, flowState);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xf1f1f1), LV_PART_MAIN | LV_STATE_PRESSED);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // CardParameter_14
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_parameter_14 = obj;
                    lv_obj_set_pos(obj, 15, 12);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_32, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x00457b), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "°C");
                }
                {
                    // CardParameter_2
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_parameter_2 = obj;
                    lv_obj_set_pos(obj, 65, 6);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Temperatura");
                }
                {
                    // CardMedition_2
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_medition_2 = obj;
                    lv_obj_set_pos(obj, 65, 20);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "25.6");
                }
                {
                    // CardUnit_2
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_unit_2 = obj;
                    lv_obj_set_pos(obj, 65, 45);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "°C");
                }
                {
                    // CardStateParameter_2
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.card_state_parameter_2 = obj;
                    lv_obj_set_pos(obj, 170, 35);
                    lv_obj_set_size(obj, 30, 20);
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 50, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // CardStateText_2
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.card_state_text_2 = obj;
                            lv_obj_set_pos(obj, 8, 5);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "OK");
                        }
                    }
                }
            }
        }
        {
            // Card_3
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.card_3 = obj;
            lv_obj_set_pos(obj, 250, 40);
            lv_obj_set_size(obj, 210, 60);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_add_event_cb(obj, event_handler_cb_main_card_3, LV_EVENT_ALL, flowState);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xf1f1f1), LV_PART_MAIN | LV_STATE_PRESSED);
            {
                lv_obj_t *parent_obj = obj;
                {
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.obj0 = obj;
                    lv_obj_set_pos(obj, 20, 10);
                    lv_obj_set_size(obj, 25, 35);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x00457b), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_34, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text(obj, "");
                }
                {
                    // CardParameter_3
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_parameter_3 = obj;
                    lv_obj_set_pos(obj, 65, 6);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "pH");
                }
                {
                    // CardMedition_3
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_medition_3 = obj;
                    lv_obj_set_pos(obj, 65, 20);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "7.21");
                }
                {
                    // CardStateParameter_3
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.card_state_parameter_3 = obj;
                    lv_obj_set_pos(obj, 170, 35);
                    lv_obj_set_size(obj, 30, 20);
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 50, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // CardStateText_3
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.card_state_text_3 = obj;
                            lv_obj_set_pos(obj, 8, 5);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "OK");
                        }
                    }
                }
            }
        }
        {
            // Card_4
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.card_4 = obj;
            lv_obj_set_pos(obj, 250, 105);
            lv_obj_set_size(obj, 210, 60);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_add_event_cb(obj, event_handler_cb_main_card_4, LV_EVENT_ALL, flowState);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xf1f1f1), LV_PART_MAIN | LV_STATE_PRESSED);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // CardParameter_16
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_parameter_16 = obj;
                    lv_obj_set_pos(obj, 15, 11);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_34, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x00457b), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text(obj, "");
                }
                {
                    // CardParameter_4
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_parameter_4 = obj;
                    lv_obj_set_pos(obj, 65, 6);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "TDS");
                }
                {
                    // CardMedition_4
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_medition_4 = obj;
                    lv_obj_set_pos(obj, 65, 20);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "720");
                }
                {
                    // CardUnit_4
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_unit_4 = obj;
                    lv_obj_set_pos(obj, 65, 45);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "ppm");
                }
                {
                    // CardStateParameter_4
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.card_state_parameter_4 = obj;
                    lv_obj_set_pos(obj, 170, 35);
                    lv_obj_set_size(obj, 30, 20);
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 50, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // CardStateText_4
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.card_state_text_4 = obj;
                            lv_obj_set_pos(obj, 8, 5);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "OK");
                        }
                    }
                }
            }
        }
        {
            // Card_5
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.card_5 = obj;
            lv_obj_set_pos(obj, 250, 170);
            lv_obj_set_size(obj, 210, 60);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_add_event_cb(obj, event_handler_cb_main_card_5, LV_EVENT_ALL, flowState);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xf1f1f1), LV_PART_MAIN | LV_STATE_PRESSED);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // CardParameter_17
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_parameter_17 = obj;
                    lv_obj_set_pos(obj, 16, 12);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_34, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x00457b), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text(obj, "");
                }
                {
                    // CardParameter_5
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_parameter_5 = obj;
                    lv_obj_set_pos(obj, 65, 6);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "ORP");
                }
                {
                    // CardMedition_5
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_medition_5 = obj;
                    lv_obj_set_pos(obj, 65, 20);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "+312");
                }
                {
                    // CardUnit_5
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_unit_5 = obj;
                    lv_obj_set_pos(obj, 65, 45);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "mV");
                }
                {
                    // CardStateParameter_5
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.card_state_parameter_5 = obj;
                    lv_obj_set_pos(obj, 170, 35);
                    lv_obj_set_size(obj, 30, 20);
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 50, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // CardStateText_5
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.card_state_text_5 = obj;
                            lv_obj_set_pos(obj, 8, 5);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "OK");
                        }
                    }
                }
            }
        }
        {
            // CardSensors
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.card_sensors = obj;
            lv_obj_set_pos(obj, 20, 237);
            lv_obj_set_size(obj, LV_PCT(92), LV_PCT(12));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // TextSensorCs
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.text_sensor_cs = obj;
                    lv_obj_set_pos(obj, 40, 14);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Sensores:");
                }
                {
                    // TextSensorCs1
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.text_sensor_cs1 = obj;
                    lv_obj_set_pos(obj, 90, 14);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "6/6 activos");
                }
                {
                    // TextSensorCsWifi
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.text_sensor_cs_wifi = obj;
                    lv_obj_set_pos(obj, 190, 14);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Wi-Fi:");
                }
                {
                    // TextSensorCsAlarms
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.text_sensor_cs_alarms = obj;
                    lv_obj_set_pos(obj, 330, 14);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Sin alarmas");
                }
                {
                    // TextSensorCsWifi1
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.text_sensor_cs_wifi1 = obj;
                    lv_obj_set_pos(obj, 225, 14);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Conectado");
                }
            }
        }
        {
            // Footer
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.footer = obj;
            lv_obj_set_pos(obj, 0, 282);
            lv_obj_set_size(obj, LV_PCT(100), LV_PCT(12));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // BtnHomeMain
                    lv_obj_t *obj = lv_btn_create(parent_obj);
                    objects.btn_home_main = obj;
                    lv_obj_set_pos(obj, 25, 0);
                    lv_obj_set_size(obj, LV_PCT(20), LV_PCT(100));
                    lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 9, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x2196f3), LV_PART_MAIN | LV_STATE_PRESSED);
                    lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_PRESSED);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // BtnHomeMainText
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.btn_home_main_text = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "Inicio");
                        }
                    }
                }
                {
                    // BtnCalibrationMain
                    lv_obj_t *obj = lv_btn_create(parent_obj);
                    objects.btn_calibration_main = obj;
                    lv_obj_set_pos(obj, 139, 0);
                    lv_obj_set_size(obj, LV_PCT(20), LV_PCT(100));
                    lv_obj_add_event_cb(obj, event_handler_cb_main_btn_calibration_main, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 9, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x218ef3), LV_PART_MAIN | LV_STATE_HOVERED);
                    lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_HOVERED);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x2196f3), LV_PART_MAIN | LV_STATE_PRESSED);
                    lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_PRESSED);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // BtnCalibrationMainText
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.btn_calibration_main_text = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "Calibracion");
                        }
                    }
                }
                {
                    // BtnWifiMain
                    lv_obj_t *obj = lv_btn_create(parent_obj);
                    objects.btn_wifi_main = obj;
                    lv_obj_set_pos(obj, 250, 0);
                    lv_obj_set_size(obj, LV_PCT(20), LV_PCT(100));
                    lv_obj_add_event_cb(obj, event_handler_cb_main_btn_wifi_main, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 9, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x218ef3), LV_PART_MAIN | LV_STATE_HOVERED);
                    lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_HOVERED);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x2196f3), LV_PART_MAIN | LV_STATE_PRESSED);
                    lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_PRESSED);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // BtnWifiMainText
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.btn_wifi_main_text = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "Wi-Fi");
                        }
                    }
                }
                {
                    // DpdwnMain
                    lv_obj_t *obj = lv_dropdown_create(parent_obj);
                    objects.dpdwn_main = obj;
                    lv_obj_set_pos(obj, 364, 0);
                    lv_obj_set_size(obj, LV_PCT(20), LV_PCT(100));
                    lv_dropdown_set_options_static(obj, "Limites y Alarmas\nHistorial\nDiagnostico\nConfiguracion");
                    lv_dropdown_set_dir(obj, LV_DIR_LEFT);
                    lv_dropdown_set_symbol(obj, LV_SYMBOL_LEFT);
                    lv_obj_add_event_cb(obj, event_handler_cb_main_dpdwn_main, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x218ef3), LV_PART_MAIN | LV_STATE_HOVERED);
                    lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_HOVERED);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x2196f3), LV_PART_MAIN | LV_STATE_PRESSED);
                    lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_PRESSED);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_INDICATOR | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_opa(obj, 255, LV_PART_INDICATOR | LV_STATE_DEFAULT);
                }
            }
        }
    }
    
    tick_screen_main();
}

void tick_screen_main() {
    void *flowState = getFlowState(0, 0);
    (void)flowState;
    {
        const char *new_val = evalTextProperty(flowState, 7, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.navbar_menu_icon);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.navbar_menu_icon;
            lv_label_set_text(objects.navbar_menu_icon, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 9, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.card_parameter_15);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.card_parameter_15;
            lv_label_set_text(objects.card_parameter_15, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 16, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.card_parameter_13);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.card_parameter_13;
            lv_label_set_text(objects.card_parameter_13, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 30, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.obj0);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.obj0;
            lv_label_set_text(objects.obj0, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 36, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.card_parameter_16);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.card_parameter_16;
            lv_label_set_text(objects.card_parameter_16, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 43, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.card_parameter_17);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.card_parameter_17;
            lv_label_set_text(objects.card_parameter_17, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        if (!(lv_obj_get_state(objects.dpdwn_main) & LV_STATE_EDITED)) {
            int32_t new_val = evalIntegerProperty(flowState, 62, 3, "Failed to evaluate Selected in Dropdown widget");
            int32_t cur_val = lv_dropdown_get_selected(objects.dpdwn_main);
            if (new_val != cur_val) {
                tick_value_change_obj = objects.dpdwn_main;
                lv_dropdown_set_selected(objects.dpdwn_main, new_val);
                tick_value_change_obj = NULL;
            }
        }
    }
}

void create_screen_calibration() {
    void *flowState = getFlowState(0, 1);
    (void)flowState;
    lv_obj_t *obj = lv_obj_create(0);
    objects.calibration = obj;
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_size(obj, 480, 320);
    lv_obj_set_style_bg_color(obj, lv_color_hex(0xfbfcff), LV_PART_MAIN | LV_STATE_DEFAULT);
    {
        lv_obj_t *parent_obj = obj;
        {
            // NavBar_1
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.nav_bar_1 = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, LV_PCT(100), LV_PCT(10));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // NavbarTitle_1
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_title_1 = obj;
                    lv_obj_set_pos(obj, 60, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Calibracion de sensores");
                }
                {
                    // NavbarStateText_2
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_state_text_2 = obj;
                    lv_obj_set_pos(obj, 400, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "OK");
                }
                {
                    // NavbarTime_1
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_time_1 = obj;
                    lv_obj_set_pos(obj, 435, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "10:50");
                }
                {
                    // ledStateNavbar1
                    lv_obj_t *obj = lv_led_create(parent_obj);
                    objects.led_state_navbar1 = obj;
                    lv_obj_set_pos(obj, 345, 12);
                    lv_obj_set_size(obj, LV_PCT(2), LV_PCT(30));
                    lv_led_set_color(obj, lv_color_hex(0x16a34a));
                    lv_led_set_brightness(obj, 255);
                }
                {
                    // NavbarStateText_3
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_state_text_3 = obj;
                    lv_obj_set_pos(obj, 360, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "WiFi");
                }
                {
                    // NavbarMenuIcon_1
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_menu_icon_1 = obj;
                    lv_obj_set_pos(obj, 15, 5);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_add_event_cb(obj, event_handler_cb_calibration_navbar_menu_icon_1, LV_EVENT_ALL, flowState);
                    lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_22, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text(obj, "");
                }
            }
        }
        {
            // SensorSelection
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.sensor_selection = obj;
            lv_obj_set_pos(obj, 10, 40);
            lv_obj_set_size(obj, LV_PCT(30), LV_PCT(85));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // SensorSelectionTitle
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.sensor_selection_title = obj;
                    lv_obj_set_pos(obj, 12, 14);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Seleccionar Sensor");
                }
                {
                    // Sensor1
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.sensor1 = obj;
                    lv_obj_set_pos(obj, 8, 35);
                    lv_obj_set_size(obj, LV_PCT(90), LV_PCT(12));
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_add_event_cb(obj, event_handler_cb_calibration_sensor1, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x2196f3), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x2196f3), LV_PART_MAIN | LV_STATE_PRESSED);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // lbl_sensor1
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.lbl_sensor1 = obj;
                            lv_obj_set_pos(obj, 10, 11);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "Turbidez");
                        }
                    }
                }
                {
                    // Sensor2
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.sensor2 = obj;
                    lv_obj_set_pos(obj, 8, 70);
                    lv_obj_set_size(obj, LV_PCT(90), LV_PCT(12));
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_add_event_cb(obj, event_handler_cb_calibration_sensor2, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // lbl_sensor2
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.lbl_sensor2 = obj;
                            lv_obj_set_pos(obj, 10, 11);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "pH");
                        }
                    }
                }
                {
                    // Sensor3
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.sensor3 = obj;
                    lv_obj_set_pos(obj, 8, 105);
                    lv_obj_set_size(obj, LV_PCT(90), LV_PCT(12));
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_add_event_cb(obj, event_handler_cb_calibration_sensor3, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // lbl_sensor3
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.lbl_sensor3 = obj;
                            lv_obj_set_pos(obj, 10, 11);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "Conductividad");
                        }
                    }
                }
                {
                    // Sensor4
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.sensor4 = obj;
                    lv_obj_set_pos(obj, 8, 140);
                    lv_obj_set_size(obj, LV_PCT(90), LV_PCT(12));
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_add_event_cb(obj, event_handler_cb_calibration_sensor4, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // lbl_sensor4
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.lbl_sensor4 = obj;
                            lv_obj_set_pos(obj, 10, 11);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "Temperatura");
                        }
                    }
                }
                {
                    // Sensor5
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.sensor5 = obj;
                    lv_obj_set_pos(obj, 8, 175);
                    lv_obj_set_size(obj, LV_PCT(90), LV_PCT(12));
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_add_event_cb(obj, event_handler_cb_calibration_sensor5, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // lbl_sensor5
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.lbl_sensor5 = obj;
                            lv_obj_set_pos(obj, 10, 11);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "ORP");
                        }
                    }
                }
            }
        }
        {
            // SensorCalibration
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.sensor_calibration = obj;
            lv_obj_set_pos(obj, 161, 40);
            lv_obj_set_size(obj, LV_PCT(65), LV_PCT(85));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // lbl_title_intr_calib
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.lbl_title_intr_calib = obj;
                    lv_obj_set_pos(obj, 103, 46);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Instrucciones:");
                }
                {
                    // TopCalibration
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.top_calibration = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_PCT(100), LV_PCT(15));
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0xcde6ff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 75, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // lbl_title_calibt
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.lbl_title_calibt = obj;
                            lv_obj_set_pos(obj, 20, 8);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text(obj, "");
                        }
                        {
                            // lblLastcalibration
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.lbl_lastcalibration = obj;
                            lv_obj_set_pos(obj, 20, 25);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_8, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "Ultima calibracion: -");
                        }
                        {
                            // lblStateCalibration
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.lbl_state_calibration = obj;
                            lv_obj_set_pos(obj, 230, 15);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0xf69e0b), LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "No calibrado");
                        }
                        {
                            // ledStateCalibration
                            lv_obj_t *obj = lv_led_create(parent_obj);
                            objects.led_state_calibration = obj;
                            lv_obj_set_pos(obj, 210, 15);
                            lv_obj_set_size(obj, LV_PCT(3), LV_PCT(25));
                            lv_led_set_color(obj, lv_color_hex(0xf69e0b));
                            lv_led_set_brightness(obj, 255);
                        }
                    }
                }
                {
                    // cont_instr_calib
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.cont_instr_calib = obj;
                    lv_obj_set_pos(obj, 3, 67);
                    lv_obj_set_size(obj, 300, 91);
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0xcde6ff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 100, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // lblTextInstruction
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.lbl_text_instruction = obj;
                            lv_obj_set_pos(obj, 15, 13);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "1. Enjuague el electrodo con agua destilada.\n2. Enjuague el electrodo con agua destilada.\n3. Enjuague el electrodo con agua destilada.\n4. Enjuague el electrodo con agua destilada.\n5. Enjuague el electrodo con agua destilada.");
                        }
                    }
                }
            }
        }
        {
            // BtnCalibrationNext
            lv_obj_t *obj = lv_btn_create(parent_obj);
            objects.btn_calibration_next = obj;
            lv_obj_set_pos(obj, 341, 277);
            lv_obj_set_size(obj, LV_PCT(20), LV_PCT(8));
            lv_obj_add_event_cb(obj, event_handler_cb_calibration_btn_calibration_next, LV_EVENT_ALL, flowState);
            lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x2196f3), LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // lnBtnCalibrationNext
                    lv_obj_t *obj = lv_line_create(parent_obj);
                    objects.ln_btn_calibration_next = obj;
                    lv_obj_set_pos(obj, 65, -1);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    static lv_point_t line_points[] = {
                        { 0, 0 },
                        { 5, 5 },
                        { 0, 10 }
                    };
                    lv_line_set_points(obj, line_points, 3);
                    lv_obj_set_style_line_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_line_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_line_width(obj, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
                {
                    // lblBtnCalibrationNext
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.lbl_btn_calibration_next = obj;
                    lv_obj_set_pos(obj, -5, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Siguiente");
                }
            }
        }
    }
    
    tick_screen_calibration();
}

void tick_screen_calibration() {
    void *flowState = getFlowState(0, 1);
    (void)flowState;
    {
        const char *new_val = evalTextProperty(flowState, 7, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.navbar_menu_icon_1);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.navbar_menu_icon_1;
            lv_label_set_text(objects.navbar_menu_icon_1, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 23, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.lbl_title_calibt);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.lbl_title_calibt;
            lv_label_set_text(objects.lbl_title_calibt, new_val);
            tick_value_change_obj = NULL;
        }
    }
}

void create_screen_details_parameters() {
    void *flowState = getFlowState(0, 2);
    (void)flowState;
    lv_obj_t *obj = lv_obj_create(0);
    objects.details_parameters = obj;
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_size(obj, 480, 320);
    lv_obj_set_style_bg_color(obj, lv_color_hex(0xfbfcff), LV_PART_MAIN | LV_STATE_DEFAULT);
    {
        lv_obj_t *parent_obj = obj;
        {
            // NavBar_3
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.nav_bar_3 = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, LV_PCT(100), LV_PCT(10));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // NavbarTitle_3
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_title_3 = obj;
                    lv_obj_set_pos(obj, 60, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Detalles parametros");
                }
                {
                    // NavbarStateText_6
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_state_text_6 = obj;
                    lv_obj_set_pos(obj, 400, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "OK");
                }
                {
                    // NavbarTime_3
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_time_3 = obj;
                    lv_obj_set_pos(obj, 435, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "10:50");
                }
                {
                    // ledStateNavbar2
                    lv_obj_t *obj = lv_led_create(parent_obj);
                    objects.led_state_navbar2 = obj;
                    lv_obj_set_pos(obj, 345, 12);
                    lv_obj_set_size(obj, LV_PCT(2), LV_PCT(30));
                    lv_led_set_color(obj, lv_color_hex(0x16a34a));
                    lv_led_set_brightness(obj, 255);
                }
                {
                    // NavbarStateText_7
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_state_text_7 = obj;
                    lv_obj_set_pos(obj, 360, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "WiFi");
                }
                {
                    // NavbarMenuIcon_2
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_menu_icon_2 = obj;
                    lv_obj_set_pos(obj, 15, 5);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_add_event_cb(obj, event_handler_cb_details_parameters_navbar_menu_icon_2, LV_EVENT_ALL, flowState);
                    lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_22, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text(obj, "");
                }
            }
        }
        {
            // Selection Sensor
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.selection_sensor = obj;
            lv_obj_set_pos(obj, 20, 40);
            lv_obj_set_size(obj, LV_PCT(92), LV_PCT(12));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // lblDetailsParameterstitle
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.lbl_details_parameterstitle = obj;
                    lv_obj_set_pos(obj, 15, 14);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x6b7280), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Parametro");
                }
                {
                    // dropdown_details_parameters
                    lv_obj_t *obj = lv_dropdown_create(parent_obj);
                    objects.dropdown_details_parameters = obj;
                    lv_obj_set_pos(obj, 90, 4);
                    lv_obj_set_size(obj, LV_PCT(25), LV_PCT(80));
                    lv_dropdown_set_options_static(obj, "Turbidez\npH\nConductividad\nTemperatura\nORP\nTDS");
                    lv_obj_add_event_cb(obj, event_handler_cb_details_parameters_dropdown_details_parameters, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                }
                {
                    // lblDetailsParametersActu
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.lbl_details_parameters_actu = obj;
                    lv_obj_set_pos(obj, 325, 14);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x6b7280), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Actualizacion: 10:50");
                }
            }
        }
        {
            // Card_6
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.card_6 = obj;
            lv_obj_set_pos(obj, 20, 85);
            lv_obj_set_size(obj, 210, 60);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // CardParameter_6
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_parameter_6 = obj;
                    lv_obj_set_pos(obj, 15, 10);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x6b7280), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Valor actual");
                }
                {
                    // CardMedition_6
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_medition_6 = obj;
                    lv_obj_set_pos(obj, 15, 25);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_22, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "0.42");
                }
                {
                    // CardUnit_3
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_unit_3 = obj;
                    lv_obj_set_pos(obj, 75, 40);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x6b7280), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text(obj, "");
                }
                {
                    // CardStateParameter_6
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.card_state_parameter_6 = obj;
                    lv_obj_set_pos(obj, 140, 25);
                    lv_obj_set_size(obj, 55, 23);
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 50, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // CardStateText_6
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.card_state_text_6 = obj;
                            lv_obj_set_pos(obj, 9, 6);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "Normal");
                        }
                    }
                }
            }
        }
        {
            // Card_7
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.card_7 = obj;
            lv_obj_set_pos(obj, 250, 85);
            lv_obj_set_size(obj, 210, 60);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // CardParameter_7
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_parameter_7 = obj;
                    lv_obj_set_pos(obj, 15, 10);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x6b7280), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Estado de lectura");
                }
                {
                    // CardMedition_7
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_medition_7 = obj;
                    lv_obj_set_pos(obj, 15, 25);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Valida - Actual");
                }
                {
                    // CardUnit_6
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_unit_6 = obj;
                    lv_obj_set_pos(obj, 15, 45);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x6b7280), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Limites configurados");
                }
            }
        }
        {
            // Tendencia Chart
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.tendencia_chart = obj;
            lv_obj_set_pos(obj, 12, 152);
            lv_obj_set_size(obj, LV_PCT(95), LV_PCT(45));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // chart
                    lv_obj_t *obj = lv_chart_create(parent_obj);
                    objects.chart = obj;
                    lv_obj_set_pos(obj, 23, 28);
                    lv_obj_set_size(obj, LV_PCT(90), LV_PCT(70));
                }
                {
                    // Chart Title
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.chart_title = obj;
                    lv_obj_set_pos(obj, 15, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Tendencia");
                }
                {
                    // Info chart
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.info_chart = obj;
                    lv_obj_set_pos(obj, 50, 130);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Min. 0.30");
                }
                {
                    // Info chart_1
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.info_chart_1 = obj;
                    lv_obj_set_pos(obj, 205, 130);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Max. 0.78");
                }
                {
                    // Info chart_2
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.info_chart_2 = obj;
                    lv_obj_set_pos(obj, 350, 130);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Prom. 0.52");
                }
            }
        }
    }
    
    tick_screen_details_parameters();
}

void tick_screen_details_parameters() {
    void *flowState = getFlowState(0, 2);
    (void)flowState;
    {
        const char *new_val = evalTextProperty(flowState, 7, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.navbar_menu_icon_2);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.navbar_menu_icon_2;
            lv_label_set_text(objects.navbar_menu_icon_2, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        if (!(lv_obj_get_state(objects.dropdown_details_parameters) & LV_STATE_EDITED)) {
            int32_t new_val = evalIntegerProperty(flowState, 10, 3, "Failed to evaluate Selected in Dropdown widget");
            int32_t cur_val = lv_dropdown_get_selected(objects.dropdown_details_parameters);
            if (new_val != cur_val) {
                tick_value_change_obj = objects.dropdown_details_parameters;
                lv_dropdown_set_selected(objects.dropdown_details_parameters, new_val);
                tick_value_change_obj = NULL;
            }
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 15, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.card_unit_3);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.card_unit_3;
            lv_label_set_text(objects.card_unit_3, new_val);
            tick_value_change_obj = NULL;
        }
    }
}

void create_screen_diagnostic() {
    void *flowState = getFlowState(0, 3);
    (void)flowState;
    lv_obj_t *obj = lv_obj_create(0);
    objects.diagnostic = obj;
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_size(obj, 480, 320);
    lv_obj_set_style_bg_color(obj, lv_color_hex(0xfbfcff), LV_PART_MAIN | LV_STATE_DEFAULT);
    {
        lv_obj_t *parent_obj = obj;
        {
            // NavBar_6
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.nav_bar_6 = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, LV_PCT(100), LV_PCT(10));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // NavbarTitle_6
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_title_6 = obj;
                    lv_obj_set_pos(obj, 60, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Diagnostico");
                }
                {
                    // NavbarTime_6
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_time_6 = obj;
                    lv_obj_set_pos(obj, 435, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "10:50");
                }
                {
                    // ledStateNavbar3
                    lv_obj_t *obj = lv_led_create(parent_obj);
                    objects.led_state_navbar3 = obj;
                    lv_obj_set_pos(obj, 380, 12);
                    lv_obj_set_size(obj, LV_PCT(2), LV_PCT(30));
                    lv_led_set_color(obj, lv_color_hex(0x16a34a));
                    lv_led_set_brightness(obj, 255);
                }
                {
                    // NavbarStateText_11
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_state_text_11 = obj;
                    lv_obj_set_pos(obj, 395, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "WiFi");
                }
                {
                    // NavbarMenuIcon_3
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_menu_icon_3 = obj;
                    lv_obj_set_pos(obj, 15, 5);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_add_event_cb(obj, event_handler_cb_diagnostic_navbar_menu_icon_3, LV_EVENT_ALL, flowState);
                    lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_22, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text(obj, "");
                }
            }
        }
        {
            // Card_8
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.card_8 = obj;
            lv_obj_set_pos(obj, 12, 40);
            lv_obj_set_size(obj, LV_PCT(95), LV_PCT(20));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // ledStatediagnostic
                    lv_obj_t *obj = lv_led_create(parent_obj);
                    objects.led_statediagnostic = obj;
                    lv_obj_set_pos(obj, 25, 23);
                    lv_obj_set_size(obj, LV_PCT(5), LV_PCT(35));
                    lv_led_set_color(obj, lv_color_hex(0x16a34a));
                    lv_led_set_brightness(obj, 255);
                }
                {
                    // CardParameter_8
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_parameter_8 = obj;
                    lv_obj_set_pos(obj, 60, 10);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x6b7280), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Estado general del sistema");
                }
                {
                    // CardMedition_8
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_medition_8 = obj;
                    lv_obj_set_pos(obj, 60, 25);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Sistema operativo");
                }
                {
                    // CardUnit_7
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_unit_7 = obj;
                    lv_obj_set_pos(obj, 320, 27);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x6b7280), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Chequeo 10:50");
                }
            }
        }
        {
            // Card_9
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.card_9 = obj;
            lv_obj_set_pos(obj, 12, 118);
            lv_obj_set_size(obj, 210, 60);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // CardParameter_9
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_parameter_9 = obj;
                    lv_obj_set_pos(obj, 15, 10);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Memoria");
                }
                {
                    // CardMedition_14
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_medition_14 = obj;
                    lv_obj_set_pos(obj, 15, 22);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "72% libre");
                }
                {
                    // CardUnit_8
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_unit_8 = obj;
                    lv_obj_set_pos(obj, 15, 40);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x6b7280), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Uso dentro del rango");
                }
            }
        }
        {
            // Card_10
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.card_10 = obj;
            lv_obj_set_pos(obj, 255, 119);
            lv_obj_set_size(obj, 210, 60);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // CardParameter_10
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_parameter_10 = obj;
                    lv_obj_set_pos(obj, 15, 10);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Wi-Fi");
                }
                {
                    // CardMedition_13
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_medition_13 = obj;
                    lv_obj_set_pos(obj, 15, 22);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Conectado");
                }
                {
                    // CardUnit_9
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_unit_9 = obj;
                    lv_obj_set_pos(obj, 15, 40);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x6b7280), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Wi-Fi disponible");
                }
            }
        }
        {
            // Card_11
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.card_11 = obj;
            lv_obj_set_pos(obj, 12, 194);
            lv_obj_set_size(obj, 210, 60);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // CardParameter_11
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_parameter_11 = obj;
                    lv_obj_set_pos(obj, 15, 6);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "MQTT");
                }
                {
                    // CardMedition_15
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_medition_15 = obj;
                    lv_obj_set_pos(obj, 15, 21);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Conectado");
                }
                {
                    // CardUnit_10
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_unit_10 = obj;
                    lv_obj_set_pos(obj, 15, 40);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x6b7280), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Recibe/Envia");
                }
            }
        }
        {
            // Card_12
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.card_12 = obj;
            lv_obj_set_pos(obj, 255, 194);
            lv_obj_set_size(obj, 210, 60);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // CardParameter_12
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_parameter_12 = obj;
                    lv_obj_set_pos(obj, 15, 6);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Sensores");
                }
                {
                    // CardMedition_12
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_medition_12 = obj;
                    lv_obj_set_pos(obj, 15, 21);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "6 / 6 activos");
                }
                {
                    // CardUnit_11
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_unit_11 = obj;
                    lv_obj_set_pos(obj, 15, 38);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x6b7280), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Todos respoden");
                }
            }
        }
        {
            // CardMedition_16
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.card_medition_16 = obj;
            lv_obj_set_pos(obj, 15, 272);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text_static(obj, "Sin errores activos - Consulte eventos para mas informacion");
        }
    }
    
    tick_screen_diagnostic();
}

void tick_screen_diagnostic() {
    void *flowState = getFlowState(0, 3);
    (void)flowState;
    {
        const char *new_val = evalTextProperty(flowState, 6, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.navbar_menu_icon_3);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.navbar_menu_icon_3;
            lv_label_set_text(objects.navbar_menu_icon_3, new_val);
            tick_value_change_obj = NULL;
        }
    }
}

void create_screen_history() {
    void *flowState = getFlowState(0, 4);
    (void)flowState;
    lv_obj_t *obj = lv_obj_create(0);
    objects.history = obj;
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_size(obj, 480, 320);
    lv_obj_set_style_bg_color(obj, lv_color_hex(0xfbfcff), LV_PART_MAIN | LV_STATE_DEFAULT);
    {
        lv_obj_t *parent_obj = obj;
        {
            // NavBar_5
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.nav_bar_5 = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, LV_PCT(100), LV_PCT(10));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // NavbarTitle_5
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_title_5 = obj;
                    lv_obj_set_pos(obj, 60, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Historial");
                }
                {
                    // NavbarTime_5
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_time_5 = obj;
                    lv_obj_set_pos(obj, 435, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "10:50");
                }
                {
                    // ledStateNavbar4
                    lv_obj_t *obj = lv_led_create(parent_obj);
                    objects.led_state_navbar4 = obj;
                    lv_obj_set_pos(obj, 380, 12);
                    lv_obj_set_size(obj, LV_PCT(2), LV_PCT(30));
                    lv_led_set_color(obj, lv_color_hex(0x16a34a));
                    lv_led_set_brightness(obj, 255);
                }
                {
                    // NavbarStateText_10
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_state_text_10 = obj;
                    lv_obj_set_pos(obj, 395, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "WiFi");
                }
                {
                    // NavbarMenuIcon_4
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_menu_icon_4 = obj;
                    lv_obj_set_pos(obj, 15, 5);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_add_event_cb(obj, event_handler_cb_history_navbar_menu_icon_4, LV_EVENT_ALL, flowState);
                    lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_22, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text(obj, "");
                }
            }
        }
        {
            // btnMeditionHistory
            lv_obj_t *obj = lv_btn_create(parent_obj);
            objects.btn_medition_history = obj;
            lv_obj_set_pos(obj, 20, 42);
            lv_obj_set_size(obj, LV_PCT(25), LV_PCT(10));
            lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x2196f3), LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Mediciones");
                }
            }
        }
        {
            // btnEventsHistory
            lv_obj_t *obj = lv_btn_create(parent_obj);
            objects.btn_events_history = obj;
            lv_obj_set_pos(obj, 180, 42);
            lv_obj_set_size(obj, LV_PCT(25), LV_PCT(10));
            lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x2196f3), LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Eventos");
                }
            }
        }
        {
            // btnAlarmsHistory
            lv_obj_t *obj = lv_btn_create(parent_obj);
            objects.btn_alarms_history = obj;
            lv_obj_set_pos(obj, 340, 42);
            lv_obj_set_size(obj, LV_PCT(25), LV_PCT(10));
            lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x2196f3), LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Alarmas");
                }
            }
        }
        {
            // Selection Sensor_1
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.selection_sensor_1 = obj;
            lv_obj_set_pos(obj, 12, 85);
            lv_obj_set_size(obj, LV_PCT(95), LV_PCT(12));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // lblFilterHistory
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.lbl_filter_history = obj;
                    lv_obj_set_pos(obj, 15, 14);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x6b7280), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Periodo:");
                }
                {
                    // dpdwnFilterHistory1
                    lv_obj_t *obj = lv_dropdown_create(parent_obj);
                    objects.dpdwn_filter_history1 = obj;
                    lv_obj_set_pos(obj, 70, 4);
                    lv_obj_set_size(obj, LV_PCT(25), LV_PCT(80));
                    lv_dropdown_set_options_static(obj, "Ultimas 24 h\nUltima semana\nUltimas 7 semanas");
                    lv_dropdown_set_selected(obj, 0);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                }
                {
                    // lblFilterHistory1
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.lbl_filter_history1 = obj;
                    lv_obj_set_pos(obj, 240, 14);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x6b7280), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Parametros: ");
                }
                {
                    // dpdwnFilterHistory
                    lv_obj_t *obj = lv_dropdown_create(parent_obj);
                    objects.dpdwn_filter_history = obj;
                    lv_obj_set_pos(obj, 315, 4);
                    lv_obj_set_size(obj, LV_PCT(25), LV_PCT(80));
                    lv_dropdown_set_options_static(obj, "Todos\nTurbidez\nConductividad\nTemperatura\npH\nTDS\nORP");
                    lv_dropdown_set_selected(obj, 0);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                }
            }
        }
        {
            // tabviewHistory
            lv_obj_t *obj = lv_tabview_create(parent_obj, LV_DIR_TOP, 16);
            objects.tabview_history = obj;
            lv_obj_set_pos(obj, 12, 130);
            lv_obj_set_size(obj, 456, 164);
        }
        {
            // btnHistory
            lv_obj_t *obj = lv_btn_create(parent_obj);
            objects.btn_history = obj;
            lv_obj_set_pos(obj, 15, 299);
            lv_obj_set_size(obj, LV_PCT(30), LV_PCT(5));
            lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0x2196f3), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x2196f3), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Exportar / Consultar");
                }
            }
        }
    }
    
    tick_screen_history();
}

void tick_screen_history() {
    void *flowState = getFlowState(0, 4);
    (void)flowState;
    {
        const char *new_val = evalTextProperty(flowState, 6, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.navbar_menu_icon_4);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.navbar_menu_icon_4;
            lv_label_set_text(objects.navbar_menu_icon_4, new_val);
            tick_value_change_obj = NULL;
        }
    }
}

void create_screen_limites_alarmas() {
    void *flowState = getFlowState(0, 5);
    (void)flowState;
    lv_obj_t *obj = lv_obj_create(0);
    objects.limites_alarmas = obj;
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_size(obj, 480, 320);
    lv_obj_set_style_bg_color(obj, lv_color_hex(0xfbfcff), LV_PART_MAIN | LV_STATE_DEFAULT);
    {
        lv_obj_t *parent_obj = obj;
        {
            // NavBar_4
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.nav_bar_4 = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, LV_PCT(100), LV_PCT(10));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // NavbarTitle_4
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_title_4 = obj;
                    lv_obj_set_pos(obj, 60, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Limites y alarmas");
                }
                {
                    // NavbarTime_4
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_time_4 = obj;
                    lv_obj_set_pos(obj, 435, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "10:50");
                }
                {
                    // ledStateNavbar5
                    lv_obj_t *obj = lv_led_create(parent_obj);
                    objects.led_state_navbar5 = obj;
                    lv_obj_set_pos(obj, 380, 12);
                    lv_obj_set_size(obj, LV_PCT(2), LV_PCT(30));
                    lv_led_set_color(obj, lv_color_hex(0x16a34a));
                    lv_led_set_brightness(obj, 255);
                }
                {
                    // NavbarStateText_9
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_state_text_9 = obj;
                    lv_obj_set_pos(obj, 395, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "WiFi");
                }
                {
                    // NavbarMenuIcon_5
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_menu_icon_5 = obj;
                    lv_obj_set_pos(obj, 15, 5);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_add_event_cb(obj, event_handler_cb_limites_alarmas_navbar_menu_icon_5, LV_EVENT_ALL, flowState);
                    lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_22, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text(obj, "");
                }
            }
        }
        {
            // SensorSelection_1
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.sensor_selection_1 = obj;
            lv_obj_set_pos(obj, 10, 40);
            lv_obj_set_size(obj, LV_PCT(30), LV_PCT(85));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // SensorSelectionTitle_1
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.sensor_selection_title_1 = obj;
                    lv_obj_set_pos(obj, 12, 14);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Parametro");
                }
                {
                    // Sensor1_1
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.sensor1_1 = obj;
                    lv_obj_set_pos(obj, 8, 35);
                    lv_obj_set_size(obj, LV_PCT(90), LV_PCT(12));
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_add_event_cb(obj, event_handler_cb_limites_alarmas_sensor1_1, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x2196f3), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // lbl_sensor1_1
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.lbl_sensor1_1 = obj;
                            lv_obj_set_pos(obj, 10, 11);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "Turbidez");
                        }
                    }
                }
                {
                    // Sensor2_1
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.sensor2_1 = obj;
                    lv_obj_set_pos(obj, 8, 70);
                    lv_obj_set_size(obj, LV_PCT(90), LV_PCT(12));
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_add_event_cb(obj, event_handler_cb_limites_alarmas_sensor2_1, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // lbl_sensor2_1
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.lbl_sensor2_1 = obj;
                            lv_obj_set_pos(obj, 10, 11);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "pH");
                        }
                    }
                }
                {
                    // Sensor3_1
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.sensor3_1 = obj;
                    lv_obj_set_pos(obj, 8, 105);
                    lv_obj_set_size(obj, LV_PCT(90), LV_PCT(12));
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_add_event_cb(obj, event_handler_cb_limites_alarmas_sensor3_1, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // lbl_sensor3_1
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.lbl_sensor3_1 = obj;
                            lv_obj_set_pos(obj, 10, 11);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "Conductividad");
                        }
                    }
                }
                {
                    // Sensor4_1
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.sensor4_1 = obj;
                    lv_obj_set_pos(obj, 8, 140);
                    lv_obj_set_size(obj, LV_PCT(90), LV_PCT(12));
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_add_event_cb(obj, event_handler_cb_limites_alarmas_sensor4_1, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // lbl_sensor4_1
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.lbl_sensor4_1 = obj;
                            lv_obj_set_pos(obj, 10, 11);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "Temperatura");
                        }
                    }
                }
                {
                    // Sensor5_1
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.sensor5_1 = obj;
                    lv_obj_set_pos(obj, 8, 175);
                    lv_obj_set_size(obj, LV_PCT(90), LV_PCT(12));
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_add_event_cb(obj, event_handler_cb_limites_alarmas_sensor5_1, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // lbl_sensor5_1
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.lbl_sensor5_1 = obj;
                            lv_obj_set_pos(obj, 10, 11);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "ORP");
                        }
                    }
                }
                {
                    // Sensor6_1
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    objects.sensor6_1 = obj;
                    lv_obj_set_pos(obj, 8, 210);
                    lv_obj_set_size(obj, LV_PCT(90), LV_PCT(12));
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_add_event_cb(obj, event_handler_cb_limites_alarmas_sensor6_1, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // lbl_sensor6_1
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.lbl_sensor6_1 = obj;
                            lv_obj_set_pos(obj, 10, 11);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "TDS");
                        }
                    }
                }
            }
        }
        {
            // SensorCalibration_1
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.sensor_calibration_1 = obj;
            lv_obj_set_pos(obj, 162, 40);
            lv_obj_set_size(obj, LV_PCT(65), LV_PCT(85));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // lblTitleLimitsAlarms
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.lbl_title_limits_alarms = obj;
                    lv_obj_set_pos(obj, 15, 8);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text(obj, "");
                }
                {
                    // listAlarmsLimits
                    lv_obj_t *obj = lv_list_create(parent_obj);
                    objects.list_alarms_limits = obj;
                    lv_obj_set_pos(obj, 6, 35);
                    lv_obj_set_size(obj, 300, 204);
                }
            }
        }
        {
            // btnLimitsalarms1
            lv_obj_t *obj = lv_btn_create(parent_obj);
            objects.btn_limitsalarms1 = obj;
            lv_obj_set_pos(obj, 331, 284);
            lv_obj_set_size(obj, LV_PCT(25), LV_PCT(7));
            lv_obj_add_event_cb(obj, event_handler_cb_limites_alarmas_btn_limitsalarms1, LV_EVENT_ALL, flowState);
            lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x2196f3), LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Guardar");
                }
            }
        }
        {
            // btnLimitsalarms2
            lv_obj_t *obj = lv_btn_create(parent_obj);
            objects.btn_limitsalarms2 = obj;
            lv_obj_set_pos(obj, 176, 284);
            lv_obj_set_size(obj, LV_PCT(25), LV_PCT(7));
            lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0x2196f3), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x2196f3), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Restablecer");
                }
            }
        }
    }
    
    tick_screen_limites_alarmas();
}

void tick_screen_limites_alarmas() {
    void *flowState = getFlowState(0, 5);
    (void)flowState;
    {
        const char *new_val = evalTextProperty(flowState, 6, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.navbar_menu_icon_5);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.navbar_menu_icon_5;
            lv_label_set_text(objects.navbar_menu_icon_5, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = evalTextProperty(flowState, 22, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.lbl_title_limits_alarms);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.lbl_title_limits_alarms;
            lv_label_set_text(objects.lbl_title_limits_alarms, new_val);
            tick_value_change_obj = NULL;
        }
    }
}

void create_screen_settings() {
    void *flowState = getFlowState(0, 6);
    (void)flowState;
    lv_obj_t *obj = lv_obj_create(0);
    objects.settings = obj;
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_size(obj, 480, 320);
    lv_obj_set_style_bg_color(obj, lv_color_hex(0xfbfcff), LV_PART_MAIN | LV_STATE_DEFAULT);
    {
        lv_obj_t *parent_obj = obj;
        {
            // NavBar_7
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.nav_bar_7 = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, LV_PCT(100), LV_PCT(10));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // NavbarTitle_7
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_title_7 = obj;
                    lv_obj_set_pos(obj, 60, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Ajustes generales");
                }
                {
                    // NavbarTime_7
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_time_7 = obj;
                    lv_obj_set_pos(obj, 435, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "10:50");
                }
                {
                    // ledStateNavbar6
                    lv_obj_t *obj = lv_led_create(parent_obj);
                    objects.led_state_navbar6 = obj;
                    lv_obj_set_pos(obj, 380, 12);
                    lv_obj_set_size(obj, LV_PCT(2), LV_PCT(30));
                    lv_led_set_color(obj, lv_color_hex(0x16a34a));
                    lv_led_set_brightness(obj, 255);
                }
                {
                    // NavbarStateText_12
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_state_text_12 = obj;
                    lv_obj_set_pos(obj, 395, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "WiFi");
                }
                {
                    // NavbarMenuIcon_6
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_menu_icon_6 = obj;
                    lv_obj_set_pos(obj, 15, 5);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_add_event_cb(obj, event_handler_cb_settings_navbar_menu_icon_6, LV_EVENT_ALL, flowState);
                    lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_22, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text(obj, "");
                }
            }
        }
        {
            // Card_13
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.card_13 = obj;
            lv_obj_set_pos(obj, 12, 40);
            lv_obj_set_size(obj, LV_PCT(95), LV_PCT(12));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // CardMedition_9
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_medition_9 = obj;
                    lv_obj_set_pos(obj, 30, 12);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Fecha y hora");
                }
                {
                    // CardUnit_12
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_unit_12 = obj;
                    lv_obj_set_pos(obj, 320, 15);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x6b7280), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "15/11/2026 - 10:50");
                }
            }
        }
        {
            // Card_14
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.card_14 = obj;
            lv_obj_set_pos(obj, 12, 85);
            lv_obj_set_size(obj, LV_PCT(95), LV_PCT(12));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // CardMedition_10
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_medition_10 = obj;
                    lv_obj_set_pos(obj, 30, 12);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Idioma");
                }
                {
                    // CardUnit_13
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_unit_13 = obj;
                    lv_obj_set_pos(obj, 320, 15);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x6b7280), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Espanol");
                }
            }
        }
        {
            // Card_16
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.card_16 = obj;
            lv_obj_set_pos(obj, 12, 130);
            lv_obj_set_size(obj, LV_PCT(95), LV_PCT(12));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // CardMedition_17
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_medition_17 = obj;
                    lv_obj_set_pos(obj, 30, 12);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Modo nocturno");
                }
                {
                    // CardUnit_15
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_unit_15 = obj;
                    lv_obj_set_pos(obj, 320, 15);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x6b7280), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Desactivado");
                }
                {
                    // swModeSettings
                    lv_obj_t *obj = lv_switch_create(parent_obj);
                    objects.sw_mode_settings = obj;
                    lv_obj_set_pos(obj, 388, 12);
                    lv_obj_set_size(obj, 38, 18);
                }
            }
        }
        {
            // Card_17
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.card_17 = obj;
            lv_obj_set_pos(obj, 12, 175);
            lv_obj_set_size(obj, LV_PCT(95), LV_PCT(12));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // CardMedition_18
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_medition_18 = obj;
                    lv_obj_set_pos(obj, 30, 12);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Actualizacion de datos");
                }
                {
                    // CardUnit_16
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_unit_16 = obj;
                    lv_obj_set_pos(obj, 320, 15);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x6b7280), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Cada 1 minuto");
                }
            }
        }
        {
            // Card_19
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.card_19 = obj;
            lv_obj_set_pos(obj, 12, 220);
            lv_obj_set_size(obj, LV_PCT(95), LV_PCT(12));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // CardMedition_19
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_medition_19 = obj;
                    lv_obj_set_pos(obj, 30, 12);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "MQTT");
                }
                {
                    // CardUnit_17
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_unit_17 = obj;
                    lv_obj_set_pos(obj, 320, 15);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_add_event_cb(obj, event_handler_cb_settings_card_unit_17, LV_EVENT_ALL, flowState);
                    lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x6b7280), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Configurar servidor");
                }
            }
        }
        {
            // Card_18
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.card_18 = obj;
            lv_obj_set_pos(obj, 9, 265);
            lv_obj_set_size(obj, LV_PCT(95), LV_PCT(12));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // CardMedition_20
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_medition_20 = obj;
                    lv_obj_set_pos(obj, 30, 12);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Informacion del equipo");
                }
                {
                    // CardUnit_18
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.card_unit_18 = obj;
                    lv_obj_set_pos(obj, 320, 15);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x6b7280), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Version y sistema");
                }
            }
        }
        {
            // panelMqttSettings
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.panel_mqtt_settings = obj;
            lv_obj_set_pos(obj, 24, 47);
            lv_obj_set_size(obj, LV_PCT(90), LV_PCT(80));
            lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // lblModalTitleMQTT
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.lbl_modal_title_mqtt = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Configuracion servidor MQTT");
                }
                {
                    // lblActiveMQTT
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.lbl_active_mqtt = obj;
                    lv_obj_set_pos(obj, 0, 35);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Activar/Desactivar");
                }
                {
                    // tbBrokerMqtt
                    lv_obj_t *obj = lv_textarea_create(parent_obj);
                    objects.tb_broker_mqtt = obj;
                    lv_obj_set_pos(obj, 198, 52);
                    lv_obj_set_size(obj, LV_PCT(50), LV_PCT(30));
                    lv_textarea_set_max_length(obj, 128);
                    lv_textarea_set_one_line(obj, true);
                    lv_textarea_set_password_mode(obj, false);
                    lv_obj_add_event_cb(obj, event_handler_cb_settings_tb_broker_mqtt, LV_EVENT_ALL, flowState);
                }
                {
                    // dpdwnIntervaloMQTT
                    lv_obj_t *obj = lv_dropdown_create(parent_obj);
                    objects.dpdwn_intervalo_mqtt = obj;
                    lv_obj_set_pos(obj, 198, 179);
                    lv_obj_set_size(obj, LV_PCT(25), LV_PCT(18));
                    lv_dropdown_set_options_static(obj, "30 s\n1 min\n5 min\n10 min");
                    lv_dropdown_set_selected(obj, 0);
                }
                {
                    // tbPuertoMQTT
                    lv_obj_t *obj = lv_textarea_create(parent_obj);
                    objects.tb_puerto_mqtt = obj;
                    lv_obj_set_pos(obj, -3, 115);
                    lv_obj_set_size(obj, LV_PCT(35), LV_PCT(30));
                    lv_textarea_set_max_length(obj, 128);
                    lv_textarea_set_one_line(obj, true);
                    lv_textarea_set_password_mode(obj, false);
                    lv_obj_add_event_cb(obj, event_handler_cb_settings_tb_puerto_mqtt, LV_EVENT_ALL, flowState);
                }
                {
                    // tbPrefijoMQTT
                    lv_obj_t *obj = lv_textarea_create(parent_obj);
                    objects.tb_prefijo_mqtt = obj;
                    lv_obj_set_pos(obj, -3, 179);
                    lv_obj_set_size(obj, LV_PCT(35), LV_PCT(30));
                    lv_textarea_set_max_length(obj, 128);
                    lv_textarea_set_one_line(obj, true);
                    lv_textarea_set_password_mode(obj, false);
                    lv_obj_add_event_cb(obj, event_handler_cb_settings_tb_prefijo_mqtt, LV_EVENT_ALL, flowState);
                }
                {
                    // tbTokenMQTT
                    lv_obj_t *obj = lv_textarea_create(parent_obj);
                    objects.tb_token_mqtt = obj;
                    lv_obj_set_pos(obj, 198, 115);
                    lv_obj_set_size(obj, LV_PCT(50), LV_PCT(30));
                    lv_textarea_set_max_length(obj, 128);
                    lv_textarea_set_one_line(obj, true);
                    lv_textarea_set_password_mode(obj, false);
                    lv_obj_add_event_cb(obj, event_handler_cb_settings_tb_token_mqtt, LV_EVENT_ALL, flowState);
                }
                {
                    // lblPrefijoMQTT
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.lbl_prefijo_mqtt = obj;
                    lv_obj_set_pos(obj, -3, 161);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Prefijo");
                }
                {
                    // lblPuertoMQTT
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.lbl_puerto_mqtt = obj;
                    lv_obj_set_pos(obj, -3, 100);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Puerto");
                }
                {
                    // lblTokenMQTT
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.lbl_token_mqtt = obj;
                    lv_obj_set_pos(obj, 198, 100);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Token");
                }
                {
                    // swActiveMQTT
                    lv_obj_t *obj = lv_switch_create(parent_obj);
                    objects.sw_active_mqtt = obj;
                    lv_obj_set_pos(obj, 0, 56);
                    lv_obj_set_size(obj, 35, 18);
                }
                {
                    // lblIntervaloMQTT
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.lbl_intervalo_mqtt = obj;
                    lv_obj_set_pos(obj, 198, 161);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Intervalo");
                }
                {
                    // lblBrokerMQTT
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.lbl_broker_mqtt = obj;
                    lv_obj_set_pos(obj, 198, 35);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Broker");
                }
                {
                    // kbMqttSettings
                    lv_obj_t *obj = lv_keyboard_create(parent_obj);
                    objects.kb_mqtt_settings = obj;
                    lv_obj_set_pos(obj, 0, 104);
                    lv_obj_set_size(obj, LV_PCT(100), LV_PCT(60));
                    lv_obj_add_event_cb(obj, event_handler_cb_settings_kb_mqtt_settings, LV_EVENT_ALL, flowState);
                    lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
                    lv_obj_set_style_align(obj, LV_ALIGN_DEFAULT, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
                {
                    lv_obj_t *obj = lv_btn_create(parent_obj);
                    objects.obj1 = obj;
                    lv_obj_set_pos(obj, 225, -2);
                    lv_obj_set_size(obj, LV_PCT(20), LV_PCT(12));
                    lv_obj_add_event_cb(obj, event_handler_cb_settings_obj1, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_color(obj, lv_color_hex(0x2196f3), LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "Cancelar");
                        }
                    }
                }
                {
                    lv_obj_t *obj = lv_btn_create(parent_obj);
                    objects.obj2 = obj;
                    lv_obj_set_pos(obj, 317, -2);
                    lv_obj_set_size(obj, LV_PCT(20), LV_PCT(12));
                    lv_obj_add_event_cb(obj, event_handler_cb_settings_obj2, LV_EVENT_ALL, flowState);
                    lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "Guardar");
                        }
                    }
                }
            }
        }
    }
    
    tick_screen_settings();
}

void tick_screen_settings() {
    void *flowState = getFlowState(0, 6);
    (void)flowState;
    {
        const char *new_val = evalTextProperty(flowState, 6, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.navbar_menu_icon_6);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.navbar_menu_icon_6;
            lv_label_set_text(objects.navbar_menu_icon_6, new_val);
            tick_value_change_obj = NULL;
        }
    }
}

void create_screen_wi_fi_config() {
    void *flowState = getFlowState(0, 7);
    (void)flowState;
    lv_obj_t *obj = lv_obj_create(0);
    objects.wi_fi_config = obj;
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_size(obj, 480, 320);
    lv_obj_set_style_bg_color(obj, lv_color_hex(0xfbfcff), LV_PART_MAIN | LV_STATE_DEFAULT);
    {
        lv_obj_t *parent_obj = obj;
        {
            // NavBar_2
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.nav_bar_2 = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, LV_PCT(100), LV_PCT(10));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // NavbarTitle_2
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_title_2 = obj;
                    lv_obj_set_pos(obj, 60, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Configuracion Wi-Fi");
                }
                {
                    // NavbarStateText_4
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_state_text_4 = obj;
                    lv_obj_set_pos(obj, 400, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "OK");
                }
                {
                    // NavbarTime_2
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_time_2 = obj;
                    lv_obj_set_pos(obj, 435, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "10:50");
                }
                {
                    // ledStateNavbar7
                    lv_obj_t *obj = lv_led_create(parent_obj);
                    objects.led_state_navbar7 = obj;
                    lv_obj_set_pos(obj, 345, 12);
                    lv_obj_set_size(obj, LV_PCT(2), LV_PCT(30));
                    lv_led_set_color(obj, lv_color_hex(0x16a34a));
                    lv_led_set_brightness(obj, 255);
                }
                {
                    // NavbarStateText_5
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_state_text_5 = obj;
                    lv_obj_set_pos(obj, 360, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "WiFi");
                }
                {
                    // NavbarMenuIcon_7
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_menu_icon_7 = obj;
                    lv_obj_set_pos(obj, 15, 5);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_add_event_cb(obj, event_handler_cb_wi_fi_config_navbar_menu_icon_7, LV_EVENT_ALL, flowState);
                    lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_22, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text(obj, "");
                }
            }
        }
        {
            // WifiList
            lv_obj_t *obj = lv_list_create(parent_obj);
            objects.wifi_list = obj;
            lv_obj_set_pos(obj, 10, 60);
            lv_obj_set_size(obj, LV_PCT(30), LV_PCT(79));
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // WiFiDetails
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.wi_fi_details = obj;
            lv_obj_set_pos(obj, 169, 40);
            lv_obj_set_size(obj, LV_PCT(63), LV_PCT(50));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // WifiDetailsTitle
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.wifi_details_title = obj;
                    lv_obj_set_pos(obj, 8, 11);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "MiRed_2.4G");
                }
                {
                    // WifiDetailsSegu
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.wifi_details_segu = obj;
                    lv_obj_set_pos(obj, 12, 33);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x6b7280), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Seguridad");
                }
                {
                    // WifiDetailsSeguAnswer
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.wifi_details_segu_answer = obj;
                    lv_obj_set_pos(obj, 12, 45);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x6b7280), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "WPA2/WPA3");
                }
                {
                    // WifiDetailsTitlePass
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.wifi_details_title_pass = obj;
                    lv_obj_set_pos(obj, 12, 65);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Contrasena");
                }
                {
                    // inputWifiDetailsPass
                    lv_obj_t *obj = lv_textarea_create(parent_obj);
                    objects.input_wifi_details_pass = obj;
                    lv_obj_set_pos(obj, 12, 81);
                    lv_obj_set_size(obj, LV_PCT(93), LV_PCT(25));
                    lv_textarea_set_max_length(obj, 128);
                    lv_textarea_set_placeholder_text(obj, "Escribe la clave de acceso");
                    lv_textarea_set_one_line(obj, true);
                    lv_textarea_set_password_mode(obj, true);
                    lv_obj_add_event_cb(obj, event_handler_cb_wi_fi_config_input_wifi_details_pass, LV_EVENT_ALL, flowState);
                }
                {
                    // BtnWifiDetails
                    lv_obj_t *obj = lv_btn_create(parent_obj);
                    objects.btn_wifi_details = obj;
                    lv_obj_set_pos(obj, 76, 128);
                    lv_obj_set_size(obj, LV_PCT(50), LV_PCT(16));
                    lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
                    {
                        lv_obj_t *parent_obj = obj;
                        {
                            // BtnWifiDetailsText
                            lv_obj_t *obj = lv_label_create(parent_obj);
                            objects.btn_wifi_details_text = obj;
                            lv_obj_set_pos(obj, 0, 0);
                            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                            lv_label_set_text_static(obj, "Conectar");
                        }
                    }
                }
            }
        }
        {
            // WiFiDetails_1
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.wi_fi_details_1 = obj;
            lv_obj_set_pos(obj, 170, 208);
            lv_obj_set_size(obj, LV_PCT(63), LV_PCT(15));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // StateWifiTitle
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.state_wifi_title = obj;
                    lv_obj_set_pos(obj, 15, 10);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Estado de conexion");
                }
                {
                    // conecctionStateWifi
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.conecction_state_wifi = obj;
                    lv_obj_set_pos(obj, 15, 25);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Conectado");
                }
                {
                    // StateWifiIp
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.state_wifi_ip = obj;
                    lv_obj_set_pos(obj, 220, 10);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "IP actual");
                }
                {
                    // ipDirectionWifi
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.ip_direction_wifi = obj;
                    lv_obj_set_pos(obj, 220, 25);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x6b7280), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "192.168.45");
                }
            }
        }
        {
            // WiFiDetails_2
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.wi_fi_details_2 = obj;
            lv_obj_set_pos(obj, 170, 264);
            lv_obj_set_size(obj, LV_PCT(63), LV_PCT(15));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x9e9e9e), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // StateTransmisionWifi
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.state_transmision_wifi = obj;
                    lv_obj_set_pos(obj, 15, 10);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Transmision de datos");
                }
                {
                    // sendDatesState
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.send_dates_state = obj;
                    lv_obj_set_pos(obj, 15, 25);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Funcionando");
                }
                {
                    // lblLastTransmi
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.lbl_last_transmi = obj;
                    lv_obj_set_pos(obj, 180, 10);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Ultima transmision");
                }
                {
                    // lastdateSendinfoWifi
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.lastdate_sendinfo_wifi = obj;
                    lv_obj_set_pos(obj, 195, 25);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x6b7280), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "15/04/2026 10:18");
                }
            }
        }
        {
            // WiifiSelectionTitle
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.wiifi_selection_title = obj;
            lv_obj_set_pos(obj, 28, 40);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text_static(obj, "Redes disponibles");
        }
        {
            // wifiKeyboard
            lv_obj_t *obj = lv_keyboard_create(parent_obj);
            objects.wifi_keyboard = obj;
            lv_obj_set_pos(obj, 0, 192);
            lv_obj_set_size(obj, LV_PCT(100), LV_PCT(40));
            lv_obj_add_event_cb(obj, event_handler_cb_wi_fi_config_wifi_keyboard, LV_EVENT_ALL, flowState);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
            lv_obj_set_style_align(obj, LV_ALIGN_DEFAULT, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
    }
    
    tick_screen_wi_fi_config();
}

void tick_screen_wi_fi_config() {
    void *flowState = getFlowState(0, 7);
    (void)flowState;
    {
        const char *new_val = evalTextProperty(flowState, 7, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.navbar_menu_icon_7);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.navbar_menu_icon_7;
            lv_label_set_text(objects.navbar_menu_icon_7, new_val);
            tick_value_change_obj = NULL;
        }
    }
}

void create_screen_limites_alarmas2() {
    void *flowState = getFlowState(0, 8);
    (void)flowState;
    lv_obj_t *obj = lv_obj_create(0);
    objects.limites_alarmas2 = obj;
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_size(obj, 480, 320);
    lv_obj_add_event_cb(obj, event_handler_cb_limites_alarmas2_limites_alarmas2, LV_EVENT_ALL, flowState);
    lv_obj_set_style_bg_color(obj, lv_color_hex(0xfbfcff), LV_PART_MAIN | LV_STATE_DEFAULT);
    {
        lv_obj_t *parent_obj = obj;
        {
            // NavBar_8
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.nav_bar_8 = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, LV_PCT(100), LV_PCT(10));
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 500, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // NavbarTitle_8
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_title_8 = obj;
                    lv_obj_set_pos(obj, 60, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Limites y alarmas");
                }
                {
                    // NavbarTime_8
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_time_8 = obj;
                    lv_obj_set_pos(obj, 435, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "10:50");
                }
                {
                    // ledStateNavbar8
                    lv_obj_t *obj = lv_led_create(parent_obj);
                    objects.led_state_navbar8 = obj;
                    lv_obj_set_pos(obj, 376, 12);
                    lv_obj_set_size(obj, LV_PCT(2), LV_PCT(30));
                    lv_led_set_color(obj, lv_color_hex(0x16a34a));
                    lv_led_set_brightness(obj, 255);
                }
                {
                    // NavbarStateText_13
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_state_text_13 = obj;
                    lv_obj_set_pos(obj, 395, 9);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0x16a34a), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "WiFi");
                }
                {
                    // NavbarMenuIcon_8
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.navbar_menu_icon_8 = obj;
                    lv_obj_set_pos(obj, 15, 5);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_add_event_cb(obj, event_handler_cb_limites_alarmas2_navbar_menu_icon_8, LV_EVENT_ALL, flowState);
                    lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_22, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text(obj, "");
                }
            }
        }
        {
            // lblsupervisionLimitsAlarms
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lblsupervision_limits_alarms = obj;
            lv_obj_set_pos(obj, 37, 132);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text_static(obj, "Supervision");
        }
        {
            // swActiveLimitsAlarms
            lv_obj_t *obj = lv_switch_create(parent_obj);
            objects.sw_active_limits_alarms = obj;
            lv_obj_set_pos(obj, 178, 128);
            lv_obj_set_size(obj, LV_PCT(10), LV_PCT(6));
        }
        {
            // lblInferiorLimitsAlarms
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_inferior_limits_alarms = obj;
            lv_obj_set_pos(obj, 36, 167);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text_static(obj, "Limite inferior");
        }
        {
            // txtareaLimitsAlarms1
            lv_obj_t *obj = lv_textarea_create(parent_obj);
            objects.txtarea_limits_alarms1 = obj;
            lv_obj_set_pos(obj, 177, 151);
            lv_obj_set_size(obj, LV_PCT(30), LV_PCT(12));
            lv_textarea_set_max_length(obj, 128);
            lv_textarea_set_one_line(obj, true);
            lv_textarea_set_password_mode(obj, false);
            lv_obj_add_event_cb(obj, event_handler_cb_limites_alarmas2_txtarea_limits_alarms1, LV_EVENT_ALL, flowState);
        }
        {
            // lblUnitsLimitsAlarms
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_units_limits_alarms = obj;
            lv_obj_set_pos(obj, 324, 167);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text_static(obj, "NTU");
        }
        {
            // lblSuperiorLimitsAlarms
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_superior_limits_alarms = obj;
            lv_obj_set_pos(obj, 36, 212);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text_static(obj, "Limite superior");
        }
        {
            // txtareaLimitsAlarms2
            lv_obj_t *obj = lv_textarea_create(parent_obj);
            objects.txtarea_limits_alarms2 = obj;
            lv_obj_set_pos(obj, 177, 196);
            lv_obj_set_size(obj, LV_PCT(30), LV_PCT(12));
            lv_textarea_set_max_length(obj, 128);
            lv_textarea_set_one_line(obj, true);
            lv_textarea_set_password_mode(obj, false);
            lv_obj_add_event_cb(obj, event_handler_cb_limites_alarmas2_txtarea_limits_alarms2, LV_EVENT_ALL, flowState);
        }
        {
            // lblUnitsLimitsAlarms1
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_units_limits_alarms1 = obj;
            lv_obj_set_pos(obj, 324, 209);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text_static(obj, "NTU");
        }
        {
            // lblConditionsLimitsAlarms
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_conditions_limits_alarms = obj;
            lv_obj_set_pos(obj, 36, 100);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text_static(obj, "Condicion de alarma");
        }
        {
            // dpdwnLimitsAlarms
            lv_obj_t *obj = lv_dropdown_create(parent_obj);
            objects.dpdwn_limits_alarms = obj;
            lv_obj_set_pos(obj, 177, 87);
            lv_obj_set_size(obj, LV_PCT(45), LV_PCT(12));
            lv_dropdown_set_options_static(obj, "Fuera de rango\nOption 2\nOption 3");
            lv_dropdown_set_selected(obj, 0);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // lblNameLimitsAlarms
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_name_limits_alarms = obj;
            lv_obj_set_pos(obj, 36, 60);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text_static(obj, "Nombre");
        }
        {
            // txtareaLimitsAlarms
            lv_obj_t *obj = lv_textarea_create(parent_obj);
            objects.txtarea_limits_alarms = obj;
            lv_obj_set_pos(obj, 177, 40);
            lv_obj_set_size(obj, 219, 40);
            lv_textarea_set_max_length(obj, 128);
            lv_textarea_set_one_line(obj, true);
            lv_textarea_set_password_mode(obj, false);
            lv_obj_add_event_cb(obj, event_handler_cb_limites_alarmas2_txtarea_limits_alarms, LV_EVENT_ALL, flowState);
        }
        {
            // lblSeveridadLimitsAlarms
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_severidad_limits_alarms = obj;
            lv_obj_set_pos(obj, 36, 252);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text_static(obj, "Severidad");
        }
        {
            // dpdwnLimitsAlarms1
            lv_obj_t *obj = lv_dropdown_create(parent_obj);
            objects.dpdwn_limits_alarms1 = obj;
            lv_obj_set_pos(obj, 177, 240);
            lv_obj_set_size(obj, LV_PCT(45), LV_PCT(12));
            lv_dropdown_set_options_static(obj, "Aviso\nCritico");
            lv_dropdown_set_selected(obj, 0);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_12, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0x0f2d4a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // btnCancelLimitsAlarms
            lv_obj_t *obj = lv_btn_create(parent_obj);
            objects.btn_cancel_limits_alarms = obj;
            lv_obj_set_pos(obj, 92, 287);
            lv_obj_set_size(obj, LV_PCT(25), LV_PCT(7));
            lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0x2196f3), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_color(obj, lv_color_hex(0x2196f3), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_outline_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // lblCancelLimitsAlarms
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.lbl_cancel_limits_alarms = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Cancelar");
                }
            }
        }
        {
            // btnSaveLimitsAlarms
            lv_obj_t *obj = lv_btn_create(parent_obj);
            objects.btn_save_limits_alarms = obj;
            lv_obj_set_pos(obj, 247, 287);
            lv_obj_set_size(obj, LV_PCT(25), LV_PCT(7));
            lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 5, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x2196f3), LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // lblSaveLimitsAlarms
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.lbl_save_limits_alarms = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_10, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Guardar");
                }
            }
        }
        {
            // kbLimitsalarms
            lv_obj_t *obj = lv_keyboard_create(parent_obj);
            objects.kb_limitsalarms = obj;
            lv_obj_set_pos(obj, 0, 192);
            lv_obj_set_size(obj, LV_PCT(100), LV_PCT(40));
            lv_obj_add_event_cb(obj, event_handler_cb_limites_alarmas2_kb_limitsalarms, LV_EVENT_ALL, flowState);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
            lv_obj_set_style_align(obj, LV_ALIGN_DEFAULT, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
    }
    
    tick_screen_limites_alarmas2();
}

void tick_screen_limites_alarmas2() {
    void *flowState = getFlowState(0, 8);
    (void)flowState;
    {
        const char *new_val = evalTextProperty(flowState, 6, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.navbar_menu_icon_8);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.navbar_menu_icon_8;
            lv_label_set_text(objects.navbar_menu_icon_8, new_val);
            tick_value_change_obj = NULL;
        }
    }
}

typedef void (*tick_screen_func_t)();
tick_screen_func_t tick_screen_funcs[] = {
    tick_screen_main,
    tick_screen_calibration,
    tick_screen_details_parameters,
    tick_screen_diagnostic,
    tick_screen_history,
    tick_screen_limites_alarmas,
    tick_screen_settings,
    tick_screen_wi_fi_config,
    tick_screen_limites_alarmas2,
};
void tick_screen(int screen_index) {
    if (screen_index >= 0 && screen_index < 9) {
        tick_screen_funcs[screen_index]();
    }
}
void tick_screen_by_id(enum ScreensEnum screenId) {
    tick_screen(screenId - 1);
}

//
// Fonts
//

ext_font_desc_t fonts[] = {
#if LV_FONT_MONTSERRAT_8
    { "MONTSERRAT_8", &lv_font_montserrat_8 },
#endif
#if LV_FONT_MONTSERRAT_10
    { "MONTSERRAT_10", &lv_font_montserrat_10 },
#endif
#if LV_FONT_MONTSERRAT_12
    { "MONTSERRAT_12", &lv_font_montserrat_12 },
#endif
#if LV_FONT_MONTSERRAT_14
    { "MONTSERRAT_14", &lv_font_montserrat_14 },
#endif
#if LV_FONT_MONTSERRAT_16
    { "MONTSERRAT_16", &lv_font_montserrat_16 },
#endif
#if LV_FONT_MONTSERRAT_18
    { "MONTSERRAT_18", &lv_font_montserrat_18 },
#endif
#if LV_FONT_MONTSERRAT_20
    { "MONTSERRAT_20", &lv_font_montserrat_20 },
#endif
#if LV_FONT_MONTSERRAT_22
    { "MONTSERRAT_22", &lv_font_montserrat_22 },
#endif
#if LV_FONT_MONTSERRAT_24
    { "MONTSERRAT_24", &lv_font_montserrat_24 },
#endif
#if LV_FONT_MONTSERRAT_26
    { "MONTSERRAT_26", &lv_font_montserrat_26 },
#endif
#if LV_FONT_MONTSERRAT_28
    { "MONTSERRAT_28", &lv_font_montserrat_28 },
#endif
#if LV_FONT_MONTSERRAT_30
    { "MONTSERRAT_30", &lv_font_montserrat_30 },
#endif
#if LV_FONT_MONTSERRAT_32
    { "MONTSERRAT_32", &lv_font_montserrat_32 },
#endif
#if LV_FONT_MONTSERRAT_34
    { "MONTSERRAT_34", &lv_font_montserrat_34 },
#endif
#if LV_FONT_MONTSERRAT_36
    { "MONTSERRAT_36", &lv_font_montserrat_36 },
#endif
#if LV_FONT_MONTSERRAT_38
    { "MONTSERRAT_38", &lv_font_montserrat_38 },
#endif
#if LV_FONT_MONTSERRAT_40
    { "MONTSERRAT_40", &lv_font_montserrat_40 },
#endif
#if LV_FONT_MONTSERRAT_42
    { "MONTSERRAT_42", &lv_font_montserrat_42 },
#endif
#if LV_FONT_MONTSERRAT_44
    { "MONTSERRAT_44", &lv_font_montserrat_44 },
#endif
#if LV_FONT_MONTSERRAT_46
    { "MONTSERRAT_46", &lv_font_montserrat_46 },
#endif
#if LV_FONT_MONTSERRAT_48
    { "MONTSERRAT_48", &lv_font_montserrat_48 },
#endif
};

//
//
//

void create_screens() {
    
    eez_flow_init_fonts(fonts, sizeof(fonts) / sizeof(ext_font_desc_t));

// Set default LVGL theme
    lv_disp_t *dispp = lv_disp_get_default();
    lv_theme_t *theme = lv_theme_default_init(dispp, lv_palette_main(LV_PALETTE_BLUE), lv_palette_main(LV_PALETTE_RED), false, LV_FONT_DEFAULT);
    lv_disp_set_theme(dispp, theme);
    
    // Initialize screens
    eez_flow_init_screen_names(screen_names, sizeof(screen_names) / sizeof(const char *));
    eez_flow_init_object_names(object_names, sizeof(object_names) / sizeof(const char *));
    
    // Create screens
    create_screen_main();
    create_screen_calibration();
    create_screen_details_parameters();
    create_screen_diagnostic();
    create_screen_history();
    create_screen_limites_alarmas();
    create_screen_settings();
    create_screen_wi_fi_config();
    create_screen_limites_alarmas2();
}