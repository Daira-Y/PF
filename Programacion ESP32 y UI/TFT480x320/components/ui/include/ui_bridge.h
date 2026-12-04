#pragma once

/*
 * Prototipos de la UI generada por EEZ.
 *
 * lvgl_port.c es C y no debe incluir "ui.h" directamente: ese header arrastra
 * "eez-flow.h", que es un header pensado para C++. Con este puente evitamos
 * acoplar el port de LVGL al codigo generado.
 */

#ifdef __cplusplus
extern "C" {
#endif

void ui_init(void);
void ui_tick(void);

#ifdef __cplusplus
}
#endif
