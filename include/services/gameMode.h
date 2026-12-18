/*
 * include/services/gameMode.h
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

namespace services::gameplay {
    /** @brief Rules that determine which target hits advance a passage. */
    enum class Mode {
        FreeOrder, ///< Mode 01 accepts the first hit on each target in any order.
        Ordered    ///< Mode 02 accepts targets in ascending order.
    };

    /**
     * @brief Maps a game mode to its touchscreen and archive identifier.
     * @param mode Rules selected for the game.
     * @return The two-character identifier, either "01" or "02".
     */
    inline const char* modeCode(Mode mode) {
        return mode == Mode::Ordered ? "02" : "01";
    }

    /**
     * @param mode Currently selected mode.
     * @return The other supported game mode.
     */
    constexpr Mode nextMode(Mode mode) {
        return mode == Mode::FreeOrder ? Mode::Ordered : Mode::FreeOrder;
    }
}
