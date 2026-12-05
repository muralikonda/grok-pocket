/*
 * Grok Pocket - Display Component
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "esp_err.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t display_init(void);
void display_deinit(void);

void display_set_brightness(uint8_t brightness);
void display_on(void);
void display_off(void);

void *display_get_panel_handle(void);
void *display_get_io_handle(void);

uint16_t display_get_width(void);
uint16_t display_get_height(void);

#ifdef __cplusplus
}
#endif
