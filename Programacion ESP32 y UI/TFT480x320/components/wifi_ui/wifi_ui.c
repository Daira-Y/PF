#include "wifi_ui.h"

#include "screens.h"
#include "lvgl.h"

#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_netif_ip_addr.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "nvs.h"

static const char *TAG = "wifi_ui";

#define WIFI_UI_SSID_MAX        32
#define WIFI_UI_PASS_MAX        64
#define WIFI_UI_SCAN_MAX        20
#define WIFI_UI_TIMER_MS        200
#define WIFI_UI_SCAN_PERIOD_MS  15000
#define WIFI_UI_CONNECT_TO_MS   25000
#define WIFI_UI_RETRY_MAX       3
#define WIFI_UI_RETRY_DELAY_MS  1500

#define NVS_NAMESPACE "wifi_ui"
#define WIFI_UI_NAV_COUNT 9
#define WIFI_UI_NAV_TEXT_X 360
#define WIFI_UI_NAV_TEXT_W 70

typedef enum {
    WIFI_UI_OFF = 0,
    WIFI_UI_STARTING,
    WIFI_UI_IDLE,
    WIFI_UI_CONNECTING,
    WIFI_UI_CONNECTED,
    WIFI_UI_FAILED,
    WIFI_UI_DISCONNECTED,
} wifi_ui_state_t;

/* ------------------------------------------------------------------------- */

static bool s_started;
static esp_netif_t *s_netif;
static lv_timer_t *s_timer;

static atomic_int s_state;
static atomic_bool s_scan_done;
static atomic_bool s_scan_running;
static atomic_bool s_force_scan;
static atomic_bool s_retry_pending;
static atomic_bool s_pending_connect;
static atomic_bool s_got_ip;
static atomic_bool s_user_disconnect;
static atomic_int s_retry;
static atomic_int s_last_reason;
static atomic_uint s_retry_at_ms;
static atomic_uint s_connect_started_ms;
static atomic_uint s_pending_since_ms;

/* Accedidos solo desde la tarea de LVGL */
static uint32_t s_last_scan_ms;
static bool s_active_prev;
static wifi_ap_record_t s_aps[WIFI_UI_SCAN_MAX];
static int s_ap_count;
static bool s_selected_valid;
static char s_selected_ssid[WIFI_UI_SSID_MAX + 1];
static wifi_auth_mode_t s_selected_auth;
static char s_last_status[40];
static char s_last_ip[16];
static int s_last_state;
static int s_last_led_state;
static uint32_t s_last_ip_ms;
static char s_hint[40];
static uint32_t s_hint_until_ms;
static bool s_send_custom;

/* Estado real cacheado para pintar segun la red seleccionada */
static char s_send_text[40];
static uint32_t s_send_color;
static char s_last_date[40];

static void refresh_network_panel(void);

/* Widgets de estado en todas las pantallas */
static lv_obj_t *s_nav_leds[WIFI_UI_NAV_COUNT];
static lv_obj_t *s_nav_labels[WIFI_UI_NAV_COUNT];
static lv_obj_t *s_menus[WIFI_UI_NAV_COUNT];
/* Etiquetas "OK" que acompanan a "WiFi" en algunos navbars: se ocultan para
 * que el texto completo ("WiFi OK", "WiFi Error", ...) quepa en una sola. */
static lv_obj_t *s_nav_ok[WIFI_UI_NAV_COUNT];
static lv_obj_t *s_btn_label;
static char s_last_main_text[24];
static char s_last_diag_text[24];
static char s_last_diag_sub[24];

/* Red realmente conectada y credenciales pendientes de guardar */
static char s_connected_ssid[WIFI_UI_SSID_MAX + 1];
static char s_target_ssid[WIFI_UI_SSID_MAX + 1];
static char s_target_pass[WIFI_UI_PASS_MAX + 1];
static char s_save_ssid[WIFI_UI_SSID_MAX + 1];
static char s_save_pass[WIFI_UI_PASS_MAX + 1];
static bool s_pending_save;

/* Credenciales guardadas en NVS */
static bool s_have_saved;
static char s_saved_ssid[WIFI_UI_SSID_MAX + 1];
static char s_saved_pass[WIFI_UI_PASS_MAX + 1];

/* Textos pendientes de aplicar desde otras tareas */
static portMUX_TYPE s_msg_mux = portMUX_INITIALIZER_UNLOCKED;
static char s_pending_send[40];
static bool s_pending_send_valid;
static char s_pending_time[32];
static bool s_pending_time_valid;

/* ------------------------------------------------------------------------- */

static uint32_t now_ms(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000);
}

static lv_color_t color_green(void)
{
    return lv_color_hex(0x16a34a);
}

static lv_color_t color_orange(void)
{
    return lv_color_hex(0xf59e0b);
}

static lv_color_t color_red(void)
{
    return lv_color_hex(0xdc2626);
}

static lv_color_t color_gray(void)
{
    return lv_color_hex(0x6b7280);
}

static lv_color_t state_color(int state)
{
    switch (state) {
    case WIFI_UI_CONNECTED:
        return color_green();
    case WIFI_UI_CONNECTING:
        return color_orange();
    case WIFI_UI_FAILED:
    case WIFI_UI_DISCONNECTED:
        return color_red();
    default:
        return color_gray();
    }
}

static const char *state_text(int state)
{
    switch (state) {
    case WIFI_UI_CONNECTED:    return "Conectado";
    case WIFI_UI_CONNECTING:   return "Conectando...";
    case WIFI_UI_FAILED:       return "Error de conexion";
    case WIFI_UI_DISCONNECTED: return "Desconectado";
    case WIFI_UI_IDLE:         return "Sin conexion";
    case WIFI_UI_STARTING:     return "Iniciando WiFi";
    case WIFI_UI_OFF:
    default:                   return "WiFi no disponible";
    }
}

static const char *navbar_text(int state)
{
    switch (state) {
    case WIFI_UI_CONNECTED:    return "WiFi OK";
    case WIFI_UI_CONNECTING:   return "WiFi...";
    case WIFI_UI_FAILED:       return "WiFi Error";
    case WIFI_UI_DISCONNECTED: return "WiFi Off";
    case WIFI_UI_IDLE:         return "WiFi --";
    case WIFI_UI_STARTING:     return "WiFi...";
    case WIFI_UI_OFF:
    default:                   return "WiFi Error";
    }
}

static bool connected_to_selected(void)
{
    return atomic_load(&s_state) == WIFI_UI_CONNECTED &&
           s_selected_valid &&
           s_connected_ssid[0] != '\0' &&
           strcmp(s_connected_ssid, s_selected_ssid) == 0;
}

static void update_button_label(void)
{
    if (s_btn_label) {
        lv_label_set_text(s_btn_label, connected_to_selected() ? "Desconectar" : "Conectar");
    }
}

