#include "i18n.h"

#include <string.h>

#include "lvgl.h"
#include "screens.h"

typedef struct { const char *key; const char *es; const char *en; } entry_t;

/* Claves app */
static const entry_t s_table[] = {
    {"settings.title", "Ajustes generales", "General settings"},
    {"settings.datetime", "Fecha y hora", "Date and time"},
    {"settings.language", "Idioma", "Language"},
    {"settings.language.value", "Espanol", "English"},
    {"settings.night", "Modo nocturno", "Night mode"},
    {"settings.night.off", "Desactivado", "Off"},
    {"settings.night.on", "Activado", "On"},
    {"settings.update", "Actualizacion de datos", "Data update"},
    {"settings.update.value", "Cada", "Every"},
    {"settings.info", "Informacion del equipo", "Device information"},
    {"settings.info.value", "Version y sistema", "Version and system"},
    {"alarm.list", "Reglas", "Rules"},
    {"alarm.new", "Nuevo", "New"},
    {"alarm.reset", "Restaurar", "Reset"},
    {"alarm.save", "Guardar", "Save"},
    {"alarm.cancel", "Cancelar", "Cancel"},
    {"alarm.delete", "Eliminar", "Delete"},
    {"alarm.edit", "Editar", "Edit"},
    {"alarm.enabled", "Activa", "Enabled"},
    {"alarm.condition", "Condicion", "Condition"},
    {"alarm.lower", "Limite inferior", "Lower limit"},
    {"alarm.upper", "Limite superior", "Upper limit"},
    {"alarm.sensor", "Sensor", "Sensor"},
    {"alarm.severity", "Severidad", "Severity"},
    {"alarm.name", "Nombre", "Name"},
    {"alarm.cond.out", "Fuera de rango", "Out of range"},
    {"alarm.cond.above", "Mayor que", "Above"},
    {"alarm.cond.below", "Menor que", "Below"},
    {"alarm.cond.rate", "Cambio brusco", "Rapid change"},
    {"alarm.sev.warn", "Aviso", "Warning"},
    {"alarm.sev.crit", "Critico", "Critical"},
    {"diag.overall", "Estado general", "Overall status"},
    {"diag.memory", "Memoria", "Memory"},
    {"diag.storage", "Almacenamiento", "Storage"},
    {"diag.sensors", "Sensores", "Sensors"},
    {"diag.errors", "Sin errores activos", "No active errors"},
};

