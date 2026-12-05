/*
 * Grok Pocket - Network Component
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

typedef enum {
    GROK_WIFI_EVENT_CONNECTED,
    GROK_WIFI_EVENT_DISCONNECTED,
    GROK_WIFI_EVENT_GOT_IP,
    GROK_WIFI_EVENT_PROVISIONING
} grok_wifi_event_t;

typedef void (*wifi_event_callback_t)(grok_wifi_event_t event);

esp_err_t network_init(wifi_event_callback_t callback);
esp_err_t network_connect(void);
esp_err_t network_disconnect(void);
bool network_is_connected(void);

int network_upload_audio(const int16_t *samples, size_t num_samples,
                          char **reply_text, uint8_t **reply_audio,
                          size_t *reply_audio_len);

const char *network_get_device_id(void);

#ifdef __cplusplus
}
#endif
