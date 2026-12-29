/*
 * SPDX-FileCopyrightText: 2026 ESP32 Cube contributors
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <iterator>
#include <new>
#include <sys/time.h>
#include <time.h>

#include "Pomodoro.hpp"
#include "Settings.hpp"
#include "XiaozhiApp.hpp"
#include "audio_session.h"
#include "chat_history.h"
#include "esp_brookesia.hpp"
#include "esp_log.h"
#include "esp_lv_adapter.h"
#include "factory_io.h"
#include "nvs_flash.h"
#include "product_display.hpp"
#include "product_theme.hpp"
#include "rtc_service.h"
#include "storage_service.h"
#include "system_status.hpp"

using namespace esp_brookesia;
using namespace esp_brookesia::gui;
using namespace esp_brookesia::systems::phone;

namespace {

constexpr const char *TAG = "StudyDevice";

esp_err_t init_nvs()
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        err = nvs_flash_erase();
        if (err == ESP_OK) {
            err = nvs_flash_init();
        }
    }
    return err;
}

void update_desktop_status(lv_timer_t *timer)
{
    auto *phone = static_cast<Phone *>(lv_timer_get_user_data(timer));
    if (phone == nullptr) {
        return;
    }
    auto *status_bar = phone->getDisplay().getStatusBar();
    if (status_bar == nullptr) {
        return;
    }

    time_t now = 0;
    struct tm local = {};
    time(&now);
    localtime_r(&now, &local);
    status_bar->setClock(local.tm_hour, local.tm_min);
}

}  // namespace

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "Starting ESP32 Cube study device");

    lv_display_t *display = nullptr;
    esp_err_t err = product_display_start(&display);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Start product display failed: %s", esp_err_to_name(err));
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

    err = init_nvs();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Initialize NVS failed: %s", esp_err_to_name(err));
        return;
    }

    err = rtc_service_init();
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "RTC synchronization skipped: %s", esp_err_to_name(err));
    }

    err = storage_service_init();
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Storage service init failed: %s", esp_err_to_name(err));
    }

    err = chat_history_init();
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Chat history unavailable: %s", esp_err_to_name(err));
    }

    err = factory_spiffs_mount();
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        ESP_LOGW(TAG, "Internal resource filesystem mount failed: %s", esp_err_to_name(err));
    }

    err = session_codec_init();
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Audio codec session init failed: %s", esp_err_to_name(err));
    }

    Phone *phone = new (std::nothrow) Phone();
    if (phone == nullptr) {
        ESP_LOGE(TAG, "Create Brookesia phone failed");
        return;
    }

    StatusBar *status_bar = nullptr;
    {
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

        using AppFactory = systems::base::App *(*)();
        struct Shortcut {
            const char *name;
            AppFactory create;
        };
        static constexpr Shortcut apps[] = {
            {"Pomodoro", []() -> systems::base::App * { return apps::Pomodoro::requestInstance(); }},
            {"AIChats", []() -> systems::base::App * { return apps::XiaozhiApp::requestInstance(); }},
            {"Settings", []() -> systems::base::App * { return apps::Settings::requestInstance(); }},
        };

        for (const auto &entry : apps) {
            systems::base::App *app = entry.create();
            const int app_id = app == nullptr ? -1 : phone->getManager().installApp(app);
            if (app_id < systems::base::App::APP_ID_MIN) {
                ESP_LOGE(TAG, "Install %s failed", entry.name);
            } else {
                ESP_LOGI(TAG, "Installed %s (id=%d)", entry.name, app_id);
            }
        }

        status_bar = phone->getDisplay().getStatusBar();
        if (status_bar != nullptr) {
            lv_timer_t *clock_timer = lv_timer_create(update_desktop_status, 1000, phone);
            if (clock_timer == nullptr) {
                ESP_LOGW(TAG, "Desktop clock timer unavailable");
            } else {
                update_desktop_status(clock_timer);
            }
        }

        if (factory_display_backlight_on() != ESP_OK) {
            ESP_LOGW(TAG, "Turn display on failed");
        }
        lv_obj_invalidate(lv_display_get_screen_active(display));
        esp_lv_adapter_refresh_now(display);
    }

    if (status_bar != nullptr) {
        err = brookesia::system_status::start(status_bar, 1000);
        if (err != ESP_OK) {
            ESP_LOGW(TAG, "Battery/Wi-Fi status monitor unavailable: %s", esp_err_to_name(err));
        }
    } else {
        ESP_LOGW(TAG, "Status bar unavailable; battery/Wi-Fi monitor not started");
    }

    ESP_LOGI(TAG, "Study device is ready");
}
