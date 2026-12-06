/*
 * src/HMSoft.cpp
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

#include "HMSoft.h"
#include "core/boot.h"
#include "services/bluetooth.h"
#include "services/display.h"
#include "services/gameplay.h"
#include "services/storage.h"

namespace HMSoft {
    namespace bluetooth = services::bluetooth;
    namespace display = services::display;
    namespace gameplay = services::gameplay;
    namespace storage = services::storage;

    namespace {
        bool manualReconnect = false;

        void recordBleInterruption() {
            if (gameplay::recordBleLoss()) { display::invalidate(); }
        }

        void archiveGame() {
            const auto& state = gameplay::snapshot();
            if (!state.gameComplete() || state.archiveStatus == gameplay::ArchiveStatus::Saved) { return; }

            const auto result = storage::saveGame(gameplay::passageResults(), gameplay::weapon().name, state.mode);
            gameplay::setArchiveResult(result);
            display::invalidate();
        }

        void recordGameHit(int target, unsigned long timeMs) {
            display::recordTargetTestHit(target);
            if (gameplay::recordHit(target, timeMs)) {
                display::invalidate();
                const auto& state = gameplay::snapshot();
                if (state.complete && state.player == state.playerCount) {
                    const auto& passages = gameplay::passageResults();
                    const bool playersSaved = storage::countCompletedRound(state.round, passages);
                    const auto& weapon = gameplay::weapon();
                    const bool weaponSaved = storage::countWeaponRound(weapon);
                    gameplay::recordCounterSaveResults(playersSaved, weaponSaved);
                    if (state.gameComplete()) {
                        archiveGame();
                    }
                }
            }
        }

        void startGame() {
            if (gameplay::isRunning() || !bluetooth::isConnected()) { return; }
            gameplay::start();
            display::showGame();
        }
    }

    void setup() {
        core::boot::run(recordGameHit);
    }

    void loop() {
        const auto reconnect = bluetooth::pollReconnect();
        if (reconnect == bluetooth::ReconnectStatus::Connected || reconnect == bluetooth::ReconnectStatus::Failed) {
            display::setAutoConnectPending(false);
            if (manualReconnect) {
                display::setBluetoothStatus(reconnect == bluetooth::ReconnectStatus::Connected
                    ? nullptr : "Connection failed. Tap to retry");
                manualReconnect = false;
            }
        }
        bluetooth::receive(recordBleInterruption);
        static bool wasConnected = false;
        const bool connected = bluetooth::isConnected();
        if (wasConnected && !connected) { recordBleInterruption(); }
        wasConnected = connected;
        display::update(gameplay::snapshot(), connected, gameplay::isRunning());
        const auto action = display::handleTouch(gameplay::isRunning());
        core::boot::confirmFirmwareStartup();
        switch (action) {
            case display::TouchAction::Start:
                startGame();
                break;
            case display::TouchAction::CancelGame:
                if (gameplay::cancel()) { display::invalidate(); }
                break;
            case display::TouchAction::Scan:
                display::setBluetoothStatus("Scanning...");
                display::update(gameplay::snapshot(), bluetooth::isConnected(), gameplay::isRunning());
                bluetooth::scan();
                display::setBluetoothStatus(nullptr);
                break;
            case display::TouchAction::Connect:
                display::setBluetoothStatus("Connecting...");
                display::update(gameplay::snapshot(), bluetooth::isConnected(), gameplay::isRunning());
                display::setBluetoothStatus(bluetooth::connectScanned(display::bluetoothSelection())
                                            ? nullptr : "Connection failed");
                break;
            case display::TouchAction::Reconnect:
                if (bluetooth::reconnectPending()) { break; }
                manualReconnect = bluetooth::startReconnect();
                display::setBluetoothStatus(manualReconnect
                    ? "Reconnecting Bluetooth..." : "Connection failed. Tap to retry");
                break;
            case display::TouchAction::Disconnect:
                bluetooth::disconnect();
                display::invalidate();
                break;
            case display::TouchAction::ToggleAutoConnect:
                display::setAutoConnectSaveResult(bluetooth::setAutoConnect(!bluetooth::autoConnectEnabled()));
                break;
            case display::TouchAction::Calibrate:
                display::calibrateTouch();
                break;
            case display::TouchAction::RemountSd:
                display::setSdStatus("Mounting SD card...");
                display::update(gameplay::snapshot(), bluetooth::isConnected(), gameplay::isRunning());
                storage::begin();
                display::setSdStatus("Remount SD card");
                break;
            case display::TouchAction::SavePlayer:
                display::setPlayerSaveResult(services::storage::addPlayer(display::playerDraft()));
                break;
            case display::TouchAction::UpdatePlayer:
                display::setPlayerSaveResult(
                    services::storage::updatePlayer(display::selectedPlayerId(), display::playerDraft()));
                break;
            case display::TouchAction::SaveWeapon:
                display::setPlayerSaveResult(
                    services::storage::addWeapon(display::playerDraft().firstname, display::weaponMaxShots(),
                                                 display::weaponEnergyMilliJoules()));
                break;
            case display::TouchAction::UpdateWeapon:
                display::setPlayerSaveResult(services::storage::updateWeapon(
                    display::selectedWeaponIndex(), display::selectedWeaponName(),
                    display::playerDraft().firstname, display::weaponMaxShots(), display::weaponEnergyMilliJoules()));
                break;
            case display::TouchAction::RetryGameArchive: {
                const auto& state = gameplay::snapshot();
                if (!state.gameComplete() || state.archiveStatus == gameplay::ArchiveStatus::Saved) { break; }

                const auto previousResult = state.archiveStatus;
                gameplay::setArchiveResult(gameplay::ArchiveStatus::Pending);
                display::invalidate();
                display::update(state, bluetooth::isConnected(), gameplay::isRunning());
                if (storage::status() == storage::Status::Unavailable ||
                    previousResult == gameplay::ArchiveStatus::ReadFailed ||
                    previousResult == gameplay::ArchiveStatus::WriteFailed) {
                    storage::begin();
                }
                archiveGame();
                break;
            }
            case display::TouchAction::None:
                if (!display::isSelectingBluetoothDevice() && bluetooth::autoReconnectDue() && bluetooth::startReconnect()) {
                    display::setAutoConnectPending(true);
                }
                break;
        }
    }
}
