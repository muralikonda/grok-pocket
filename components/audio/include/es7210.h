/*
 * Grok Pocket - ES7210 Microphone ADC Driver
 * SPDX-License-Identifier: MIT
 *
 * ES7210 is a high-performance 4-channel audio ADC.
 * Datasheet: Everest Semiconductor ES7210
 */

#pragma once

#include "esp_err.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t es7210_init(void);
esp_err_t es7210_deinit(void);
esp_err_t es7210_set_gain(uint8_t gain_db);

#ifdef __cplusplus
}
#endif
