/*
 * Grok Pocket - User Interface Component
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "esp_err.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t ui_init(void);

void ui_show_splash(void);
void ui_show_connecting(void);
void ui_show_ready(void);
void ui_show_recording(void);
void ui_show_uploading(void);
void ui_show_playing(void);
void ui_show_error(const char *message);
void ui_show_reply(const char *text);
void ui_show_low_battery(void);
void ui_show_sleep_screen(void);

void ui_update_battery(int percent);

#ifdef __cplusplus
}
#endif
