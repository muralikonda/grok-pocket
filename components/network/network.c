/*
 * Grok Pocket - Network Component Implementation
 * SPDX-License-Identifier: MIT
 *
 * Handles Wi-Fi connectivity and HTTP communication with the bridge.
 */

#include "network.h"
#include "board_config.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_http_client.h"
#include "esp_mac.h"
#include "esp_tls.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "cJSON.h"
#include "mbedtls/base64.h"
#include <string.h>
#include <stdlib.h>

static const char *TAG = "network";

#define WIFI_CONNECTED_BIT  BIT0
#define WIFI_FAIL_BIT       BIT1

static EventGroupHandle_t s_wifi_event_group;
static wifi_event_callback_t s_event_callback = NULL;
static int s_retry_num = 0;
static char s_device_id[32] = {0};
static bool s_connected = false;

static void wifi_event_handler(void *arg, esp_event_base_t event_base,
                                int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT) {
        switch (event_id) {
            case WIFI_EVENT_STA_START:
                esp_wifi_connect();
                break;
            case WIFI_EVENT_STA_DISCONNECTED:
                s_connected = false;
                if (s_retry_num < CONFIG_GROK_POCKET_WIFI_MAX_RETRY) {
                    esp_wifi_connect();
                    s_retry_num++;
                    ESP_LOGI(TAG, "Retrying WiFi connection (%d/%d)",
                             s_retry_num, CONFIG_GROK_POCKET_WIFI_MAX_RETRY);
                } else {
                    xEventGroupSetBits(s_wifi_event_group, WIFI_FAIL_BIT);
                }
                if (s_event_callback) {
                    s_event_callback(GROK_WIFI_EVENT_DISCONNECTED);
                }
                break;
            case WIFI_EVENT_STA_CONNECTED:
                ESP_LOGI(TAG, "Connected to WiFi");
                break;
        }
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        ESP_LOGI(TAG, "Got IP: " IPSTR, IP2STR(&event->ip_info.ip));
        s_retry_num = 0;
        s_connected = true;
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
        if (s_event_callback) {
            s_event_callback(GROK_WIFI_EVENT_CONNECTED);
        }
    }
}

esp_err_t network_init(wifi_event_callback_t callback)
{
    s_event_callback = callback;
    s_wifi_event_group = xEventGroupCreate();

    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_WIFI_STA);
    snprintf(s_device_id, sizeof(s_device_id), "grok-pocket-%02X%02X%02X",
             mac[3], mac[4], mac[5]);
    ESP_LOGI(TAG, "Device ID: %s", s_device_id);

    ESP_ERROR_CHECK(esp_netif_init());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
        ESP_EVENT_ANY_ID, &wifi_event_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
        IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL, NULL));

    return ESP_OK;
}

esp_err_t network_connect(void)
{
    wifi_config_t wifi_config = {0};

#ifdef CONFIG_GROK_POCKET_WIFI_SSID
    const char *ssid = CONFIG_GROK_POCKET_WIFI_SSID;
    if (ssid[0] != '\0') {
        strncpy((char *)wifi_config.sta.ssid, CONFIG_GROK_POCKET_WIFI_SSID,
                sizeof(wifi_config.sta.ssid) - 1);
        strncpy((char *)wifi_config.sta.password, CONFIG_GROK_POCKET_WIFI_PASSWORD,
                sizeof(wifi_config.sta.password) - 1);
        wifi_config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
        wifi_config.sta.pmf_cfg.capable = true;
        wifi_config.sta.pmf_cfg.required = false;
        ESP_LOGI(TAG, "Connecting to %s", CONFIG_GROK_POCKET_WIFI_SSID);
    } else
#endif
    {
        nvs_handle_t nvs;
        if (nvs_open("wifi", NVS_READONLY, &nvs) == ESP_OK) {
            size_t ssid_len = sizeof(wifi_config.sta.ssid);
            size_t pass_len = sizeof(wifi_config.sta.password);
            nvs_get_str(nvs, "ssid", (char *)wifi_config.sta.ssid, &ssid_len);
            nvs_get_str(nvs, "password", (char *)wifi_config.sta.password, &pass_len);
            nvs_close(nvs);
            ESP_LOGI(TAG, "Loaded WiFi credentials from NVS");
        } else {
            ESP_LOGW(TAG, "No WiFi credentials configured");
            return ESP_ERR_NOT_FOUND;
        }
    }

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group,
        WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
        pdFALSE, pdFALSE, pdMS_TO_TICKS(30000));

    if (bits & WIFI_CONNECTED_BIT) {
        return ESP_OK;
    } else if (bits & WIFI_FAIL_BIT) {
        ESP_LOGE(TAG, "Failed to connect to WiFi");
        return ESP_FAIL;
    } else {
        ESP_LOGE(TAG, "WiFi connection timeout");
        return ESP_ERR_TIMEOUT;
    }
}

