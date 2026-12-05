/*
 * Grok Pocket - ES8311 Audio Codec Driver
 * SPDX-License-Identifier: MIT
 *
 * ES8311 is a low-power mono audio codec with integrated headphone driver.
 * Datasheet: Everest Semiconductor ES8311
 */

#pragma once

#include "esp_err.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t es8311_init(void);
esp_err_t es8311_deinit(void);
esp_err_t es8311_set_volume(uint8_t volume_percent);
esp_err_t es8311_mute(bool enable);
esp_err_t es8311_set_mic_gain(uint8_t gain_db);

#ifdef __cplusplus
}
#endif
