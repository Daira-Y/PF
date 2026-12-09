#include "app_ui.h"

#include "calibration_ui.h"
#include "clock_ui.h"
#include "alarms_ui.h"
#include "alarm_engine.h"
#include "dash_ui.h"
#include "sensor_driver.h"
#include "diag_ui.h"
#include "settings_ui.h"
#include "mqtt_link.h"
#include "display.h"
#include "touch.h"
#include "ui_bridge.h"
#include "ui_calibration.h"
#include "wifi_ui.h"

#include "esp_check.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "lvgl.h"

static const char *TAG = "ui";

#define LVGL_TASK_STACK     8192
#define LVGL_TASK_PRIORITY  4
#define LVGL_TASK_MIN_MS    5
#define LVGL_TASK_MAX_MS    20
#define LVGL_TICK_PERIOD_US 2000

static SemaphoreHandle_t s_mutex;
static lv_disp_draw_buf_t s_draw_buf;
static lv_disp_drv_t s_disp_drv;
static lv_indev_drv_t s_indev_drv;
static esp_timer_handle_t s_tick_timer;
static SemaphoreHandle_t s_flush_sem;
static volatile uint32_t s_frames;
static volatile uint32_t s_ui_ready;
/* Touch calibration must own the active screen before EEZ is created. */
static volatile bool s_calibrating;

/* ------------------------------------------------------------------------- */

bool app_ui_lock(uint32_t timeout_ms)
{
    return xSemaphoreTakeRecursive(s_mutex, pdMS_TO_TICKS(timeout_ms)) == pdTRUE;
}

void app_ui_unlock(void)
{
    xSemaphoreGiveRecursive(s_mutex);
}

uint32_t app_ui_take_frames(void)
{
    uint32_t frames = s_frames;
    s_frames = 0;
    return frames;
}

/* ------------------------------------------------------------------------- */

static void tick_cb(void *arg)
{
    (void)arg;
    lv_tick_inc(LVGL_TICK_PERIOD_US / 1000);
}

static void flush_cb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_map)
{
    /* El touch comparte el bus SPI: esperamos a que el DMA termine antes de
     * devolver el control, asi la lectura del touch nunca compite con una
     * transferencia de video en curso. */
    xSemaphoreTake(s_flush_sem, 0);

    if (display_flush(area->x1, area->y1, area->x2 + 1, area->y2 + 1, color_map) == ESP_OK) {
        xSemaphoreTake(s_flush_sem, pdMS_TO_TICKS(1000));
    }

    if (lv_disp_flush_is_last(drv)) {
        s_frames++;
    }
    lv_disp_flush_ready(drv);
}

static bool flush_done_cb(void *ctx)
{
    (void)ctx;
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(s_flush_sem, &woken);
    return woken == pdTRUE;
}

static void indev_read_cb(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    (void)drv;
    static int16_t last_x;
    static int16_t last_y;
    touch_point_t p;

    if (touch_read(&p) == ESP_OK && p.pressed) {
        last_x = p.x;
        last_y = p.y;
        data->state = LV_INDEV_STATE_PRESSED;
    } else {
        data->state = LV_INDEV_STATE_RELEASED;
    }
    data->point.x = last_x;
    data->point.y = last_y;
}

static void lvgl_task(void *arg)
{
    (void)arg;
    while (1) {
        uint32_t wait_ms = LVGL_TASK_MAX_MS;

        if (xSemaphoreTakeRecursive(s_mutex, portMAX_DELAY) == pdTRUE) {
            /* La UI (EEZ: eez_flow_init + create_screens) se arranca en esta
             * tarea, que tiene suficiente pila, y ui_tick() solo cuando esta
             * lista, para que tick_screen(g_currentScreen) no salga del array. */
            if (!s_ui_ready && !s_calibrating) {
                ui_init();
                esp_err_t wifi_err = wifi_ui_start();
                if (wifi_err != ESP_OK) {
                    ESP_LOGW(TAG, "wifi_ui_start: %s", esp_err_to_name(wifi_err));
                }
                esp_err_t clock_err = clock_ui_start();
                if (clock_err != ESP_OK) {
                    ESP_LOGW(TAG, "clock_ui_start: %s", esp_err_to_name(clock_err));
                }
                esp_err_t diag_err = diag_ui_start();
                if (diag_err != ESP_OK) { ESP_LOGW(TAG, "diag_ui_start: %s", esp_err_to_name(diag_err)); }
                /* Calibration interactiva sobre pantalla EEZ `calibration`. */
                esp_err_t cal_err = calibration_ui_start();
                if (cal_err != ESP_OK) { ESP_LOGW(TAG, "calibration_ui_start: %s", esp_err_to_name(cal_err)); }
                esp_err_t alarms_err = alarms_ui_start();
                if (alarms_err != ESP_OK) { ESP_LOGW(TAG, "alarms_ui_start: %s", esp_err_to_name(alarms_err)); }
                esp_err_t settings_err = settings_ui_start();
                if (settings_err != ESP_OK) { ESP_LOGW(TAG, "settings_ui_start: %s", esp_err_to_name(settings_err)); }
                esp_err_t dash_err = dash_ui_start();
                if (dash_err != ESP_OK) { ESP_LOGW(TAG, "dash_ui_start: %s", esp_err_to_name(dash_err)); }
                esp_err_t engine_err = alarm_engine_start();
                if (engine_err != ESP_OK) { ESP_LOGW(TAG, "alarm_engine_start: %s", esp_err_to_name(engine_err)); }
                /* Sensores reales ADS1115+DS18B20 -> sensor_hub_set_measurement.
                 * Se lanza antes de MQTT pero no muestrea hasta despues; MQTT sigue siendo el ultimo. */
                esp_err_t sensor_err = sensor_driver_start();
                if (sensor_err != ESP_OK) { ESP_LOGW(TAG, "sensor_driver_start: %s", esp_err_to_name(sensor_err)); }
                esp_err_t mqtt_err = mqtt_link_start();
                if (mqtt_err != ESP_OK) { ESP_LOGW(TAG, "mqtt_link_start: %s", esp_err_to_name(mqtt_err)); }
                ESP_LOGI(TAG, "heap libre tras UI+WiFi: %u bytes",
                         (unsigned)esp_get_free_heap_size());
                s_ui_ready = 1;
            }
            wait_ms = lv_timer_handler();
            if (s_ui_ready) {
                ui_tick();
                dash_ui_sync_details();
            }
            xSemaphoreGiveRecursive(s_mutex);
        }

        if (wait_ms < LVGL_TASK_MIN_MS) {
            wait_ms = LVGL_TASK_MIN_MS;
        }
        if (wait_ms > LVGL_TASK_MAX_MS) {
            wait_ms = LVGL_TASK_MAX_MS;
        }
        vTaskDelay(pdMS_TO_TICKS(wait_ms));
    }
}

