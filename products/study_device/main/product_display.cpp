/*
 * SPDX-FileCopyrightText: 2026 ESP32 Cube contributors
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "product_display.hpp"

#include "esp_board_manager.h"
#include "esp_board_manager_defs.h"
#include "esp_log.h"
#include "factory_io.h"

namespace {

constexpr const char *TAG = "ProductDisplay";
constexpr uint32_t kLvglTaskStackSize = 16 * 1024;
constexpr uint16_t kDrawBufferHeight = 4;

void align_co5300_area(lv_event_t *event)
{
    auto *area = static_cast<lv_area_t *>(lv_event_get_param(event));
    if (area == nullptr) {
        return;
    }
    area->x1 = (area->x1 >> 1) << 1;
    area->y1 = (area->y1 >> 1) << 1;
    area->x2 = ((area->x2 >> 1) << 1) + 1;
    area->y2 = ((area->y2 >> 1) << 1) + 1;
}

}  // namespace

esp_err_t product_display_start(lv_display_t **out_display)
{
    if (out_display == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }
    *out_display = nullptr;

    esp_lv_adapter_config_t adapter_config = ESP_LV_ADAPTER_DEFAULT_CONFIG();
    adapter_config.task_stack_size = kLvglTaskStackSize;
    adapter_config.task_core_id = 1;
    adapter_config.task_priority = 5;
    adapter_config.stack_in_psram = false;

    esp_err_t err = esp_lv_adapter_init(&adapter_config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "LVGL adapter init failed: %s", esp_err_to_name(err));
        return err;
    }

    err = esp_board_manager_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Board manager init failed: %s", esp_err_to_name(err));
        return err;
    }

    esp_lcd_panel_handle_t panel = nullptr;
    esp_lcd_panel_io_handle_t panel_io = nullptr;
    err = factory_display_get_handles(&panel, &panel_io);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Display handles unavailable: %s", esp_err_to_name(err));
        return err;
    }

    esp_lv_adapter_display_config_t display_config =
        ESP_LV_ADAPTER_DISPLAY_SPI_WITHOUT_PSRAM_DEFAULT_CONFIG(
            panel,
            panel_io,
            FACTORY_LCD_H_RES,
            FACTORY_LCD_V_RES,
            ESP_LV_ADAPTER_ROTATE_0
        );
    display_config.profile.buffer_height = kDrawBufferHeight;
    display_config.profile.require_double_buffer = true;

    lv_display_t *display = esp_lv_adapter_register_display(&display_config);
    if (display == nullptr) {
        ESP_LOGE(TAG, "Register LVGL display failed");
        return ESP_FAIL;
    }
    lv_display_add_event_cb(display, align_co5300_area, LV_EVENT_INVALIDATE_AREA, nullptr);

    esp_lcd_touch_handle_t touch = nullptr;
    err = factory_touch_get_handle(&touch);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Touch handle unavailable: %s", esp_err_to_name(err));
        return err;
    }
    const esp_lv_adapter_touch_config_t touch_config =
        ESP_LV_ADAPTER_TOUCH_DEFAULT_CONFIG(display, touch);
    if (esp_lv_adapter_register_touch(&touch_config) == nullptr) {
        ESP_LOGE(TAG, "Register LVGL touch failed");
        return ESP_FAIL;
    }

    if (factory_display_backlight_off() != ESP_OK) {
        ESP_LOGW(TAG, "Turn display off before startup failed");
    }
    err = esp_lv_adapter_start();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "LVGL adapter start failed: %s", esp_err_to_name(err));
        return err;
    }

    *out_display = display;
    return ESP_OK;
}
