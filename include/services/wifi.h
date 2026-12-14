/*
 * include/services/wifi.h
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

#include <string>

/** @brief Manages Wi-Fi connections and saved network credentials. */
namespace services::wifi {
    /** @brief Connection state, including whether new credentials could be saved. */
    enum class Status {
        Offline,             /**< No active connection or pending attempt. */
        Connecting,          /**< A connection attempt is in progress. */
        Connected,           /**< The ESP32 is connected to the network. */
        ConnectedSaveFailed, /**< The connection succeeded but the credentials could not be saved. */
        Failed              /**< The attempt timed out or the supplied credentials were invalid. */
    };

    /**
     * @param status Current Wi-Fi state.
     * @return True when connected, including when saving credentials failed.
     */
    constexpr bool isConnected(Status status) {
        return status == Status::Connected || status == Status::ConnectedSaveFailed;
    }

    /** @brief Loads the startup setting and attempts to connect to the saved network when enabled. */
    void begin();

    /** @return True when automatic Wi-Fi connection is enabled at startup. */
    bool autoConnectEnabled();

    /**
     * @brief Saves the startup setting and attempts a connection when enabled while offline or after a failure.
     * @param enabled Whether to use the saved network automatically at startup.
     * @return True when the setting was saved.
     */
    bool setAutoConnect(bool enabled);

    /**
     * @brief Starts a connection and saves the supplied credentials if it succeeds.
     * @param ssid Null-terminated network name.
     * @param password Null-terminated password. An empty string requests an open network.
     *                 Pass nullptr to reuse saved credentials for the matching network or try an open connection.
     */
    void connect(const char* ssid, const char* password);

    /** @return The network name saved in NVS, or an empty string when unavailable. */
    std::string savedNetwork();

    /**
     * @brief Starts a connection using the stored credentials.
     * @param expectedNetwork Network name that must match the saved name, or nullptr to accept any saved network.
     * @return True if a connection attempt was started or one was already in progress.
     */
    bool connectSaved(const char* expectedNetwork = nullptr);

    /** @brief Disconnects the current Wi-Fi session while retaining the stored credentials. */
    void disconnect();

    /**
     * @brief Refreshes the connection state, enforces the timeout, and saves new credentials on success.
     * @return Current Wi-Fi connection state.
     */
    Status poll();
}
