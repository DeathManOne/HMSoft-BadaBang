/*
 * include/screens/playerStats.h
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

#include "database/games.h"

#include <cstdint>
#include <string>

namespace ST7796S { class MSP4021; }
namespace database::players { struct Player; }

namespace screens {
    /** @brief Displays a player's saved round count and archived timing statistics. */
    class PlayerStats final {
        std::string name;
        uint64_t rounds       = 0;
        database::games::PlayerStats stats;
        bool historyAvailable = false;
        std::size_t modePage = 0; /**< Zero-based page of two mode-specific best times. */

        /**
         * @brief Draws the two best-time rows for the current mode page.
         * @param tft Display used to render the time values.
         */
        void drawModeTimes(ST7796S::MSP4021& tft) const;
    public:
        /**
         * @brief Loads the player details and looks up their archived timings.
         * @param player Registered player whose statistics will be displayed.
         */
        void open(const database::players::Player& player);

        /**
         * @brief Draws the saved round count, the current page of mode-specific best times, and the overall archive average.
         * @param tft Initialized display instance.
         */
        void draw(ST7796S::MSP4021& tft) const;

        /**
         * @brief Navigates the best-time pages when either mode arrow is touched.
         * @param tft Display used to refresh the best-time rows.
         * @param x Horizontal touch coordinate in pixels.
         * @param y Vertical touch coordinate in pixels.
         */
        void handleModeTouch(ST7796S::MSP4021& tft, int x, int y);

        /**
         * @param x Horizontal coordinate in pixels.
         * @param y Vertical coordinate in pixels.
         * @return True when the coordinates fall inside Back.
         */
        bool wantsBack(int x, int y) const;

        /**
         * @param x Horizontal coordinate in pixels.
         * @param y Vertical coordinate in pixels.
         * @return True when the coordinates fall inside Edit.
         */
        bool wantsEdit(int x, int y) const;

        /**
         * @param x Horizontal coordinate in pixels.
         * @param y Vertical coordinate in pixels.
         * @return True when the coordinates fall inside History.
         */
        bool wantsHistory(int x, int y) const;
    };
}
