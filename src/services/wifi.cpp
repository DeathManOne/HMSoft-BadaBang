/*
 * src/services/wifi.cpp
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

#include "services/wifi.h"
#include "database/nvs.h"
#include "utilities/text.h"

#include <WiFi.h>

namespace {
    namespace nvs = database::nvs;
    namespace text = utilities::text;
    using services::wifi::Status;
    enum class BootMode : uint8_t { Never = 0, Always = 1 };
    constexpr unsigned long CONNECT_TIMEOUT_MS = 15000;
    bool autoConnect = false;
    Status status = Status::Offline;
    unsigned long startedAt = 0;
    nvs::WifiCredentials pendingCredentials;
    bool saveOnConnect = false;

    void startConnection(const nvs::WifiCredentials& credentials) {
        WiFi.persistent(false);
        WiFi.mode(WIFI_STA);
        WiFi.setAutoReconnect(false);
        WiFi.disconnect();
        WiFi.begin(credentials.ssid, credentials.password[0] ? credentials.password : nullptr);
        startedAt = millis();
        status = Status::Connecting;
    }
}

void services::wifi::begin() {
    autoConnect = nvs::getWifiBootMode() == static_cast<uint8_t>(BootMode::Always);
    if (autoConnect) { connectSaved(); }
}

bool services::wifi::autoConnectEnabled() {
    return autoConnect;
}

bool services::wifi::setAutoConnect(bool enabled) {
    const auto mode = enabled ? BootMode::Always : BootMode::Never;
    if (!nvs::setWifiBootMode(static_cast<uint8_t>(mode))) { return false; }
    autoConnect = enabled;
    if (enabled && (status == Status::Offline || status == Status::Failed)) { connectSaved(); }
    return true;
}

void services::wifi::connect(const char* ssid, const char* password) {
    pendingCredentials = {};
    if (!text::copy(pendingCredentials.ssid, sizeof(pendingCredentials.ssid), ssid) ||
        !pendingCredentials.ssid[0] ||
        !text::copy(pendingCredentials.password, sizeof(pendingCredentials.password), password)) {
        pendingCredentials = {};
        saveOnConnect = false;
        status = Status::Failed;
        return;
    }
    saveOnConnect = true;
    startConnection(pendingCredentials);
}

std::string services::wifi::savedNetwork() {
    nvs::WifiCredentials credentials;
    return nvs::getWifiCredentials(credentials) ? std::string(credentials.ssid) : std::string{};
}

bool services::wifi::connectSaved(const char* expectedNetwork) {
    if (status == Status::Connecting) { return true; }
    nvs::WifiCredentials credentials;
    if (!nvs::getWifiCredentials(credentials) ||
        (expectedNetwork && !text::equals(expectedNetwork, credentials.ssid))) { return false; }
    saveOnConnect = false;
    startConnection(credentials);
    return true;
}

void services::wifi::disconnect() {
    if (WiFi.disconnect()) { status = Status::Offline; }
}

services::wifi::Status services::wifi::poll() {
    const auto connection = WiFi.status();
    if (status == Status::Connecting) {
        if (connection == WL_CONNECTED) {
            status = !saveOnConnect || nvs::setWifiCredentials(pendingCredentials)
                ? Status::Connected : Status::ConnectedSaveFailed;
            pendingCredentials = {};
            saveOnConnect = false;
        } else if (millis() - startedAt >= CONNECT_TIMEOUT_MS) {
            WiFi.disconnect();
            pendingCredentials = {};
            saveOnConnect = false;
            status = Status::Failed;
        }
    } else if ((status == Status::Connected || status == Status::ConnectedSaveFailed) &&
               connection != WL_CONNECTED) {
        status = Status::Offline;
    }
    return status;
}
