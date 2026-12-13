/*
 * include/services/update.h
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

#include "utilities/hashSizes.h"
#include "utilities/version.h"

namespace services::update {
    /** @brief Current phase or result of an OTA check or installation. */
    enum class Status {
        Idle, Checking, UpToDate, Available, Offline, NetworkError, InvalidManifest, Busy,
        Installing, FirmwareUnavailable, SizeMismatch, HashMismatch, FlashFailed, Restarting
    };

    constexpr bool isInstallingOrRestarting(Status status) {
        return status == Status::Installing || status == Status::Restarting;
    }

    /** @brief Coherent copy of the OTA state, safe to read from the application loop. */
    struct Snapshot {
        Status status = Status::Idle;
        char version[utilities::version::TEXT_SIZE] = {};
        char sha256[utilities::hash::SHA256_TEXT_SIZE] = {};
        uint32_t size = 0;
        uint8_t progress = 0;
    };

    /** @brief Starts a background HTTPS manifest check when no update operation is running. */
    void check();
    /** @brief Starts installing an available image and restarts after verification and boot selection succeed. */
    void install();
    /** @return A copy of the current status, manifest metadata, and installation percentage. */
    Snapshot snapshot();
}
