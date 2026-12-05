/*
 * Grok Pocket - Audio Component Implementation
 * SPDX-License-Identifier: MIT
 *
 * Handles audio recording (microphone) and playback (speaker) using I2S.
 * Supports ES8311+ES7210 (AMOLED board) and PCM5101+PDM mic (LCD board).
 */

#include "audio.h"
#include "board_config.h"
#include "esp_log.h"
#include "driver/i2s_std.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include <string.h>
#include <stdlib.h>

#if BOARD_HAS_ES8311
#include "es8311.h"
#endif
#if BOARD_HAS_ES7210
#include "es7210.h"
#endif

static const char *TAG = "audio";

#define AUDIO_BUFFER_SIZE    (CONFIG_GROK_POCKET_AUDIO_SAMPLE_RATE * \
                              CONFIG_GROK_POCKET_AUDIO_MAX_DURATION_SEC)

static i2s_chan_handle_t s_tx_handle = NULL;
static i2s_chan_handle_t s_rx_handle = NULL;
static int16_t *s_record_buffer = NULL;
static size_t s_record_samples = 0;
static bool s_recording = false;
static bool s_playing = false;
static SemaphoreHandle_t s_audio_mutex = NULL;
static TaskHandle_t s_record_task = NULL;
static TaskHandle_t s_playback_task = NULL;

static void record_task(void *arg)
{
    size_t bytes_read;
    int16_t dma_buffer[512];
    int silence_samples = 0;
    const int silence_threshold = CONFIG_GROK_POCKET_AUDIO_SILENCE_THRESHOLD;
    const int silence_stop_samples = (CONFIG_GROK_POCKET_AUDIO_SILENCE_DURATION_MS *
                                      CONFIG_GROK_POCKET_AUDIO_SAMPLE_RATE) / 1000;

    ESP_LOGI(TAG, "Recording started");

    while (s_recording && s_record_samples < AUDIO_BUFFER_SIZE) {
        esp_err_t ret = i2s_channel_read(s_rx_handle, dma_buffer, sizeof(dma_buffer),
                                          &bytes_read, pdMS_TO_TICKS(100));
        if (ret != ESP_OK) {
            ESP_LOGW(TAG, "I2S read error: %s", esp_err_to_name(ret));
            continue;
        }

        size_t samples_read = bytes_read / sizeof(int16_t);

        xSemaphoreTake(s_audio_mutex, portMAX_DELAY);

        for (size_t i = 0; i < samples_read && s_record_samples < AUDIO_BUFFER_SIZE; i++) {
            s_record_buffer[s_record_samples++] = dma_buffer[i];

            if (abs(dma_buffer[i]) < silence_threshold) {
                silence_samples++;
            } else {
                silence_samples = 0;
            }
        }

        xSemaphoreGive(s_audio_mutex);

        if (silence_samples >= silence_stop_samples && s_record_samples > silence_stop_samples) {
            ESP_LOGI(TAG, "Silence detected, stopping");
            break;
        }
    }

    ESP_LOGI(TAG, "Recording complete: %zu samples (%.1f sec)",
             s_record_samples, (float)s_record_samples / CONFIG_GROK_POCKET_AUDIO_SAMPLE_RATE);

    s_recording = false;
    s_record_task = NULL;
    vTaskDelete(NULL);
}

static void playback_task(void *arg)
{
    struct {
        const int16_t *samples;
        size_t num_samples;
    } *params = arg;

    size_t bytes_written;
    size_t offset = 0;
    const size_t chunk_samples = 512;

    ESP_LOGI(TAG, "Playback started: %zu samples", params->num_samples);

#if BOARD_HAS_ES8311
    gpio_set_level(AUDIO_PIN_PA_EN, 1);
#endif

    while (s_playing && offset < params->num_samples) {
        size_t to_write = params->num_samples - offset;
        if (to_write > chunk_samples) to_write = chunk_samples;

        esp_err_t ret = i2s_channel_write(s_tx_handle,
            &params->samples[offset], to_write * sizeof(int16_t),
            &bytes_written, pdMS_TO_TICKS(100));

        if (ret != ESP_OK) {
            ESP_LOGW(TAG, "I2S write error: %s", esp_err_to_name(ret));
        }

        offset += bytes_written / sizeof(int16_t);
    }

#if BOARD_HAS_ES8311
    gpio_set_level(AUDIO_PIN_PA_EN, 0);
#endif

    ESP_LOGI(TAG, "Playback complete");
    free((void *)params);

    s_playing = false;
    s_playback_task = NULL;
    vTaskDelete(NULL);
}

