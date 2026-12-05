/*
 * Grok Pocket - Audio Component
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t audio_init(void);
void audio_deinit(void);

esp_err_t audio_start_recording(void);
esp_err_t audio_stop_recording(void);
const int16_t *audio_get_recording(size_t *out_samples);
void audio_clear_recording(void);
bool audio_is_recording(void);

esp_err_t audio_play(const int16_t *samples, size_t num_samples);
esp_err_t audio_stop_playback(void);
bool audio_is_playing(void);

esp_err_t audio_set_speaker_volume(uint8_t volume_percent);
esp_err_t audio_set_mic_gain(uint8_t gain_db);

#ifdef __cplusplus
}
#endif
