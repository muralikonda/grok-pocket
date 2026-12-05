/*
 * Grok Pocket - Board Configuration
 * SPDX-License-Identifier: MIT
 *
 * Hardware pinouts from Waveshare wiki:
 * - ESP32-S3-Touch-AMOLED-1.75C: https://www.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.75C
 * - ESP32-S3-Touch-LCD-1.46: https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.46
 */

#pragma once

#include "sdkconfig.h"

#ifdef CONFIG_GROK_POCKET_BOARD_AMOLED_175C
/*
 * Waveshare ESP32-S3-Touch-AMOLED-1.75C
 * - 466x466 round AMOLED (CO5300 QSPI)
 * - CST9217 capacitive touch (I2C)
 * - ES8311 audio codec + ES7210 mic ADC (I2S + I2C)
 * - AXP2101 power management (I2C)
 * - QMI8658 IMU (I2C)
 * - 16MB Flash, 8MB PSRAM (N16R8)
 *
 * Reference: ESP32-S3-Touch-AMOLED-1.75C schematic PDF
 * https://files.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.75C/ESP32-S3-Touch-AMOLED-1.75C-schematic.pdf
 */

#define BOARD_NAME                  "ESP32-S3-Touch-AMOLED-1.75C"
#define BOARD_HAS_AMOLED            1
#define BOARD_HAS_ES8311            1
#define BOARD_HAS_ES7210            1
#define BOARD_HAS_AXP2101           1

/* Display: CO5300 QSPI AMOLED 466x466 */
#define DISPLAY_WIDTH               466
#define DISPLAY_HEIGHT              466
#define DISPLAY_QSPI_HOST           SPI2_HOST
#define DISPLAY_QSPI_CLK_HZ         40000000
#define DISPLAY_PIN_SCK             38
#define DISPLAY_PIN_D0              4
#define DISPLAY_PIN_D1              5
#define DISPLAY_PIN_D2              6
#define DISPLAY_PIN_D3              7
#define DISPLAY_PIN_CS              12
#define DISPLAY_PIN_RST             1
#define DISPLAY_PIN_TE              13

/* Touch: CST9217 (I2C @ 0x5A) */
#define TOUCH_I2C_ADDR              0x5A
#define TOUCH_PIN_SDA               15
#define TOUCH_PIN_SCL               14
#define TOUCH_PIN_INT               11
#define TOUCH_PIN_RST               2

/* Shared I2C bus (Touch, PMU, IMU, Audio codecs) */
#define I2C_MASTER_NUM              I2C_NUM_0
#define I2C_MASTER_FREQ_HZ          400000
#define I2C_PIN_SDA                 15
#define I2C_PIN_SCL                 14

/* Audio: ES8311 codec (speaker) + ES7210 ADC (microphone) */
#define AUDIO_I2S_NUM               I2S_NUM_0
#define AUDIO_SAMPLE_RATE           16000
#define AUDIO_PIN_MCLK              16
#define AUDIO_PIN_BCLK              9
#define AUDIO_PIN_WS                45
#define AUDIO_PIN_DOUT              8      /* ESP32 -> ES8311 (speaker) */
#define AUDIO_PIN_DIN               10     /* ES7210 -> ESP32 (mic) */
#define AUDIO_PIN_PA_EN             46     /* NS4150B power amp enable */
#define ES8311_I2C_ADDR             0x18
#define ES7210_I2C_ADDR             0x40

/* Power: AXP2101 PMU */
#define AXP2101_I2C_ADDR            0x34

/* IMU: QMI8658 (optional, not used for voice) */
#define QMI8658_I2C_ADDR            0x6B

/* Buttons */
#define BUTTON_BOOT_PIN             0
#define BUTTON_PWR_PIN              3

/* Power control */
#define POWER_BUTTON_WAKEUP         1

#elif defined(CONFIG_GROK_POCKET_BOARD_LCD_146)
/*
 * Waveshare ESP32-S3-Touch-LCD-1.46
 * - 412x412 round TFT (SPD2010 QSPI)
 * - SPD2010 integrated touch (I2C)
 * - PCM5101 DAC (I2S output only)
 * - PDM microphone (I2S input)
 * - TCA9554 GPIO expander (I2C)
 * - 16MB Flash, 8MB PSRAM
 *
 * Reference: ESP32-S3-Touch-LCD-1.46 wiki
 * https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-1.46
 */

#define BOARD_NAME                  "ESP32-S3-Touch-LCD-1.46"
#define BOARD_HAS_AMOLED            0
#define BOARD_HAS_ES8311            0
#define BOARD_HAS_ES7210            0
#define BOARD_HAS_AXP2101           0
#define BOARD_HAS_PCM5101           1
#define BOARD_HAS_TCA9554           1

/* Display: SPD2010 QSPI TFT 412x412 */
#define DISPLAY_WIDTH               412
#define DISPLAY_HEIGHT              412
#define DISPLAY_QSPI_HOST           SPI2_HOST
#define DISPLAY_QSPI_CLK_HZ         40000000
#define DISPLAY_PIN_SCK             40
#define DISPLAY_PIN_D0              46
#define DISPLAY_PIN_D1              45
#define DISPLAY_PIN_D2              42
#define DISPLAY_PIN_D3              41
#define DISPLAY_PIN_CS              21
#define DISPLAY_PIN_TE              18
#define DISPLAY_PIN_BL              5      /* Backlight PWM */
/* RST via TCA9554 EXIO2 */

/* Touch: SPD2010 (I2C @ 0x53) */
#define TOUCH_I2C_ADDR              0x53
#define TOUCH_PIN_SDA               11
#define TOUCH_PIN_SCL               10
#define TOUCH_PIN_INT               4
/* RST via TCA9554 EXIO1 */

/* Shared I2C bus */
#define I2C_MASTER_NUM              I2C_NUM_0
#define I2C_MASTER_FREQ_HZ          400000
#define I2C_PIN_SDA                 11
#define I2C_PIN_SCL                 10

/* GPIO Expander: TCA9554 */
#define TCA9554_I2C_ADDR            0x20
#define TCA9554_EXIO_LCD_RST        2
#define TCA9554_EXIO_TP_RST         1

/* Audio output: PCM5101 DAC (I2S) */
#define AUDIO_I2S_OUT_NUM           I2S_NUM_0
#define AUDIO_SAMPLE_RATE           16000
#define AUDIO_PIN_BCK               48
#define AUDIO_PIN_LRCK              38
#define AUDIO_PIN_DIN               47

/* Audio input: PDM Microphone */
#define AUDIO_I2S_IN_NUM            I2S_NUM_1
#define MIC_PIN_WS                  2
#define MIC_PIN_SCK                 15
#define MIC_PIN_SD                  39

/* Buttons */
#define BUTTON_BOOT_PIN             0
#define BUTTON_PWR_PIN              6

/* Battery power latch (hold high to keep powered) */
#define POWER_LATCH_PIN             7

#else
#error "No board selected. Run 'idf.py menuconfig' and select a target board."
#endif

/* Common configuration */
#define AUDIO_BITS_PER_SAMPLE       16
#define AUDIO_CHANNELS              1  /* Mono for voice */
