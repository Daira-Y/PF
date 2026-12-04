#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t settings_ui_start(void);
void settings_ui_apply_translations(void);

#ifdef __cplusplus
}
#endif