esp_err_t network_disconnect(void)
{
    return esp_wifi_disconnect();
}

bool network_is_connected(void)
{
    return s_connected;
}

typedef struct {
    char *buffer;
    size_t len;
    size_t capacity;
} http_response_t;

static esp_err_t http_event_handler(esp_http_client_event_t *evt)
{
    http_response_t *resp = (http_response_t *)evt->user_data;

    switch (evt->event_id) {
        case HTTP_EVENT_ON_DATA:
            if (resp && evt->data_len > 0) {
                size_t new_len = resp->len + evt->data_len;
                if (new_len >= resp->capacity) {
                    size_t new_cap = resp->capacity * 2;
                    if (new_cap < new_len + 1) new_cap = new_len + 1;
                    char *new_buf = realloc(resp->buffer, new_cap);
                    if (!new_buf) {
                        ESP_LOGE(TAG, "Failed to reallocate response buffer");
                        return ESP_FAIL;
                    }
                    resp->buffer = new_buf;
                    resp->capacity = new_cap;
                }
                memcpy(resp->buffer + resp->len, evt->data, evt->data_len);
                resp->len = new_len;
                resp->buffer[resp->len] = '\0';
            }
            break;
        default:
            break;
    }
    return ESP_OK;
}

int network_upload_audio(const int16_t *samples, size_t num_samples,
                          char **reply_text, uint8_t **reply_audio,
                          size_t *reply_audio_len)
{
    if (!s_connected) {
        ESP_LOGE(TAG, "Not connected to WiFi");
        return -1;
    }

    *reply_text = NULL;
    *reply_audio = NULL;
    *reply_audio_len = 0;

    size_t audio_bytes = num_samples * sizeof(int16_t);

    size_t wav_size = 44 + audio_bytes;
    uint8_t *wav_buffer = malloc(wav_size);
    if (!wav_buffer) {
        ESP_LOGE(TAG, "Failed to allocate WAV buffer");
        return -1;
    }

    uint8_t wav_header[44] = {
        'R', 'I', 'F', 'F',
        (wav_size - 8) & 0xFF, ((wav_size - 8) >> 8) & 0xFF,
        ((wav_size - 8) >> 16) & 0xFF, ((wav_size - 8) >> 24) & 0xFF,
        'W', 'A', 'V', 'E',
        'f', 'm', 't', ' ',
        16, 0, 0, 0,
        1, 0,
        1, 0,
        (CONFIG_GROK_POCKET_AUDIO_SAMPLE_RATE) & 0xFF,
        (CONFIG_GROK_POCKET_AUDIO_SAMPLE_RATE >> 8) & 0xFF,
        (CONFIG_GROK_POCKET_AUDIO_SAMPLE_RATE >> 16) & 0xFF,
        (CONFIG_GROK_POCKET_AUDIO_SAMPLE_RATE >> 24) & 0xFF,
        (CONFIG_GROK_POCKET_AUDIO_SAMPLE_RATE * 2) & 0xFF,
        (CONFIG_GROK_POCKET_AUDIO_SAMPLE_RATE * 2 >> 8) & 0xFF,
        (CONFIG_GROK_POCKET_AUDIO_SAMPLE_RATE * 2 >> 16) & 0xFF,
        (CONFIG_GROK_POCKET_AUDIO_SAMPLE_RATE * 2 >> 24) & 0xFF,
        2, 0,
        16, 0,
        'd', 'a', 't', 'a',
        audio_bytes & 0xFF, (audio_bytes >> 8) & 0xFF,
        (audio_bytes >> 16) & 0xFF, (audio_bytes >> 24) & 0xFF
    };

    memcpy(wav_buffer, wav_header, 44);
    memcpy(wav_buffer + 44, samples, audio_bytes);

    http_response_t response = {
        .buffer = malloc(4096),
        .len = 0,
        .capacity = 4096
    };

    if (!response.buffer) {
        free(wav_buffer);
        return -1;
    }

    char url[256];
    snprintf(url, sizeof(url), "%s?device_id=%s",
             CONFIG_GROK_POCKET_BRIDGE_URL, s_device_id);

    esp_http_client_config_t config = {
        .url = url,
        .method = HTTP_METHOD_POST,
        .timeout_ms = CONFIG_GROK_POCKET_BRIDGE_TIMEOUT_MS,
        .event_handler = http_event_handler,
        .user_data = &response,
        .use_global_ca_store = true,
    };

    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (!client) {
        free(wav_buffer);
        free(response.buffer);
        return -1;
    }

    esp_http_client_set_header(client, "Content-Type", "audio/wav");

    ESP_LOGI(TAG, "Uploading %zu bytes of audio to %s", wav_size, url);

    esp_err_t err = esp_http_client_open(client, wav_size);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to open connection: %s", esp_err_to_name(err));
        esp_http_client_cleanup(client);
        free(wav_buffer);
        free(response.buffer);
        return -1;
    }

    int written = esp_http_client_write(client, (const char *)wav_buffer, wav_size);
    free(wav_buffer);

    if (written < 0) {
        ESP_LOGE(TAG, "Failed to write audio data");
        esp_http_client_cleanup(client);
        free(response.buffer);
        return -1;
    }

    int content_length = esp_http_client_fetch_headers(client);
    int status_code = esp_http_client_get_status_code(client);

    ESP_LOGI(TAG, "Response: status=%d, content_length=%d", status_code, content_length);

    if (content_length > 0) {
        char *read_buf = malloc(1024);
        if (read_buf) {
            int read_len;
            while ((read_len = esp_http_client_read(client, read_buf, 1024)) > 0) {
                if (response.len + read_len >= response.capacity) {
                    size_t new_cap = response.capacity * 2;
                    char *new_buf = realloc(response.buffer, new_cap);
                    if (new_buf) {
                        response.buffer = new_buf;
                        response.capacity = new_cap;
                    }
                }
                if (response.len + read_len < response.capacity) {
                    memcpy(response.buffer + response.len, read_buf, read_len);
                    response.len += read_len;
                    response.buffer[response.len] = '\0';
                }
            }
            free(read_buf);
        }
    }

    esp_http_client_close(client);
    esp_http_client_cleanup(client);

    if (status_code != 200) {
        ESP_LOGE(TAG, "HTTP error: %d", status_code);
        free(response.buffer);
        return -1;
    }

    if (response.len > 0) {
        cJSON *json = cJSON_Parse(response.buffer);
        if (json) {
            cJSON *text = cJSON_GetObjectItem(json, "reply_text");
            if (text && cJSON_IsString(text)) {
                *reply_text = strdup(text->valuestring);
            }

            cJSON *audio = cJSON_GetObjectItem(json, "reply_audio");
            if (audio && cJSON_IsString(audio)) {
                size_t base64_len = strlen(audio->valuestring);
                size_t decoded_len = base64_len * 3 / 4 + 4;
                *reply_audio = malloc(decoded_len);
                if (*reply_audio) {
                    int ret = mbedtls_base64_decode(*reply_audio, decoded_len,
                        reply_audio_len,
                        (const unsigned char *)audio->valuestring, base64_len);
                    if (ret != 0) {
                        free(*reply_audio);
                        *reply_audio = NULL;
                        *reply_audio_len = 0;
                    }
                }
            }

            cJSON_Delete(json);
        }
    }

    free(response.buffer);

    ESP_LOGI(TAG, "Reply: text=%s, audio=%zu bytes",
             *reply_text ? *reply_text : "(none)", *reply_audio_len);

    return 0;
}

const char *network_get_device_id(void)
{
    return s_device_id;
}
