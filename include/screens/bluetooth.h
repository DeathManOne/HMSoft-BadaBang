/*
 * include/screens/bluetooth.h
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

namespace ST7796S { class MSP4021; }
namespace services::bluetooth { struct ScanResult; }

namespace screens {
    /** @brief Displays scan results and lets the user choose a BLE peripheral. */
    class Bluetooth final {
        std::string previousStatus;
        std::string previousName;
        std::string previousDetails;

        bool previousCanConnect = false;
        bool previousCanNext    = false;

    public:
        /** @brief Actions requested by the Bluetooth screen controls. */
        enum class Action {
            None,   /**< No enabled control was pressed. */
            Back,   /**< Return to the previous screen. */
            Scan,   /**< Request a new BLE scan. */
            Next,   /**< Advance to the next scan result. */
            Connect /**< Connect to the selected peripheral. */
        };

        /**
         * @brief Draws the Bluetooth screen or refreshes the status, device details, and controls that changed.
         * @param tft Display used to render the screen.
         * @param result Selected scan result, or nullptr when no device is selected.
         * @param selection One-based position displayed for the selected device. Ignored when result is nullptr.
         * @param count Total number of scan results.
         * @param status Status text, or nullptr to clear it.
         * @param fullRedraw Whether to repaint the entire screen.
         */
        void draw(ST7796S::MSP4021& tft, const services::bluetooth::ScanResult* result, std::size_t selection, std::size_t count, const char* status, bool fullRedraw);

        /**
         * @brief Maps a touch position to an available button action.
         * @param x Horizontal touch coordinate in pixels.
         * @param y Vertical touch coordinate in pixels.
         * @param selection One-based position of the selected device.
         * @param count Total number of scan results.
         * @return The action for the touched button area, or Action::None outside all button areas.
         */
        Action handleTouch(int x, int y, std::size_t selection, std::size_t count) const;
    };
}