esp_err_t audio_init(void)
{
    esp_err_t ret;

    s_audio_mutex = xSemaphoreCreateMutex();
    if (!s_audio_mutex) {
        return ESP_ERR_NO_MEM;
    }

    s_record_buffer = heap_caps_malloc(AUDIO_BUFFER_SIZE * sizeof(int16_t),
                                        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!s_record_buffer) {
        ESP_LOGE(TAG, "Failed to allocate recording buffer");
        return ESP_ERR_NO_MEM;
    }

#if BOARD_HAS_ES8311
    gpio_config_t pa_conf = {
        .pin_bit_mask = (1ULL << AUDIO_PIN_PA_EN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&pa_conf);
    gpio_set_level(AUDIO_PIN_PA_EN, 0);

    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(AUDIO_I2S_NUM, I2S_ROLE_MASTER);
    chan_cfg.auto_clear = true;
    ret = i2s_new_channel(&chan_cfg, &s_tx_handle, &s_rx_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to create I2S channel: %s", esp_err_to_name(ret));
        return ret;
    }

    i2s_std_config_t std_cfg = {
        .clk_cfg = {
            .sample_rate_hz = CONFIG_GROK_POCKET_AUDIO_SAMPLE_RATE,
            .clk_src = I2S_CLK_SRC_DEFAULT,
            .mclk_multiple = I2S_MCLK_MULTIPLE_256,
        },
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
        .gpio_cfg = {
            .mclk = AUDIO_PIN_MCLK,
            .bclk = AUDIO_PIN_BCLK,
            .ws = AUDIO_PIN_WS,
            .dout = AUDIO_PIN_DOUT,
            .din = AUDIO_PIN_DIN,
            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv = false,
            },
        },
    };

    ret = i2s_channel_init_std_mode(s_tx_handle, &std_cfg);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to init TX channel: %s", esp_err_to_name(ret));
        return ret;
    }

    ret = i2s_channel_init_std_mode(s_rx_handle, &std_cfg);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to init RX channel: %s", esp_err_to_name(ret));
        return ret;
    }

    ret = es8311_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "ES8311 init failed: %s", esp_err_to_name(ret));
        return ret;
    }

    ret = es7210_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "ES7210 init failed: %s", esp_err_to_name(ret));
        return ret;
    }

    i2s_channel_enable(s_tx_handle);
    i2s_channel_enable(s_rx_handle);

#elif BOARD_HAS_PCM5101
    i2s_chan_config_t tx_chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(AUDIO_I2S_OUT_NUM, I2S_ROLE_MASTER);
    ret = i2s_new_channel(&tx_chan_cfg, &s_tx_handle, NULL);
    if (ret != ESP_OK) return ret;

    i2s_std_config_t tx_std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(CONFIG_GROK_POCKET_AUDIO_SAMPLE_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = AUDIO_PIN_BCK,
            .ws = AUDIO_PIN_LRCK,
            .dout = AUDIO_PIN_DIN,
            .din = I2S_GPIO_UNUSED,
        },
    };
    ret = i2s_channel_init_std_mode(s_tx_handle, &tx_std_cfg);
    if (ret != ESP_OK) return ret;

    i2s_chan_config_t rx_chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(AUDIO_I2S_IN_NUM, I2S_ROLE_MASTER);
    ret = i2s_new_channel(&rx_chan_cfg, NULL, &s_rx_handle);
    if (ret != ESP_OK) return ret;

    i2s_std_config_t rx_std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(CONFIG_GROK_POCKET_AUDIO_SAMPLE_RATE),
        .slot_cfg = I2S_STD_MSB_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = MIC_PIN_SCK,
            .ws = MIC_PIN_WS,
            .dout = I2S_GPIO_UNUSED,
            .din = MIC_PIN_SD,
        },
    };
    ret = i2s_channel_init_std_mode(s_rx_handle, &rx_std_cfg);
    if (ret != ESP_OK) return ret;

    i2s_channel_enable(s_tx_handle);
    i2s_channel_enable(s_rx_handle);