static void copy_target_credentials(char *ssid, size_t ssid_size,
                                    char *pass, size_t pass_size)
{
    portENTER_CRITICAL(&s_msg_mux);
    if (ssid && ssid_size) {
        snprintf(ssid, ssid_size, "%s", s_target_ssid);
    }
    if (pass && pass_size) {
        snprintf(pass, pass_size, "%s", s_target_pass);
    }
    portEXIT_CRITICAL(&s_msg_mux);
}

static void set_state(wifi_ui_state_t state)
{
    atomic_store(&s_state, state);
}

static const char *auth_text(wifi_auth_mode_t mode)
{
    switch (mode) {
    case WIFI_AUTH_OPEN:            return "Abierta";
    case WIFI_AUTH_WEP:             return "WEP";
    case WIFI_AUTH_WPA_PSK:         return "WPA";
    case WIFI_AUTH_WPA2_PSK:        return "WPA2";
    case WIFI_AUTH_WPA_WPA2_PSK:    return "WPA/WPA2";
    case WIFI_AUTH_WPA2_ENTERPRISE: return "WPA2 Enterprise";
    case WIFI_AUTH_WPA3_PSK:        return "WPA3";
    case WIFI_AUTH_WPA2_WPA3_PSK:   return "WPA2/WPA3";
    case WIFI_AUTH_WAPI_PSK:        return "WAPI";
    default:                        return "Desconocida";
    }
}

static const char *reason_hint(int reason)
{
    switch (reason) {
    case WIFI_REASON_NO_AP_FOUND:
        return "Red no encontrada";
    case WIFI_REASON_AUTH_FAIL:
    case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_HANDSHAKE_TIMEOUT:
        return "Clave incorrecta";
    default:
        return "Error de conexion";
    }
}

/* ------------------------------------------------------------------------- */
/* NVS                                                                       */
/* ------------------------------------------------------------------------- */

static void load_credentials(void)
{
    nvs_handle_t handle;
    if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle) != ESP_OK) {
        return;
    }

    size_t len = sizeof(s_saved_ssid);
    if (nvs_get_str(handle, "ssid", s_saved_ssid, &len) == ESP_OK && s_saved_ssid[0]) {
        len = sizeof(s_saved_pass);
        if (nvs_get_str(handle, "pass", s_saved_pass, &len) != ESP_OK) {
            s_saved_pass[0] = '\0';
        }
        s_have_saved = true;
        ESP_LOGI(TAG, "Credenciales cargadas para \"%s\"", s_saved_ssid);
    }
    nvs_close(handle);
}

static void save_credentials(const char *ssid, const char *password)
{
    nvs_handle_t handle;
    if (nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle) != ESP_OK) {
        ESP_LOGW(TAG, "No se pudo abrir NVS para guardar credenciales");
        return;
    }

    esp_err_t err = nvs_set_str(handle, "ssid", ssid);
    if (err == ESP_OK) {
        err = nvs_set_str(handle, "pass", password ? password : "");
    }
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }
    nvs_close(handle);

    if (err == ESP_OK) {
        snprintf(s_saved_ssid, sizeof(s_saved_ssid), "%s", ssid);
        snprintf(s_saved_pass, sizeof(s_saved_pass), "%s", password ? password : "");
        s_have_saved = true;
        ESP_LOGI(TAG, "Credenciales guardadas para \"%s\"", ssid);
    } else {
        ESP_LOGW(TAG, "No se pudieron guardar las credenciales: %s", esp_err_to_name(err));
    }
}

static void erase_credentials(void)
{
    nvs_handle_t handle;
    if (nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle) == ESP_OK) {
        nvs_erase_key(handle, "ssid");
        nvs_erase_key(handle, "pass");
        nvs_commit(handle);
        nvs_close(handle);
    }

    s_have_saved = false;
    s_saved_ssid[0] = '\0';
    s_saved_pass[0] = '\0';
    ESP_LOGI(TAG, "Credenciales borradas de NVS");
}

/* ------------------------------------------------------------------------- */
/* Conexion                                                                  */
/* ------------------------------------------------------------------------- */

static void schedule_retry(void)
{
    atomic_store(&s_connect_started_ms, now_ms());
    if (atomic_load(&s_retry) < WIFI_UI_RETRY_MAX) {
        atomic_fetch_add(&s_retry, 1);
        atomic_store(&s_retry_at_ms, now_ms() + WIFI_UI_RETRY_DELAY_MS);
        atomic_store(&s_retry_pending, true);
        set_state(WIFI_UI_CONNECTING);
    } else {
        /* La conexion no ha funcionado: no se guardan las credenciales */
        portENTER_CRITICAL(&s_msg_mux);
        s_pending_save = false;
        portEXIT_CRITICAL(&s_msg_mux);
        set_state(WIFI_UI_FAILED);
    }
}

static void begin_connect(void)
{
    atomic_store(&s_connect_started_ms, now_ms());
    set_state(WIFI_UI_CONNECTING);

    esp_err_t err = esp_wifi_connect();
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "esp_wifi_connect: %s", esp_err_to_name(err));
        schedule_retry();
    }
}

/* ------------------------------------------------------------------------- */
/* Eventos WiFi                                                              */
/* ------------------------------------------------------------------------- */

static void wifi_event_handler(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;

    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        if (s_have_saved) {
            ESP_LOGI(TAG, "Auto-conectando a \"%s\"", s_saved_ssid);
            begin_connect();
        } else {
            set_state(WIFI_UI_IDLE);
        }
        return;
    }

    if (base == WIFI_EVENT && id == WIFI_EVENT_SCAN_DONE) {
        atomic_store(&s_scan_running, false);
        atomic_store(&s_scan_done, true);
        return;
    }

    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        wifi_event_sta_disconnected_t *ev = (wifi_event_sta_disconnected_t *)data;
        atomic_store(&s_got_ip, false);
        atomic_store(&s_last_reason, ev ? ev->reason : 0);
        ESP_LOGW(TAG, "Desconectado, reason=%d", ev ? ev->reason : 0);

        if (atomic_load(&s_user_disconnect)) {
            atomic_store(&s_pending_connect, false);
            set_state(WIFI_UI_DISCONNECTED);
        } else if (atomic_exchange(&s_pending_connect, false)) {
            /* Estabamos cambiando de red: ahora si conectamos a la nueva */
            begin_connect();
        } else {
            schedule_retry();
        }
        return;
    }

    if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *ev = (ip_event_got_ip_t *)data;
        if (ev) {
            ESP_LOGI(TAG, "IP obtenida: " IPSTR, IP2STR(&ev->ip_info.ip));
        }
        atomic_store(&s_got_ip, true);
        atomic_store(&s_retry, 0);
        set_state(WIFI_UI_CONNECTED);
        return;
    }

    if (base == IP_EVENT && id == IP_EVENT_STA_LOST_IP) {
        atomic_store(&s_got_ip, false);
    }
}

/* ------------------------------------------------------------------------- */
/* UI                                                                        */
/* ------------------------------------------------------------------------- */

