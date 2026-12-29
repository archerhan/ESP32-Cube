/*
 * SPDX-FileCopyrightText: 2026 ESP32 Cube contributors
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include "systems/phone/esp_brookesia_phone_app.hpp"

namespace esp32_cube::apps {

class StudyHome final : public esp_brookesia::systems::phone::App {
public:
    static StudyHome *requestInstance();

    StudyHome(const StudyHome &) = delete;
    StudyHome &operator=(const StudyHome &) = delete;

protected:
    StudyHome();

    bool run(void) override;
    bool back(void) override;

private:
    static StudyHome *instance_;
};

}  // namespace esp32_cube::apps
