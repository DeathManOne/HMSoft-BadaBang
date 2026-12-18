/*
 * include/screens/settings.h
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

namespace ST7796S { class MSP4021; }

namespace screens {
    /** @brief Renders the device, data management, and firmware update settings pages. */
    class Settings final {
        bool previousAutoConnect     = false;
        bool previousSaveFailed      = false;
        bool previousSdMounted       = false;
        bool previousAutoWifi        = false;
        bool previousUpdateAvailable = false;
        const char* calibrationLabel = "Calibrate touchscreen";
        const char* sdLabel          = "Remount SD card";
        const char* dataStatus       = nullptr;
        const char* updateStatus     = nullptr;
        bool updateAvailable         = false;
        bool statusMessageDirty      = false;
        std::string archiveUsage;
        bool calibrationLabelDirty   = false;
        bool sdLabelDirty            = false;

        /** @brief Active settings page in navigation order. */
        enum class Page { Device, Data, Updates };

        /** @brief Tests whether a settings page precedes the current page. */
        bool hasPreviousPage() const { return page != Page::Device; }

        /** @brief Tests whether a settings page follows the current page. */
        bool hasNextPage() const { return page != Page::Updates; }

        Page page = Page::Device;
        Page previousPage = Page::Device;
    public:
        /** @brief Navigation result or request for an operation on the current page. */
        enum class Action {
            None,              /**< No enabled control was pressed. */
            Home,              /**< Return to the home screen. */
            PageChanged,       /**< Redraw after moving to the previous or next settings page. */
            ToggleAutoConnect, /**< Toggle automatic BLE connection. */
            Calibrate,         /**< Start touchscreen calibration. */
            RemountSd,         /**< Remount the SD card. */
            TestTargets,       /**< Open the target test screen. */
            ClearWeapons,      /**< Request confirmation before deleting all weapons. */
            ClearPlayers,      /**< Request confirmation before deleting all players. */
            ClearHistory,      /**< Request confirmation before clearing the game archive. */
            ClearStats,        /**< Request confirmation before resetting all statistics. */
            FirmwareUpdate,    /**< Check for a newer firmware version. */
            ConfigureWifi,     /**< Open the Wi-Fi setup screen. */
            ToggleAutoWifi,    /**< Toggle automatic Wi-Fi connection at startup. */
            InstallFirmware    /**< Install the available firmware update. */
        };

        /**
         * @brief Updates the calibration button label on the device page.
         * @param label Text that must remain valid until replaced.
         */
        void setCalibrationStatus(const char* label);

        /**
         * @brief Updates the SD remount button label on the device page.
         * @param label Text that must remain valid until replaced.
         */
        void setSdStatus(const char* label);

        /**
         * @brief Sets the data management message shown in place of archive usage.
         * @param label Text that must remain valid until replaced, or nullptr to show archive usage.
         */
        void setDataStatus(const char* label) { dataStatus = label; statusMessageDirty = true; }

        /**
         * @brief Updates the status and installation control on the updates page.
         * @param label Text that remains valid until replaced, or nullptr to clear it.
         * @param available Whether an update is ready to install.
         */
        void setUpdateStatus(const char* label, bool available) {
            updateStatus       = label;
            statusMessageDirty = true;
            updateAvailable    = available;
        }

        /**
         * @brief Stores a copy of the archive usage label for the data management page.
         * @param label Null-terminated text to display when no operation message is set.
         */
        void setArchiveUsage(const char* label) {
            archiveUsage       = label;
            statusMessageDirty = true;
        }

        /**
         * @brief Draws the active settings page and refreshes changed controls.
         * @param tft Initialized display instance.
         * @param autoConnect Whether automatic BLE connection is enabled.
         * @param saveFailed Whether the last automatic connection setting write failed.
         * @param sdMounted Whether the SD card is mounted.
         * @param autoWifi Whether Wi-Fi connects automatically at startup.
         * @param fullRedraw Whether to repaint the entire screen.
         */
        void draw(ST7796S::MSP4021& tft, bool autoConnect, bool saveFailed, bool sdMounted, bool autoWifi, bool fullRedraw);

        /**
         * @brief Changes pages or identifies the control pressed on the active page.
         * @param x Horizontal coordinate in pixels.
         * @param y Vertical coordinate in pixels.
         * @return The selected action, or Action::None when no enabled control was pressed.
         */
        Action handleTouch(int x, int y);
    };
}
