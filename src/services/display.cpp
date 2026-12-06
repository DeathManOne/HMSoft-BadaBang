/*
 * src/services/display.cpp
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

#include "services/display.h"
#include "screens/main.h"
#include "screens/bluetooth.h"
#include "screens/home.h"
#include "screens/gameSelection.h"
#include "screens/gameResults.h"
#include "screens/settings.h"
#include "screens/playerEditor.h"
#include "screens/playerStats.h"
#include "screens/playerHistory.h"
#include "screens/players.h"
#include "screens/weapons.h"
#include "screens/removeEntry.h"
#include "screens/targetTest.h"
#include "screens/wifi.h"
#include "services/settings.h"
#include "services/update.h"

#include <MSP4021.h>
#include <algorithm>
#include <cstdio>
#include <vector>

namespace displayService = services::display;
namespace settings = services::settings;
namespace bluetooth = services::bluetooth;
namespace wifi = services::wifi;
namespace firmware = services::update;

namespace {
    enum class Page { Home, Players, Weapons, GameSelection, Game, GameResults, Bluetooth, Settings, PlayerEditor, PlayerStats,
                      PlayerHistory, RemoveEntry, TargetTest, Wifi };

    ST7796S::MSP4021* tft = nullptr;
    bool touchReady = false;
    bool calibrationAttempted = false;
    unsigned long lastCalibrationAttemptMs = 0;
    constexpr unsigned long CALIBRATION_RETRY_MS = 3000;
    bool touchPressed = false;
    bool screenDirty = true;
    bool fullRedraw = true;
    Page activePage = Page::Home;
    Page renderedPage = Page::Home;
    Page bluetoothReturnPage = Page::Home;
    constexpr unsigned long GAME_CLOCK_REFRESH_MS = 100;
    unsigned long displayedElapsedMs = 0;
    bool screenConnected = false;
    bool screenTargetSignal = false;
    unsigned screenTargetRearming = 0;
    bool screenAutoConnect = false;
    bool autoConnectPending = false;
    bool autoConnectSaveFailed = false;
    unsigned long lastTouchPollMs = 0;
    screens::Main mainScreen;
    screens::Home homeScreen;
    screens::Players playersScreen;
    screens::Weapons weaponsScreen;
    screens::GameSelection gameSelection;
    screens::GameResults gameResultsScreen;
    screens::Settings settingsScreen;
    screens::Wifi wifiScreen;
    wifi::Status wifiStatus = wifi::Status::Offline;
    bool checkFirmwareAfterWifi = false;
    firmware::Status firmwareStatus = firmware::Status::Idle;
    uint8_t firmwareProgress = 0;
    char firmwareLabel[48] = {};
    screens::TargetTest targetTestScreen;
    screens::PlayerEditor playerEditor;
    Page editorReturnPage = Page::Players;
    uint64_t statsPlayerId = 0;
    bool editingExistingWeapon = false;
    screens::RemoveEntry removeEntryScreen;
    Page removeReturnPage = Page::Players;
    enum class ClearAction { Entry, Weapons, Players, History, Statistics };
    ClearAction clearAction = ClearAction::Entry;
    const char* clearSuccessLabel = nullptr;
    uint64_t removedPlayerId = 0;
    std::size_t removedWeaponIndex = 0;
    std::string removedWeaponName;
    screens::PlayerStats playerStatsScreen;
    screens::PlayerHistory playerHistoryScreen;
    unsigned selectedRounds = 1;
    services::gameplay::Mode selectedMode = services::gameplay::Mode::FreeOrder;
    unsigned selectedPlayerCount = 1;
    size_t selectedPlayer = 0;
    std::vector<size_t> pickedPlayers;
    std::vector<database::weapons::Weapon> gameWeapons;
    size_t selectedGameWeapon = 0;
    unsigned gameWeaponsRevision = 0;
    unsigned selectionRosterRevision = 0;
    screens::Bluetooth bluetoothScreen;
    size_t peerIndex = 0;
    const char* bluetoothStatus = nullptr;

    const database::players::Player* selectedRosterPlayer() {
        const auto& roster = services::storage::players();
        return selectedPlayer != 0 && selectedPlayer <= roster.size() ? &roster[selectedPlayer - 1] : nullptr;
    }

    void resetPlayerSelection() {
        pickedPlayers.clear();
        selectedPlayer = selectedPlayerCount > 1 ? 1 : 0;
    }

    std::string gameWeaponName() {
        return selectedGameWeapon == 0 ? std::string{} : gameWeapons[selectedGameWeapon - 1].name;
    }

    void selectAdjacentPlayer(bool backwards) {
        const size_t count = services::storage::players().size();
        if (count == 0) { return; }
        const size_t first = selectedPlayerCount > 1 ? 1 : 0;
        do {
            if (backwards) {
                selectedPlayer = selectedPlayer <= first ? count : selectedPlayer - 1;
            } else {
                selectedPlayer = selectedPlayer >= count ? first : selectedPlayer + 1;
            }
        } while (std::find(pickedPlayers.begin(), pickedPlayers.end(), selectedPlayer) != pickedPlayers.end());
    }

    void openBluetooth() {
        bluetoothReturnPage = activePage;
        activePage = Page::Bluetooth;
        peerIndex = 0;
        bluetoothStatus = nullptr;
    }

    void refreshArchiveUsage() {
        std::size_t archiveBytes = 0;
        std::size_t backupBytes = 0;
        char status[48] = "SD card unavailable";
        if (services::storage::gameHistorySizes(archiveBytes, backupBytes)) {
            std::snprintf(status, sizeof(status), "Archive %.1f / %u KiB", archiveBytes / 1024.0,
                          static_cast<unsigned>(services::storage::MAX_GAME_FILE_BYTES / 1024U));
        }
        settingsScreen.setArchiveUsage(status);
    }

    void confirmClear(const char* label, ClearAction action, const char* successLabel, const char* description = "",
                      Page returnPage = Page::Settings) {
        removeEntryScreen.open(label, description);
        removeReturnPage = returnPage;
        clearAction = action;
        clearSuccessLabel = successLabel;
        if (returnPage == Page::Settings) { settingsScreen.setDataStatus(nullptr); }
        activePage = Page::RemoveEntry;
        displayService::invalidate();
    }

    const char* clearSelectedEntry() {
        namespace storage = services::storage;
        switch (clearAction) {
            case ClearAction::Entry:
                if (removeReturnPage == Page::Weapons) {
                    return storage::removeWeapon(removedWeaponIndex, removedWeaponName) ? nullptr : "Could not delete";
                }
                return storage::removePlayer(removedPlayerId) ? nullptr : "Could not delete";
            case ClearAction::Weapons: return storage::clearWeapons() ? nullptr : "Could not delete";
            case ClearAction::Players: return storage::clearPlayers() ? nullptr : "Could not delete";
            case ClearAction::History: return storage::clearGameHistory() ? nullptr : "Could not delete";
            case ClearAction::Statistics:
                switch (storage::clearStatistics()) {
                    case storage::ClearStatisticsResult::Cleared: return nullptr;
                    case storage::ClearStatisticsResult::Unavailable: return "Statistics storage unavailable";
                    case storage::ClearStatisticsResult::InvalidCatalog: return "Could not read the catalogues";
                    case storage::ClearStatisticsResult::PlayersFailed: return "Player counter reset failed";
                    case storage::ClearStatisticsResult::WeaponsFailed: return "Player counts reset. Weapon reset failed.";
                    case storage::ClearStatisticsResult::HistoryFailed: return "Counts reset. History erase failed.";
                    case storage::ClearStatisticsResult::CleanupFailed:
                        return "Stats cleared. SD cleanup incomplete.";
                }
                break;
        }
        return "Could not delete";
    }

    const database::players::Player* statsPlayer() {
        const auto& roster = services::storage::players();
        const auto player = std::find_if(roster.begin(), roster.end(), [](const database::players::Player& entry) {
            return entry.id == statsPlayerId;
        });
        return player == roster.end() ? nullptr : &*player;
    }
}

bool displayService::begin() {
    SPI.begin(TFT_SHARED_CLK, TFT_TOUCH_MISO, TFT_SHARED_MOSI);
    static ST7796S::MSP4021 screen(SPI, TFT_TOUCH_CS, TFT_SCREEN_CS, TFT_SCREEN_DC,
                                 TFT_WIDTH, TFT_HEIGHT, TFT_SCREEN_RST, TFT_SCREEN_MISO,
                                 TFT_TOUCH_MISO, TFT_SHARED_MOSI, TFT_SHARED_CLK);
    if (!screen.detected()) { return false; }
    tft = &screen;
    tft->setRotation(1);
    settings::Calibration calibration;
    touchReady = settings::getTouchCalibration(calibration);
    if (touchReady) {
        tft->TCalibrate(
            calibration.swapXY, calibration.invertX, calibration.invertY,
            calibration.coeffXA, calibration.coeffXB, calibration.coeffXC,
            calibration.coeffYA, calibration.coeffYB, calibration.coeffYC
        );
    }
    return true;
}

bool displayService::isTouchReady() {
    return touchReady;
}

void displayService::showFirmwareConfirmationError() {
    settingsScreen.setUpdateStatus("Boot confirmation failed", false);
    invalidate();
}

void displayService::calibrateTouch() {
    if (tft == nullptr) { return; }
    if (tft->TCalibrate()) {
        touchReady = true;
        settings::Calibration calibration;
        tft->TCalibrateInfo(
            calibration.swapXY, calibration.invertX, calibration.invertY,
            calibration.coeffXA, calibration.coeffXB, calibration.coeffXC,
            calibration.coeffYA, calibration.coeffYB, calibration.coeffYC
        );
        const bool saved = settings::setTouchCalibration(calibration);
        settingsScreen.setCalibrationStatus(saved ? "Calibrate (saved)" : "Calibrate (session only)");
    } else {
        settingsScreen.setCalibrationStatus("Calibrate (failed)");
    }
    calibrationAttempted = true;
    lastCalibrationAttemptMs = millis();
    fullRedraw = true;
    screenDirty = true;
}

void displayService::setSdStatus(const char* status) {
    settingsScreen.setSdStatus(status);
    invalidate();
}

void displayService::invalidate() {
    screenDirty = true;
}

void displayService::showGame() {
    activePage = Page::Game;
    invalidate();
}

void displayService::recordTargetTestHit(int target) {
    if (activePage == Page::TargetTest && targetTestScreen.recordTarget(target)) { invalidate(); }
}

void displayService::update(const gameplay::Snapshot& state, bool connected, bool running) {
    if (tft == nullptr) { return; }
    const auto connection = wifi::poll();
    if (connection != wifiStatus && activePage == Page::Wifi) { invalidate(); }
    wifiStatus = connection;
    if (activePage == Page::Wifi && checkFirmwareAfterWifi && connection == wifi::Status::Connected) {
        checkFirmwareAfterWifi = false;
        activePage = Page::Settings;
        firmware::check();
        invalidate();
    }
    const auto firmwareState = firmware::snapshot();
    if (firmwareState.status != firmwareStatus || firmwareState.progress != firmwareProgress) {
        firmwareStatus = firmwareState.status;
        firmwareProgress = firmwareState.progress;
        const char* label = nullptr;
        switch (firmwareStatus) {
            case firmware::Status::Idle: break;
            case firmware::Status::Checking: label = "Checking for updates..."; break;
            case firmware::Status::UpToDate: label = "Firmware up to date"; break;
            case firmware::Status::Available:
                std::snprintf(firmwareLabel, sizeof(firmwareLabel), "Update: %s", firmwareState.version);
                label = firmwareLabel;
                break;
            case firmware::Status::Offline: label = "Wi-Fi disconnected"; break;
            case firmware::Status::NetworkError: label = "Manifest unavailable"; break;
            case firmware::Status::InvalidManifest: label = "Invalid manifest"; break;
            case firmware::Status::Busy: label = "Could not start check"; break;
            case firmware::Status::Installing:
                std::snprintf(firmwareLabel, sizeof(firmwareLabel), "Installing: %u%%",
                              static_cast<unsigned>(firmwareProgress));
                label = firmwareLabel;
                break;
            case firmware::Status::FirmwareUnavailable: label = "Firmware download failed"; break;
            case firmware::Status::SizeMismatch: label = "Firmware size mismatch"; break;
            case firmware::Status::HashMismatch: label = "Firmware SHA-256 failed"; break;
            case firmware::Status::FlashFailed: label = "Could not write firmware"; break;
            case firmware::Status::Restarting: label = "Restarting..."; break;
        }
        settingsScreen.setUpdateStatus(label, firmwareStatus == firmware::Status::Available);
        if (activePage == Page::Settings) { invalidate(); }
    }
    if (!touchReady && (!calibrationAttempted || millis() - lastCalibrationAttemptMs >= CALIBRATION_RETRY_MS)) {
        calibrateTouch();
    }
    const unsigned long elapsedMs = running ? gameplay::elapsedMs() : 0;
    const unsigned long clockMs = elapsedMs - elapsedMs % GAME_CLOCK_REFRESH_MS;
    const bool clockChanged = clockMs != displayedElapsedMs;
    const bool autoConnect = bluetooth::autoConnectEnabled();
    const bool targetSignal = connected && bluetooth::hasTargetSignal();
    const unsigned targetRearming = connected && activePage == Page::TargetTest ? bluetooth::targetRearmingMask() : 0U;
    if (!screenDirty && !clockChanged && targetRearming == screenTargetRearming &&
        connected == screenConnected && targetSignal == screenTargetSignal && autoConnect == screenAutoConnect) { return; }
    displayedElapsedMs = clockMs;
    if (autoConnect != screenAutoConnect) { autoConnectSaveFailed = false; }
    if (connected && !screenConnected) { bluetoothStatus = nullptr; }
    screenAutoConnect = autoConnect;
    screenConnected = connected;
    screenTargetSignal = targetSignal;
    screenTargetRearming = targetRearming;
    screenDirty = false;
    if (activePage == Page::Bluetooth && connected) {
        activePage = bluetoothReturnPage;
    }
    const bool redrawScreen = fullRedraw || renderedPage != activePage;
    renderedPage = activePage;
    fullRedraw = false;
    if (activePage == Page::Home) {
        homeScreen.draw(*tft, connected, touchReady, autoConnectPending, targetSignal, redrawScreen);
        return;
    }
    if (activePage == Page::Players) {
        playersScreen.draw(*tft, services::storage::status(), redrawScreen);
        return;
    }
    if (activePage == Page::Weapons) {
        weaponsScreen.draw(*tft, redrawScreen);
        return;
    }
    if (activePage == Page::GameSelection) {
        const unsigned revision = services::storage::playersRevision();
        const auto& roster = services::storage::players();
        if (selectionRosterRevision != revision) {
            const unsigned available = static_cast<unsigned>(roster.size());
            selectedPlayerCount = std::min(selectedPlayerCount, std::max(1U, available));
            resetPlayerSelection();
            selectionRosterRevision = revision;
        }
        const auto* player = selectedRosterPlayer();
        const bool canSelect = !roster.empty();
        const unsigned slot = static_cast<unsigned>(pickedPlayers.size()) + 1;
        std::string label = player != nullptr
            ? database::players::displayName(*player)
            : canSelect ? "Guest" : "Guest (no players registered)";
        if (selectedPlayerCount > 1) {
            label = "Player " + std::to_string(slot) + "/" + std::to_string(selectedPlayerCount) + ": " + label;
        }
        gameSelection.draw(*tft, selectedRounds, selectedPlayerCount, slot,
                           label, canSelect, roster.size() > 1,
                           selectedPlayerCount < roster.size() &&
                               gameplay::canConfigure(selectedRounds, selectedPlayerCount + 1),
                           gameplay::canConfigure(selectedRounds + 1, selectedPlayerCount),
                           gameWeaponName(), !gameWeapons.empty(), redrawScreen, selectedMode);
        return;
    }
    if (activePage == Page::Wifi) {
        wifiScreen.draw(*tft, wifiStatus);
        return;
    }
    if (activePage == Page::Settings) {
        const bool sdMounted = services::storage::status() != services::storage::Status::Unavailable;
        settingsScreen.draw(*tft, autoConnect, autoConnectSaveFailed, sdMounted, wifi::autoConnectEnabled(),
                            redrawScreen);
        return;
    }
    if (activePage == Page::TargetTest) {
        targetTestScreen.draw(*tft, connected, targetRearming, redrawScreen);
        return;
    }
    if (activePage == Page::PlayerEditor) {
        playerEditor.draw(*tft, redrawScreen);
        return;
    }
    if (activePage == Page::PlayerStats) {
        if (redrawScreen) { playerStatsScreen.draw(*tft); }
        return;
    }
    if (activePage == Page::PlayerHistory) {
        playerHistoryScreen.draw(*tft, redrawScreen);
        return;
    }
    if (activePage == Page::RemoveEntry) {
        removeEntryScreen.draw(*tft, redrawScreen);
        return;
    }
    if (activePage == Page::GameResults) {
        const bool archiveChanged = gameResultsScreen.setArchiveStatus(state.archiveStatus);
        gameResultsScreen.draw(*tft, redrawScreen, archiveChanged);
        return;
    }
    if (activePage == Page::Bluetooth) {
        const auto& results = bluetooth::scanResults();
        if (peerIndex >= results.size()) { peerIndex = 0; }
        const auto* peer = results.empty() ? nullptr : &results[peerIndex];
        bluetoothScreen.draw(*tft, peer, peerIndex + 1, results.size(), bluetoothStatus, redrawScreen);
        return;
    }
    const char* connectionStatus = autoConnectPending ? "Connecting..." : running ? bluetoothStatus : nullptr;
    mainScreen.draw(*tft, state, connected, running, displayedElapsedMs, touchReady, targetSignal,
                    connectionStatus, redrawScreen);
}

displayService::TouchAction displayService::handleTouch(bool running) {
    const unsigned long now = millis();
    if (!touchReady || now - lastTouchPollMs < 25) { return TouchAction::None; }
    lastTouchPollMs = now;

    int x, y;
    const bool pressed = tft->TRead(x, y);
    const bool activate = pressed && !touchPressed;
    touchPressed = pressed;
    if (!activate) { return TouchAction::None; }
    if (firmwareStatus == firmware::Status::Installing || firmwareStatus == firmware::Status::Restarting) {
        return TouchAction::None;
    }
    if (running) {
        if (activePage != Page::Game) { return TouchAction::None; }
        if (mainScreen.handleHomeTouch(x, y)) { return TouchAction::CancelGame; }
        if (!screenConnected && mainScreen.handleTouch(x, y)) { return TouchAction::Reconnect; }
        return TouchAction::None;
    }
    if (activePage == Page::Home) {
        switch (homeScreen.handleTouch(x, y, screenConnected)) {
            case screens::Home::Action::Play:
                resetPlayerSelection();
                gameWeapons.clear();
                services::storage::loadWeapons(gameWeapons);
                gameWeaponsRevision = services::storage::weaponsRevision();
                selectedGameWeapon = 0;
                activePage = Page::GameSelection;
                invalidate();
                return TouchAction::None;
            case screens::Home::Action::Connect:
                if (bluetooth::reconnectPending()) { return TouchAction::None; }
                openBluetooth();
                return TouchAction::Scan;
            case screens::Home::Action::Disconnect:
                return TouchAction::Disconnect;
            case screens::Home::Action::Settings:
                settingsScreen.setDataStatus(nullptr);
                refreshArchiveUsage();
                activePage = Page::Settings;
                invalidate();
                return TouchAction::None;
            case screens::Home::Action::Players:
                activePage = Page::Players;
                invalidate();
                return TouchAction::None;
            case screens::Home::Action::Weapons:
                weaponsScreen.open();
                activePage = Page::Weapons;
                invalidate();
                return TouchAction::None;
            case screens::Home::Action::None:
                return TouchAction::None;
        }
    }
    if (activePage == Page::Players) {
        switch (playersScreen.handleTouch(x, y)) {
            case screens::Players::Action::Home:
                activePage = Page::Home;
                invalidate();
                break;
            case screens::Players::Action::PlayersPageChanged:
                invalidate();
                break;
            case screens::Players::Action::AddPlayer:
                playerEditor.reset();
                editorReturnPage = Page::Players;
                activePage = Page::PlayerEditor;
                invalidate();
                break;
            case screens::Players::Action::PlayerStats: {
                const auto& player = services::storage::players()[playersScreen.selectedPlayerIndex()];
                statsPlayerId = player.id;
                playerStatsScreen.open(player);
                activePage = Page::PlayerStats;
                invalidate();
                break;
            }
            case screens::Players::Action::RemovePlayer: {
                const auto& player = services::storage::players()[playersScreen.selectedPlayerIndex()];
                removedPlayerId = player.id;
                removeEntryScreen.open(database::players::displayName(player));
                clearAction = ClearAction::Entry;
                removeReturnPage = Page::Players;
                activePage = Page::RemoveEntry;
                invalidate();
                break;
            }
            case screens::Players::Action::None:
                break;
        }
        return TouchAction::None;
    }
    if (activePage == Page::Weapons) {
        const auto action = weaponsScreen.handleTouch(x, y);
        if (action == screens::Weapons::Action::Home) {
            activePage = Page::Home;
            invalidate();
        } else if (action == screens::Weapons::Action::PageChanged) {
            invalidate();
        } else if (action == screens::Weapons::Action::Add) {
            playerEditor.reset(true);
            editingExistingWeapon = false;
            editorReturnPage = Page::Weapons;
            activePage = Page::PlayerEditor;
            invalidate();
        } else if (action == screens::Weapons::Action::Edit) {
            playerEditor.editWeapon(weaponsScreen.selectedName(), weaponsScreen.selectedMaxShots(),
                                    weaponsScreen.selectedEnergyMilliJoules());
            editingExistingWeapon = true;
            editorReturnPage = Page::Weapons;
            activePage = Page::PlayerEditor;
            invalidate();
        } else if (action == screens::Weapons::Action::Remove) {
            removedWeaponIndex = weaponsScreen.selectedIndex();
            removedWeaponName = weaponsScreen.selectedName();
            removeEntryScreen.open(removedWeaponName);
            clearAction = ClearAction::Entry;
            removeReturnPage = Page::Weapons;
            activePage = Page::RemoveEntry;
            invalidate();
        }
        return TouchAction::None;
    }
    if (activePage == Page::PlayerStats) {
        if (playerStatsScreen.wantsBack(x, y)) {
            activePage = Page::Players;
            invalidate();
        } else if (playerStatsScreen.wantsEdit(x, y)) {
            if (const auto* player = statsPlayer()) {
                playerEditor.editPlayer(*player);
                editorReturnPage = Page::PlayerStats;
                activePage = Page::PlayerEditor;
                invalidate();
            }
        } else if (playerStatsScreen.wantsHistory(x, y)) {
            if (const auto* player = statsPlayer()) {
                playerHistoryScreen.open(*player);
                activePage = Page::PlayerHistory;
                invalidate();
            }
        }
        return TouchAction::None;
    }
    if (activePage == Page::PlayerHistory) {
        const auto action = playerHistoryScreen.handleTouch(x, y);
        if (action == screens::PlayerHistory::Action::Back) {
            activePage = Page::PlayerStats;
            invalidate();
        } else if (action != screens::PlayerHistory::Action::None) {
            if (action == screens::PlayerHistory::Action::ViewChanged) { fullRedraw = true; }
            invalidate();
        }
        return TouchAction::None;
    }
    if (activePage == Page::PlayerEditor) {
        switch (playerEditor.handleTouch(*tft, x, y)) {
            case screens::PlayerEditor::Action::Back:
                activePage = editorReturnPage;
                invalidate();
                break;
            case screens::PlayerEditor::Action::Redraw:
                invalidate();
                break;
            case screens::PlayerEditor::Action::Save:
                if (editorReturnPage == Page::PlayerStats) { return TouchAction::UpdatePlayer; }
                if (editorReturnPage != Page::Weapons) { return TouchAction::SavePlayer; }
                return editingExistingWeapon ? TouchAction::UpdateWeapon : TouchAction::SaveWeapon;
            case screens::PlayerEditor::Action::None:
                break;
        }
        return TouchAction::None;
    }
    if (activePage == Page::RemoveEntry) {
        const auto action = removeEntryScreen.handleTouch(x, y);
        if (action == screens::RemoveEntry::Action::Cancel) {
            activePage = removeReturnPage;
            invalidate();
        } else if (action == screens::RemoveEntry::Action::Confirm) {
            const char* error = clearSelectedEntry();
            if (!error) {
                if (removeReturnPage == Page::Weapons) { weaponsScreen.open(); }
                if (removeReturnPage == Page::Settings) {
                    settingsScreen.setDataStatus(clearSuccessLabel);
                    if (clearAction == ClearAction::Players || clearAction == ClearAction::Statistics) {
                        gameplay::configure(1, {});
                    }
                }
                activePage = removeReturnPage;
                if (activePage == Page::GameResults) {
                    invalidate();
                    return TouchAction::RetryGameArchive;
                }
            } else {
                removeEntryScreen.showError(error);
            }
            invalidate();
        }
        return TouchAction::None;
    }
    if (activePage == Page::Wifi) {
        switch (wifiScreen.handleTouch(*tft, x, y, wifiStatus)) {
            case screens::Wifi::Action::Back:
                checkFirmwareAfterWifi = false;
                activePage = Page::Settings;
                invalidate();
                break;
            case screens::Wifi::Action::Redraw:
                invalidate();
                break;
            case screens::Wifi::Action::Connect:
                if (wifiScreen.hasPasswordOverride() || !wifi::connectSaved(wifiScreen.network())) {
                    wifi::connect(wifiScreen.network(), wifiScreen.passphrase());
                }
                wifiScreen.clearPassword();
                invalidate();
                break;
            case screens::Wifi::Action::Disconnect:
                checkFirmwareAfterWifi = false;
                wifi::disconnect();
                invalidate();
                break;
            case screens::Wifi::Action::None:
                break;
        }
        return TouchAction::None;
    }
    if (activePage == Page::Settings) {
        switch (settingsScreen.handleTouch(x, y)) {
            case screens::Settings::Action::Home:
                activePage = Page::Home;
                invalidate();
                return TouchAction::None;
            case screens::Settings::Action::PageChanged:
                settingsScreen.setDataStatus(nullptr);
                refreshArchiveUsage();
                invalidate();
                return TouchAction::None;
            case screens::Settings::Action::ToggleAutoConnect:
                return TouchAction::ToggleAutoConnect;
            case screens::Settings::Action::Calibrate:
                return TouchAction::Calibrate;
            case screens::Settings::Action::RemountSd:
                return TouchAction::RemountSd;
            case screens::Settings::Action::TestTargets:
                targetTestScreen.reset();
                activePage = Page::TargetTest;
                invalidate();
                return TouchAction::None;
            case screens::Settings::Action::ClearWeapons:
                confirmClear("All weapons", ClearAction::Weapons, "All weapons deleted");
                return TouchAction::None;
            case screens::Settings::Action::ClearPlayers:
                confirmClear("All players", ClearAction::Players, "All players deleted");
                return TouchAction::None;
            case screens::Settings::Action::ClearHistory: {
                std::size_t archiveBytes = 0;
                std::size_t backupBytes = 0;
                char sizes[80] = "SD card unavailable";
                if (services::storage::gameHistorySizes(archiveBytes, backupBytes)) {
                    std::snprintf(sizes, sizeof(sizes), "Archive %lu bytes | Backup %lu bytes",
                                  static_cast<unsigned long>(archiveBytes), static_cast<unsigned long>(backupBytes));
                }
                confirmClear("Game history and SD backup", ClearAction::History, "History cleared", sizes);
                return TouchAction::None;
            }
            case screens::Settings::Action::ClearStats:
                confirmClear("Game history and round counters", ClearAction::Statistics, "All statistics cleared");
                return TouchAction::None;
            case screens::Settings::Action::ToggleAutoWifi:
                settingsScreen.setDataStatus(wifi::setAutoConnect(!wifi::autoConnectEnabled())
                    ? nullptr : "NVS save failed");
                invalidate();
                return TouchAction::None;
            case screens::Settings::Action::InstallFirmware:
                settingsScreen.setDataStatus(nullptr);
                firmware::install();
                invalidate();
                return TouchAction::None;
            case screens::Settings::Action::FirmwareUpdate:
                if (wifiStatus == wifi::Status::Connected ||
                    wifiStatus == wifi::Status::ConnectedSaveFailed) {
                    settingsScreen.setDataStatus(nullptr);
                    firmware::check();
                    invalidate();
                    return TouchAction::None;
                }
                if (wifiStatus == wifi::Status::Offline) { wifi::connectSaved(); }
                checkFirmwareAfterWifi = true;
                // Fall through.
            case screens::Settings::Action::ConfigureWifi:
                settingsScreen.setDataStatus(nullptr);
                wifiScreen.open(wifi::savedNetwork());
                activePage = Page::Wifi;
                invalidate();
                return TouchAction::None;
            case screens::Settings::Action::None:
                return TouchAction::None;
        }
    }
    if (activePage == Page::TargetTest) {
        switch (targetTestScreen.handleTouch(x, y, screenConnected)) {
            case screens::TargetTest::Action::Back:
                activePage = Page::Settings;
                invalidate();
                return TouchAction::None;
            case screens::TargetTest::Action::Connect:
                if (bluetooth::reconnectPending()) { return TouchAction::None; }
                openBluetooth();
                return TouchAction::Scan;
            case screens::TargetTest::Action::Reset:
                targetTestScreen.reset();
                invalidate();
                return TouchAction::None;
            case screens::TargetTest::Action::None:
                return TouchAction::None;
        }
    }
    if (activePage == Page::GameSelection) {
        switch (gameSelection.handleTouch(x, y)) {
            case screens::GameSelection::Action::Back:
                if (pickedPlayers.empty()) {
                    activePage = Page::Home;
                } else {
                    selectedPlayer = pickedPlayers.back();
                    pickedPlayers.pop_back();
                }
                invalidate();
                break;
            case screens::GameSelection::Action::ChangeMode:
                selectedMode = selectedMode == gameplay::Mode::FreeOrder ? gameplay::Mode::Ordered : gameplay::Mode::FreeOrder;
                invalidate();
                break;
            case screens::GameSelection::Action::FewerRounds:
                if (selectedRounds > 1) {
                    --selectedRounds;
                    invalidate();
                }
                break;
            case screens::GameSelection::Action::MoreRounds:
                if (gameplay::canConfigure(selectedRounds + 1, selectedPlayerCount)) {
                    ++selectedRounds;
                    invalidate();
                }
                break;
            case screens::GameSelection::Action::FewerPlayers:
                if (selectedPlayerCount > 1) {
                    --selectedPlayerCount;
                    resetPlayerSelection();
                    invalidate();
                }
                break;
            case screens::GameSelection::Action::MorePlayers:
                if (selectedPlayerCount < services::storage::players().size() &&
                    gameplay::canConfigure(selectedRounds, selectedPlayerCount + 1)) {
                    ++selectedPlayerCount;
                    resetPlayerSelection();
                    invalidate();
                }
                break;
            case screens::GameSelection::Action::PreviousPlayer:
                selectAdjacentPlayer(true);
                invalidate();
                break;
            case screens::GameSelection::Action::NextPlayer:
                selectAdjacentPlayer(false);
                invalidate();
                break;
            case screens::GameSelection::Action::PreviousWeapon:
                if (!gameWeapons.empty()) {
                    selectedGameWeapon = selectedGameWeapon == 0 ? gameWeapons.size() : selectedGameWeapon - 1;
                    invalidate();
                }
                break;
            case screens::GameSelection::Action::NextWeapon:
                if (!gameWeapons.empty()) {
                    selectedGameWeapon = selectedGameWeapon == gameWeapons.size() ? 0 : selectedGameWeapon + 1;
                    invalidate();
                }
                break;
            case screens::GameSelection::Action::Continue: {
                if (selectedPlayer != 0) { pickedPlayers.push_back(selectedPlayer); }
                if (selectedPlayerCount > 1 && pickedPlayers.size() < selectedPlayerCount) {
                    selectAdjacentPlayer(false);
                    invalidate();
                    break;
                }
                std::vector<gameplay::Participant> participants;
                const auto& roster = services::storage::players();
                for (const size_t index : pickedPlayers) {
                    const auto& player = roster[index - 1];
                    participants.push_back({player.id, database::players::displayName(player)});
                }
                gameplay::WeaponSelection weapon;
                if (selectedGameWeapon != 0) {
                    weapon.name = gameWeaponName();
                    weapon.index = selectedGameWeapon - 1;
                    weapon.catalogRevision = gameWeaponsRevision;
                }
                gameplay::configure(selectedRounds, participants, weapon, selectedMode);
                showGame();
                break;
            }
            case screens::GameSelection::Action::None:
                break;
        }
        return TouchAction::None;
    }
    if (activePage == Page::GameResults) {
        const auto action = gameResultsScreen.handleTouch(x, y);
        if (action == screens::GameResults::Action::RetryArchive) { return TouchAction::RetryGameArchive; }
        if (action == screens::GameResults::Action::ClearHistory) {
            confirmClear("Delete game history and its backup", ClearAction::History, nullptr,
                         "The current game will be retried", Page::GameResults);
            return TouchAction::None;
        }
        if (action == screens::GameResults::Action::Back) {
            activePage = Page::Game;
            invalidate();
        } else if (action != screens::GameResults::Action::None) {
            if (action == screens::GameResults::Action::ViewChanged) { fullRedraw = true; }
            invalidate();
        }
        return TouchAction::None;
    }
    if (activePage == Page::Game) {
        const auto& state = gameplay::snapshot();
        if (state.gameComplete() && mainScreen.handleResultsTouch(x, y)) {
            gameResultsScreen.open(state);
            activePage = Page::GameResults;
            invalidate();
            return TouchAction::None;
        }
        if (mainScreen.handleHomeTouch(x, y)) {
            activePage = Page::Home;
            invalidate();
            return TouchAction::None;
        }
        if (!mainScreen.handleTouch(x, y)) { return TouchAction::None; }
        if (screenConnected) { return TouchAction::Start; }
        if (bluetooth::reconnectPending()) { return TouchAction::None; }
        openBluetooth();
        return TouchAction::Scan;
    }

    const size_t count = bluetooth::scanResults().size();
    switch (bluetoothScreen.handleTouch(x, y)) {
        case screens::Bluetooth::Action::Back:
            activePage = bluetoothReturnPage;
            invalidate();
            break;
        case screens::Bluetooth::Action::Scan:
            peerIndex = 0;
            return TouchAction::Scan;
        case screens::Bluetooth::Action::Next:
            if (count > 1) {
                peerIndex = (peerIndex + 1) % count;
                setBluetoothStatus(nullptr);
            }
            break;
        case screens::Bluetooth::Action::Connect:
            if (peerIndex < count) { return TouchAction::Connect; }
            break;
        case screens::Bluetooth::Action::None:
            break;
    }
    return TouchAction::None;
}

bool displayService::isSelectingBluetoothDevice() {
    return activePage == Page::Bluetooth;
}

unsigned long displayService::bluetoothSelection() {
    return peerIndex + 1;
}

void displayService::setBluetoothStatus(const char* status) {
    bluetoothStatus = status;
    invalidate();
}

void displayService::setAutoConnectPending(bool pending) {
    autoConnectPending = pending;
    invalidate();
}

void displayService::setAutoConnectSaveResult(bool saved) {
    autoConnectSaveFailed = !saved;
    invalidate();
}

const database::players::Draft& displayService::playerDraft() {
    return playerEditor.draft();
}

uint64_t displayService::selectedPlayerId() {
    return statsPlayerId;
}

uint64_t displayService::weaponMaxShots() {
    return playerEditor.weaponMaxShots();
}

uint32_t displayService::weaponEnergyMilliJoules() {
    return playerEditor.weaponEnergyMilliJoules();
}

std::size_t displayService::selectedWeaponIndex() {
    return weaponsScreen.selectedIndex();
}

const std::string& displayService::selectedWeaponName() {
    return weaponsScreen.selectedName();
}

void displayService::setPlayerSaveResult(bool saved) {
    if (saved) {
        if (editorReturnPage == Page::Weapons) {
            weaponsScreen.open();
        } else if (editorReturnPage == Page::PlayerStats) {
            if (const auto* player = statsPlayer()) { playerStatsScreen.open(*player); }
        } else {
            playersScreen.showNewestPlayer();
        }
        activePage = editorReturnPage;
    } else {
        playerEditor.showSaveError();
    }
    invalidate();
}
