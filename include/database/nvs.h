/*
 * include/database/nvs.h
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

#include <cstddef>
#include <cstdint>

/** @brief Persists HMSoft settings in the ESP32 non-volatile storage. */
namespace database::nvs {
    /** @brief Buffer capacity for a colon-separated BLE address, including its null terminator. */
    constexpr std::size_t BLUETOOTH_ADDRESS_TEXT_SIZE = 18;

    /** @brief Maximum stored SSID length in bytes, excluding the null terminator. */
    constexpr std::size_t WIFI_SSID_MAX_BYTES         = 32;

    /** @brief Maximum stored Wi-Fi password length in bytes, excluding the null terminator. */
    constexpr std::size_t WIFI_PASSWORD_MAX_BYTES     = 64;

    /**
     * Initializes the HMSoft NVS namespace.
     * Repeated calls are harmless after a successful initialization.
     * @return `true` when the namespace is ready, otherwise `false`.
     */
    bool begin();

    /** @return The stored automatic connection setting, or false if unavailable. */
    bool getBluetoothAutoConnect();

    /**
     * @brief Stores the automatic BLE connection setting.
     * @param enabled Whether automatic connection is enabled.
     * @return True when the value was written.
     */
    bool setBluetoothAutoConnect(bool enabled);

    /**
     * @brief Loads a stored BLE address of the expected length.
     * @param address Destination buffer for the null-terminated address.
     * @param size Destination capacity in bytes, including the null terminator.
     * @return True when the complete address was copied.
     */
    bool getBluetoothPeer(char* address, size_t size);

    /**
     * @brief Stores a BLE peer address.
     * @param address Null-terminated address to save.
     * @return True when the address was written.
     */
    bool setBluetoothPeer(const char* address);

    /** @brief Touchscreen axis settings and affine coefficients for the normal display orientation. */
    struct TouchCalibration {
        bool swapXY   = false; /**< Whether to exchange the touch axes. */
        bool invertX  = false; /**< Whether to invert the X axis. */
        bool invertY  = false; /**< Whether to invert the Y axis. */
        float coeffXA = 0.0f;  /**< First linear coefficient for calibrated X. */
        float coeffXB = 0.0f;  /**< Second linear coefficient for calibrated X. */
        float coeffXC = 0.0f;  /**< Constant offset for calibrated X. */
        float coeffYA = 0.0f;  /**< First linear coefficient for calibrated Y. */
        float coeffYB = 0.0f;  /**< Second linear coefficient for calibrated Y. */
        float coeffYC = 0.0f;  /**< Constant offset for calibrated Y. */
    };

    /**
     * Retrieves the touchscreen calibration for the normal display orientation.
     * @param calibration Destination modified only when a stored calibration is available.
     * @return `true` when a complete stored calibration was retrieved, otherwise `false`.
     */
    bool getTouchCalibrationNormal(TouchCalibration& calibration);

    /**
     * Stores the touchscreen calibration for the normal display orientation.
     * The calibration is marked as valid only after every calibration value is written.
     * @param calibration Axis orientation and affine coefficients.
     * @return `true` when the complete calibration was stored, otherwise `false`.
     */
    bool setTouchCalibrationNormal(const TouchCalibration& calibration);

    /**
     * Retrieves the stored Wi-Fi SSID.
     * After successful NVS initialization, a valid destination is always
     * null-terminated. If the SSID does not fit, it is truncated.
     * @param buffer Destination buffer.
     * @param size Total destination capacity, including the null terminator.
     * @return `true` when the complete SSID was copied, otherwise `false`.
     */
    bool getWifiSSID(char* buffer, size_t size);

    /** @brief Network credentials stored together in one NVS entry. */
    struct WifiCredentials {
        char ssid[WIFI_SSID_MAX_BYTES + 1]         = {}; ///< Network name with space for its null terminator.
        char password[WIFI_PASSWORD_MAX_BYTES + 1] = {}; ///< Password with space for its null terminator, or an empty string for an open network.
    };

    /**
     * @brief Loads the credentials, falling back to the legacy keys when the combined entry is absent.
     * @param credentials Destination modified only when a valid network is available.
     * @return True when the stored network name is nonempty and both strings fit their buffers.
     */
    bool getWifiCredentials(WifiCredentials& credentials);

    /**
     * @brief Writes the network name and password together.
     * @param credentials Credentials with a nonempty network name and null-terminated fields.
     * @return True when NVS reports that it stored the complete record.
     */
    bool setWifiCredentials(const WifiCredentials& credentials);

    /**
     * Retrieves the stored Wi-Fi password.
     * After successful NVS initialization, a valid destination is always
     * null-terminated. If the password does not fit, it is truncated.
     * @param buffer Destination buffer.
     * @param size Total destination capacity, including the null terminator.
     * @return `true` when the complete password was copied, otherwise `false`.
     */
    bool getWifiPassword(char* buffer, size_t size);

    /**
     * Returns the stored Wi-Fi boot-mode identifier.
     * @return Stored identifier, or the default value if unavailable.
     */
    uint8_t getWifiBootMode();

    /**
     * Stores a Wi-Fi boot-mode identifier.
     * @param mode Boot-mode identifier.
     * @return `true` when the value was stored, otherwise `false`.
     */
    bool setWifiBootMode(uint8_t mode);
}