static lv_obj_t *find_type_recursive(lv_obj_t *obj, const lv_obj_class_t *cls)
{
    if (!obj) {
        return NULL;
    }
    if (lv_obj_check_type(obj, cls)) {
        return obj;
    }
    uint32_t cnt = lv_obj_get_child_cnt(obj);
    for (uint32_t i = 0; i < cnt; i++) {
        lv_obj_t *found = find_type_recursive(lv_obj_get_child(obj, i), cls);
        if (found) {
            return found;
        }
    }
    return NULL;
}

static lv_obj_t *find_led_recursive(lv_obj_t *obj)
{
    if (!obj) {
        return NULL;
    }
    if (lv_obj_check_type(obj, &lv_led_class)) {
        return obj;
    }
    uint32_t cnt = lv_obj_get_child_cnt(obj);
    for (uint32_t i = 0; i < cnt; i++) {
        lv_obj_t *found = find_led_recursive(lv_obj_get_child(obj, i));
        if (found) {
            return found;
        }
    }
    return NULL;
}

static bool screen_active(void)
{
    return objects.wi_fi_config != NULL && lv_scr_act() == objects.wi_fi_config;
}

static bool user_is_typing(void)
{
    if (objects.input_wifi_details_pass &&
        lv_obj_has_state(objects.input_wifi_details_pass, LV_STATE_FOCUSED)) {
        return true;
    }
    if (objects.wifi_keyboard &&
        !lv_obj_has_flag(objects.wifi_keyboard, LV_OBJ_FLAG_HIDDEN)) {
        return true;
    }
    return false;
}

static void show_hint(const char *text, uint32_t duration_ms)
{
    snprintf(s_hint, sizeof(s_hint), "%s", text ? text : "");
    s_hint_until_ms = now_ms() + duration_ms;
}

static void hide_keyboard(void)
{
    if (objects.wifi_keyboard) {
        lv_obj_add_flag(objects.wifi_keyboard, LV_OBJ_FLAG_HIDDEN);
    }
    if (objects.input_wifi_details_pass) {
        lv_obj_clear_state(objects.input_wifi_details_pass, LV_STATE_FOCUSED);
    }
}

static void start_scan(uint32_t now)
{
    wifi_scan_config_t cfg = { 0 };
    cfg.show_hidden = false;

    esp_err_t err = esp_wifi_scan_start(&cfg, false);
    s_last_scan_ms = now;

    if (err == ESP_OK) {
        atomic_store(&s_scan_running, true);
        if (objects.wifi_list && lv_obj_get_child_cnt(objects.wifi_list) == 0) {
            lv_list_add_text(objects.wifi_list, "Buscando redes...");
        }
    } else if (err != ESP_ERR_WIFI_STATE) {
        ESP_LOGW(TAG, "No se pudo escanear: %s", esp_err_to_name(err));
    }
}

static int rssi_cmp(const void *a, const void *b)
{
    const wifi_ap_record_t *ra = (const wifi_ap_record_t *)a;
    const wifi_ap_record_t *rb = (const wifi_ap_record_t *)b;
    return (int)rb->rssi - (int)ra->rssi;
}

static void select_network(int idx);

static void on_network_clicked(lv_event_t *e)
{
    lv_obj_t *btn = lv_event_get_target(e);
    int idx = (int)(intptr_t)lv_obj_get_user_data(btn) - 1;
    select_network(idx);
}

static void rebuild_list(void)
{
    if (!objects.wifi_list) {
        return;
    }

    lv_obj_clean(objects.wifi_list);

    if (s_ap_count == 0) {
        lv_list_add_text(objects.wifi_list, "Sin redes");
        return;
    }

    for (int i = 0; i < s_ap_count; i++) {
        const char *ssid = (const char *)s_aps[i].ssid;
        if (!ssid[0]) {
            continue;
        }

        lv_obj_t *btn = lv_list_add_btn(objects.wifi_list, LV_SYMBOL_WIFI, ssid);
        if (!btn) {
            continue;
        }

        lv_obj_set_user_data(btn, (void *)(intptr_t)(i + 1));
        lv_obj_add_event_cb(btn, on_network_clicked, LV_EVENT_CLICKED, NULL);
        lv_obj_set_style_bg_color(btn, lv_color_hex(0xdbeafe),
                                  LV_PART_MAIN | LV_STATE_CHECKED);
        lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_CHECKED);

        if (s_selected_valid && strcmp(ssid, s_selected_ssid) == 0) {
            lv_obj_add_state(btn, LV_STATE_CHECKED);
        }
    }
}

static void select_network(int idx)
{
    if (idx < 0 || idx >= s_ap_count) {
        return;
    }

    char previous_ssid[WIFI_UI_SSID_MAX + 1];
    snprintf(previous_ssid, sizeof(previous_ssid), "%s", s_selected_ssid);

    snprintf(s_selected_ssid, sizeof(s_selected_ssid), "%s", (const char *)s_aps[idx].ssid);
    s_selected_auth = s_aps[idx].authmode;
    s_selected_valid = s_selected_ssid[0] != '\0';

    if (!s_selected_valid) {
        return;
    }

    if (objects.wifi_details_title) {
        lv_label_set_text(objects.wifi_details_title, s_selected_ssid);
    }
    if (objects.wifi_details_segu_answer) {
        lv_label_set_text(objects.wifi_details_segu_answer, auth_text(s_selected_auth));
    }
    /* La clave guardada no se vuelca en el textarea: se usa en silencio al
     * pulsar Conectar. Si cambia la red, se limpia lo que hubiera escrito. */
    if (objects.input_wifi_details_pass &&
        strcmp(previous_ssid, s_selected_ssid) != 0) {
        lv_textarea_set_text(objects.input_wifi_details_pass, "");
    }

    update_button_label();
    refresh_network_panel();

    /* Marca la red seleccionada en la lista */
    if (objects.wifi_list) {
        uint32_t cnt = lv_obj_get_child_cnt(objects.wifi_list);
        for (uint32_t i = 0; i < cnt; i++) {
            lv_obj_t *child = lv_obj_get_child(objects.wifi_list, i);
            int child_idx = (int)(intptr_t)lv_obj_get_user_data(child) - 1;
            if (child_idx == idx) {
                lv_obj_add_state(child, LV_STATE_CHECKED);
            } else if (child_idx >= 0) {
                lv_obj_clear_state(child, LV_STATE_CHECKED);
            }
        }
    }

    ESP_LOGI(TAG, "Red seleccionada: %s (%s)", s_selected_ssid,
             auth_text(s_selected_auth));
}

