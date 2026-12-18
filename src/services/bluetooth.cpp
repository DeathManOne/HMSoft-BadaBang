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
#include "utilities/targetMask.h"
#include "utilities/text.h"

#include <esp32-hal.h>
#include <BTClient.h>
#include <BTScan.h>
#include <algorithm>
#include <atomic>
#include <cstring>
#include <iterator>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include <limits>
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
    bool targetLinkVerified = false;
    unsigned long lastAutoAttempt = 0;
    std::string lastPeer;

    void allowImmediateAutoReconnect() {
        lastAutoAttempt = millis() - AUTO_RETRY_MS;
    }

    std::string reconnectAddress;
    std::atomic<bluetooth::ReconnectStatus> reconnectStatus{bluetooth::ReconnectStatus::Idle};

    std::vector<bluetooth::ScanResult> discoveredDevices;

    bluetooth::HitHandler onHit = nullptr;

    struct BleEvent {
        unsigned sequence;
        unsigned long timeMs;
        uint8_t captured;
        bool truncated;
        uint8_t payload[64];
    };
    static_assert(sizeof(BleEvent::payload) <= (std::numeric_limits<uint8_t>::max)(),
                  "BLE payload size must fit in the captured byte count");

    QueueHandle_t bleEvents = nullptr;
    // The BLE callback publishes the next sequence after attempting to enqueue each notification.
    std::atomic<unsigned> nextBleSequence{0};
    unsigned expectedBleSequence = 0;
    bool hasBleSequence = false;

    constexpr char TARGET_UUID[] = "0000ffe1-0000-1000-8000-00805f9b34fb";
    constexpr char TARGET_PREFIX[] = "{'id': '";
    constexpr char TARGET_SUFFIX[] = "' ;'val':'1' ;}";
    constexpr size_t TARGET_ID_OFFSET = sizeof(TARGET_PREFIX) - 1;
    constexpr size_t TARGET_SUFFIX_OFFSET = TARGET_ID_OFFSET + 1;
    constexpr size_t TARGET_SUFFIX_LENGTH = sizeof(TARGET_SUFFIX) - 1;
    constexpr size_t TARGET_FRAME_LENGTH = TARGET_SUFFIX_OFFSET + TARGET_SUFFIX_LENGTH;
    constexpr unsigned long TARGET_REARM_MS = 500;
    char targetFrame[TARGET_FRAME_LENGTH];
    size_t targetFrameLength = 0;
    unsigned long targetFrameStartMs = 0;

    struct TargetState {
        bool seen;
        unsigned long lastMessageMs;
    };
    TargetState targets[COUNT_TARGET]{};

    bool isTargetArmed(const TargetState& target, unsigned long timeMs) {
        return !target.seen || timeMs - target.lastMessageMs >= TARGET_REARM_MS;
    }

    void handleTargetFrame(unsigned long timeMs) {
        if (std::memcmp(targetFrame, TARGET_PREFIX, TARGET_ID_OFFSET) != 0 ||
            std::memcmp(targetFrame + TARGET_SUFFIX_OFFSET, TARGET_SUFFIX, TARGET_SUFFIX_LENGTH) != 0) {
            return;
        }
        const char id = targetFrame[TARGET_ID_OFFSET];
        if (!utilities::text::isDecimalDigit(id)) { return; }
        const int number = id - '0';
        if (!utilities::targetMask::isValidTarget(number)) { return; }

        TargetState& target = targets[number - 1];
        const bool armed = isTargetArmed(target, timeMs);
        target.seen = true;
        target.lastMessageMs = timeMs;
        if (armed) {
            if (onHit != nullptr) { onHit(number, targetFrameStartMs, timeMs); }
        }
    }

    void reportReceiveLoss(void (*onLoss)()) {
        targetFrameLength = 0;
        if (onLoss) { onLoss(); }
    }

    void decodeTargetEvent(const BleEvent& event, void (*onLoss)()) {
        for (size_t index = 0; index < event.captured; ++index) {
            const char byte = static_cast<char>(event.payload[index]);
            if (byte == '{') {
                if (targetFrameLength != 0) { reportReceiveLoss(onLoss); }
                targetFrameStartMs = event.timeMs;
            } else if (targetFrameLength == 0) {
                continue;
            }
            if (targetFrameLength == sizeof(targetFrame)) {
                reportReceiveLoss(onLoss);
                continue;
            }
            targetFrame[targetFrameLength++] = byte;
            if (byte == '}') {
                if (targetFrameLength == TARGET_FRAME_LENGTH) {
                    handleTargetFrame(event.timeMs);
                    targetFrameLength = 0;
                } else {
                    reportReceiveLoss(onLoss);
                }
            }
        }
    }

    void captureBleEvent(BLERemoteCharacteristic* characteristic, uint8_t* data,
                         size_t length, bool) {
        if (characteristic == nullptr || (data == nullptr && length != 0)) { return; }
        if (characteristic->getUUID().toString() != TARGET_UUID) { return; }

        BleEvent event{};
        event.sequence = nextBleSequence.load(std::memory_order_relaxed);
        event.timeMs = millis();
        event.captured = static_cast<uint8_t>(std::min(length, sizeof(event.payload)));
        event.truncated = event.captured != length;
        if (event.captured != 0) {
            std::memcpy(event.payload, data, event.captured);
        }
        xQueueSend(bleEvents, &event, 0);
        nextBleSequence.store(event.sequence + 1U, std::memory_order_release);
    }

    void drainBleEvents(void (*onLoss)()) {
        if (bleEvents == nullptr) { return; }

        BleEvent event;
        while (xQueueReceive(bleEvents, &event, 0) == pdTRUE) {
            const bool gap = hasBleSequence && event.sequence != expectedBleSequence;
            hasBleSequence = true;
            expectedBleSequence = event.sequence + 1U;
            if (gap || event.truncated) { reportReceiveLoss(onLoss); }
            if (event.truncated) { continue; }
            decodeTargetEvent(event, onLoss);
        }
        // A trailing gap is certain only if the producer advanced and the queue is still empty.
        const unsigned published = nextBleSequence.load(std::memory_order_acquire);
        const unsigned missing = published - expectedBleSequence;
        if (hasBleSequence && missing != 0 && missing <= std::numeric_limits<unsigned>::max() / 2 &&
            uxQueueMessagesWaiting(bleEvents) == 0) {
            expectedBleSequence = published;
            reportReceiveLoss(onLoss);
        }
    }

    Bluetooth::client& bluetoothClient() {
        static Bluetooth::client client(0, false);
        return client;
    }

    bool hasVerifiedConnection() {
        return targetLinkVerified && bluetoothClient().isConnected();
    }

    bool canStartReconnect() {
        return !bluetooth::reconnectPending() && !lastPeer.empty() && !hasVerifiedConnection();
    }

    bool connectTarget(const std::string& address) {
        auto& client = bluetoothClient();
        if (client.isConnected()) { client.disconnect(); }
        if (!client.connect(address, DEFAULT_MTU, SCAN_SECONDS, CONNECT_SECONDS)) { return false; }
        if (client.setSubscription(TARGET_UUID, true)) { return true; }
        client.disconnect();
        return false;
    }

    void resetReceiveState() {
        targetFrameLength = 0;
        targetLinkVerified = false;
        hasBleSequence = false;
        if (bleEvents != nullptr) { xQueueReset(bleEvents); }
        std::fill(std::begin(targets), std::end(targets), TargetState{});
    }

    void finishConnectionAttempt(bool connected) {
        lastAutoAttempt = millis();
        if (connected) {
            targetLinkVerified = true;
            autoConnectPaused = false;
        } else {
            resetReceiveState();
        }
    }

    void reconnectTask(void*) {
        const bool connected = connectTarget(reconnectAddress);
        reconnectStatus.store(connected ? bluetooth::ReconnectStatus::Connected : bluetooth::ReconnectStatus::Failed,
                              std::memory_order_release);
        vTaskDelete(nullptr);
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
    lastPeer = config.peer;
    lastPeerSaved = !lastPeer.empty();
    allowImmediateAutoReconnect();
}