#endif

    ESP_LOGI(TAG, "Audio initialized at %d Hz", CONFIG_GROK_POCKET_AUDIO_SAMPLE_RATE);
    return ESP_OK;
}

void audio_deinit(void)
{
    audio_stop_recording();
    audio_stop_playback();

    if (s_tx_handle) {
        i2s_channel_disable(s_tx_handle);
        i2s_del_channel(s_tx_handle);
        s_tx_handle = NULL;
    }

    if (s_rx_handle) {
        i2s_channel_disable(s_rx_handle);
        i2s_del_channel(s_rx_handle);
        s_rx_handle = NULL;
    }

    if (s_record_buffer) {
        free(s_record_buffer);
        s_record_buffer = NULL;
    }

    if (s_audio_mutex) {
        vSemaphoreDelete(s_audio_mutex);
        s_audio_mutex = NULL;
    }

    ESP_LOGI(TAG, "Audio deinitialized");
}

esp_err_t audio_start_recording(void)
{
    if (s_recording) {
        return ESP_ERR_INVALID_STATE;
    }

    xSemaphoreTake(s_audio_mutex, portMAX_DELAY);
    s_record_samples = 0;
    xSemaphoreGive(s_audio_mutex);

    s_recording = true;

    BaseType_t ret = xTaskCreatePinnedToCore(record_task, "record", 4096, NULL, 10, &s_record_task, 0);
    if (ret != pdPASS) {
        s_recording = false;
        return ESP_ERR_NO_MEM;
    }

    return ESP_OK;
}

esp_err_t audio_stop_recording(void)
{
    s_recording = false;

    if (s_record_task) {
        int timeout = 10;
        while (s_record_task && timeout-- > 0) {
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }

    return ESP_OK;
}

const int16_t *audio_get_recording(size_t *out_samples)
{
    xSemaphoreTake(s_audio_mutex, portMAX_DELAY);
    *out_samples = s_record_samples;
    xSemaphoreGive(s_audio_mutex);
    return s_record_buffer;
}

void audio_clear_recording(void)
{
    xSemaphoreTake(s_audio_mutex, portMAX_DELAY);
    s_record_samples = 0;
    xSemaphoreGive(s_audio_mutex);
}

bool audio_is_recording(void)
{
    return s_recording;
}

esp_err_t audio_play(const int16_t *samples, size_t num_samples)
{
    if (s_playing) {
        return ESP_ERR_INVALID_STATE;
    }

    struct {
        const int16_t *samples;
        size_t num_samples;
    } *params = malloc(sizeof(*params));

    if (!params) {
        return ESP_ERR_NO_MEM;
    }

    params->samples = samples;
    params->num_samples = num_samples;

    s_playing = true;

    BaseType_t ret = xTaskCreatePinnedToCore(playback_task, "playback", 4096, params, 10, &s_playback_task, 0);
    if (ret != pdPASS) {
        free(params);
        s_playing = false;
        return ESP_ERR_NO_MEM;
    }

    return ESP_OK;
}

esp_err_t audio_stop_playback(void)
{
    s_playing = false;

    if (s_playback_task) {
        int timeout = 10;
        while (s_playback_task && timeout-- > 0) {
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }

    return ESP_OK;
}

bool audio_is_playing(void)
{
    return s_playing;
}

esp_err_t audio_set_speaker_volume(uint8_t volume_percent)
{
#if BOARD_HAS_ES8311
    return es8311_set_volume(volume_percent);
#else
    return ESP_OK;
#endif
}

esp_err_t audio_set_mic_gain(uint8_t gain_db)
{
#if BOARD_HAS_ES7210
    return es7210_set_gain(gain_db);
#else
    return ESP_OK;
#endif
}
