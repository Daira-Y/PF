#include "display.h"

#include <string.h>

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_dev.h"
#include "esp_lcd_st7796.h"
#include "esp_log.h"

static const char *TAG = "display";

static esp_lcd_panel_handle_t s_panel;
static esp_lcd_panel_io_handle_t s_io;
static display_flush_done_cb_t s_flush_cb;
static void *s_flush_ctx;
static int s_miso_pin = DISPLAY_PIN_MISO;

/* ------------------------------------------------------------------------- */

static bool lcd_on_color_trans_done(esp_lcd_panel_io_handle_t io,
                                    esp_lcd_panel_io_event_data_t *edata,
                                    void *user_ctx)
{
    (void)io;
    (void)edata;
    (void)user_ctx;

    if (s_flush_cb) {
        return s_flush_cb(s_flush_ctx);
    }
    return false;
}

void display_on_flush_done(display_flush_done_cb_t cb, void *user_ctx)
{
    s_flush_cb = cb;
    s_flush_ctx = user_ctx;
}

/* ------------------------------------------------------------------------- */

void display_backlight(bool on)
{
#if DISPLAY_PIN_BL >= 0
    gpio_set_level(DISPLAY_PIN_BL, on ? DISPLAY_BL_ON_LEVEL : !DISPLAY_BL_ON_LEVEL);
#else
    (void)on; /* LED fijo a 3V3 */
#endif
}

void display_set_miso_pin(int pin)
{
    s_miso_pin = pin;
}

/* ------------------------------------------------------------------------- */

esp_err_t display_init(void)
{
#if DISPLAY_PIN_BL >= 0
    gpio_config_t bl_cfg = {
        .pin_bit_mask = 1ULL << DISPLAY_PIN_BL,
        .mode = GPIO_MODE_OUTPUT,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&bl_cfg), TAG, "config backlight");
    display_backlight(false);
#endif

    spi_bus_config_t bus_cfg = {
        .sclk_io_num = DISPLAY_PIN_SCK,
        .mosi_io_num = DISPLAY_PIN_MOSI,
        .miso_io_num = s_miso_pin,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = DISPLAY_WIDTH * DISPLAY_BUF_LINES * (int)sizeof(uint16_t),
    };
    ESP_RETURN_ON_ERROR(spi_bus_initialize(DISPLAY_SPI_HOST, &bus_cfg, SPI_DMA_CH_AUTO),
                        TAG, "spi_bus_initialize");

    esp_lcd_panel_io_handle_t io = NULL;
    esp_lcd_panel_io_spi_config_t io_cfg = {
        .dc_gpio_num = DISPLAY_PIN_DC,
        .cs_gpio_num = DISPLAY_PIN_CS,
        .pclk_hz = DISPLAY_SPI_CLOCK_HZ,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
        .spi_mode = DISPLAY_SPI_MODE,
        .trans_queue_depth = 10,
        .on_color_trans_done = lcd_on_color_trans_done,
        .user_ctx = NULL,
    };
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)DISPLAY_SPI_HOST,
                                                 &io_cfg, &io),
                        TAG, "esp_lcd_new_panel_io_spi");
    s_io = io;

    esp_lcd_panel_dev_config_t panel_cfg = {
        .reset_gpio_num = DISPLAY_PIN_RST,
        .rgb_ele_order = DISPLAY_RGB_ORDER,
        .bits_per_pixel = 16,
        .flags.reset_active_high = 0,
    };
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_st7796(io, &panel_cfg, &s_panel),
                        TAG, "esp_lcd_new_panel_st7796");

    ESP_RETURN_ON_ERROR(esp_lcd_panel_reset(s_panel), TAG, "panel reset");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_init(s_panel), TAG, "panel init");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_invert_color(s_panel, DISPLAY_INVERT_COLOR),
                        TAG, "panel invert");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_swap_xy(s_panel, DISPLAY_SWAP_XY), TAG, "panel swap_xy");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_mirror(s_panel, DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y),
                        TAG, "panel mirror");
    if (DISPLAY_GAP_X || DISPLAY_GAP_Y) {
        ESP_RETURN_ON_ERROR(esp_lcd_panel_set_gap(s_panel, DISPLAY_GAP_X, DISPLAY_GAP_Y),
                            TAG, "panel gap");
    }
    ESP_RETURN_ON_ERROR(esp_lcd_panel_disp_on_off(s_panel, true), TAG, "panel on");

    display_backlight(true);

    ESP_LOGI(TAG, "ST7796S %dx%d listo (SPI %d MHz, %s, invert=%d)",
             DISPLAY_WIDTH, DISPLAY_HEIGHT, DISPLAY_SPI_CLOCK_HZ / 1000000,
             (DISPLAY_RGB_ORDER == LCD_RGB_ELEMENT_ORDER_BGR) ? "BGR" : "RGB",
             DISPLAY_INVERT_COLOR);
    return ESP_OK;
}

/* ------------------------------------------------------------------------- */

esp_err_t display_read_lcd_id(uint8_t *out, size_t len)
{
    if (!s_io || !out || len == 0) {
        return ESP_ERR_INVALID_ARG;
    }
    return esp_lcd_panel_io_rx_param(s_io, 0x04, out, len);
}

esp_lcd_panel_handle_t display_panel(void)
{
    return s_panel;
}

esp_err_t display_flush(int x1, int y1, int x2, int y2, const void *pixels)
{
    return esp_lcd_panel_draw_bitmap(s_panel, x1, y1, x2, y2, pixels);
}

int display_width(void)
{
    return DISPLAY_WIDTH;
}

int display_height(void)
{
    return DISPLAY_HEIGHT;
}
