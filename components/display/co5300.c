/*
 * Grok Pocket - CO5300 QSPI AMOLED Driver
 * SPDX-License-Identifier: MIT
 *
 * CO5300 is a 466x466 round AMOLED display controller by Chipone.
 * Uses QSPI interface for high-bandwidth pixel data transfer.
 *
 * Reference: Waveshare ESP32-S3-Touch-AMOLED-1.75C demo code
 */

#include "board_config.h"

#if BOARD_HAS_AMOLED

#include "esp_log.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include <string.h>

static const char *TAG = "co5300";

typedef struct {
    uint8_t cmd;
    uint8_t data[16];
    uint8_t len;
    uint8_t delay_ms;
} lcd_init_cmd_t;

static const lcd_init_cmd_t co5300_init_cmds[] = {
    {0xFE, {0x00}, 1, 0},
    {0xC4, {0x80}, 1, 0},
    {0x35, {0x00}, 1, 0},
    {0x53, {0x20}, 1, 0},
    {0x51, {0xFF}, 1, 0},
    {0x63, {0xFF}, 1, 0},
    {0x2A, {0x00, 0x00, 0x01, 0xD1}, 4, 0},
    {0x2B, {0x00, 0x00, 0x01, 0xD1}, 4, 0},
    {0x11, {0}, 0, 120},
    {0x29, {0}, 0, 20},
    {0x00, {0}, 0xFF, 0}
};

static esp_err_t co5300_send_cmd(spi_device_handle_t spi, uint8_t cmd, const uint8_t *data, size_t len)
{
    spi_transaction_t t = {0};
    uint8_t buf[20];

    buf[0] = 0x02;
    buf[1] = 0x00;
    buf[2] = cmd;
    buf[3] = 0x00;

    if (data && len > 0) {
        memcpy(&buf[4], data, len);
    }

    t.length = (4 + len) * 8;
    t.tx_buffer = buf;

    gpio_set_level(DISPLAY_PIN_CS, 0);
    esp_err_t ret = spi_device_polling_transmit(spi, &t);
    gpio_set_level(DISPLAY_PIN_CS, 1);

    return ret;
}

esp_err_t co5300_init(esp_lcd_panel_handle_t *panel, esp_lcd_panel_io_handle_t *io)
{
    esp_err_t ret;

    gpio_config_t cs_conf = {
        .pin_bit_mask = (1ULL << DISPLAY_PIN_CS),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&cs_conf);
    gpio_set_level(DISPLAY_PIN_CS, 1);

    spi_bus_config_t bus_cfg = {
        .sclk_io_num = DISPLAY_PIN_SCK,
        .data0_io_num = DISPLAY_PIN_D0,
        .data1_io_num = DISPLAY_PIN_D1,
        .data2_io_num = DISPLAY_PIN_D2,
        .data3_io_num = DISPLAY_PIN_D3,
        .max_transfer_sz = DISPLAY_WIDTH * DISPLAY_HEIGHT * 2 / 10,
        .flags = SPICOMMON_BUSFLAG_QUAD,
    };

    ret = spi_bus_initialize(DISPLAY_QSPI_HOST, &bus_cfg, SPI_DMA_CH_AUTO);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize SPI bus: %s", esp_err_to_name(ret));
        return ret;
    }

    spi_device_interface_config_t dev_cfg = {
        .clock_speed_hz = DISPLAY_QSPI_CLK_HZ,
        .mode = 0,
        .spics_io_num = -1,
        .queue_size = 10,
        .flags = SPI_DEVICE_HALFDUPLEX,
    };

    spi_device_handle_t spi;
    ret = spi_bus_add_device(DISPLAY_QSPI_HOST, &dev_cfg, &spi);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to add SPI device: %s", esp_err_to_name(ret));
        return ret;
    }

    for (int i = 0; co5300_init_cmds[i].len != 0xFF; i++) {
        co5300_send_cmd(spi, co5300_init_cmds[i].cmd,
                        co5300_init_cmds[i].data,
                        co5300_init_cmds[i].len);
        if (co5300_init_cmds[i].delay_ms > 0) {
            vTaskDelay(pdMS_TO_TICKS(co5300_init_cmds[i].delay_ms));
        }
    }

    ESP_LOGI(TAG, "CO5300 AMOLED initialized");

    *panel = NULL;
    *io = NULL;

    return ESP_OK;
}

#endif