static void on_connect_clicked(lv_event_t *e)
{
    (void)e;

    if (connected_to_selected()) {
        ESP_LOGI(TAG, "Desconectar pulsado: se borran las credenciales");
        hide_keyboard();
        wifi_ui_forget();
        s_connected_ssid[0] = '\0';
        if (objects.input_wifi_details_pass) {
            lv_textarea_set_text(objects.input_wifi_details_pass, "");
        }
        update_button_label();
        return;
    }

    if (!s_selected_valid) {
        ESP_LOGW(TAG, "Conectar pulsado sin red seleccionada");
        show_hint("Selecciona una red", 3000);
        return;
    }

    const char *pass = "";
    if (objects.input_wifi_details_pass) {
        const char *txt = lv_textarea_get_text(objects.input_wifi_details_pass);
        if (txt) {
            pass = txt;
        }
    }

    size_t pass_len = strlen(pass);

    /* Si no se ha escrito nada y hay credenciales guardadas para esta misma
     * red, se reutilizan sin mostrarlas en el textarea. */
    if (pass_len == 0 && s_have_saved &&
        strcmp(s_saved_ssid, s_selected_ssid) == 0) {
        pass = s_saved_pass;
        pass_len = strlen(pass);
    }

    ESP_LOGI(TAG, "Conectar pulsado: red=\"%s\" pass_len=%u",
             s_selected_ssid, (unsigned)pass_len);

    if (s_selected_auth != WIFI_AUTH_OPEN) {
        if (pass_len < 8) {
            ESP_LOGW(TAG, "Clave demasiado corta");
            show_hint("Clave de 8+ caracteres", 4000);
            return;
        }
        if (pass_len > WIFI_UI_PASS_MAX) {
            ESP_LOGW(TAG, "Clave demasiado larga");
            show_hint("Clave demasiado larga", 4000);
            return;
        }
    }

    hide_keyboard();
    s_hint[0] = '\0';

    esp_err_t err = wifi_ui_connect(s_selected_ssid,
                                    s_selected_auth == WIFI_AUTH_OPEN ? "" : pass);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "No se pudo conectar: %s", esp_err_to_name(err));
        show_hint("No se pudo iniciar", 4000);
    }
}

static void apply_pending_texts(void)
{
    char buf[40];
    bool have_send = false;
    bool have_time = false;

    portENTER_CRITICAL(&s_msg_mux);
    if (s_pending_send_valid) {
        memcpy(buf, s_pending_send, sizeof(buf));
        s_pending_send_valid = false;
        have_send = true;
    }
    portEXIT_CRITICAL(&s_msg_mux);

    if (have_send) {
        uint32_t color = 0x16a34a; /* verde */
        if (strstr(buf, "Error")) {
            color = 0xdc2626;
        } else if (strstr(buf, "Enviando")) {
            color = 0xf59e0b;
        } else if (strstr(buf, "Sin")) {
            color = 0x6b7280;
        }
        snprintf(s_send_text, sizeof(s_send_text), "%s", buf);
        s_send_color = color;
        s_send_custom = true;
        refresh_network_panel();
    }

    portENTER_CRITICAL(&s_msg_mux);
    if (s_pending_time_valid) {
        snprintf(buf, sizeof(buf), "%s", s_pending_time);
        s_pending_time_valid = false;
        have_time = true;
    }
    portEXIT_CRITICAL(&s_msg_mux);

    if (have_time) {
        memcpy(s_last_date, buf, sizeof(s_last_date) - 1);
        s_last_date[sizeof(s_last_date) - 1] = '\0';
        refresh_network_panel();
    }
}

static void process_scan_done(void)
{
    if (!atomic_exchange(&s_scan_done, false)) {
        return;
    }

    uint16_t num = 0;
    esp_wifi_scan_get_ap_num(&num);

    uint16_t count = num > WIFI_UI_SCAN_MAX ? WIFI_UI_SCAN_MAX : num;
    if (count > 0) {
        esp_err_t err = esp_wifi_scan_get_ap_records(&count, s_aps);
        if (err != ESP_OK) {
            ESP_LOGW(TAG, "get_ap_records: %s", esp_err_to_name(err));
            count = 0;
        }
    }

    if (count == 0) {
        /* Al conectar se aborta el escaneo en curso y llega un SCAN_DONE
         * vacio. No borramos la lista para no mostrar "Sin redes" justo
         * cuando el usuario acaba de pulsar Conectar. */
        if (s_ap_count > 0) {
            ESP_LOGI(TAG, "Escaneo sin resultados; se conserva la lista anterior");
            return;
        }
        s_ap_count = 0;
        rebuild_list();
        return;
    }

    /* Ordena de mas fuerte a mas debil */
    if (count > 1) {
        qsort(s_aps, count, sizeof(s_aps[0]), rssi_cmp);
    }

    /* Elimina SSID duplicados y redes ocultas, conservando la senal mas alta */
    int out = 0;
    for (int i = 0; i < count; i++) {
        if (s_aps[i].ssid[0] == '\0') {
            continue;
        }
        bool dup = false;
        for (int j = 0; j < out; j++) {
            if (strcmp((const char *)s_aps[j].ssid, (const char *)s_aps[i].ssid) == 0) {
                dup = true;
                break;
            }
        }
        if (!dup) {
            if (out != i) {
                s_aps[out] = s_aps[i];
            }
            out++;
        }
    }
    s_ap_count = out;

    ESP_LOGI(TAG, "Escaneo: %d redes visibles", s_ap_count);
    rebuild_list();

    /* Si aun no hay seleccion, intenta seleccionar la red guardada */
    if (!s_selected_valid && s_have_saved) {
        for (int i = 0; i < s_ap_count; i++) {
            if (strcmp((const char *)s_aps[i].ssid, s_saved_ssid) == 0) {
                select_network(i);
                break;
            }
        }
    }
}

static void process_pending_connect(uint32_t now)
{
    if (!atomic_load(&s_pending_connect)) {
        return;
    }
    if ((uint32_t)(now - atomic_load(&s_pending_since_ms)) < 2000) {
        return;
    }

    atomic_store(&s_pending_connect, false);
    ESP_LOGW(TAG, "Sin evento de desconexion, conectando igualmente");
    begin_connect();
}

static void process_retry(uint32_t now)
{
    if (!atomic_load(&s_retry_pending)) {
        return;
    }
    if ((int32_t)(now - atomic_load(&s_retry_at_ms)) < 0) {
        return;
    }

    atomic_store(&s_retry_pending, false);
    ESP_LOGI(TAG, "Reintento de conexion (%d/%d)",
             atomic_load(&s_retry), WIFI_UI_RETRY_MAX);
    begin_connect();
}

static void process_connect_timeout(uint32_t now)
{
    if (atomic_load(&s_state) != WIFI_UI_CONNECTING) {
        return;
    }
    if (atomic_load(&s_retry_pending) || atomic_load(&s_pending_connect)) {
        return;
    }
    if ((uint32_t)(now - atomic_load(&s_connect_started_ms)) < WIFI_UI_CONNECT_TO_MS) {
        return;
    }

    ESP_LOGW(TAG, "Tiempo de conexion agotado");
    atomic_store(&s_connect_started_ms, now);
    atomic_store(&s_retry_pending, false);
    atomic_store(&s_pending_connect, false);
    /* Evita que el evento de desconexion lance otro intento automatico */
    atomic_store(&s_user_disconnect, true);
    portENTER_CRITICAL(&s_msg_mux);
    s_pending_save = false;
    portEXIT_CRITICAL(&s_msg_mux);
    set_state(WIFI_UI_FAILED);
    esp_wifi_disconnect();
}

