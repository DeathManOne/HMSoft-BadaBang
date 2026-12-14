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

    public:
        /**
         * @brief Loads the player details and looks up their archived timings.
         * @param player Registered player whose statistics will be displayed.
         */
        void open(const database::players::Player& player);

        /**
         * @brief Draws the saved round count, the best time for each mode, and the overall archive average.
         * @param tft Initialized display instance.
         */
        void draw(ST7796S::MSP4021& tft) const;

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
