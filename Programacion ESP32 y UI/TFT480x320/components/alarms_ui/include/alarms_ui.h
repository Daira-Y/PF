#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t alarms_ui_start(void);
void alarms_ui_refresh(void);

#ifdef __cplusplus
}
#endif