bool bluetooth::isConnected() {
    return !reconnectPending() && hasVerifiedConnection();
}

bool bluetooth::hasTargetSignal() {
    return std::any_of(std::begin(targets), std::end(targets), [](const TargetState& target) {
        return target.seen;
    });
}

unsigned bluetooth::targetRearmingMask() {
    const unsigned long now = millis();
    unsigned rearming = 0;
    for (int target = 1; target <= COUNT_TARGET; ++target) {
        if (!isTargetArmed(targets[target - 1], now)) {
            rearming |= utilities::targetMask::bitForTarget(target);
        }
    }
    return rearming;
}

void bluetooth::receive(void (*onLoss)()) {
    if (targetLinkVerified && !reconnectPending()) { drainBleEvents(onLoss); }
}

bool bluetooth::startAutoReconnect() {
    return autoConnect && !autoConnectPaused &&
           millis() - lastAutoAttempt >= AUTO_RETRY_MS && startReconnect();
}

void bluetooth::scan() {
    if (reconnectPending()) { return; }
    discoveredDevices.clear();
    Bluetooth::scan scanner(SCAN_SECONDS);

    {
        BLEScanResults results = scanner.start(false);
        const int count = results.getCount();
        if (count > 0) { discoveredDevices.reserve(static_cast<std::size_t>(count)); }
        for (int index = 0; index < count; ++index) {
            BLEAdvertisedDevice device = results.getDevice(index);
            discoveredDevices.push_back({device.getAddress().toString(), device.getName(), device.getRSSI()});
        }
    }

    scanner.clear();
}

const std::vector<bluetooth::ScanResult>& bluetooth::scanResults() {
    return discoveredDevices;
}

bool bluetooth::connectScanned(unsigned long selection) {
    if (reconnectPending() || !isValidScanSelection(selection, discoveredDevices.size())) {
        return false;
    }
    const std::string address = discoveredDevices[selection - 1].address;
    resetReceiveState();
    const bool connected = connectTarget(address);
    finishConnectionAttempt(connected);
    if (connected) {
        if (address != lastPeer || !lastPeerSaved) {
            lastPeerSaved = settings::setBluetoothPeer(address.c_str());
        }
        lastPeer = address;
    }
    return connected;
}

bool bluetooth::startReconnect() {
    if (!canStartReconnect()) { return false; }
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
    const bool connected = result == ReconnectStatus::Connected;
    finishConnectionAttempt(connected);
    reconnectStatus.store(ReconnectStatus::Idle, std::memory_order_release);
    return result;
}

void bluetooth::disconnect() {
    if (reconnectPending()) { return; }
    autoConnectPaused = true;
    resetReceiveState();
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
    allowImmediateAutoReconnect();
    return true;
}