/* ------------------------------------------------------------------------- */

static esp_err_t lvgl_port_init(void)
{
    s_mutex = xSemaphoreCreateRecursiveMutex();
    ESP_RETURN_ON_FALSE(s_mutex, ESP_ERR_NO_MEM, TAG, "mutex");

    s_flush_sem = xSemaphoreCreateBinary();
    ESP_RETURN_ON_FALSE(s_flush_sem, ESP_ERR_NO_MEM, TAG, "flush sem");

    const size_t px_count = (size_t)DISPLAY_WIDTH * DISPLAY_BUF_LINES;
    lv_color_t *buf1 = heap_caps_malloc(px_count * sizeof(lv_color_t),
                                       MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    lv_color_t *buf2 = heap_caps_malloc(px_count * sizeof(lv_color_t),
                                       MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    ESP_RETURN_ON_FALSE(buf1 && buf2, ESP_ERR_NO_MEM, TAG,
                        "buffers LVGL (%u bytes)", (unsigned)(px_count * sizeof(lv_color_t)));

    lv_disp_draw_buf_init(&s_draw_buf, buf1, buf2, px_count);

    lv_disp_drv_init(&s_disp_drv);
    s_disp_drv.hor_res = DISPLAY_WIDTH;
    s_disp_drv.ver_res = DISPLAY_HEIGHT;
    s_disp_drv.flush_cb = flush_cb;
    s_disp_drv.draw_buf = &s_draw_buf;

    lv_disp_t *disp = lv_disp_drv_register(&s_disp_drv);
    ESP_RETURN_ON_FALSE(disp, ESP_FAIL, TAG, "lv_disp_drv_register");

    /* s_disp_drv es estatico: LVGL guarda el puntero, asi que es valido siempre */
    display_on_flush_done(flush_done_cb, &s_disp_drv);

    lv_indev_drv_init(&s_indev_drv);
    s_indev_drv.type = LV_INDEV_TYPE_POINTER;
    s_indev_drv.read_cb = indev_read_cb;
    lv_indev_t *indev = lv_indev_drv_register(&s_indev_drv);
    ESP_RETURN_ON_FALSE(indev, ESP_FAIL, TAG, "lv_indev_drv_register");

    esp_timer_create_args_t tick_args = {
        .callback = tick_cb,
        .name = "lv_tick",
    };
    ESP_RETURN_ON_ERROR(esp_timer_create(&tick_args, &s_tick_timer), TAG, "tick timer");
    ESP_RETURN_ON_ERROR(esp_timer_start_periodic(s_tick_timer, LVGL_TICK_PERIOD_US),
                        TAG, "tick start");

    BaseType_t ok = xTaskCreate(lvgl_task, "lvgl", LVGL_TASK_STACK, NULL,
                               LVGL_TASK_PRIORITY, NULL);
    ESP_RETURN_ON_FALSE(ok == pdPASS, ESP_ERR_NO_MEM, TAG, "tarea lvgl");

    ESP_LOGI(TAG, "LVGL %d.%d.%d: %dx%d, buffer %dx%d px (x2), %d ms",
             LVGL_VERSION_MAJOR, LVGL_VERSION_MINOR, LVGL_VERSION_PATCH,
             DISPLAY_WIDTH, DISPLAY_HEIGHT, DISPLAY_WIDTH, DISPLAY_BUF_LINES,
             LVGL_TASK_MAX_MS);
    return ESP_OK;
}

/* ------------------------------------------------------------------------- */

esp_err_t app_ui_start(void)
{
    /* Se lee el touch antes de calibrar; en calibracion hay que bloquear
     * temporalmente la creacion EEZ para que no se limpien objetos vivos. */
    touch_point_t p = {0};
    bool held = (touch_read(&p) == ESP_OK) && p.pressed;
    bool need_calibration = !touch_is_calibrated() || held;
    ESP_LOGI(TAG, "held=%d calibrado=%d", held, touch_is_calibrated());

    /* Do not let LVGL create/clean EEZ screens while calibration owns scr. */
    s_calibrating = need_calibration;

    lv_init();
    esp_err_t init_err = lvgl_port_init();
    if (init_err != ESP_OK) {
        s_calibrating = false;
        return init_err;
    }

    if (need_calibration) {
        ESP_LOGI(TAG, "Abriendo calibracion del touch...");
        ui_calibration_run();
        s_calibrating = false;
    }

    /* ui_init() se hace en la tarea LVGL, tras la calibracion, ver lvgl_task() */

    ESP_LOGI(TAG, "UI lista");
    return ESP_OK;
}
