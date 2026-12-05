/*
 * Grok Pocket - Display Component Implementation
 * SPDX-License-Identifier: MIT
 *
 * Supports CO5300 QSPI AMOLED (1.75C) and SPD2010 QSPI TFT (1.46).
 */

#include "display.h"
#include "board_config.h"
#include "esp_log.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "driver/ledc.h"

static const char *TAG = "display";

static esp_lcd_panel_handle_t s_panel_handle = NULL;
static esp_lcd_panel_io_handle_t s_io_handle = NULL;

#if BOARD_HAS_AMOLED
extern esp_err_t co5300_init(esp_lcd_panel_handle_t *panel, esp_lcd_panel_io_handle_t *io);
#else
extern esp_err_t spd2010_init(esp_lcd_panel_handle_t *panel, esp_lcd_panel_io_handle_t *io);
#endif

esp_err_t display_init(void)
{
    esp_err_t ret;

    gpio_config_t rst_conf = {
        .pin_bit_mask = (1ULL << DISPLAY_PIN_RST),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&rst_conf);

    gpio_set_level(DISPLAY_PIN_RST, 0);
    vTaskDelay(pdMS_TO_TICKS(10));
    gpio_set_level(DISPLAY_PIN_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(120));

#if !BOARD_HAS_AMOLED
    ledc_timer_config_t ledc_timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_8_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = 5000,
        .clk_cfg = LEDC_AUTO_CLK
    };
    ledc_timer_config(&ledc_timer);

    ledc_channel_config_t ledc_channel = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0,
        .intr_type = LEDC_INTR_DISABLE,
        .gpio_num = DISPLAY_PIN_BL,
        .duty = 255,
        .hpoint = 0
    };
    ledc_channel_config(&ledc_channel);
#endif

#if BOARD_HAS_AMOLED
    ret = co5300_init(&s_panel_handle, &s_io_handle);
#else
    ret = spd2010_init(&s_panel_handle, &s_io_handle);
#endif

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize display: %s", esp_err_to_name(ret));
        return ret;
    }

    esp_lcd_panel_reset(s_panel_handle);
    esp_lcd_panel_init(s_panel_handle);
    esp_lcd_panel_disp_on_off(s_panel_handle, true);

    ESP_LOGI(TAG, "Display initialized: %dx%d", DISPLAY_WIDTH, DISPLAY_HEIGHT);
    return ESP_OK;
}

void display_deinit(void)
{
    if (s_panel_handle) {
        esp_lcd_panel_disp_on_off(s_panel_handle, false);
        esp_lcd_panel_del(s_panel_handle);
        s_panel_handle = NULL;
    }
    if (s_io_handle) {
        esp_lcd_panel_io_del(s_io_handle);
        s_io_handle = NULL;
    }
}

void display_set_brightness(uint8_t brightness)
{
#if BOARD_HAS_AMOLED
    (void)brightness;
#else
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, brightness);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
#endif
}

void display_on(void)
{
    if (s_panel_handle) {
        esp_lcd_panel_disp_on_off(s_panel_handle, true);
    }
#if !BOARD_HAS_AMOLED
    display_set_brightness(255);
#endif
}

void display_off(void)
{
#if !BOARD_HAS_AMOLED
    display_set_brightness(0);
#endif
    if (s_panel_handle) {
        esp_lcd_panel_disp_on_off(s_panel_handle, false);
    }
}

void *display_get_panel_handle(void)
{
    return s_panel_handle;
}

void *display_get_io_handle(void)
{
    return s_io_handle;
}

uint16_t display_get_width(void)
{
    return DISPLAY_WIDTH;
}

uint16_t display_get_height(void)
{
    return DISPLAY_HEIGHT;
}
