/*
 * Grok Pocket - Power Management Implementation
 * SPDX-License-Identifier: MIT
 *
 * Supports AXP2101 PMU (AMOLED board) and software-only (LCD board).
 */

#include "power.h"
#include "board_config.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "driver/i2c.h"

#if BOARD_HAS_AXP2101
#include "axp2101.h"
#endif

static const char *TAG = "power";
static bool s_initialized = false;

esp_err_t power_init(void)
{
    esp_err_t ret = ESP_OK;

#if BOARD_HAS_AXP2101
    i2c_config_t i2c_conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_PIN_SDA,
        .scl_io_num = I2C_PIN_SCL,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ
    };

    ret = i2c_param_config(I2C_MASTER_NUM, &i2c_conf);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "I2C config failed: %s", esp_err_to_name(ret));
        return ret;
    }

    ret = i2c_driver_install(I2C_MASTER_NUM, I2C_MODE_MASTER, 0, 0, 0);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "I2C driver install failed: %s", esp_err_to_name(ret));
        return ret;
    }

    ret = axp2101_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "AXP2101 init failed: %s", esp_err_to_name(ret));
        return ret;
    }
#endif

#ifdef POWER_LATCH_PIN
    gpio_config_t latch_conf = {
        .pin_bit_mask = (1ULL << POWER_LATCH_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&latch_conf);
    gpio_set_level(POWER_LATCH_PIN, 1);
#endif

    s_initialized = true;
    ESP_LOGI(TAG, "Power management initialized");
    return ESP_OK;
}

void power_deinit(void)
{
#if BOARD_HAS_AXP2101
    i2c_driver_delete(I2C_MASTER_NUM);
#endif
    s_initialized = false;
}

int power_get_battery_percent(void)
{
#if BOARD_HAS_AXP2101
    return axp2101_get_battery_percent();
#else
    return -1;
#endif
}

float power_get_battery_voltage(void)
{
#if BOARD_HAS_AXP2101
    return axp2101_get_battery_voltage();
#else
    return 0.0f;
#endif
}

bool power_is_charging(void)
{
#if BOARD_HAS_AXP2101
    return axp2101_is_charging();
#else
    return false;
#endif
}

void power_prepare_sleep(void)
{
#if BOARD_HAS_AXP2101
    axp2101_prepare_sleep();
#endif
}
