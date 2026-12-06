/*
 * include/games/01.h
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

#include "core/game.h"

/** @brief Game mode that records each configured target once per turn. */
class gameMode01 : public game {
    public:
        using game::game;
        /**
         * @brief Records a hit when the target exists and has not already been marked.
         * @param playerPosition Zero-based index of an existing player history.
         * @param number One-based target number.
         */
        void targetTouched(int playerPosition, int number) override;
};
