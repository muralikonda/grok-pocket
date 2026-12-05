/*
 * Grok Pocket - ES8311 Audio Codec Driver
 * SPDX-License-Identifier: MIT
 *
 * I2C registers and initialization based on:
 * - Waveshare ESP32-S3-Touch-AMOLED-1.75C demo code
 * - ES8311 datasheet
 */

#include "es8311.h"
#include "board_config.h"
#include "esp_log.h"
#include "driver/i2c.h"

#if BOARD_HAS_ES8311

static const char *TAG = "es8311";

#define ES8311_REG_RESET        0x00
#define ES8311_REG_CLK_MANAGER1 0x01
#define ES8311_REG_CLK_MANAGER2 0x02
#define ES8311_REG_CLK_MANAGER3 0x03
#define ES8311_REG_CLK_MANAGER4 0x04
#define ES8311_REG_CLK_MANAGER5 0x05
#define ES8311_REG_CLK_MANAGER6 0x06
#define ES8311_REG_CLK_MANAGER7 0x07
#define ES8311_REG_CLK_MANAGER8 0x08
#define ES8311_REG_SDPIN       0x09
#define ES8311_REG_SDPOUT      0x0A
#define ES8311_REG_SYSTEM      0x0B
#define ES8311_REG_SYSTEM1     0x0C
#define ES8311_REG_ADC_VOL     0x17
#define ES8311_REG_DAC_VOL     0x32
#define ES8311_REG_GPIO        0x44
#define ES8311_REG_GP          0x45

static esp_err_t es8311_write_reg(uint8_t reg, uint8_t val)
{
    uint8_t data[2] = {reg, val};
    return i2c_master_write_to_device(I2C_MASTER_NUM, ES8311_I2C_ADDR,
                                       data, sizeof(data), pdMS_TO_TICKS(100));
}

static esp_err_t es8311_read_reg(uint8_t reg, uint8_t *val)
{
    return i2c_master_write_read_device(I2C_MASTER_NUM, ES8311_I2C_ADDR,
                                         &reg, 1, val, 1, pdMS_TO_TICKS(100));
}

esp_err_t es8311_init(void)
{
    esp_err_t ret;
    uint8_t chip_id;

    ret = es8311_read_reg(0xFD, &chip_id);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read chip ID");
        return ret;
    }
    ESP_LOGI(TAG, "ES8311 chip ID: 0x%02X", chip_id);

    es8311_write_reg(ES8311_REG_RESET, 0x1F);
    vTaskDelay(pdMS_TO_TICKS(10));
    es8311_write_reg(ES8311_REG_RESET, 0x00);

    es8311_write_reg(ES8311_REG_GP, 0x00);
    es8311_write_reg(ES8311_REG_CLK_MANAGER1, 0x30);
    es8311_write_reg(ES8311_REG_CLK_MANAGER2, 0x00);
    es8311_write_reg(ES8311_REG_CLK_MANAGER3, 0x10);
    es8311_write_reg(ES8311_REG_CLK_MANAGER4, 0x10);
    es8311_write_reg(ES8311_REG_CLK_MANAGER5, 0x00);
    es8311_write_reg(ES8311_REG_CLK_MANAGER6, 0x00);
    es8311_write_reg(ES8311_REG_CLK_MANAGER7, 0x00);
    es8311_write_reg(ES8311_REG_CLK_MANAGER8, 0xFF);

    es8311_write_reg(ES8311_REG_SDPIN, 0x0C);
    es8311_write_reg(ES8311_REG_SDPOUT, 0x0C);
    es8311_write_reg(ES8311_REG_SYSTEM, 0x00);
    es8311_write_reg(ES8311_REG_SYSTEM1, 0x00);

    es8311_write_reg(0x0D, 0x01);
    es8311_write_reg(0x0E, 0x02);
    es8311_write_reg(0x12, 0x00);
    es8311_write_reg(0x13, 0x10);
    es8311_write_reg(0x14, 0x1A);
    es8311_write_reg(0x15, 0x00);
    es8311_write_reg(0x16, 0x00);

    es8311_write_reg(ES8311_REG_ADC_VOL, 0xBF);

    es8311_write_reg(0x37, 0x08);
    es8311_write_reg(ES8311_REG_DAC_VOL, 0xD7);

    es8311_write_reg(ES8311_REG_GPIO, 0x08);

    ESP_LOGI(TAG, "ES8311 initialized");
    return ESP_OK;
}

esp_err_t es8311_deinit(void)
{
    return es8311_write_reg(ES8311_REG_RESET, 0x1F);
}

esp_err_t es8311_set_volume(uint8_t volume_percent)
{
    if (volume_percent > 100) volume_percent = 100;
    uint8_t reg_val = (volume_percent * 256 / 100);
    if (reg_val > 0) reg_val--;
    return es8311_write_reg(ES8311_REG_DAC_VOL, reg_val);
}

esp_err_t es8311_mute(bool enable)
{
    uint8_t val;
    esp_err_t ret = es8311_read_reg(0x31, &val);
    if (ret != ESP_OK) return ret;

    if (enable) {
        val |= 0x60;
    } else {
        val &= ~0x60;
    }
    return es8311_write_reg(0x31, val);
}

esp_err_t es8311_set_mic_gain(uint8_t gain_db)
{
    if (gain_db > 24) gain_db = 24;
    uint8_t reg_val = gain_db / 3;
    return es8311_write_reg(0x14, reg_val);
}

#else

esp_err_t es8311_init(void) { return ESP_OK; }
esp_err_t es8311_deinit(void) { return ESP_OK; }
esp_err_t es8311_set_volume(uint8_t volume_percent) { return ESP_OK; }
esp_err_t es8311_mute(bool enable) { return ESP_OK; }
esp_err_t es8311_set_mic_gain(uint8_t gain_db) { return ESP_OK; }

#endif