static void get_ip_string(char *buf, size_t buf_size)
{
    if (!buf || buf_size == 0) return;
    snprintf(buf, buf_size, "--");
    if (atomic_load(&s_state) != WIFI_UI_CONNECTED || !s_netif) return;
    esp_netif_ip_info_t info;
    if (esp_netif_get_ip_info(s_netif, &info) == ESP_OK && info.ip.addr != 0) {
        esp_ip4addr_ntoa(&info.ip, buf, (int)buf_size);
    }
}

static void refresh_network_panel(void)
{
    int state = atomic_load(&s_state);
    uint32_t now = now_ms();
    bool hint = s_hint[0] != '\0' && (int32_t)(now - s_hint_until_ms) < 0;

    bool selected_connected = connected_to_selected();
    bool target_selected = s_selected_valid &&
                           s_target_ssid[0] != '\0' &&
                           strcmp(s_target_ssid, s_selected_ssid) == 0;

    const char *conn_text;
    uint32_t conn_color;

    if (hint) {
        conn_text = s_hint;
        conn_color = 0xf59e0b;
    } else if (selected_connected) {
        conn_text = "Conectado";
        conn_color = 0x16a34a;
    } else if (state == WIFI_UI_CONNECTING && target_selected) {
        conn_text = "Conectando...";
        conn_color = 0xf59e0b;
    } else if (state == WIFI_UI_FAILED && target_selected) {
        conn_text = "Error de conexion";
        conn_color = 0xdc2626;
    } else {
        conn_text = "No conectado";
        conn_color = 0x6b7280;
    }

    if (objects.conecction_state_wifi) {
        lv_label_set_text(objects.conecction_state_wifi, conn_text);
        lv_obj_set_style_text_color(objects.conecction_state_wifi, lv_color_hex(conn_color),
                                    LV_PART_MAIN | LV_STATE_DEFAULT);
        snprintf(s_last_status, sizeof(s_last_status), "%s", conn_text);
    }

    /* IP solo real si la red seleccionada es la que esta conectada */
    char ip[16];
    if (selected_connected) get_ip_string(ip, sizeof(ip));
    else snprintf(ip, sizeof(ip), "--");
    if (objects.ip_direction_wifi) lv_label_set_text(objects.ip_direction_wifi, ip);

    /* transmision solo se atribuye a la red conectada seleccionada */
    const char *send_text;
    uint32_t send_color;
    const char *last_date;
    if (selected_connected) {
        send_text = s_send_text[0] ? s_send_text : "Sin conexion";
        send_color = s_send_text[0] ? s_send_color : 0x6b7280;
        last_date = s_last_date[0] ? s_last_date : "--";
    } else {
        send_text = "Sin conexion";
        send_color = 0x6b7280;
        last_date = "--";
    }
    if (objects.send_dates_state) {
        lv_label_set_text(objects.send_dates_state, send_text);
        lv_obj_set_style_text_color(objects.send_dates_state, lv_color_hex(send_color),
                                    LV_PART_MAIN | LV_STATE_DEFAULT);
    }
    if (objects.lastdate_sendinfo_wifi) lv_label_set_text(objects.lastdate_sendinfo_wifi, last_date);
}

static void render_state(uint32_t now)
{
    (void)now;
    refresh_network_panel();
}
static void update_menu_icons(void)
{
    bool on_main = objects.main && lv_scr_act() == objects.main;
    const char *symbol = on_main ? LV_SYMBOL_BARS : LV_SYMBOL_LEFT;

    for (int i = 0; i < WIFI_UI_NAV_COUNT; i++) {
        lv_obj_t *menu = s_menus[i];
        if (!menu) continue;

        lv_menu_set_mode_root_back_btn(menu, LV_MENU_ROOT_BACK_BTN_ENABLED);
        lv_obj_set_size(menu, 32, 32);
        lv_obj_set_pos(menu, 4, 0);
        lv_obj_set_style_pad_all(menu, 2, LV_PART_MAIN | LV_STATE_DEFAULT);

        lv_obj_t *back = lv_menu_get_main_header_back_btn(menu);
        if (back) {
            lv_obj_set_size(back, 24, 24);
            lv_obj_center(back);
            lv_obj_t *label = lv_obj_get_child(back, 0);
            if (label && lv_obj_check_type(label, &lv_label_class)) {
                lv_label_set_text(label, symbol);
                lv_obj_set_style_text_font(label, &lv_font_montserrat_14,
                                           LV_PART_MAIN | LV_STATE_DEFAULT);
                lv_obj_set_style_text_color(label, lv_color_hex(0xffffff),
                                            LV_PART_MAIN | LV_STATE_DEFAULT);
            }
        }
    }
}