/* Textos estaticos generados por EEZ: se traducen sin tocar screens.c */
static const entry_t s_static[] = {
    {"x","Inicio","Home"},
    {"x","Analizador de Agua Farmaceutica","Pharmaceutical Water Analyzer"},
    {"x","Calibracion","Calibration"},
    {"x","Calibracion de sensores","Sensor calibration"},
    {"x","Detalles parametros","Parameter details"},
    {"x","Diagnostico","Diagnostic"},
    {"x","Historial","History"},
    {"x","Limites y alarmas","Limits and alarms"},
    {"x","Ajustes generales","General settings"},
    {"x","Configuracion Wi-Fi","Wi-Fi configuration"},
    {"x","WiFi","WiFi"},
    {"x","OK","OK"},

    {"x","Turbidez","Turbidity"},
    {"x","Conductividad","Conductivity"},
    {"x","Temperatura","Temperature"},
    {"x","pH","pH"}, {"x","TDS","TDS"}, {"x","ORP","ORP"},
    {"x","NTU","NTU"}, {"x","uS/cm","uS/cm"}, {"x","mV","mV"}, {"x","ppm","ppm"},
    {"x","Estado de conexion","Connection status"},
    {"x","Estado de lectura","Reading status"},
    {"x","Estado general","Overall status"},
    {"x","Sistema operativo","System operative"},
    {"x","Memoria","Memory"}, {"x","Wi-Fi","Wi-Fi"}, {"x","Wi-Fi:","Wi-Fi:"},
    {"x","IP actual","Current IP"}, {"x","Ultima transmision","Last transmission"},
    {"x","Transmision de datos","Data transmission"}, {"x","Actualizacion:","Update:"},
    {"x","Conectado","Connected"}, {"x","Conectando...","Connecting..."},
    {"x","Desconectado","Disconnected"}, {"x","Sin conexion","No connection"},
    {"x","Conectar","Connect"}, {"x","Desconectar","Disconnect"},
    {"x","Contrasena","Password"}, {"x","Redes disponibles","Available networks"},
    {"x","Seguridad","Security"}, {"x","Wi-Fi disponible","Wi-Fi available"},
    {"x","Registro local OK","Local record OK"}, {"x","Uso dentro del rango","Within range"},
    {"x","Disponible","Available"}, {"x","Valor actual","Current value"},
    {"x","Sensores","Sensors"}, {"x","Todos respoden","All respond"}, {"x","Todos responden","All respond"},
    {"x","Sin errores activos - Consulte eventos para mas informacion","No active errors - See events for more information"},
    {"x","Sin errores activos","No active errors"},

    {"x","Tendencia","Trend"}, {"x","Mediciones","Measurements"}, {"x","Eventos","Events"},
    {"x","Alarmas","Alarms"}, {"x","Periodo:","Period:"}, {"x","Parametros:","Parameters:"},
    {"x","Exportar / Consultar","Export / Query"}, {"x","Seleccionar Sensor","Select sensor"},

    {"x","Limites configurados","Configured limits"}, {"x","Supervision","Supervision"},
    {"x","Limite inferior","Lower limit"}, {"x","Limite superior","Upper limit"},
    {"x","Condicion de alarma","Alarm condition"}, {"x","Fuera de rango","Out of range"},
    {"x","Guardar","Save"}, {"x","Restablecer","Reset"}, {"x","Sin alarmas","No alarms"},
    {"x","Parametro","Parameter"}, {"x","Sensores:","Sensors:"},

    {"x","Fecha y hora","Date and time"}, {"x","Idioma","Language"},
    {"x","Modo nocturno","Night mode"}, {"x","Desactivado","Off"}, {"x","Activado","On"},
    {"x","Actualizacion de datos","Data update"}, {"x","Cada 1 minuto","Every 1 minute"},
    {"x","Informacion del equipo","Device information"}, {"x","Version y sistema","Version and system"},
    {"x","Espanol","Spanish"},

    {"x","Instrucciones:","Instructions:"}, {"x","Siguiente","Next"},
    {"x","Valida - Actual","Valid - Current"}, {"x","Ultima calibracion: -","Last calibration: -"},
    {"x","No calibrado","Not calibrated"}, {"x","Normal","Normal"},
    {"x","1. Enjuague el electrodo con agua destilada.\n2. Enjuague el electrodo con agua destilada.\n3. Enjuague el electrodo con agua destilada.\n4. Enjuague el electrodo con agua destilada.\n5. Enjuague el electrodo con agua destilada.","1. Rinse electrode with distilled water.\n2. Rinse electrode with distilled water.\n3. Rinse electrode with distilled water.\n4. Rinse electrode with distilled water.\n5. Rinse electrode with distilled water."},
};

void i18n_init(void) { /* settings_store ya cargo el idioma */ }
app_lang_t i18n_lang(void) { return settings_get_lang(); }

const char *i18n(const char *key)
{
    app_lang_t lang = settings_get_lang();
    for (size_t i = 0; i < sizeof(s_table) / sizeof(s_table[0]); i++) {
        if (strcmp(s_table[i].key, key) == 0) return lang == APP_LANG_EN ? s_table[i].en : s_table[i].es;
    }
    return key;
}

static const char *translate(const char *text, app_lang_t lang)
{
    if (!text || !text[0]) return text;
    if (lang == APP_LANG_EN) {
        for (size_t i = 0; i < sizeof(s_static) / sizeof(s_static[0]); i++) {
            if (strcmp(s_static[i].es, text) == 0) return s_static[i].en;
        }
    } else {
        for (size_t i = 0; i < sizeof(s_static) / sizeof(s_static[0]); i++) {
            if (strcmp(s_static[i].en, text) == 0) return s_static[i].es;
        }
    }
    return text;
}

static void apply_lang_tree(lv_obj_t *obj, app_lang_t lang)
{
    if (!obj || !lv_obj_is_valid(obj)) return;
    if (lv_obj_check_type(obj, &lv_label_class)) {
        const char *cur = lv_label_get_text(obj);
        lv_label_set_text(obj, translate(cur, lang));
    }
    uint32_t cnt = lv_obj_get_child_cnt(obj);
    for (uint32_t i = 0; i < cnt; i++) apply_lang_tree(lv_obj_get_child(obj, i), lang);
}

void i18n_apply_all(void)
{
    app_lang_t lang = settings_get_lang();
    lv_obj_t *screens[] = {
        objects.main, objects.calibration, objects.details_parameters,
        objects.diagnostic, objects.history, objects.limites_alarmas,
        objects.settings, objects.wi_fi_config,
    };
    for (size_t i = 0; i < sizeof(screens) / sizeof(screens[0]); i++) {
        if (screens[i]) apply_lang_tree(screens[i], lang);
    }
}
