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
#include "screens/catalogLayout.h"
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
#include "services/bluetooth.h"
#include "services/gameplay.h"
#include "services/settings.h"
#include "services/storage.h"
#include "services/update.h"
#include "services/wifi.h"

#include <MSP4021.h>
#include <algorithm>
#include <cstdio>
#include <esp32-hal.h>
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
    screens::RemoveEntry removeEntryScreen;
    Page removeReturnPage = Page::Players;
    enum class ClearAction { Player, Weapon, Weapons, Players, History, Statistics };
    ClearAction clearAction = ClearAction::Player;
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

    void showPage(Page page) {
        activePage = page;
        displayService::invalidate();
    }

    void startFirmwareCheck() {
        checkFirmwareAfterWifi = false;
        settingsScreen.setDataStatus(nullptr);
        firmware::check();
        showPage(Page::Settings);
    }

    bool canIncreasePlayerCount() {
        return selectedPlayerCount < services::storage::players().size() &&
               services::gameplay::canConfigure(selectedRounds, selectedPlayerCount + 1);
    }

    bool canIncreaseRoundCount() {
        return services::gameplay::canConfigure(selectedRounds + 1, selectedPlayerCount);
    }

    const database::players::Player* rosterPlayerForOption(std::size_t option) {
        const auto& roster = services::storage::players();
        return option != 0 && option <= roster.size() ? &roster[option - 1] : nullptr;
    }

    std::size_t firstPlayerOption() {
        return selectedPlayerCount > 1 ? 1U : 0U;
    }

    std::size_t playerOptionCount(std::size_t rosterSize) {
        return rosterSize + (firstPlayerOption() == 0 ? 1U : 0U);
    }

    void resetPlayerSelection() {
        const auto available = static_cast<unsigned>(services::storage::players().size());
        selectedPlayerCount = std::min(selectedPlayerCount, std::max(1U, available));
        pickedPlayers.clear();
        selectedPlayer = firstPlayerOption();
        selectionRosterRevision = services::storage::playersRevision();
    }

    void openGameSelection() {
        resetPlayerSelection();
        gameWeapons.clear();
        services::storage::loadWeapons(gameWeapons);
        gameWeaponsRevision = services::storage::weaponsRevision();
        selectedGameWeapon = 0;
        showPage(Page::GameSelection);
    }

    bool gameSetupNeedsRefresh(const services::gameplay::Snapshot& state) {
        return state.gameComplete() && (!state.playerName.empty() || !state.weaponName.empty()) &&
               gameWeaponsRevision != services::storage::weaponsRevision();
    }

    const database::weapons::Weapon* gameWeaponForOption(std::size_t option) {
        return option != 0 && option <= gameWeapons.size() ? &gameWeapons[option - 1] : nullptr;
    }

    services::gameplay::WeaponSelection gameWeaponSelection() {
        services::gameplay::WeaponSelection weapon;
        if (const auto* selected = gameWeaponForOption(selectedGameWeapon)) {
            weapon.index = selectedGameWeapon - 1;
            weapon.name = selected->name;
            weapon.catalogRevision = gameWeaponsRevision;
        }
        return weapon;
    }

    std::size_t adjacentOption(std::size_t current, std::size_t first, std::size_t last, bool backwards) {
        if (backwards) { return current <= first ? last : current - 1; }
        return current >= last ? first : current + 1;
    }

    bool isPlayerOptionPicked(std::size_t option) {
        return std::find(pickedPlayers.begin(), pickedPlayers.end(), option) != pickedPlayers.end();
    }

    void selectAdjacentPlayer(bool backwards) {
        const size_t count = services::storage::players().size();
        if (count == 0) { return; }
        const auto first = firstPlayerOption();
        auto candidate = selectedPlayer;
        const auto optionCount = playerOptionCount(count);
        for (std::size_t visited = 0; visited < optionCount; ++visited) {
            candidate = adjacentOption(candidate, first, count, backwards);
            if (!isPlayerOptionPicked(candidate)) {
                selectedPlayer = candidate;
                return;
            }
        }
    }

    displayService::TouchAction requestBluetoothScan() {
        using displayService::TouchAction;
        if (activePage != Page::Bluetooth) {
            if (bluetooth::reconnectPending()) { return TouchAction::None; }
            bluetoothReturnPage = activePage;
            bluetoothStatus = nullptr;
            showPage(Page::Bluetooth);
        }
        peerIndex = 0;
        return TouchAction::Scan;
    }

    constexpr char SD_UNAVAILABLE[] = "SD card unavailable";

    void refreshSettingsData() {
        settingsScreen.setDataStatus(nullptr);
        std::size_t archiveBytes = 0;
        char status[48] = {};
        if (services::storage::gameHistorySizes(archiveBytes)) {
            std::snprintf(status, sizeof(status), "Archive %.1f / %u KiB",
                          static_cast<double>(archiveBytes) / services::storage::BYTES_PER_KIB,
                          services::storage::MAX_GAME_FILE_KIB);
        }
        settingsScreen.setArchiveUsage(status);
    }

    void refreshResultView(bool viewChanged) {
        if (viewChanged) { fullRedraw = true; }
        displayService::invalidate();
    }

    void showEditor() {
        editorReturnPage = activePage;
        showPage(Page::PlayerEditor);
    }

    void confirmDeletion(const std::string& label, ClearAction action,
                         const char* successLabel = nullptr, const char* description = "") {
        removeEntryScreen.open(label, description);
        removeReturnPage = activePage;
        clearAction = action;
        clearSuccessLabel = successLabel;
        if (removeReturnPage == Page::Settings) { settingsScreen.setDataStatus(nullptr); }
        showPage(Page::RemoveEntry);
    }

    const char* clearSelectedEntry() {
        namespace storage = services::storage;
        constexpr char const* failure = "Could not delete";
        switch (clearAction) {
            case ClearAction::Weapon:
                return storage::removeWeapon(removedWeaponIndex, removedWeaponName) ? nullptr : failure;
            case ClearAction::Player:
                return storage::removePlayer(removedPlayerId) ? nullptr : failure;
            case ClearAction::Weapons: return storage::clearWeapons() ? nullptr : failure;
            case ClearAction::Players: return storage::clearPlayers() ? nullptr : failure;
            case ClearAction::History: return storage::clearGameHistory() ? nullptr : failure;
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
        return failure;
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
    showPage(Page::Game);
}

void displayService::recordTargetTestHit(int target) {
    if (activePage == Page::TargetTest && targetTestScreen.recordTarget(target)) { invalidate(); }
}

void displayService::update(const gameplay::Snapshot& state, bool connected, bool running) {
    if (tft == nullptr) { return; }
    const auto connection = wifi::poll();
    const bool wifiStatusChanged = connection != wifiStatus;
    wifiStatus = connection;
    if (activePage == Page::Wifi) {
        if (checkFirmwareAfterWifi && wifi::isConnected(wifiStatus)) {
            startFirmwareCheck();
        } else if (wifiStatusChanged) {
            invalidate();
        }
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
        const auto& roster = services::storage::players();
        if (selectionRosterRevision != services::storage::playersRevision()) {
            resetPlayerSelection();
        }
        const auto* player = rosterPlayerForOption(selectedPlayer);
        const bool canSelect = playerOptionCount(roster.size()) > pickedPlayers.size() + 1;
        const unsigned slot = static_cast<unsigned>(pickedPlayers.size()) + 1;
        std::string label = player != nullptr
            ? database::players::displayName(*player)
            : services::gameplay::GUEST_NAME;
        if (roster.empty()) { label += " (no players registered)"; }
        static const std::string noWeapon;
        const auto* weapon = gameWeaponForOption(selectedGameWeapon);
        gameSelection.draw(*tft, selectedRounds, selectedPlayerCount, slot,
                           screens::catalogLayout::playerLabel(label, slot, selectedPlayerCount),
                           canSelect, canIncreasePlayerCount(), canIncreaseRoundCount(),
                           weapon ? weapon->name : noWeapon, !gameWeapons.empty(), redrawScreen, selectedMode);
        return;
    }
    if (activePage == Page::Wifi) {
        wifiScreen.draw(*tft, wifiStatus);
        return;
    }
    if (activePage == Page::Settings) {
        const bool sdMounted = services::storage::isMounted();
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
        bluetoothScreen.draw(*tft, peer, bluetoothSelection(), results.size(), bluetoothStatus, redrawScreen);
        return;
    }
    const char* connectionStatus = autoConnectPending ? "Connecting..." : running ? bluetoothStatus : nullptr;
    mainScreen.draw(*tft, state, connected, running, displayedElapsedMs, touchReady, targetSignal,
                    connectionStatus, gameSetupNeedsRefresh(state), redrawScreen);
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
    if (firmware::isInstallingOrRestarting(firmwareStatus)) {
        return TouchAction::None;
    }
    if (running) {
        if (activePage != Page::Game) { return TouchAction::None; }
        if (mainScreen.handleHomeTouch(x, y)) { return TouchAction::CancelGame; }
        if (mainScreen.handleTouch(x, y)) { return TouchAction::Reconnect; }
        return TouchAction::None;
    }
    if (activePage == Page::Home) {
        switch (homeScreen.handleTouch(x, y, screenConnected, autoConnectPending)) {
            case screens::Home::Action::Play:
                openGameSelection();
                return TouchAction::None;
            case screens::Home::Action::Connect:
                return requestBluetoothScan();
            case screens::Home::Action::Disconnect:
                return TouchAction::Disconnect;
            case screens::Home::Action::Settings:
                refreshSettingsData();
                showPage(Page::Settings);
                return TouchAction::None;
            case screens::Home::Action::Players:
                showPage(Page::Players);
                return TouchAction::None;
            case screens::Home::Action::Weapons:
                weaponsScreen.open();
                showPage(Page::Weapons);
                return TouchAction::None;
            case screens::Home::Action::None:
                return TouchAction::None;
        }
    }
    if (activePage == Page::Players) {
        switch (playersScreen.handleTouch(x, y)) {
            case screens::Players::Action::Home:
                showPage(Page::Home);
                break;
            case screens::Players::Action::PlayersPageChanged:
                invalidate();
                break;
            case screens::Players::Action::AddPlayer:
                playerEditor.reset();
                showEditor();
                break;
            case screens::Players::Action::PlayerStats: {
                const auto& player = services::storage::players()[playersScreen.selectedPlayerIndex()];
                statsPlayerId = player.id;
                playerStatsScreen.open(player);
                showPage(Page::PlayerStats);
                break;
            }
            case screens::Players::Action::RemovePlayer: {
                const auto& player = services::storage::players()[playersScreen.selectedPlayerIndex()];
                removedPlayerId = player.id;
                confirmDeletion(database::players::displayName(player), ClearAction::Player);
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
            showPage(Page::Home);
        } else if (action == screens::Weapons::Action::PageChanged) {
            invalidate();
        } else if (action == screens::Weapons::Action::Add) {
            playerEditor.reset(true);
            showEditor();
        } else if (action == screens::Weapons::Action::Edit) {
            playerEditor.editWeapon(weaponsScreen.selectedWeapon());
            showEditor();
        } else if (action == screens::Weapons::Action::Remove) {
            removedWeaponIndex = weaponsScreen.selectedIndex();
            removedWeaponName = weaponsScreen.selectedWeapon().name;
            confirmDeletion(removedWeaponName, ClearAction::Weapon);
        }
        return TouchAction::None;
    }
    if (activePage == Page::PlayerStats) {
        if (playerStatsScreen.wantsBack(x, y)) {
            showPage(Page::Players);
        } else if (playerStatsScreen.wantsEdit(x, y)) {
            if (const auto* player = statsPlayer()) {
                playerEditor.editPlayer(*player);
                showEditor();
            }
        } else if (playerStatsScreen.wantsHistory(x, y)) {
            if (const auto* player = statsPlayer()) {
                playerHistoryScreen.open(*player);
                showPage(Page::PlayerHistory);
            }
        } else {
            playerStatsScreen.handleModeTouch(*tft, x, y);
        }
        return TouchAction::None;
    }
    if (activePage == Page::PlayerHistory) {
        const auto action = playerHistoryScreen.handleTouch(x, y);
        if (action == screens::PlayerHistory::Action::Back) {
            showPage(Page::PlayerStats);
        } else if (action != screens::PlayerHistory::Action::None) {
            refreshResultView(action == screens::PlayerHistory::Action::ViewChanged);
        }
        return TouchAction::None;
    }
    if (activePage == Page::PlayerEditor) {
        switch (playerEditor.handleTouch(*tft, x, y)) {
            case screens::PlayerEditor::Action::Back:
                showPage(editorReturnPage);
                break;
            case screens::PlayerEditor::Action::Redraw:
                invalidate();
                break;
            case screens::PlayerEditor::Action::Save:
                if (playerEditor.isWeapon()) {
                    return playerEditor.isEditing() ? TouchAction::UpdateWeapon : TouchAction::SaveWeapon;
                }
                return playerEditor.isEditing() ? TouchAction::UpdatePlayer : TouchAction::SavePlayer;
            case screens::PlayerEditor::Action::None:
                break;
        }
        return TouchAction::None;
    }
    if (activePage == Page::RemoveEntry) {
        const auto action = removeEntryScreen.handleTouch(x, y);
        if (action == screens::RemoveEntry::Action::Cancel) {
            showPage(removeReturnPage);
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
                showPage(removeReturnPage);
                if (removeReturnPage == Page::GameResults) {
                    return TouchAction::RetryGameArchive;
                }
            } else {
                removeEntryScreen.showError(error);
                invalidate();
            }
        }
        return TouchAction::None;
    }
    if (activePage == Page::Wifi) {
        switch (wifiScreen.handleTouch(*tft, x, y, wifiStatus)) {
            case screens::Wifi::Action::Back:
                checkFirmwareAfterWifi = false;
                showPage(Page::Settings);
                break;
            case screens::Wifi::Action::Redraw:
                invalidate();
                break;
            case screens::Wifi::Action::Connect:
                wifi::connect(wifiScreen.network(),
                              wifiScreen.hasPasswordOverride() ? wifiScreen.passphrase() : nullptr);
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
                showPage(Page::Home);
                return TouchAction::None;
            case screens::Settings::Action::PageChanged:
                refreshSettingsData();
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
                showPage(Page::TargetTest);
                return TouchAction::None;
            case screens::Settings::Action::ClearWeapons:
                confirmDeletion("All weapons", ClearAction::Weapons, "All weapons deleted");
                return TouchAction::None;
            case screens::Settings::Action::ClearPlayers:
                confirmDeletion("All players", ClearAction::Players, "All players deleted");
                return TouchAction::None;
            case screens::Settings::Action::ClearHistory: {
                std::size_t archiveBytes = 0;
                std::size_t backupBytes = 0;
                char sizes[80];
                const char* description = SD_UNAVAILABLE;
                if (services::storage::gameHistorySizes(archiveBytes, &backupBytes)) {
                    std::snprintf(sizes, sizeof(sizes), "Archive %lu bytes | Backup %lu bytes",
                                  static_cast<unsigned long>(archiveBytes), static_cast<unsigned long>(backupBytes));
                    description = sizes;
                }
                confirmDeletion("Game history and SD backup", ClearAction::History, "History cleared", description);
                return TouchAction::None;
            }
            case screens::Settings::Action::ClearStats:
                confirmDeletion("Game history and round counters", ClearAction::Statistics,
                                "All statistics cleared");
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
                if (wifi::isConnected(wifiStatus)) {
                    startFirmwareCheck();
                    return TouchAction::None;
                }
                if (wifiStatus == wifi::Status::Offline || wifiStatus == wifi::Status::Failed) {
                    wifi::connectSaved();
                }
                checkFirmwareAfterWifi = true;
                // Fall through.
            case screens::Settings::Action::ConfigureWifi:
                settingsScreen.setDataStatus(nullptr);
                wifiScreen.open(wifi::savedNetwork());
                showPage(Page::Wifi);
                return TouchAction::None;
            case screens::Settings::Action::None:
                return TouchAction::None;
        }
    }
    if (activePage == Page::TargetTest) {
        switch (targetTestScreen.handleTouch(x, y, screenConnected)) {
            case screens::TargetTest::Action::Back:
                showPage(Page::Settings);
                return TouchAction::None;
            case screens::TargetTest::Action::Connect:
                return requestBluetoothScan();
            case screens::TargetTest::Action::Reset:
                targetTestScreen.reset();
                invalidate();
                return TouchAction::None;
            case screens::TargetTest::Action::None:
                return TouchAction::None;
        }
    }
    if (activePage == Page::GameSelection) {
        switch (const auto action = gameSelection.handleTouch(x, y)) {
            case screens::GameSelection::Action::Back:
                if (pickedPlayers.empty()) {
                    showPage(Page::Home);
                } else {
                    selectedPlayer = pickedPlayers.back();
                    pickedPlayers.pop_back();
                    invalidate();
                }
                break;
            case screens::GameSelection::Action::PreviousMode:
                selectedMode = gameplay::previousMode(selectedMode);
                invalidate();
                break;
            case screens::GameSelection::Action::NextMode:
                selectedMode = gameplay::nextMode(selectedMode);
                invalidate();
                break;
            case screens::GameSelection::Action::FewerRounds:
            case screens::GameSelection::Action::MoreRounds: {
                const bool increase = action == screens::GameSelection::Action::MoreRounds;
                if (increase ? canIncreaseRoundCount() : selectedRounds > 1) {
                    selectedRounds = increase ? selectedRounds + 1 : selectedRounds - 1;
                    invalidate();
                }
                break;
            }
            case screens::GameSelection::Action::FewerPlayers:
            case screens::GameSelection::Action::MorePlayers: {
                const bool increase = action == screens::GameSelection::Action::MorePlayers;
                if (increase ? canIncreasePlayerCount() : selectedPlayerCount > 1) {
                    selectedPlayerCount = increase ? selectedPlayerCount + 1 : selectedPlayerCount - 1;
                    resetPlayerSelection();
                    invalidate();
                }
                break;
            }
            case screens::GameSelection::Action::PreviousPlayer:
            case screens::GameSelection::Action::NextPlayer:
                selectAdjacentPlayer(action == screens::GameSelection::Action::PreviousPlayer);
                invalidate();
                break;
            case screens::GameSelection::Action::PreviousWeapon:
            case screens::GameSelection::Action::NextWeapon:
                if (!gameWeapons.empty()) {
                    const bool backwards = action == screens::GameSelection::Action::PreviousWeapon;
                    selectedGameWeapon = adjacentOption(selectedGameWeapon, 0, gameWeapons.size(), backwards);
                    invalidate();
                }
                break;
            case screens::GameSelection::Action::Continue: {
                if (isPlayerOptionPicked(selectedPlayer)) {
                    selectAdjacentPlayer(false);
                    invalidate();
                    break;
                }
                if (selectedPlayer != 0) { pickedPlayers.push_back(selectedPlayer); }
                if (selectedPlayerCount > 1 && pickedPlayers.size() < selectedPlayerCount) {
                    selectAdjacentPlayer(false);
                    invalidate();
                    break;
                }
                std::vector<gameplay::Participant> participants;
                for (const auto option : pickedPlayers) {
                    const auto* player = rosterPlayerForOption(option);
                    if (!player) { break; }
                    participants.push_back({player->id, database::players::displayName(*player)});
                }
                if (participants.size() != pickedPlayers.size() ||
                    !gameplay::configure(selectedRounds, participants, gameWeaponSelection(), selectedMode)) {
                    resetPlayerSelection();
                    invalidate();
                    break;
                }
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
            confirmDeletion("Delete game history and its backup", ClearAction::History,
                            nullptr, "The current game will be retried");
            return TouchAction::None;
        }
        if (action == screens::GameResults::Action::Back) {
            showPage(Page::Game);
        } else if (action != screens::GameResults::Action::None) {
            refreshResultView(action == screens::GameResults::Action::ViewChanged);
        }
        return TouchAction::None;
    }
    if (activePage == Page::Game) {
        const auto& state = gameplay::snapshot();
        if (mainScreen.handleResultsTouch(x, y)) {
            gameResultsScreen.open(state);
            showPage(Page::GameResults);
            return TouchAction::None;
        }
        if (mainScreen.handleHomeTouch(x, y)) {
            showPage(Page::Home);
            return TouchAction::None;
        }
        if (!mainScreen.handleTouch(x, y)) { return TouchAction::None; }
        if (gameSetupNeedsRefresh(state)) {
            openGameSelection();
            return TouchAction::None;
        }
        if (screenConnected) { return TouchAction::Start; }
        return requestBluetoothScan();
    }

    const size_t count = bluetooth::scanResults().size();
    switch (bluetoothScreen.handleTouch(x, y, bluetoothSelection(), count)) {
        case screens::Bluetooth::Action::Back:
            showPage(bluetoothReturnPage);
            break;
        case screens::Bluetooth::Action::Scan:
            return requestBluetoothScan();
        case screens::Bluetooth::Action::Next:
            peerIndex = adjacentOption(peerIndex, 0, count - 1, false);
            setBluetoothStatus(nullptr);
            break;
        case screens::Bluetooth::Action::Connect:
            return TouchAction::Connect;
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

const database::weapons::Draft& displayService::weaponDraft() {
    return playerEditor.weaponChanges();
}

std::size_t displayService::selectedWeaponIndex() {
    return weaponsScreen.selectedIndex();
}

const std::string& displayService::selectedWeaponName() {
    return weaponsScreen.selectedWeapon().name;
}

void displayService::setEditorSaveResult(bool saved) {
    if (saved) {
        if (editorReturnPage == Page::Weapons) {
            weaponsScreen.open();
        } else if (editorReturnPage == Page::PlayerStats) {
            if (const auto* player = statsPlayer()) { playerStatsScreen.open(*player); }
        } else {
            playersScreen.showNewestPlayer();
        }
        showPage(editorReturnPage);
    } else {
        playerEditor.showSaveError();
        invalidate();
    }
}
