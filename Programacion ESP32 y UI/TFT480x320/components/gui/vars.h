#ifndef EEZ_LVGL_UI_VARS_H
#define EEZ_LVGL_UI_VARS_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// enum declarations

// Flow global variables

enum FlowGlobalVariables {
    FLOW_GLOBAL_VARIABLE_MENU_OTROS = 0,
    FLOW_GLOBAL_VARIABLE_LBL_TITLE_CALIB = 1,
    FLOW_GLOBAL_VARIABLE_CARD_SELECTED_CALIB = 2,
    FLOW_GLOBAL_VARIABLE_DETAILS_PARAMETERS_SELECTED = 3,
    FLOW_GLOBAL_VARIABLE_DETAILS_PARAMETERS_LBL_UNIT = 4,
    FLOW_GLOBAL_VARIABLE_CARD_SELECTED_LIMITS_ALARMS = 5,
    FLOW_GLOBAL_VARIABLE_LBL_TITLE_LIMITS_ALARMS = 6,
    FLOW_GLOBAL_VARIABLE_WIFI_PASSWORD = 7
};

// Native global variables

#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_VARS_H*/