static void render_navbars(int state)
{
    update_menu_icons();
    if (state == s_last_led_state) {
        return;
    }

    lv_color_t color = state_color(state);
    const char *text = navbar_text(state);

    for (int i = 0; i < WIFI_UI_NAV_COUNT; i++) {
        if (s_nav_leds[i]) {
            lv_led_set_color(s_nav_leds[i], color);
            lv_led_set_brightness(s_nav_leds[i], 255);
        }
        if (s_nav_labels[i]) {
            lv_label_set_text(s_nav_labels[i], text);
            lv_obj_set_style_text_color(s_nav_labels[i], color,
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        }
    }
    s_last_led_state = state;
}

static void render_main_diag(int state, bool force)
{
    const char *text = state_text(state);
    lv_color_t color = state_color(state);

    if (objects.text_sensor_cs_wifi1 &&
        (force || strcmp(text, s_last_main_text) != 0)) {
        lv_label_set_text(objects.text_sensor_cs_wifi1, text);
        lv_obj_set_style_text_color(objects.text_sensor_cs_wifi1, color,
                                    LV_PART_MAIN | LV_STATE_DEFAULT);
        snprintf(s_last_main_text, sizeof(s_last_main_text), "%s", text);
    }

    if (objects.card_medition_13 &&
        (force || strcmp(text, s_last_diag_text) != 0)) {
        lv_label_set_text(objects.card_medition_13, text);
        lv_obj_set_style_text_color(objects.card_medition_13, color,
                                    LV_PART_MAIN | LV_STATE_DEFAULT);
        snprintf(s_last_diag_text, sizeof(s_last_diag_text), "%s", text);
    }
}

static void render_ip(uint32_t now, bool force)
{
    if (!force && (uint32_t)(now - s_last_ip_ms) < 1000) {
        return;
    }
    s_last_ip_ms = now;

    char buf[16] = "--";
    bool connected = atomic_load(&s_state) == WIFI_UI_CONNECTED;
    if (connected) {
        get_ip_string(buf, sizeof(buf));
    }

    refresh_network_panel();

    if (objects.card_unit_9) {
        char sub[24];
        if (connected && strcmp(buf, "--") != 0) {
            snprintf(sub, sizeof(sub), "IP %s", buf);
        } else {
            snprintf(sub, sizeof(sub), "Wi-Fi disponible");
        }
        if (force || strcmp(sub, s_last_diag_sub) != 0) {
            lv_label_set_text(objects.card_unit_9, sub);
            lv_obj_set_style_text_color(objects.card_unit_9,
                                        connected && strcmp(buf, "--") != 0
                                            ? color_green() : color_gray(),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
            snprintf(s_last_diag_sub, sizeof(s_last_diag_sub), "%s", sub);
        }
    }
}
static void render_send_state(int state, bool state_changed)
{
    if (s_send_custom || !state_changed) {
        return;
    }

    const char *text;
    uint32_t color;
    if (state == WIFI_UI_CONNECTED) {
        text = "Listo";
        color = 0x16a34a;
    } else if (state == WIFI_UI_FAILED) {
        text = "Error";
        color = 0xdc2626;
    } else {
        text = "Sin conexion";
        color = 0x6b7280;
    }

    snprintf(s_send_text, sizeof(s_send_text), "%s", text);
    s_send_color = color;
    refresh_network_panel();
}
static void handle_connected_state(void)
{
    wifi_ap_record_t ap;
    if (esp_wifi_sta_get_ap_info(&ap) == ESP_OK) {
        snprintf(s_connected_ssid, sizeof(s_connected_ssid), "%s",
                 (const char *)ap.ssid);
        if (!s_selected_valid) {
            snprintf(s_selected_ssid, sizeof(s_selected_ssid), "%s",
                     (const char *)ap.ssid);
            s_selected_auth = ap.authmode;
            s_selected_valid = s_selected_ssid[0] != '\0';
            if (objects.wifi_details_title) {
                lv_label_set_text(objects.wifi_details_title, s_selected_ssid);
            }
            if (objects.wifi_details_segu_answer) {
                lv_label_set_text(objects.wifi_details_segu_answer,
                                  auth_text(s_selected_auth));
            }
        }
    } else {
        copy_target_credentials(s_connected_ssid, sizeof(s_connected_ssid), NULL, 0);
    }

    /* Solo se limpia la clave si la red conectada es la que el usuario tiene
     * seleccionada; si el auto-conexion ha ido a otra red, se respeta lo que
     * el usuario estuviera escribiendo. */
    bool same_as_selected = s_selected_valid &&
                            s_connected_ssid[0] != '\0' &&
                            strcmp(s_connected_ssid, s_selected_ssid) == 0;
    if (same_as_selected) {
        if (objects.input_wifi_details_pass) {
            lv_textarea_set_text(objects.input_wifi_details_pass, "");
        }
        hide_keyboard();
    }

    /* Guarda las credenciales solo cuando la conexion ha funcionado */
    bool save = false;
    char ssid[WIFI_UI_SSID_MAX + 1];
    char pass[WIFI_UI_PASS_MAX + 1];
    portENTER_CRITICAL(&s_msg_mux);
    if (s_pending_save) {
        snprintf(ssid, sizeof(ssid), "%s", s_save_ssid);
        snprintf(pass, sizeof(pass), "%s", s_save_pass);
        s_pending_save = false;
        save = true;
    }
    portEXIT_CRITICAL(&s_msg_mux);

    if (save) {
        save_credentials(ssid, pass);
    }

    refresh_network_panel();
}

static void ui_timer_cb(lv_timer_t *timer)
{
    (void)timer;

    if (!objects.wi_fi_config) {
        return;
    }

    uint32_t now = now_ms();
    int state = atomic_load(&s_state);
    bool state_changed = state != s_last_state;

    apply_pending_texts();
    process_scan_done();
    process_pending_connect(now);
    process_retry(now);
    process_connect_timeout(now);

    bool active = screen_active();
    if (active && !s_active_prev) {
        /* Al entrar a la pantalla WiFi se escanea de inmediato */
        ESP_LOGI(TAG, "Pantalla WiFi activa");
        atomic_store(&s_force_scan, true);
    }
    s_active_prev = active;

    if (active &&
        (atomic_load(&s_force_scan) ||
         (uint32_t)(now - s_last_scan_ms) >= WIFI_UI_SCAN_PERIOD_MS) &&
        !atomic_load(&s_scan_running) &&
        !user_is_typing() &&
        state != WIFI_UI_CONNECTING &&
        state != WIFI_UI_STARTING &&
        state != WIFI_UI_OFF) {
        atomic_store(&s_force_scan, false);
        start_scan(now);
    }

    if (state_changed) {
        if (state == WIFI_UI_FAILED) {
            show_hint(reason_hint(atomic_load(&s_last_reason)), 5000);
        }
        if (state == WIFI_UI_CONNECTED) {
            handle_connected_state();
        } else if (state == WIFI_UI_DISCONNECTED ||
                   state == WIFI_UI_FAILED ||
                   state == WIFI_UI_IDLE ||
                   state == WIFI_UI_OFF) {
            s_connected_ssid[0] = '\0';
        }
        update_button_label();
        render_send_state(state, true);
        s_last_state = state;
    }

    render_state(now);
    render_navbars(state);
    render_main_diag(state, state_changed);
    render_ip(now, state_changed);
}

/* ------------------------------------------------------------------------- */
/* API publica                                                               */
/* ------------------------------------------------------------------------- */

esp_err_t wifi_ui_start(void)
{
    if (s_started) {
        return ESP_OK;
    }

    if (!objects.wi_fi_config || !objects.btn_wifi_details || !objects.wifi_list) {
        ESP_LOGE(TAG, "La pantalla WiFi aun no existe");
        return ESP_ERR_INVALID_STATE;
    }

    load_credentials();

    /* Etiquetas iniciales */
    if (objects.wifi_details_title) {
        lv_label_set_text(objects.wifi_details_title,
                          s_have_saved ? s_saved_ssid : "Selecciona una red");
    }
    if (objects.wifi_details_segu_answer) {
        lv_label_set_text(objects.wifi_details_segu_answer, "--");
    }
    if (objects.input_wifi_details_pass) {
        lv_textarea_set_text(objects.input_wifi_details_pass, "");
    }
    if (objects.ip_direction_wifi) {
        lv_label_set_text(objects.ip_direction_wifi, "--");
    }
    if (objects.lastdate_sendinfo_wifi) {
        lv_label_set_text(objects.lastdate_sendinfo_wifi, "--");
    }
    if (objects.send_dates_state) {
        lv_label_set_text(objects.send_dates_state, "Sin conexion");
        lv_obj_set_style_text_color(objects.send_dates_state, color_gray(),
                                    LV_PART_MAIN | LV_STATE_DEFAULT);
    }
    if (objects.conecction_state_wifi) {
        lv_label_set_text(objects.conecction_state_wifi, "Iniciando WiFi");
        lv_obj_set_style_text_color(objects.conecction_state_wifi, color_gray(),
                                    LV_PART_MAIN | LV_STATE_DEFAULT);
    }
    s_last_status[0] = '\0';
    s_last_ip[0] = '\0';
    s_last_state = -1;
    s_last_led_state = -1;

    s_last_main_text[0] = '\0';
    s_last_diag_text[0] = '\0';
    s_last_diag_sub[0] = '\0';
    s_connected_ssid[0] = '\0';
    s_target_ssid[0] = '\0';
    s_target_pass[0] = '\0';
    s_pending_save = false;
    if (s_have_saved) {
        snprintf(s_target_ssid, sizeof(s_target_ssid), "%s", s_saved_ssid);
        snprintf(s_target_pass, sizeof(s_target_pass), "%s", s_saved_pass);
    }

    /* Widgets de estado WiFi en todas las pantallas.
     * No cablear por objN: EEZ puede renumerar. Buscar el lv_led dentro
     * de cada navbar. obj26 en Diagnostic pertenece a "Estado general". */
    s_nav_leds[0] = find_led_recursive(objects.nav_bar);
    s_nav_leds[1] = find_led_recursive(objects.nav_bar_1);
    s_nav_leds[2] = find_led_recursive(objects.nav_bar_3);
    s_nav_leds[3] = find_led_recursive(objects.nav_bar_6);
    s_nav_leds[4] = find_led_recursive(objects.nav_bar_5);
    s_nav_leds[5] = find_led_recursive(objects.nav_bar_4);
    s_nav_leds[6] = find_led_recursive(objects.nav_bar_7);
    s_nav_leds[7] = find_led_recursive(objects.nav_bar_2);
    s_nav_leds[8] = find_led_recursive(objects.nav_bar_8);

    s_menus[0] = find_type_recursive(objects.nav_bar, &lv_menu_class);
    s_menus[1] = find_type_recursive(objects.nav_bar_1, &lv_menu_class);
    s_menus[2] = find_type_recursive(objects.nav_bar_3, &lv_menu_class);
    s_menus[3] = find_type_recursive(objects.nav_bar_6, &lv_menu_class);
    s_menus[4] = find_type_recursive(objects.nav_bar_5, &lv_menu_class);
    s_menus[5] = find_type_recursive(objects.nav_bar_4, &lv_menu_class);
    s_menus[6] = find_type_recursive(objects.nav_bar_7, &lv_menu_class);
    s_menus[7] = find_type_recursive(objects.nav_bar_2, &lv_menu_class);
    s_menus[8] = find_type_recursive(objects.nav_bar_8, &lv_menu_class);

    /* El menu invisible generado por EEZ en WiFi puede emitir CLICKED y
     * rebotar a Main. No dependemos de su numero objN; lo localizamos por tipo. */
    lv_obj_t *wifi_menu = find_type_recursive(objects.nav_bar_2, &lv_menu_class);
    if (wifi_menu) {
        lv_obj_clear_flag(wifi_menu, LV_OBJ_FLAG_CLICKABLE);
    }

    s_nav_labels[0] = objects.navbar_state_text_1;
    s_nav_labels[1] = objects.navbar_state_text_3;
    s_nav_labels[2] = objects.navbar_state_text_7;
    s_nav_labels[3] = objects.navbar_state_text_11;
    s_nav_labels[4] = objects.navbar_state_text_10;
    s_nav_labels[5] = objects.navbar_state_text_9;
    s_nav_labels[6] = objects.navbar_state_text_12;
    s_nav_labels[7] = objects.navbar_state_text_5;
    s_nav_labels[8] = objects.navbar_state_text_13;

    /* En main, calibration, details_parameters y wi_fi_config el texto "WiFi"
     * iba seguido de una etiqueta "OK" independiente. Ahora el estado completo
     * se escribe en la etiqueta WiFi, asi que se oculta la "OK" sobrante. */
    s_nav_ok[0] = objects.navbar_state_text;
    s_nav_ok[1] = objects.navbar_state_text_2;
    s_nav_ok[2] = objects.navbar_state_text_6;
    s_nav_ok[3] = NULL;
    s_nav_ok[4] = NULL;
    s_nav_ok[5] = NULL;
    s_nav_ok[6] = NULL;
    s_nav_ok[7] = objects.navbar_state_text_4;
    s_nav_ok[8] = NULL;

    /* El texto "WiFi Error" necesita un poco mas de sitio en el navbar.
     * Se fija la misma posicion y ancho en todas las pantallas y se alinea a
     * la derecha para que nunca invada la hora. */
    for (int i = 0; i < WIFI_UI_NAV_COUNT; i++) {
        /* LED y texto nunca se superponen: LED a la izquierda, texto a su derecha */
        if (s_nav_leds[i]) {
            lv_obj_set_pos(s_nav_leds[i], 345, 12);
            lv_obj_set_size(s_nav_leds[i], 8, 8);
        }
        if (s_nav_labels[i]) {
            lv_obj_set_style_text_font(s_nav_labels[i], &lv_font_montserrat_10,
                                       LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_x(s_nav_labels[i], WIFI_UI_NAV_TEXT_X);
            lv_obj_set_width(s_nav_labels[i], WIFI_UI_NAV_TEXT_W);
            lv_obj_set_style_text_align(s_nav_labels[i], LV_TEXT_ALIGN_LEFT,
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        if (s_nav_ok[i]) {
            lv_obj_add_flag(s_nav_ok[i], LV_OBJ_FLAG_HIDDEN);
        }
    }

    s_btn_label = objects.btn_wifi_details
                      ? lv_obj_get_child(objects.btn_wifi_details, 0)
                      : NULL;
    update_button_label();

    /* Callback propio del boton Conectar (EEZ no le asigno ninguno) */
    lv_obj_add_event_cb(objects.btn_wifi_details, on_connect_clicked,
                        LV_EVENT_CLICKED, NULL);

    esp_err_t err = esp_netif_init();
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        ESP_LOGE(TAG, "esp_netif_init: %s", esp_err_to_name(err));
        set_state(WIFI_UI_OFF);
    } else {
        err = esp_event_loop_create_default();
        if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
            ESP_LOGE(TAG, "esp_event_loop_create_default: %s", esp_err_to_name(err));
            set_state(WIFI_UI_OFF);
        } else {
            err = ESP_OK;
        }
    }

    if (err == ESP_OK) {
        s_netif = esp_netif_create_default_wifi_sta();
        if (!s_netif) {
            ESP_LOGE(TAG, "No se pudo crear el netif STA");
            err = ESP_FAIL;
        }
    }

    if (err == ESP_OK) {
        wifi_init_config_t init_cfg = WIFI_INIT_CONFIG_DEFAULT();
        err = esp_wifi_init(&init_cfg);
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "esp_wifi_init: %s", esp_err_to_name(err));
        }
    }

    if (err == ESP_OK) {
        err = esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                                  wifi_event_handler, NULL, NULL);
        if (err == ESP_OK) {
            err = esp_event_handler_instance_register(IP_EVENT, ESP_EVENT_ANY_ID,
                                                      wifi_event_handler, NULL, NULL);
        }
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Registro de eventos: %s", esp_err_to_name(err));
        }
    }

    if (err == ESP_OK) {
        err = esp_wifi_set_storage(WIFI_STORAGE_RAM);
        if (err == ESP_OK) {
            err = esp_wifi_set_mode(WIFI_MODE_STA);
        }
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Configuracion STA: %s", esp_err_to_name(err));
        }
    }

    if (err == ESP_OK && s_have_saved) {
        wifi_config_t cfg = { 0 };
        size_t n = strlen(s_saved_ssid);
        if (n > sizeof(cfg.sta.ssid)) {
            n = sizeof(cfg.sta.ssid);
        }
        memcpy(cfg.sta.ssid, s_saved_ssid, n);

        n = strlen(s_saved_pass);
        if (n > sizeof(cfg.sta.password)) {
            n = sizeof(cfg.sta.password);
        }
        memcpy(cfg.sta.password, s_saved_pass, n);

        cfg.sta.threshold.authmode = WIFI_AUTH_OPEN;
        cfg.sta.pmf_cfg.capable = true;
        cfg.sta.pmf_cfg.required = false;

        esp_err_t cfg_err = esp_wifi_set_config(WIFI_IF_STA, &cfg);
        if (cfg_err != ESP_OK) {
            ESP_LOGW(TAG, "esp_wifi_set_config: %s", esp_err_to_name(cfg_err));
        }
    }

    if (err == ESP_OK) {
        set_state(WIFI_UI_STARTING);
        err = esp_wifi_start();
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "esp_wifi_start: %s", esp_err_to_name(err));
            set_state(WIFI_UI_OFF);
        }
    }

    if (err != ESP_OK) {
        set_state(WIFI_UI_OFF);
    }

    s_timer = lv_timer_create(ui_timer_cb, WIFI_UI_TIMER_MS, NULL);
    if (!s_timer) {
        ESP_LOGE(TAG, "No se pudo crear el timer de la UI WiFi");
    }

    s_started = true;
    ESP_LOGI(TAG, "WiFi UI lista (estado=%s)",
             err == ESP_OK ? "ok" : esp_err_to_name(err));
    return err;
}

