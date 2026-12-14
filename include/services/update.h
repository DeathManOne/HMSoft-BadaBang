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

/** @brief Checks for and installs firmware updates over HTTPS. */
namespace services::update {
    /** @brief Current phase or result of an OTA check or installation. */
    enum class Status {
        Idle,                /**< No update operation has been requested yet. */
        Checking,            /**< The firmware manifest is being fetched and checked. */
        UpToDate,            /**< The manifest version is equal to or older than the installed version. */
        Available,           /**< The manifest advertises a newer version. */
        Offline,             /**< The operation requires a Wi-Fi connection. */
        NetworkError,        /**< The manifest could not be fetched successfully. */
        InvalidManifest,     /**< The manifest body or its metadata failed validation. */
        Busy,                /**< The background task could not be started. */
        Installing,          /**< The firmware is being downloaded, written, and verified. */
        FirmwareUnavailable, /**< The firmware download could not be started or completed. */
        SizeMismatch,        /**< The firmware size differs from the manifest. */
        HashMismatch,        /**< SHA-256 verification failed. */
        FlashFailed,         /**< Preparing, writing, finalizing, or selecting the OTA partition failed. */
        Restarting           /**< The new image was selected and a restart is pending. */
    };

    /**
     * @param status Current update state.
     * @return True while installation is in progress or a restart is pending.
     */
    constexpr bool isInstallingOrRestarting(Status status) {
        return status == Status::Installing || status == Status::Restarting;
    }

    /** @brief Coherent copy of the OTA state, safe to read from the application loop. */
    struct Snapshot {
        Status status                                  = Status::Idle; /**< Current phase or result. */
        char version[utilities::version::TEXT_SIZE]    = {};          /**< Manifest version, when available. */
        char sha256[utilities::hash::SHA256_TEXT_SIZE] = {};          /**< Lowercase manifest digest, when available. */
        uint32_t size                                  = 0;           /**< Firmware size declared by the manifest, in bytes. */
        uint8_t progress                               = 0;           /**< Percentage of firmware bytes written during installation. */
    };

    /** @brief Starts a background HTTPS manifest check when no update operation is running. */
    void check();

    /** @brief Starts installing an available image and restarts after verification and boot selection succeed. */
    void install();

    /** @return A copy of the current status, manifest metadata, and installation percentage. */
    Snapshot snapshot();
}
