#pragma once

#include "settings_store.h"

#ifdef __cplusplus
extern "C" {
#endif

void i18n_init(void);
app_lang_t i18n_lang(void);
const char *i18n(const char *key);
void i18n_apply_all(void);

#ifdef __cplusplus
}
#endif
