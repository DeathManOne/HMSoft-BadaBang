/*
 * include/screens/home.h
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

namespace ST7796S { class MSP4021; }

namespace screens {
    /** @brief Renders the home menu and the Bluetooth link and target signal indicators. */
    class Home final {
        bool previousConnected          = false;
        bool previousTouchReady         = false;
        bool previousAutoConnectPending = false;
        bool previousTargetSignal       = false;
    public:
        /** @brief Actions requested by the home screen controls. */
        enum class Action {
            None,       /**< No enabled control was pressed. */
            Players,    /**< Open the player catalogue and statistics. */
            Weapons,    /**< Open the weapon catalogue. */
            Play,       /**< Open game setup. */
            Connect,    /**< Open Bluetooth selection and start a scan. */
            Disconnect, /**< Disconnect from the current peripheral. */
            Settings    /**< Open Settings. */
        };

        /**
         * @brief Draws the home screen or refreshes the controls and status that changed.
         * @param tft Display used to render the screen.
         * @param connected Whether the BLE link is active.
         * @param touchReady Whether touch calibration is ready.
         * @param autoConnectPending Whether automatic BLE connection is pending.
         * @param targetSignal Whether a signal has been received from the target.
         * @param fullRedraw Whether to repaint the entire screen.
         */
        void draw(ST7796S::MSP4021& tft, bool connected, bool touchReady, bool autoConnectPending, bool targetSignal, bool fullRedraw);

        /**
         * @brief Maps a touch position to a home screen action.
         * @param x Horizontal touch coordinate in pixels.
         * @param y Vertical touch coordinate in pixels.
         * @param connected Whether the BLE link is active.
         * @param autoConnectPending Whether automatic BLE connection is pending.
         * @return The action for the touched control, or Action::None outside the controls.
         */
        Action handleTouch(int x, int y, bool connected, bool autoConnectPending) const;
    };
}
