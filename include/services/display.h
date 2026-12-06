/*
 * include/services/display.h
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

#include "services/gameplay.h"

namespace database::players { struct Draft; }

namespace services::display {
    /** @brief Requests that the application loop perform an action selected on the touchscreen. */
    enum class TouchAction {
        None, Start, CancelGame, Scan, Connect, Reconnect, Disconnect, ToggleAutoConnect, Calibrate, RemountSd,
        SavePlayer, UpdatePlayer, SaveWeapon, UpdateWeapon, RetryGameArchive
    };

    /**
     * @brief Initializes the TFT and restores the stored touch calibration if available.
     * @return True when a display controller was detected.
     */
    bool begin();
    /** @return True when the touchscreen calibration was loaded or completed. */
    bool isTouchReady();
    /** @brief Shows a firmware startup confirmation error on the Settings updates page. */
    void showFirmwareConfirmationError();
    /** @brief Runs interactive touch calibration and attempts to persist the result. */
    void calibrateTouch();
    /**
     * @brief Updates the SD remount button label and requests a redraw.
     * @param status Label that must remain valid until it is replaced.
     */
    void setSdStatus(const char* status);
    /** @brief Requests a redraw on the next update. */
    void invalidate();
    /** @brief Opens the active game screen. */
    void showGame();
    /**
     * @brief Records an accepted hit when the target test screen is open.
     * @param target One-based target number.
     */
    void recordTargetTestHit(int target);
    /**
     * @brief Updates the active screen when its input changes or a redraw has been requested.
     * @note Runs calibration automatically when the detected touchscreen has no usable calibration.
     * @param state Current game progress and timing values.
     * @param connected Whether the BLE link is active.
     * @param running Whether a passage is actively being timed.
     */
    void update(const gameplay::Snapshot& state, bool connected, bool running);
    /**
     * @brief Polls for a new press and handles navigation within the active screen.
     * @param running Whether a passage is actively being timed.
     * @return An action for the main loop, or TouchAction::None when navigation was handled internally or no action occurred.
     */
    TouchAction handleTouch(bool running);
    /** @return True while the manual Bluetooth selection screen is open. */
    bool isSelectingBluetoothDevice();
    /** @return The one-based scan index selected for TouchAction::Connect. */
    unsigned long bluetoothSelection();
    /**
     * @brief Updates the Bluetooth scan or manual reconnect message.
     * @param status Message that must remain valid until cleared or replaced. Use nullptr to clear it.
     */
    void setBluetoothStatus(const char* status);
    /**
     * @brief Updates the connection indicator on the home and game screens.
     * @param pending Whether an automatic connection attempt is in progress.
     */
    void setAutoConnectPending(bool pending);
    /**
     * @brief Updates the touchscreen feedback after an auto-connect setting change.
     * @param saved Whether the setting was saved.
     */
    void setAutoConnectSaveResult(bool saved);
    /** @return The editor's current draft. The weapon editor uses firstname as the catalogue name. */
    const database::players::Draft& playerDraft();
    /** @return The ID of the player whose statistics page opened the editor. */
    uint64_t selectedPlayerId();
    /** @return The weapon draft's configured maximum shot count, or zero when unspecified. */
    uint64_t weaponMaxShots();
    /** @return The weapon draft's energy in millijoules, or zero when unspecified. */
    uint32_t weaponEnergyMilliJoules();
    /** @return The zero-based catalogue index selected for TouchAction::UpdateWeapon. */
    std::size_t selectedWeaponIndex();
    /** @return The original catalogue name for TouchAction::UpdateWeapon, valid until the list is reloaded. */
    const std::string& selectedWeaponName();
    /**
     * @brief Closes the player or weapon editor on success, or displays its save error.
     * @param saved Whether the editor's draft was saved.
     */
    void setPlayerSaveResult(bool saved);
}
