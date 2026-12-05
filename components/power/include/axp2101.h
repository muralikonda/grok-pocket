/*
 * Grok Pocket - AXP2101 PMU Driver
 * SPDX-License-Identifier: MIT
 *
 * AXP2101 is a highly integrated power management IC by X-Powers.
 */

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t axp2101_init(void);
int axp2101_get_battery_percent(void);
float axp2101_get_battery_voltage(void);
bool axp2101_is_charging(void);
void axp2101_prepare_sleep(void);

#ifdef __cplusplus
}
#endif
