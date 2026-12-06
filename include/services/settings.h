/*
 * include/services/settings.h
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

#pragma once

#include "database/nvs.h"

namespace services::settings {
    /** @brief Touch orientation and affine coefficients for the normal display orientation. */
    struct Calibration {
        bool swapXY = false;
        bool invertX = false;
        bool invertY = false;
        float coeffXA = 0.0f;
        float coeffXB = 0.0f;
        float coeffXC = 0.0f;
        float coeffYA = 0.0f;
        float coeffYB = 0.0f;
        float coeffYC = 0.0f;
    };

    /** @brief Persisted BLE client configuration. */
    struct Bluetooth {
        /** @brief Whether automatic connection is enabled. */
        bool autoConnect = false;
        /** @brief Null-terminated peer address, or an empty string when unavailable. */
        char peer[database::nvs::BLUETOOTH_ADDRESS_TEXT_SIZE] = {};
    };

    /**
     * @brief Loads the saved calibration for the normal display orientation.
     * @param calibration Destination for the saved coefficients.
     * @return True when a calibration was loaded.
     */
    bool getTouchCalibration(Calibration& calibration);
    /**
     * @brief Stores the calibration for the normal display orientation.
     * @param calibration Coefficients and orientation flags to save.
     * @return True when storage reports success.
     */
    bool setTouchCalibration(const Calibration& calibration);
    /** @return Saved BLE configuration with automatic connection off and no peer as defaults. */
    Bluetooth bluetooth();
    /**
     * @brief Stores the automatic BLE connection setting.
     * @param enabled Whether automatic connection is enabled.
     * @return True when storage reports success.
     */
    bool setBluetoothAutoConnect(bool enabled);
    /**
     * @brief Stores the address of the last successfully connected BLE peripheral.
     * @param address Null-terminated peer address in XX:XX:XX:XX:XX:XX format.
     * @return True when storage reports success.
     */
    bool setBluetoothPeer(const char* address);
}
