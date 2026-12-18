/*
 * include/screens/targetTest.h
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

#include <array>

namespace ST7796S { class MSP4021; }

namespace screens {
    /** @brief Displays per-target hit counts and rearm status during the diagnostic test. */
    class TargetTest final {
        /** @brief Diagnostic hit counters indexed by zero-based target position. */
        using HitCounts           = std::array<unsigned, COUNT_TARGET>;
        HitCounts hits{};
        HitCounts previousHits{};
        bool previousConnected    = false;
        unsigned previousRearming = 0;

        /**
         * @brief Tests whether at least one diagnostic counter is nonzero.
         * @param counts Diagnostic counters to inspect.
         * @return True when any counter is nonzero.
         */
        static bool hasHits(const HitCounts& counts) { return counts != HitCounts{}; }
    public:
        /** @brief Navigation result or request to connect or reset the test. */
        enum class Action {
            None,    /**< No enabled control was pressed. */
            Back,    /**< Return to Settings. */
            Connect, /**< Open Bluetooth selection. */
            Reset    /**< Clear all diagnostic hit counts. */
        };

        /** @brief Clears all diagnostic hit counts. */
        void reset() { hits.fill(0); }

        /**
         * @brief Increments the diagnostic counter of a target that registered a hit.
         * @param target One-based target number.
         * @return True when the counter was incremented.
         */
        bool recordTarget(int target);

        /**
         * @brief Updates the target indicators and connection controls. A disconnection clears the counts.
         * @param tft Initialized display instance.
         * @param connected Whether the BLE link is active.
         * @param rearming One bit per target still within its rearm window, with target 1 in bit zero.
         * @param fullRedraw Whether to repaint the entire screen.
         */
        void draw(ST7796S::MSP4021& tft, bool connected, unsigned rearming, bool fullRedraw);

        /**
         * @brief Identifies the action for a touch on the test screen.
         * @param x Horizontal coordinate in pixels.
         * @param y Vertical coordinate in pixels.
         * @param connected Whether the BLE link is active.
         * @return The selected action, or Action::None when no enabled control was pressed.
         */
        Action handleTouch(int x, int y, bool connected) const;
    };
}
