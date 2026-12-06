/*
 * src/services/bluetooth.cpp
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

#include "services/bluetooth.h"
#include "services/settings.h"

#include <Arduino.h>
#include <BTClient.h>
#include <BTScan.h>
#include <algorithm>
#include <atomic>
#include <cstring>
#include <freertos/queue.h>
#include <freertos/task.h>
#include <vector>

namespace bluetooth = services::bluetooth;
namespace settings = services::settings;

namespace {
    constexpr int SCAN_SECONDS    = 5;
    constexpr int CONNECT_SECONDS = 10;
    constexpr int DEFAULT_MTU     = 23;
    constexpr unsigned long AUTO_RETRY_MS = 15000;

    bool autoConnect = false;
    bool autoConnectPaused = false;
    bool lastPeerSaved = false;
    bool targetSignalReceived = false;
    unsigned long lastAutoAttempt = 0;
    std::string lastPeer;
    std::string reconnectAddress;
    std::atomic<bluetooth::ReconnectStatus> reconnectStatus{bluetooth::ReconnectStatus::Idle};

    std::vector<bluetooth::ScanResult> discoveredDevices;

    bluetooth::HitHandler onHit = nullptr;

    struct BleEvent {
        unsigned long timeMs;
        size_t length;
        size_t captured;
        char uuid[37];
        uint8_t payload[64];
    };

    QueueHandle_t bleEvents = nullptr;
    std::atomic<unsigned> droppedBleEvents{0};

    constexpr char TARGET_UUID[] = "0000ffe1-0000-1000-8000-00805f9b34fb";
    constexpr char TARGET_PREFIX[] = "{'id': '";
    constexpr char TARGET_SUFFIX[] = "' ;'val':'1' ;}";
    constexpr size_t TARGET_ID_OFFSET = sizeof(TARGET_PREFIX) - 1;
    constexpr size_t TARGET_FRAME_LENGTH = TARGET_ID_OFFSET + sizeof(TARGET_SUFFIX);
    constexpr unsigned long TARGET_REARM_MS = 500;
    char targetFrame[TARGET_FRAME_LENGTH];
    size_t targetFrameLength = 0;

    struct TargetState {
        bool seen;
        unsigned long lastMessageMs;
    };
    TargetState targets[4]{};

    bool isTargetArmed(const TargetState& target, unsigned long timeMs) {
        return !target.seen || timeMs - target.lastMessageMs >= TARGET_REARM_MS;
    }

    void handleTargetFrame(unsigned long timeMs) {
        const char id = targetFrame[TARGET_ID_OFFSET];
        if (targetFrameLength != TARGET_FRAME_LENGTH || id < '1' || id > '4' ||
            std::memcmp(targetFrame, TARGET_PREFIX, TARGET_ID_OFFSET) != 0 ||
            std::memcmp(targetFrame + TARGET_ID_OFFSET + 1, TARGET_SUFFIX,
                        sizeof(TARGET_SUFFIX) - 1) != 0) {
            return;
        }

        targetSignalReceived = true;
        TargetState& target = targets[id - '1'];
        const bool armed = isTargetArmed(target, timeMs);
        target.seen = true;
        target.lastMessageMs = timeMs;
        if (armed) {
            if (onHit != nullptr) { onHit(id - '0', timeMs); }
        }
    }

    void decodeTargetEvent(const BleEvent& event) {
        if (std::strcmp(event.uuid, TARGET_UUID) != 0) { return; }
        if (event.captured != event.length) {
            targetFrameLength = 0;
            return;
        }

        for (size_t index = 0; index < event.captured; ++index) {
            const char byte = static_cast<char>(event.payload[index]);
            if (byte == '{') {
                targetFrameLength = 0;
            } else if (targetFrameLength == 0) {
                continue;
            }
            if (targetFrameLength == sizeof(targetFrame)) {
                targetFrameLength = 0;
                continue;
            }
            targetFrame[targetFrameLength++] = byte;
            if (byte == '}') {
                handleTargetFrame(event.timeMs);
                targetFrameLength = 0;
            }
        }
    }

    void captureBleEvent(BLERemoteCharacteristic* characteristic, uint8_t* data,
                         size_t length, bool) {
        if (characteristic == nullptr || (data == nullptr && length != 0)) { return; }

        BleEvent event{};
        event.timeMs = millis();
        event.length = length;
        event.captured = std::min(length, sizeof(event.payload));
        const std::string uuid = characteristic->getUUID().toString();
        uuid.copy(event.uuid, sizeof(event.uuid) - 1);
        if (event.captured != 0) {
            std::memcpy(event.payload, data, event.captured);
        }
        if (xQueueSend(bleEvents, &event, 0) != pdTRUE) {
            droppedBleEvents.fetch_add(1, std::memory_order_relaxed);
        }
    }

    void drainBleEvents() {
        if (bleEvents == nullptr) { return; }

        BleEvent event;
        while (xQueueReceive(bleEvents, &event, 0) == pdTRUE) {
            decodeTargetEvent(event);
        }
        const unsigned dropped = droppedBleEvents.exchange(0, std::memory_order_relaxed);
        if (dropped != 0) {
            targetFrameLength = 0;
        }
    }

    Bluetooth::client& bluetoothClient() {
        static Bluetooth::client client(0, false);
        return client;
    }

    void resetReceiveState() {
        targetFrameLength = 0;
        targetSignalReceived = false;
        if (bleEvents != nullptr) { xQueueReset(bleEvents); }
        droppedBleEvents.store(0, std::memory_order_relaxed);
        for (auto& target : targets) {
            target = {};
        }
    }

    void reconnectTask(void*) {
        const bool connected = bluetoothClient().connect(reconnectAddress, DEFAULT_MTU, SCAN_SECONDS, CONNECT_SECONDS);
        reconnectStatus.store(connected ? bluetooth::ReconnectStatus::Connected : bluetooth::ReconnectStatus::Failed,
                              std::memory_order_release);
        vTaskDelete(nullptr);
    }

    void scanDevices() {
        discoveredDevices.clear();
        Bluetooth::scan scanner(SCAN_SECONDS);

        {
            BLEScanResults results = scanner.start();
            for (int index = 0; index < results.getCount(); ++index) {
                BLEAdvertisedDevice device = results.getDevice(index);
                discoveredDevices.push_back({device.getAddress().toString(), device.getName(), device.getRSSI()});
            }
        }

        scanner.clear();
    }
}

void bluetooth::begin(HitHandler handler) {
    onHit = handler;
    bluetoothClient().setAutoReconnect(false);
    bleEvents = xQueueCreate(24, sizeof(BleEvent));
    if (bleEvents != nullptr) {
        bluetoothClient().setCallbacksNotify(new notify_callback(captureBleEvent));
    }
    const settings::Bluetooth config = settings::bluetooth();
    autoConnect = config.autoConnect;
    lastPeerSaved = config.peer[0] != '\0';
    if (lastPeerSaved) {
        lastPeer = config.peer;
    }
    lastAutoAttempt = millis() - AUTO_RETRY_MS;
}

bool bluetooth::isConnected() {
    return !reconnectPending() && bluetoothClient().isConnected();
}

bool bluetooth::hasTargetSignal() {
    return targetSignalReceived;
}

unsigned bluetooth::targetRearmingMask() {
    const unsigned long now = millis();
    unsigned rearming = 0;
    unsigned bit = 1U;
    for (const auto& target : targets) {
        if (!isTargetArmed(target, now)) { rearming |= bit; }
        bit <<= 1U;
    }
    return rearming;
}

void bluetooth::receive() {
    if (!reconnectPending()) { drainBleEvents(); }
}

bool bluetooth::autoReconnectDue() {
    return !reconnectPending() && autoConnect && !autoConnectPaused && !lastPeer.empty() &&
           !bluetoothClient().isConnected() && millis() - lastAutoAttempt >= AUTO_RETRY_MS;
}

void bluetooth::scan() {
    if (!reconnectPending()) { scanDevices(); }
}

const std::vector<bluetooth::ScanResult>& bluetooth::scanResults() {
    return discoveredDevices;
}

bool bluetooth::connectScanned(unsigned long selection) {
    if (reconnectPending() || selection == 0 || selection > discoveredDevices.size()) {
        return false;
    }
    const std::string address = discoveredDevices[selection - 1].address;
    resetReceiveState();
    const bool connected = bluetoothClient().connect(address, DEFAULT_MTU, SCAN_SECONDS, CONNECT_SECONDS);
    lastAutoAttempt = millis();
    if (connected) {
        autoConnectPaused = false;
        if (address != lastPeer || !lastPeerSaved) {
            lastPeerSaved = settings::setBluetoothPeer(address.c_str());
        }
        lastPeer = address;
    }
    return connected;
}

bool bluetooth::startReconnect() {
    if (reconnectPending() || lastPeer.empty() || bluetoothClient().isConnected()) { return false; }
    resetReceiveState();
    reconnectAddress = lastPeer;
    reconnectStatus.store(ReconnectStatus::Connecting, std::memory_order_release);
    if (xTaskCreate(reconnectTask, "ble-reconnect", 8192, nullptr, 1, nullptr) != pdPASS) {
        reconnectStatus.store(ReconnectStatus::Idle, std::memory_order_release);
        lastAutoAttempt = millis();
        return false;
    }
    return true;
}

bool bluetooth::reconnectPending() {
    return reconnectStatus.load(std::memory_order_acquire) != ReconnectStatus::Idle;
}

bluetooth::ReconnectStatus bluetooth::pollReconnect() {
    const auto result = reconnectStatus.load(std::memory_order_acquire);
    if (result == ReconnectStatus::Idle || result == ReconnectStatus::Connecting) { return result; }
    lastAutoAttempt = millis();
    if (result == ReconnectStatus::Connected) { autoConnectPaused = false; }
    else { resetReceiveState(); }
    reconnectStatus.store(ReconnectStatus::Idle, std::memory_order_release);
    return result;
}

void bluetooth::disconnect() {
    if (reconnectPending()) { return; }
    autoConnectPaused = true;
    targetSignalReceived = false;
    Bluetooth::client& client = bluetoothClient();
    if (client.isConnected()) { client.disconnect(); }
}

bool bluetooth::autoConnectEnabled() {
    return autoConnect;
}

bool bluetooth::setAutoConnect(bool enabled) {
    if (!settings::setBluetoothAutoConnect(enabled)) {
        return false;
    }
    autoConnect = enabled;
    autoConnectPaused = false;
    lastAutoAttempt = millis() - AUTO_RETRY_MS;
    return true;
}
