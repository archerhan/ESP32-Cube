/*
 * SPDX-FileCopyrightText: 2026 ESP32 Cube contributors
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <new>

#include "app_study_home.hpp"
#include "example_display.h"
#include "esp_brookesia.hpp"
#include "esp_log.h"
#include "esp_lv_adapter.h"
#include "product_theme.hpp"

using namespace esp_brookesia;
using namespace esp_brookesia::gui;
using namespace esp_brookesia::systems::phone;

namespace {

constexpr const char *TAG = "StudyDevice";

}

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "Starting ESP32 Cube study device");

    esp_err_t err = example_display_start();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Start display failed: %s", esp_err_to_name(err));
        return;
    }

    LvLock::registerCallbacks(
        [](int timeout_ms) {
            return esp_lv_adapter_lock(timeout_ms) == ESP_OK;
        },
        []() {
            esp_lv_adapter_unlock();
            return true;
        }
    );

    Phone *phone = new (std::nothrow) Phone();
    if (phone == nullptr) {
        ESP_LOGE(TAG, "Create Brookesia phone failed");
        return;
    }

    LvLockGuard gui_guard;
    static constexpr auto stylesheet = study_device::study_theme();
    if (!phone->addStylesheet(stylesheet)) {
        ESP_LOGE(TAG, "Add 480x480 study theme failed");
        return;
    }
    if (!phone->begin()) {
        ESP_LOGE(TAG, "Begin Brookesia phone failed");
        return;
    }

    auto *home = esp32_cube::apps::StudyHome::requestInstance();
    if (home == nullptr) {
        ESP_LOGE(TAG, "Create study app failed");
        return;
    }

    const int app_id = phone->getManager().installApp(home);
    if (app_id < systems::base::App::APP_ID_MIN) {
        ESP_LOGE(TAG, "Install study app failed");
        return;
    }

    ESP_LOGI(TAG, "Study device shell is ready");
}
