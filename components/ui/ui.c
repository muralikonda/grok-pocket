/*
 * Grok Pocket - User Interface Implementation
 * SPDX-License-Identifier: MIT
 *
 * LVGL-based round-safe UI for the voice assistant.
 * Uses a central circular area to avoid clipping on round displays.
 */

#include "ui.h"
#include "board_config.h"
#include "display.h"
#include "esp_log.h"
#include "lvgl.h"
#include "esp_lvgl_port.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>

static const char *TAG = "ui";

static lv_obj_t *s_screen = NULL;
static lv_obj_t *s_main_label = NULL;
static lv_obj_t *s_status_label = NULL;
static lv_obj_t *s_battery_label = NULL;
static lv_obj_t *s_circle_indicator = NULL;

#define UI_SAFE_RADIUS   ((DISPLAY_WIDTH / 2) - 40)
#define UI_CENTER_X      (DISPLAY_WIDTH / 2)
#define UI_CENTER_Y      (DISPLAY_HEIGHT / 2)

static lv_color_t s_color_bg;
static lv_color_t s_color_primary;
static lv_color_t s_color_recording;
static lv_color_t s_color_success;
static lv_color_t s_color_error;

static void ui_create_base_screen(void)
{
    s_screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(s_screen, s_color_bg, 0);

    s_circle_indicator = lv_obj_create(s_screen);
    lv_obj_set_size(s_circle_indicator, UI_SAFE_RADIUS * 2, UI_SAFE_RADIUS * 2);
    lv_obj_center(s_circle_indicator);
    lv_obj_set_style_radius(s_circle_indicator, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(s_circle_indicator, LV_OPA_20, 0);
    lv_obj_set_style_bg_color(s_circle_indicator, s_color_primary, 0);
    lv_obj_set_style_border_width(s_circle_indicator, 4, 0);
    lv_obj_set_style_border_color(s_circle_indicator, s_color_primary, 0);
    lv_obj_remove_flag(s_circle_indicator, LV_OBJ_FLAG_SCROLLABLE);

    s_main_label = lv_label_create(s_screen);
    lv_obj_set_style_text_color(s_main_label, lv_color_white(), 0);
    lv_obj_set_style_text_align(s_main_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(s_main_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(s_main_label, UI_SAFE_RADIUS * 1.4);
    lv_obj_center(s_main_label);

    s_status_label = lv_label_create(s_screen);
    lv_obj_set_style_text_color(s_status_label, lv_palette_main(LV_PALETTE_GREY), 0);
    lv_obj_set_style_text_align(s_status_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(s_status_label, "");
    lv_obj_align(s_status_label, LV_ALIGN_CENTER, 0, 80);

    s_battery_label = lv_label_create(s_screen);
    lv_obj_set_style_text_color(s_battery_label, lv_palette_main(LV_PALETTE_GREY), 0);
    lv_label_set_text(s_battery_label, "");
    lv_obj_align(s_battery_label, LV_ALIGN_TOP_MID, 0, 60);
}

esp_err_t ui_init(void)
{
    s_color_bg = lv_color_hex(0x1a1a2e);
    s_color_primary = lv_color_hex(0x4a90d9);
    s_color_recording = lv_color_hex(0xe94560);
    s_color_success = lv_color_hex(0x0f9b0f);
    s_color_error = lv_color_hex(0xe94560);

    const lvgl_port_cfg_t lvgl_cfg = ESP_LVGL_PORT_INIT_CONFIG();
    esp_err_t ret = lvgl_port_init(&lvgl_cfg);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "LVGL port init failed: %s", esp_err_to_name(ret));
        return ret;
    }

    if (lvgl_port_lock(0)) {
        ui_create_base_screen();
        lv_screen_load(s_screen);
        lvgl_port_unlock();
    }

    ESP_LOGI(TAG, "UI initialized (%dx%d)", DISPLAY_WIDTH, DISPLAY_HEIGHT);
    return ESP_OK;
}

void ui_show_splash(void)
{
    if (!lvgl_port_lock(pdMS_TO_TICKS(100))) return;

    lv_obj_set_style_border_color(s_circle_indicator, s_color_primary, 0);
    lv_obj_set_style_bg_color(s_circle_indicator, s_color_primary, 0);
    lv_label_set_text(s_main_label, "Grok\nPocket");
    lv_label_set_text(s_status_label, "Starting...");

    lvgl_port_unlock();
}

void ui_show_connecting(void)
{
    if (!lvgl_port_lock(pdMS_TO_TICKS(100))) return;

    lv_obj_set_style_border_color(s_circle_indicator, s_color_primary, 0);
    lv_obj_set_style_bg_color(s_circle_indicator, s_color_primary, 0);
    lv_label_set_text(s_main_label, LV_SYMBOL_WIFI);
    lv_label_set_text(s_status_label, "Connecting...");

    lvgl_port_unlock();
}

void ui_show_ready(void)
{
    if (!lvgl_port_lock(pdMS_TO_TICKS(100))) return;

    lv_obj_set_style_border_color(s_circle_indicator, s_color_primary, 0);
    lv_obj_set_style_bg_color(s_circle_indicator, s_color_primary, 0);
    lv_label_set_text(s_main_label, LV_SYMBOL_AUDIO);
    lv_label_set_text(s_status_label, "Press to talk");

    lvgl_port_unlock();
}

void ui_show_recording(void)
{
    if (!lvgl_port_lock(pdMS_TO_TICKS(100))) return;

    lv_obj_set_style_border_color(s_circle_indicator, s_color_recording, 0);
    lv_obj_set_style_bg_color(s_circle_indicator, s_color_recording, 0);
    lv_label_set_text(s_main_label, LV_SYMBOL_AUDIO);
    lv_label_set_text(s_status_label, "Listening...");

    lvgl_port_unlock();
}

void ui_show_uploading(void)
{
    if (!lvgl_port_lock(pdMS_TO_TICKS(100))) return;

    lv_obj_set_style_border_color(s_circle_indicator, s_color_primary, 0);
    lv_obj_set_style_bg_color(s_circle_indicator, s_color_primary, 0);
    lv_label_set_text(s_main_label, LV_SYMBOL_UPLOAD);
    lv_label_set_text(s_status_label, "Processing...");

    lvgl_port_unlock();
}

void ui_show_playing(void)
{
    if (!lvgl_port_lock(pdMS_TO_TICKS(100))) return;

    lv_obj_set_style_border_color(s_circle_indicator, s_color_success, 0);
    lv_obj_set_style_bg_color(s_circle_indicator, s_color_success, 0);
    lv_label_set_text(s_main_label, LV_SYMBOL_PLAY);
    lv_label_set_text(s_status_label, "Playing...");

    lvgl_port_unlock();
}

void ui_show_error(const char *message)
{
    if (!lvgl_port_lock(pdMS_TO_TICKS(100))) return;

    lv_obj_set_style_border_color(s_circle_indicator, s_color_error, 0);
    lv_obj_set_style_bg_color(s_circle_indicator, s_color_error, 0);
    lv_label_set_text(s_main_label, LV_SYMBOL_WARNING);
    lv_label_set_text(s_status_label, message ? message : "Error");

    lvgl_port_unlock();
}

void ui_show_reply(const char *text)
{
    if (!lvgl_port_lock(pdMS_TO_TICKS(100))) return;

    lv_obj_set_style_border_color(s_circle_indicator, s_color_success, 0);
    lv_obj_set_style_bg_color(s_circle_indicator, s_color_success, 0);

    if (text && strlen(text) > 0) {
        char truncated[128];
        strncpy(truncated, text, sizeof(truncated) - 1);
        truncated[sizeof(truncated) - 1] = '\0';
        if (strlen(text) >= sizeof(truncated)) {
            strcpy(truncated + sizeof(truncated) - 4, "...");
        }
        lv_label_set_text(s_main_label, truncated);
    } else {
        lv_label_set_text(s_main_label, LV_SYMBOL_OK);
    }
    lv_label_set_text(s_status_label, "");

    lvgl_port_unlock();
}

void ui_show_low_battery(void)
{
    if (!lvgl_port_lock(pdMS_TO_TICKS(100))) return;

    lv_obj_set_style_text_color(s_battery_label, s_color_error, 0);

    lvgl_port_unlock();
}

void ui_show_sleep_screen(void)
{
    if (!lvgl_port_lock(pdMS_TO_TICKS(100))) return;

    lv_obj_set_style_border_color(s_circle_indicator, lv_palette_main(LV_PALETTE_GREY), 0);
    lv_obj_set_style_bg_color(s_circle_indicator, lv_palette_main(LV_PALETTE_GREY), 0);
    lv_label_set_text(s_main_label, LV_SYMBOL_POWER);
    lv_label_set_text(s_status_label, "Sleeping...");

    lvgl_port_unlock();
}

void ui_update_battery(int percent)
{
    if (!lvgl_port_lock(pdMS_TO_TICKS(50))) return;

    if (percent >= 0 && percent <= 100) {
        char buf[16];
        const char *icon = LV_SYMBOL_BATTERY_FULL;
        if (percent <= 10) icon = LV_SYMBOL_BATTERY_EMPTY;
        else if (percent <= 25) icon = LV_SYMBOL_BATTERY_1;
        else if (percent <= 50) icon = LV_SYMBOL_BATTERY_2;
        else if (percent <= 75) icon = LV_SYMBOL_BATTERY_3;

        snprintf(buf, sizeof(buf), "%s %d%%", icon, percent);
        lv_label_set_text(s_battery_label, buf);
    }

    lvgl_port_unlock();
}
