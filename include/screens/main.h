/*
 * include/screens/main.h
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

namespace ST7796S {
    class MSP4021;
}

namespace screens {
    /** @brief Renders the active game and defines the hit areas for its controls. */
    class Main final {
        services::gameplay::Snapshot previousState;
        unsigned long previousTotalMs = 0;
        bool previousTotalAvailable   = false;
        bool previousConnected        = false;
        bool previousTargetSignal     = false;
        bool previousRunning          = false;
        const char* previousAction    = "";
        bool previousActionEnabled    = false;
        bool previousShowResults      = false;

    public:
        /**
         * @brief Renders the passage, with partial updates for changed fields.
         * @param tft Initialized display instance.
         * @param state Progress and timing values to render.
         * @param connected Whether the BLE link is active.
         * @param running Whether a passage is actively being timed.
         * @param liveElapsedMs Elapsed passage time in milliseconds while running.
         * @param touchReady Whether touch calibration is available.
         * @param targetSignal Whether a valid frame has been received on the active BLE link.
         * @param reconnectStatus Optional replacement label for the main action button while disconnected.
         * @param setupNeedsRefresh Whether the player and equipment selection must be refreshed before replay.
         * @param fullRedraw Whether the previous screen contents must be replaced.
         */
        void draw(ST7796S::MSP4021& tft,  const services::gameplay::Snapshot& state,
            bool connected,         bool running,      unsigned long liveElapsedMs,
            bool touchReady,        bool targetSignal, const char* reconnectStatus,
            bool setupNeedsRefresh, bool fullRedraw
        );

        /**
         * @brief Tests whether the touchscreen coordinates fall inside the action button.
         * @param x Horizontal coordinate in pixels.
         * @param y Vertical coordinate in pixels.
         * @return True if the displayed action button is enabled and contains the touch.
         */
        bool handleTouch(int x, int y) const;

        /**
         * @brief Checks the shared Home and Cancel game hit area.
         * @param x Horizontal coordinate in pixels.
         * @param y Vertical coordinate in pixels.
         * @return True when the coordinates fall inside the header button.
         */
        bool handleHomeTouch(int x, int y) const;

        /**
         * @brief Checks the area used by Results after the final passage.
         * @param x Horizontal coordinate in pixels.
         * @param y Vertical coordinate in pixels.
         * @return True when the displayed Results button contains the touch.
         */
        bool handleResultsTouch(int x, int y) const;
    };
}
