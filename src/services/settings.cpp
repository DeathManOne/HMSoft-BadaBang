/*
 * src/services/settings.cpp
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

#include "services/settings.h"
#include "database/nvs.h"

namespace settings = services::settings;
namespace nvs = database::nvs;

bool settings::getTouchCalibration(Calibration& calibration) {
    return nvs::getTouchCalibrationNormal(
        calibration.swapXY, calibration.invertX, calibration.invertY,
        calibration.coeffXA, calibration.coeffXB, calibration.coeffXC,
        calibration.coeffYA, calibration.coeffYB, calibration.coeffYC
    );
}

bool settings::setTouchCalibration(const Calibration& calibration) {
    return nvs::setTouchCalibrationNormal(
        calibration.swapXY, calibration.invertX, calibration.invertY,
        calibration.coeffXA, calibration.coeffXB, calibration.coeffXC,
        calibration.coeffYA, calibration.coeffYB, calibration.coeffYC
    );
}

settings::Bluetooth settings::bluetooth() {
    Bluetooth config;
    config.autoConnect = nvs::getBluetoothAutoConnect();
    nvs::getBluetoothPeer(config.peer, sizeof(config.peer));
    return config;
}

bool settings::setBluetoothAutoConnect(bool enabled) {
    return nvs::setBluetoothAutoConnect(enabled);
}

bool settings::setBluetoothPeer(const char* address) {
    return nvs::setBluetoothPeer(address);
}
