/*
 * Grok Pocket - AXP2101 PMU Driver
 * SPDX-License-Identifier: MIT
 *
 * I2C registers based on:
 * - X-Powers AXP2101 datasheet
 * - Waveshare ESP32-S3-Touch-AMOLED-1.75C demo code
 */

#include "axp2101.h"
#include "board_config.h"
#include "esp_log.h"
#include "driver/i2c.h"

#if BOARD_HAS_AXP2101

static const char *TAG = "axp2101";

#define AXP2101_REG_STATUS1         0x00
#define AXP2101_REG_STATUS2         0x01
#define AXP2101_REG_CHIP_ID         0x03
#define AXP2101_REG_DATA_BUFFER0    0x04
#define AXP2101_REG_COM_STAT0       0x20
#define AXP2101_REG_COM_STAT1       0x21
#define AXP2101_REG_BATFET_CTRL     0x12
#define AXP2101_REG_ADC_EN          0x30
#define AXP2101_REG_VBAT_H          0x34
#define AXP2101_REG_VBAT_L          0x35
#define AXP2101_REG_BAT_PERCENT     0xA4
#define AXP2101_REG_DCDC1_CTRL      0x82
#define AXP2101_REG_DCDC2_CTRL      0x83
#define AXP2101_REG_DCDC3_CTRL      0x84
#define AXP2101_REG_ALDO1_CTRL      0x92
#define AXP2101_REG_ALDO2_CTRL      0x93
#define AXP2101_REG_ALDO3_CTRL      0x94
#define AXP2101_REG_ALDO4_CTRL      0x95
#define AXP2101_REG_BLDO1_CTRL      0x96
#define AXP2101_REG_BLDO2_CTRL      0x97

static esp_err_t axp2101_write_reg(uint8_t reg, uint8_t val)
{
    uint8_t data[2] = {reg, val};
    return i2c_master_write_to_device(I2C_MASTER_NUM, AXP2101_I2C_ADDR,
                                       data, sizeof(data), pdMS_TO_TICKS(100));
}

static esp_err_t axp2101_read_reg(uint8_t reg, uint8_t *val)
{
    return i2c_master_write_read_device(I2C_MASTER_NUM, AXP2101_I2C_ADDR,
                                         &reg, 1, val, 1, pdMS_TO_TICKS(100));
}

static esp_err_t axp2101_read_reg16(uint8_t reg, uint16_t *val)
{
    uint8_t data[2];
    esp_err_t ret = i2c_master_write_read_device(I2C_MASTER_NUM, AXP2101_I2C_ADDR,
                                                  &reg, 1, data, 2, pdMS_TO_TICKS(100));
    if (ret == ESP_OK) {
        *val = (data[0] << 8) | data[1];
    }
    return ret;
}

esp_err_t axp2101_init(void)
{
    esp_err_t ret;
    uint8_t chip_id;

    ret = axp2101_read_reg(AXP2101_REG_CHIP_ID, &chip_id);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read chip ID");
        return ret;
    }
    ESP_LOGI(TAG, "AXP2101 chip ID: 0x%02X", chip_id);

    axp2101_write_reg(AXP2101_REG_ADC_EN, 0x03);

    axp2101_write_reg(AXP2101_REG_DCDC1_CTRL, 0x14);
    axp2101_write_reg(AXP2101_REG_DCDC3_CTRL, 0x14);
    axp2101_write_reg(AXP2101_REG_ALDO1_CTRL, 0x14);
    axp2101_write_reg(AXP2101_REG_ALDO2_CTRL, 0x14);
    axp2101_write_reg(AXP2101_REG_ALDO3_CTRL, 0x14);
    axp2101_write_reg(AXP2101_REG_ALDO4_CTRL, 0x1C);
    axp2101_write_reg(AXP2101_REG_BLDO1_CTRL, 0x14);
    axp2101_write_reg(AXP2101_REG_BLDO2_CTRL, 0x14);

    ESP_LOGI(TAG, "AXP2101 initialized");
    return ESP_OK;
}

int axp2101_get_battery_percent(void)
{
    uint8_t val;
    if (axp2101_read_reg(AXP2101_REG_BAT_PERCENT, &val) != ESP_OK) {
        return -1;
    }
    return (val > 100) ? 100 : val;
}

float axp2101_get_battery_voltage(void)
{
    uint8_t h, l;
    if (axp2101_read_reg(AXP2101_REG_VBAT_H, &h) != ESP_OK) return 0;
    if (axp2101_read_reg(AXP2101_REG_VBAT_L, &l) != ESP_OK) return 0;

    uint16_t raw = ((uint16_t)h << 4) | (l & 0x0F);
    return raw * 1.1f / 1000.0f;
}

bool axp2101_is_charging(void)
{
    uint8_t val;
    if (axp2101_read_reg(AXP2101_REG_COM_STAT1, &val) != ESP_OK) {
        return false;
    }
    return (val & 0x60) == 0x20;
}

void axp2101_prepare_sleep(void)
{
    axp2101_write_reg(AXP2101_REG_ADC_EN, 0x00);
}

#else

esp_err_t axp2101_init(void) { return ESP_OK; }
int axp2101_get_battery_percent(void) { return -1; }
float axp2101_get_battery_voltage(void) { return 0.0f; }
bool axp2101_is_charging(void) { return false; }
void axp2101_prepare_sleep(void) {}

#endif
