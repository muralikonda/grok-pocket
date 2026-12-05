/*
 * Grok Pocket - ES7210 Microphone ADC Driver
 * SPDX-License-Identifier: MIT
 *
 * I2C registers and initialization based on:
 * - Waveshare ESP32-S3-Touch-AMOLED-1.75C demo code
 * - ES7210 datasheet
 */

#include "es7210.h"
#include "board_config.h"
#include "esp_log.h"
#include "driver/i2c.h"

#if BOARD_HAS_ES7210

static const char *TAG = "es7210";

#define ES7210_REG_RESET        0x00
#define ES7210_REG_CLOCK_OFF    0x01
#define ES7210_REG_MAINCLK      0x02
#define ES7210_REG_MASTER_CLK   0x03
#define ES7210_REG_LRCK_DIVH    0x04
#define ES7210_REG_LRCK_DIVL    0x05
#define ES7210_REG_POWER_DOWN   0x06
#define ES7210_REG_OSR          0x07
#define ES7210_REG_MODE_CFG     0x08
#define ES7210_REG_TIME_CTL0    0x09
#define ES7210_REG_TIME_CTL1    0x0A
#define ES7210_REG_SDP_CFG1     0x11
#define ES7210_REG_SDP_CFG2     0x12
#define ES7210_REG_ADC34_HPF2   0x20
#define ES7210_REG_ADC34_HPF1   0x21
#define ES7210_REG_ADC12_HPF2   0x22
#define ES7210_REG_ADC12_HPF1   0x23
#define ES7210_REG_ADC1_GAIN    0x43
#define ES7210_REG_ADC2_GAIN    0x44
#define ES7210_REG_ADC3_GAIN    0x45
#define ES7210_REG_ADC4_GAIN    0x46

static esp_err_t es7210_write_reg(uint8_t reg, uint8_t val)
{
    uint8_t data[2] = {reg, val};
    return i2c_master_write_to_device(I2C_MASTER_NUM, ES7210_I2C_ADDR,
                                       data, sizeof(data), pdMS_TO_TICKS(100));
}

static esp_err_t es7210_read_reg(uint8_t reg, uint8_t *val)
{
    return i2c_master_write_read_device(I2C_MASTER_NUM, ES7210_I2C_ADDR,
                                         &reg, 1, val, 1, pdMS_TO_TICKS(100));
}

esp_err_t es7210_init(void)
{
    esp_err_t ret;
    uint8_t chip_id;

    ret = es7210_read_reg(0x3D, &chip_id);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read chip ID");
        return ret;
    }
    ESP_LOGI(TAG, "ES7210 chip ID: 0x%02X", chip_id);

    es7210_write_reg(ES7210_REG_RESET, 0xFF);
    vTaskDelay(pdMS_TO_TICKS(10));
    es7210_write_reg(ES7210_REG_RESET, 0x32);

    es7210_write_reg(ES7210_REG_CLOCK_OFF, 0x00);
    es7210_write_reg(ES7210_REG_MAINCLK, 0x04);
    es7210_write_reg(ES7210_REG_MASTER_CLK, 0x01);

    es7210_write_reg(ES7210_REG_LRCK_DIVH, 0x00);
    es7210_write_reg(ES7210_REG_LRCK_DIVL, 0xC0);

    es7210_write_reg(ES7210_REG_POWER_DOWN, 0x00);
    es7210_write_reg(ES7210_REG_OSR, 0x20);
    es7210_write_reg(ES7210_REG_MODE_CFG, 0x10);

    es7210_write_reg(ES7210_REG_TIME_CTL0, 0x30);
    es7210_write_reg(ES7210_REG_TIME_CTL1, 0x30);

    es7210_write_reg(ES7210_REG_SDP_CFG1, 0x00);
    es7210_write_reg(ES7210_REG_SDP_CFG2, 0x0C);

    es7210_write_reg(ES7210_REG_ADC12_HPF1, 0x01);
    es7210_write_reg(ES7210_REG_ADC12_HPF2, 0x01);
    es7210_write_reg(ES7210_REG_ADC34_HPF1, 0x01);
    es7210_write_reg(ES7210_REG_ADC34_HPF2, 0x01);

    es7210_write_reg(ES7210_REG_ADC1_GAIN, 0x1E);
    es7210_write_reg(ES7210_REG_ADC2_GAIN, 0x1E);
    es7210_write_reg(ES7210_REG_ADC3_GAIN, 0x00);
    es7210_write_reg(ES7210_REG_ADC4_GAIN, 0x00);

    es7210_write_reg(0x40, 0x40);
    es7210_write_reg(0x41, 0x70);
    es7210_write_reg(0x42, 0x70);

    es7210_write_reg(0x4B, 0x0F);
    es7210_write_reg(0x4C, 0x0F);

    ESP_LOGI(TAG, "ES7210 initialized");
    return ESP_OK;
}

esp_err_t es7210_deinit(void)
{
    return es7210_write_reg(ES7210_REG_RESET, 0xFF);
}

esp_err_t es7210_set_gain(uint8_t gain_db)
{
    if (gain_db > 37) gain_db = 37;
    es7210_write_reg(ES7210_REG_ADC1_GAIN, gain_db);
    es7210_write_reg(ES7210_REG_ADC2_GAIN, gain_db);
    return ESP_OK;
}

#else

esp_err_t es7210_init(void) { return ESP_OK; }
esp_err_t es7210_deinit(void) { return ESP_OK; }
esp_err_t es7210_set_gain(uint8_t gain_db) { return ESP_OK; }

#endif
