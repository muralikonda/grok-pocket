/*
 * Grok Pocket - Touch/Button Input Implementation
 * SPDX-License-Identifier: MIT
 *
 * Supports physical button (BOOT) and touchscreen center-tap for PTT.
 */

#include "touch.h"
#include "board_config.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "iot_button.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "touch";

static ptt_callback_t s_ptt_callback = NULL;
static button_handle_t s_boot_button = NULL;
static bool s_pressed = false;

static void button_press_cb(void *arg, void *data)
{
    s_pressed = true;
    if (s_ptt_callback) {
        s_ptt_callback(true);
    }
}

static void button_release_cb(void *arg, void *data)
{
    s_pressed = false;
    if (s_ptt_callback) {
        s_ptt_callback(false);
    }
}

esp_err_t touch_init(ptt_callback_t callback)
{
    s_ptt_callback = callback;

    button_config_t btn_cfg = {
        .type = BUTTON_TYPE_GPIO,
        .long_press_time = 0,
        .short_press_time = 0,
        .gpio_button_config = {
            .gpio_num = BUTTON_BOOT_PIN,
            .active_level = 0,
        }
    };

    s_boot_button = iot_button_create(&btn_cfg);
    if (!s_boot_button) {
        ESP_LOGE(TAG, "Failed to create boot button");
        return ESP_FAIL;
    }

    iot_button_register_cb(s_boot_button, BUTTON_PRESS_DOWN, button_press_cb, NULL);
    iot_button_register_cb(s_boot_button, BUTTON_PRESS_UP, button_release_cb, NULL);

    ESP_LOGI(TAG, "Touch/button input initialized (BOOT=GPIO%d)", BUTTON_BOOT_PIN);
    return ESP_OK;
}

void touch_deinit(void)
{
    if (s_boot_button) {
        iot_button_delete(s_boot_button);
        s_boot_button = NULL;
    }
}

bool touch_is_pressed(void)
{
    return s_pressed;
}
