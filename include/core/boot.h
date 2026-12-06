/*
 * include/core/boot.h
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

#include "services/bluetooth.h"

namespace core::boot {
    /**
     * @brief Runs the ordered HMSoft startup sequence.
     * @param onHit Callback that receives decoded target impacts.
     */
    void run(services::bluetooth::HitHandler onHit);
    /**
     * @brief Confirms a pending OTA image after display and touch initialization.
     * @note Call from the main loop. A missing TFT triggers rollback when a previous image is eligible.
     */
    void confirmFirmwareStartup();
}
