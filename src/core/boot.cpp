/*
 * src/core/boot.cpp
 *
 * Copyright (c) 2026 DeathManOne
 * https://github.com/DeathManOne
 *
 * This file is part of the HMSoft project.
 *
 * HMSoft is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * HMSoft is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with HMSoft.
 * If not, see <https://www.gnu.org/licenses/>.
 */

#include "core/boot.h"

#include "services/display.h"
#include "services/gameplay.h"
#include "services/storage.h"
#include "services/wifi.h"

#include <esp_ota_ops.h>
#include <sdkconfig.h>

namespace boot = core::boot;
namespace bluetooth = services::bluetooth;
namespace display = services::display;
namespace gameplay = services::gameplay;

namespace {
    bool displayReady = false;
}

#ifdef CONFIG_APP_ROLLBACK_ENABLE
// Override the Arduino default, which accepts a pending image before setup().
extern "C" bool verifyRollbackLater() {
    return true;
}
#endif

void boot::run(bluetooth::HitHandler onHit) {
    bluetooth::begin(onHit);
    displayReady = display::begin();
    services::storage::begin();
    services::wifi::begin();
    display::update(gameplay::snapshot(), bluetooth::isConnected(), gameplay::isRunning());
}

void boot::confirmFirmwareStartup() {
#ifdef CONFIG_APP_ROLLBACK_ENABLE
    static bool pending = [] {
        esp_ota_img_states_t state;
        const auto* running = esp_ota_get_running_partition();
        return running && esp_ota_get_state_partition(running, &state) == ESP_OK &&
               state == ESP_OTA_IMG_PENDING_VERIFY;
    }();
    if (!pending || (displayReady && !display::isTouchReady())) { return; }
    pending = false;

    if (displayReady) {
        if (esp_ota_mark_app_valid_cancel_rollback() != ESP_OK) {
            display::showFirmwareConfirmationError();
        }
    } else if (esp_ota_check_rollback_is_possible()) {
        esp_ota_mark_app_invalid_rollback_and_reboot();
    }
#endif
}
