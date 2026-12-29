/*
 * SPDX-FileCopyrightText: 2026 ESP32 Cube contributors
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include "systems/phone/stylesheets/480_480/dark/stylesheet.hpp"

namespace study_device {

constexpr auto study_theme()
{
    using namespace esp_brookesia::gui;

    auto theme = ESP_BROOKESIA_PHONE_480_480_DARK_STYLESHEET();

    constexpr int status_bar_height = 40;
    constexpr int grid_height = 480 - status_bar_height - 20;
    constexpr int cell_width = 110;
    constexpr int cell_height = 128;
    static_assert(480 / cell_width == 4);
    static_assert(grid_height / cell_height == 3);

    theme.core.display.background.wallpaper_image_resource = StyleImage::IMAGE(nullptr);
    theme.core.display.background.color = StyleColor::COLOR(0x080C12);
    theme.core.manager.flags.enable_app_save_snapshot = 0;

    theme.display.status_bar.data.main.size = StyleSize::RECT_W_PERCENT(100, status_bar_height);
    theme.display.status_bar.data.main.background_color = StyleColor::COLOR(0x080C12);

    auto &launcher = theme.display.app_launcher.data;
    launcher.table.default_num = 1;
    launcher.table.size = StyleSize::RECT_W_PERCENT(100, grid_height);
    launcher.icon.main.size = StyleSize::RECT(cell_width, cell_height);
    launcher.icon.main.layout_row_pad = 6;
    launcher.icon.image.default_size = StyleSize::SQUARE(84);
    launcher.icon.image.press_size = StyleSize::SQUARE(80);
    launcher.icon.label.text_font = StyleFont::SIZE(18);
    launcher.indicator.main_size = StyleSize::RECT_W_PERCENT(100, 20);
    launcher.indicator.spot_active_background_color = StyleColor::COLOR_WITH_OPACITY(0, LV_OPA_TRANSP);
    launcher.indicator.spot_inactive_background_color = launcher.indicator.spot_active_background_color;
    launcher.flags.enable_table_scroll_anim = 0;

    auto &nav = theme.display.navigation_bar.data;
    nav.main.background_color = StyleColor::COLOR(0x141D29);
    nav.visual_flex.show_animation.duration_ms = 0;
    nav.visual_flex.hide_animation.duration_ms = 0;

    auto &gesture = theme.manager.gesture;
    auto &handle = gesture.indicator_bars[static_cast<int>(
        esp_brookesia::systems::phone::Gesture::IndicatorBarType::BOTTOM
    )];
    handle.main.size_max = StyleSize::RECT(128, 8);
    handle.main.size_min = StyleSize::RECT(0, 8);
    handle.main.color = StyleColor::COLOR(0x080C12);
    handle.indicator.color = StyleColor::COLOR(0xA5B6CB);
    for (auto &bar : gesture.indicator_bars) {
        bar.animation.scale_back_time_ms = 16;
    }

    return theme;
}

}  // namespace study_device
