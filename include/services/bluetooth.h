/*
 * include/services/bluetooth.h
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
#include <string>
#include <vector>

namespace services::bluetooth {
    /** @brief A peripheral found during the latest scan. */
    struct ScanResult {
        std::string address; /**< Peripheral address used to connect to the scan result. */
        std::string name;    /**< Advertised name. */
        int rssi;            /**< Received signal strength in dBm. */
    };

    /** @brief Handles a target number and the reception timestamps of its first and last BLE fragments. */
    using HitHandler = void (*)(int target, unsigned long frameStartMs, unsigned long timeMs);

    /**
     * @brief Initializes the BLE client and reloads the saved connection settings.
     * @param handler Impact callback invoked by receive(), or nullptr to suppress dispatch.
     */
    void begin(HitHandler handler);

    /** @return True when the BLE link is active and the target subscription was confirmed. */
    bool isConnected();

    /**
     * @return True after a valid target frame has been decoded. A connection attempt or manual disconnect resets the flag.
     * @note Check isConnected() separately to determine whether the link is still active.
     */
    bool hasTargetSignal();

    /**
     * @return One bit per target still within its rearm window, with target 1 in bit zero.
     * @note A target rearms after 500 ms without a valid message from that target.
     */
    unsigned targetRearmingMask();

    /**
     * @brief Drains queued target notifications and dispatches accepted impacts.
     * @param onLoss Callback for missing or incomplete target notifications, or nullptr.
     */
    void receive(void (*onLoss)());

    /** @return True when an automatic reconnect attempt was started. */
    bool startAutoReconnect();

    /** @brief Runs a blocking scan for named peripherals and replaces the previous results. */
    void scan();

    /** @return The current scan results in discovery order. */
    const std::vector<ScanResult>& scanResults();

    /**
     * @param selection One-based result number.
     * @param count Number of available results.
     * @return True when the selection refers to a result.
     */
    constexpr bool isValidScanSelection(std::size_t selection, std::size_t count) {
        return selection != 0 && selection <= count;
    }

    /**
     * @brief Runs a blocking connection attempt and remembers the peripheral on success.
     * @param selection One-based index in the scan results.
     * @return True when the target subscription was confirmed, even if saving the address in NVS failed.
     */
    bool connectScanned(unsigned long selection);

    /** @brief State or completion result of a background reconnect attempt. */
    enum class ReconnectStatus {
        Idle,       /**< No reconnect attempt or unconsumed result is pending. */
        Connecting, /**< A background connection attempt is in progress. */
        Connected,  /**< The connection and target subscription succeeded. */
        Failed      /**< The background connection attempt failed. */
    };

    /**
     * @brief Starts a background connection attempt to the last known peripheral.
     * @return True when the reconnect task was started.
     */
    bool startReconnect();

    /** @return True while an attempt is running or its result awaits polling. */
    bool reconnectPending();

    /**
     * @brief Collects a completed reconnect result on the application loop.
     * @return Current state, or Connected or Failed once when a completed result is consumed.
     */
    ReconnectStatus pollReconnect();

    /** @brief Requests link closure and pauses automatic attempts until reconnect or a setting change. */
    void disconnect();

    /** @return True when the automatic connection setting is enabled, including when attempts are paused. */
    bool autoConnectEnabled();

    /**
     * @brief Persists the automatic connection setting and clears the manual pause on success.
     * @param enabled Whether automatic attempts should be enabled.
     * @return True when the setting was saved and applied.
     */
    bool setAutoConnect(bool enabled);
}