void wifi_ui_scan(void)
{
    atomic_store(&s_force_scan, true);
}

esp_err_t wifi_ui_connect(const char *ssid, const char *password)
{
    if (!ssid || !ssid[0]) {
        return ESP_ERR_INVALID_ARG;
    }

    wifi_config_t cfg = { 0 };
    size_t n = strlen(ssid);
    if (n > sizeof(cfg.sta.ssid)) {
        n = sizeof(cfg.sta.ssid);
    }
    memcpy(cfg.sta.ssid, ssid, n);

    char passbuf[WIFI_UI_PASS_MAX + 1] = { 0 };
    if (password && password[0]) {
        snprintf(passbuf, sizeof(passbuf), "%s", password);
        n = strlen(passbuf);
        memcpy(cfg.sta.password, passbuf, n);
    }

    cfg.sta.threshold.authmode = WIFI_AUTH_OPEN;
    cfg.sta.pmf_cfg.capable = true;
    cfg.sta.pmf_cfg.required = false;

    esp_err_t err = esp_wifi_set_config(WIFI_IF_STA, &cfg);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_wifi_set_config: %s", esp_err_to_name(err));
        return err;
    }

    /* Se guardaran en NVS solo si la conexion termina bien */
    portENTER_CRITICAL(&s_msg_mux);
    snprintf(s_target_ssid, sizeof(s_target_ssid), "%s", ssid);
    snprintf(s_target_pass, sizeof(s_target_pass), "%s", passbuf);
    snprintf(s_save_ssid, sizeof(s_save_ssid), "%s", ssid);
    snprintf(s_save_pass, sizeof(s_save_pass), "%s", passbuf);
    s_pending_save = true;
    portEXIT_CRITICAL(&s_msg_mux);

    int prev_state = atomic_load(&s_state);

    atomic_store(&s_user_disconnect, false);
    atomic_store(&s_retry, 0);
    atomic_store(&s_retry_pending, false);
    atomic_store(&s_pending_connect, false);
    atomic_store(&s_got_ip, false);
    atomic_store(&s_connect_started_ms, now_ms());

    if (prev_state == WIFI_UI_CONNECTED || prev_state == WIFI_UI_CONNECTING) {
        /* Primero hay que soltar la red actual; al llegar el evento
         * DISCONNECTED se conecta a la nueva configuracion. */
        set_state(WIFI_UI_CONNECTING);
        atomic_store(&s_pending_connect, true);
        atomic_store(&s_pending_since_ms, now_ms());

        esp_err_t derr = esp_wifi_disconnect();
        if (derr == ESP_ERR_WIFI_NOT_CONNECT) {
            /* No habia conexion real: conecta directamente */
            atomic_store(&s_pending_connect, false);
            begin_connect();
        }
    } else {
        begin_connect();
    }

    ESP_LOGI(TAG, "Conectando a \"%s\"", ssid);
    return ESP_OK;
}

