/*
 * SPDX-FileCopyrightText: 2026 ESP32 Cube contributors
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include "esp_err.h"
#include "lvgl.h"

esp_err_t product_display_start(lv_display_t **out_display);
