/*
 * Grok Pocket - Main Application
 * SPDX-License-Identifier: MIT
 *
 * Push-to-talk voice device for Grok Bot on ESP32-S3
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "esp_timer.h"
#include "esp_pm.h"
#include "esp_sleep.h"

#include "board_config.h"
#include "audio.h"
#include "display.h"
#include "network.h"
#include "power.h"
#include "touch.h"
#include "ui.h"

static const char *TAG = "grok-pocket";

#define EVENT_WIFI_CONNECTED   BIT0
#define EVENT_PTT_PRESSED      BIT1
#define EVENT_PTT_RELEASED     BIT2
#define EVENT_RECORDING_DONE   BIT3
#define EVENT_REPLY_RECEIVED   BIT4
#define EVENT_PLAYBACK_DONE    BIT5
#define EVENT_IDLE_TIMEOUT     BIT6

static EventGroupHandle_t s_app_events;
static esp_timer_handle_t s_idle_timer;

typedef enum {
    APP_STATE_INIT,
    APP_STATE_CONNECTING,
    APP_STATE_IDLE,
    APP_STATE_RECORDING,
    APP_STATE_UPLOADING,
    APP_STATE_PLAYING,
    APP_STATE_ERROR,
    APP_STATE_SLEEP
} app_state_t;

static app_state_t s_app_state = APP_STATE_INIT;

static void idle_timer_callback(void *arg)
{
    xEventGroupSetBits(s_app_events, EVENT_IDLE_TIMEOUT);
}

static void reset_idle_timer(void)
{
#if CONFIG_GROK_POCKET_IDLE_TIMEOUT_SEC > 0
    esp_timer_stop(s_idle_timer);
    esp_timer_start_once(s_idle_timer,
        (uint64_t)CONFIG_GROK_POCKET_IDLE_TIMEOUT_SEC * 1000000ULL);
#endif
}

static void ptt_callback(bool pressed)
{
    if (pressed) {
        xEventGroupSetBits(s_app_events, EVENT_PTT_PRESSED);
    } else {
        xEventGroupSetBits(s_app_events, EVENT_PTT_RELEASED);
    }
}

static void wifi_event_callback(grok_wifi_event_t event)
{
    switch (event) {
        case GROK_WIFI_EVENT_CONNECTED:
            xEventGroupSetBits(s_app_events, EVENT_WIFI_CONNECTED);
            break;
        case GROK_WIFI_EVENT_DISCONNECTED:
            xEventGroupClearBits(s_app_events, EVENT_WIFI_CONNECTED);
            break;
        default:
            break;
    }
}

static void enter_deep_sleep(void)
{
    ESP_LOGI(TAG, "Entering deep sleep");
    s_app_state = APP_STATE_SLEEP;
    ui_show_sleep_screen();
    vTaskDelay(pdMS_TO_TICKS(500));

    display_deinit();
    audio_deinit();

#if BOARD_HAS_AXP2101
    power_prepare_sleep();
#endif

#ifdef BUTTON_PWR_PIN
    esp_sleep_enable_ext0_wakeup(BUTTON_PWR_PIN, 0);
#else
    esp_sleep_enable_ext0_wakeup(BUTTON_BOOT_PIN, 0);
#endif

    esp_deep_sleep_start();
}

static void app_main_task(void *arg)
{
    EventBits_t bits;
    char *reply_text = NULL;
    uint8_t *reply_audio = NULL;
    size_t reply_audio_len = 0;

    ESP_LOGI(TAG, "Starting main application loop");

    s_app_state = APP_STATE_CONNECTING;
    ui_show_connecting();

    network_connect();

    while (1) {
        bits = xEventGroupWaitBits(s_app_events,
            EVENT_WIFI_CONNECTED | EVENT_PTT_PRESSED | EVENT_PTT_RELEASED |
            EVENT_RECORDING_DONE | EVENT_IDLE_TIMEOUT,
            pdTRUE, pdFALSE, pdMS_TO_TICKS(100));

        if (bits & EVENT_WIFI_CONNECTED) {
            if (s_app_state == APP_STATE_CONNECTING) {
                ESP_LOGI(TAG, "WiFi connected");
                s_app_state = APP_STATE_IDLE;
                ui_show_ready();
                reset_idle_timer();
            }
        }

        if (bits & EVENT_PTT_PRESSED) {
            if (s_app_state == APP_STATE_IDLE) {
                ESP_LOGI(TAG, "Starting recording");
                s_app_state = APP_STATE_RECORDING;
                ui_show_recording();
                audio_start_recording();
                reset_idle_timer();
            }
        }

        if (bits & EVENT_PTT_RELEASED) {
            if (s_app_state == APP_STATE_RECORDING) {
                ESP_LOGI(TAG, "Stopping recording");
                audio_stop_recording();

                s_app_state = APP_STATE_UPLOADING;
                ui_show_uploading();

                size_t audio_len;
                const int16_t *audio_data = audio_get_recording(&audio_len);

                if (audio_len > 0) {
                    int ret = network_upload_audio(audio_data, audio_len,
                        &reply_text, &reply_audio, &reply_audio_len);

                    if (ret == 0) {
                        ui_show_reply(reply_text);

                        if (reply_audio && reply_audio_len > 0) {
                            s_app_state = APP_STATE_PLAYING;
                            ui_show_playing();
                            audio_play((const int16_t *)reply_audio,
                                reply_audio_len / sizeof(int16_t));
                        }

                        if (reply_text) {
                            free(reply_text);
                            reply_text = NULL;
                        }
                        if (reply_audio) {
                            free(reply_audio);
                            reply_audio = NULL;
                            reply_audio_len = 0;
                        }
                    } else {
                        ESP_LOGE(TAG, "Upload failed: %d", ret);
                        s_app_state = APP_STATE_ERROR;
                        ui_show_error("Upload failed");
                    }
                } else {
                    ESP_LOGW(TAG, "No audio recorded");
                    ui_show_error("No audio");
                }

                audio_clear_recording();

                vTaskDelay(pdMS_TO_TICKS(2000));
                s_app_state = APP_STATE_IDLE;
                ui_show_ready();
                reset_idle_timer();
            }
        }

        if (bits & EVENT_IDLE_TIMEOUT) {
            if (s_app_state == APP_STATE_IDLE) {
                enter_deep_sleep();
            }
        }

        int battery_pct = power_get_battery_percent();
        ui_update_battery(battery_pct);

        if (battery_pct > 0 && battery_pct < CONFIG_GROK_POCKET_LOW_BATTERY_THRESHOLD) {
            ui_show_low_battery();
        }

        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "Grok Pocket starting on %s", BOARD_NAME);
    ESP_LOGI(TAG, "Free heap: %lu bytes", esp_get_free_heap_size());

    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_ERROR_CHECK(esp_event_loop_create_default());

    s_app_events = xEventGroupCreate();
    configASSERT(s_app_events);

#if CONFIG_GROK_POCKET_IDLE_TIMEOUT_SEC > 0
    const esp_timer_create_args_t idle_timer_args = {
        .callback = idle_timer_callback,
        .name = "idle_timer"
    };
    ESP_ERROR_CHECK(esp_timer_create(&idle_timer_args, &s_idle_timer));
#endif

    ESP_LOGI(TAG, "Initializing power management");
    ESP_ERROR_CHECK(power_init());

    ESP_LOGI(TAG, "Initializing display");
    ESP_ERROR_CHECK(display_init());

    ESP_LOGI(TAG, "Initializing UI");
    ESP_ERROR_CHECK(ui_init());
    ui_show_splash();

    ESP_LOGI(TAG, "Initializing audio");
    ESP_ERROR_CHECK(audio_init());

    ESP_LOGI(TAG, "Initializing touch");
    ESP_ERROR_CHECK(touch_init(ptt_callback));

    ESP_LOGI(TAG, "Initializing network");
    ESP_ERROR_CHECK(network_init(wifi_event_callback));

    xTaskCreatePinnedToCore(app_main_task, "app_main", 8192, NULL, 5, NULL, 1);

    ESP_LOGI(TAG, "Initialization complete");
}
