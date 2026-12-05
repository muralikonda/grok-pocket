/*
 * Grok Pocket - Power Management Component
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t power_init(void);
void power_deinit(void);

int power_get_battery_percent(void);
float power_get_battery_voltage(void);
bool power_is_charging(void);

void power_prepare_sleep(void);

#ifdef __cplusplus
}
#endif
