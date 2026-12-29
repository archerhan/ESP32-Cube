/*
 * SPDX-FileCopyrightText: 2026 ESP32 Cube contributors
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "app_study_home.hpp"

#include "lvgl.h"

namespace esp32_cube::apps {

namespace {

constexpr uint32_t kBackground = 0x080C12;
constexpr uint32_t kSurface = 0x111A24;
constexpr uint32_t kTitle = 0xF4F7FA;
constexpr uint32_t kBody = 0xA9B6C5;
constexpr uint32_t kMuted = 0x6F8193;
constexpr uint32_t kAccent = 0x5ED3C1;

lv_obj_t *create_label(lv_obj_t *parent, const char *text, const lv_font_t *font, uint32_t color)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, lv_color_hex(color), LV_PART_MAIN);
    return label;
}

}  // namespace

StudyHome *StudyHome::instance_ = nullptr;

StudyHome *StudyHome::requestInstance()
{
    if (instance_ == nullptr) {
        instance_ = new StudyHome();
    }
    return instance_;
}

StudyHome::StudyHome()
    : App("Study", nullptr, true, false, true)
{
}

bool StudyHome::run(void)
{
    lv_obj_t *screen = lv_scr_act();
    lv_obj_clean(screen);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(screen, lv_color_hex(kBackground), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);

    lv_obj_t *header = lv_obj_create(screen);
    lv_obj_remove_style_all(header);
    lv_obj_set_size(header, 408, 132);
    lv_obj_align(header, LV_ALIGN_TOP_MID, 0, 36);

    lv_obj_t *eyebrow = create_label(header, "ESP32-S3  /  STUDY DEVICE", &lv_font_montserrat_12, kAccent);
    lv_obj_align(eyebrow, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t *title = create_label(header, "ESP32 Cube", &lv_font_montserrat_38, kTitle);
    lv_obj_align(title, LV_ALIGN_TOP_LEFT, 0, 26);

    lv_obj_t *subtitle = create_label(
        header,
        "An offline-first foundation for focused learning.",
        &lv_font_montserrat_16,
        kBody
    );
    lv_obj_set_width(subtitle, 390);
    lv_label_set_long_mode(subtitle, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_align(subtitle, LV_ALIGN_TOP_LEFT, 0, 84);

    lv_obj_t *card = lv_obj_create(screen);
    lv_obj_remove_style_all(card);
    lv_obj_set_size(card, 408, 190);
    lv_obj_align(card, LV_ALIGN_CENTER, 0, -2);
    lv_obj_set_style_radius(card, 24, LV_PART_MAIN);
    lv_obj_set_style_bg_color(card, lv_color_hex(kSurface), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_pad_all(card, 24, LV_PART_MAIN);

    lv_obj_t *card_title = create_label(card, "Product shell ready", &lv_font_montserrat_24, kTitle);
    lv_obj_align(card_title, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t *description = create_label(
        card,
        "This first build verifies the product project, 480 x 480 dark theme, "
        "display, touch, and own-app installation path.",
        &lv_font_montserrat_16,
        kBody
    );
    lv_obj_set_width(description, 348);
    lv_label_set_long_mode(description, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_align(description, LV_ALIGN_TOP_LEFT, 0, 44);

    lv_obj_t *roadmap = create_label(
        card,
        "Flashcards  /  Focus  /  Todo  /  Weather  /  XiaoZhi AI",
        &lv_font_montserrat_12,
        kAccent
    );
    lv_obj_set_width(roadmap, 348);
    lv_label_set_long_mode(roadmap, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_align(roadmap, LV_ALIGN_BOTTOM_LEFT, 0, 0);

    lv_obj_t *footer = create_label(
        screen,
        "Swipe up from the bottom edge to return to the launcher.",
        &lv_font_montserrat_12,
        kMuted
    );
    lv_obj_align(footer, LV_ALIGN_BOTTOM_MID, 0, -32);

    return true;
}

bool StudyHome::back(void)
{
    return notifyCoreClosed();
}

}  // namespace esp32_cube::apps