void wifi_ui_disconnect(void)
{
    atomic_store(&s_user_disconnect, true);
    atomic_store(&s_retry_pending, false);
    atomic_store(&s_pending_connect, false);
    atomic_store(&s_got_ip, false);
    portENTER_CRITICAL(&s_msg_mux);
    s_pending_save = false;
    portEXIT_CRITICAL(&s_msg_mux);
    esp_wifi_disconnect();
    set_state(WIFI_UI_DISCONNECTED);
}

void wifi_ui_forget(void)
{
    erase_credentials();
    portENTER_CRITICAL(&s_msg_mux);
    s_pending_save = false;
    s_save_ssid[0] = '\0';
    s_save_pass[0] = '\0';
    portEXIT_CRITICAL(&s_msg_mux);
    wifi_ui_disconnect();
}

bool wifi_ui_is_connected(void)
{
    return atomic_load(&s_state) == WIFI_UI_CONNECTED && atomic_load(&s_got_ip);
}

bool wifi_ui_get_ip(char *buffer, size_t buffer_size)
{
    if (!buffer || buffer_size == 0 || !s_netif ||
        atomic_load(&s_state) != WIFI_UI_CONNECTED) {
        return false;
    }

    esp_netif_ip_info_t info;
    if (esp_netif_get_ip_info(s_netif, &info) != ESP_OK || info.ip.addr == 0) {
        return false;
    }

    return esp_ip4addr_ntoa(&info.ip, buffer, (int)buffer_size) != NULL;
}

void wifi_ui_set_send_status(const char *text)
{
    portENTER_CRITICAL(&s_msg_mux);
    snprintf(s_pending_send, sizeof(s_pending_send), "%s", text ? text : "");
    s_pending_send_valid = true;
    portEXIT_CRITICAL(&s_msg_mux);
}

void wifi_ui_set_last_send_time(const char *text)
{
    portENTER_CRITICAL(&s_msg_mux);
    snprintf(s_pending_time, sizeof(s_pending_time), "%s", text ? text : "");
    s_pending_time_valid = true;
    portEXIT_CRITICAL(&s_msg_mux);
}
