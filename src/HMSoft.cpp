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
    namespace display   = services::display;
    namespace gameplay  = services::gameplay;
    namespace storage   = services::storage;

    namespace {
        constexpr char RECONNECT_FAILED[] = "Connection failed. Tap to retry";
        bool manualReconnect              = false;

        void refreshDisplay(bool connected = bluetooth::isConnected(), bool running = gameplay::isRunning()) {
            display::update(gameplay::snapshot(), connected, running);
        }

        void showBluetoothProgress(const char* status) {
            display::setBluetoothStatus(status);
            refreshDisplay();
        }

        void recordBleInterruption() {
            if (gameplay::recordBleLoss()) { display::invalidate(); }
        }

        void archiveGame() {
            const auto& state = gameplay::snapshot();

            if (
                !state.gameComplete() ||
                state.archiveStatus == gameplay::ArchiveStatus::Saved
            ) { return; }

            const auto result = storage::saveGame(
                gameplay::passageResults(),
                gameplay::registeredParticipants(),
                gameplay::weapon().name, state.mode, state.sequenceMode
            );

            gameplay::setArchiveResult(result);
        }

        void recordGameHit(int target, unsigned long frameStartMs, unsigned long timeMs) {
            display::recordTargetTestHit(target);

            if (!gameplay::recordHit(target, frameStartMs, timeMs)) { return; }
            display::invalidate();

            const auto& state       = gameplay::snapshot();
            if (!state.roundComplete()) { return; }

            const bool playersSaved = storage::countCompletedRound(gameplay::registeredParticipants());
            const bool weaponSaved  = storage::countWeaponRound(gameplay::weapon());

            gameplay::recordCounterSaveResults(playersSaved, weaponSaved);
            archiveGame();
        }

        void startGame() {
            if (
                gameplay::isRunning() ||
                !bluetooth::isConnected()
            ) { return; }

            gameplay::start();
            display::showGame();
        }
    }

    void setup() {
        core::boot::run(recordGameHit);
        refreshDisplay();
    }

    void loop() {
        const auto reconnect          = bluetooth::pollReconnect();
        const bool reconnectSucceeded = reconnect == bluetooth::ReconnectStatus::Connected;

        if (reconnectSucceeded || reconnect == bluetooth::ReconnectStatus::Failed) {
            if (manualReconnect) {
                display::setBluetoothStatus(reconnectSucceeded ? nullptr : RECONNECT_FAILED);
                manualReconnect = false;
            } else { display::setAutoConnectPending(false); }
        }

        bluetooth::receive(recordBleInterruption);

        static bool wasConnected = false;
        const bool connected     = bluetooth::isConnected();
        if (wasConnected && !connected) { recordBleInterruption(); }

        wasConnected             = connected;
        const bool running       = gameplay::isRunning();
        refreshDisplay(connected, running);

        const auto action        = display::handleTouch(running);
        core::boot::confirmFirmwareStartup();

        switch (action) {
            case display::TouchAction::Start:
                startGame();
                break;
            case display::TouchAction::CancelGame:
                if (gameplay::cancel())
                    { display::invalidate(); }
                break;
            case display::TouchAction::Scan:
                showBluetoothProgress("Scanning...");
                bluetooth::scan();
                display::setBluetoothStatus(nullptr);
                break;
            case display::TouchAction::Connect:
                showBluetoothProgress("Connecting...");
                display::setBluetoothStatus(
                    bluetooth::connectScanned(display::bluetoothSelection())
                        ? nullptr
                        : "Connection failed"
                );
                break;
            case display::TouchAction::Reconnect:
                if (bluetooth::reconnectPending()) { break; }
                manualReconnect = bluetooth::startReconnect();
                display::setBluetoothStatus(manualReconnect ? "Reconnecting Bluetooth..." : RECONNECT_FAILED);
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
                refreshDisplay();
                storage::begin();
                display::setSdStatus("Remount SD card");
                break;
            case display::TouchAction::SavePlayer:
                display::setEditorSaveResult(storage::addPlayer(display::playerDraft()));
                break;
            case display::TouchAction::UpdatePlayer:
                display::setEditorSaveResult(
                    storage::updatePlayer(display::selectedPlayerId(), display::playerDraft())
                );
                break;
            case display::TouchAction::SaveWeapon:
                display::setEditorSaveResult(storage::addWeapon(display::weaponDraft()));
                break;
            case display::TouchAction::UpdateWeapon:
                display::setEditorSaveResult(storage::updateWeapon(
                    display::selectedWeaponIndex(), display::selectedWeaponName(),
                    display::weaponDraft()));
                break;
            case display::TouchAction::RetryGameArchive: {
                const auto& state         = gameplay::snapshot();
                if (!state.gameComplete() || !gameplay::canRetryArchive(state.archiveStatus)) { break; }

                const auto previousResult = state.archiveStatus;
                gameplay::setArchiveResult(gameplay::ArchiveStatus::Pending);
                display::invalidate();
                refreshDisplay();

                if (!storage::isMounted() ||
                    previousResult == gameplay::ArchiveStatus::RosterReadFailed ||
                    previousResult == gameplay::ArchiveStatus::RosterMismatch   ||
                    previousResult == gameplay::ArchiveStatus::ReadFailed       ||
                    previousResult == gameplay::ArchiveStatus::InvalidHistory   ||
                    previousResult == gameplay::ArchiveStatus::WriteFailed
                ) { storage::begin(); }

                archiveGame();
                display::invalidate();
                break;
            }
            case display::TouchAction::None:
                if (!display::isSelectingBluetoothDevice() && bluetooth::startAutoReconnect())
                    { display::setAutoConnectPending(true); }
                break;
        }
    }
}
