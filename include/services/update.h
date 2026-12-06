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

#include "utilities/version.h"

namespace services::update {
    enum class Status {
        Idle, Checking, UpToDate, Available, Offline, NetworkError, InvalidManifest, Busy,
        Installing, FirmwareUnavailable, SizeMismatch, HashMismatch, FlashFailed, Restarting
    };

    struct Snapshot {
        Status status = Status::Idle;
        char version[utilities::version::TEXT_SIZE] = {};
        char sha256[65] = {};
        uint32_t size = 0;
        uint8_t progress = 0;
    };

    void check();
    void install();
    Snapshot snapshot();
}
