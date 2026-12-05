/*
 * Grok Pocket - Touch/Button Input Component
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*ptt_callback_t)(bool pressed);

esp_err_t touch_init(ptt_callback_t callback);
void touch_deinit(void);

bool touch_is_pressed(void);

#ifdef __cplusplus
}
#endif
