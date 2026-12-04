#pragma once

/*
 * EEZ Studio genera #include <lvgl/lvgl.h>, pero el componente LVGL de IDF
 * expone el include como "lvgl.h". Este shim evita tener que editar los
 * archivos generados cada vez que se reexporta el proyecto desde EEZ.
 */
#include <lvgl.h>
