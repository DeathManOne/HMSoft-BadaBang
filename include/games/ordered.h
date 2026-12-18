/*
 * include/games/ordered.h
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
#include "services/gameMode.h"

/** @brief Shared engine for modes that require a fixed target sequence. */
class gameModeOrdered : public game {
    const char* sequence; /**< Fixed sequence from the mode catalogue, valid for the lifetime of the engine. */
public:
    /**
     * @brief Creates a game that enforces a fixed target sequence.
     * @param countTargets Number of configured targets. HMSoft uses four.
     * @param mode Fixed mode identifier from 02 through 25.
     */
    explicit gameModeOrdered(int countTargets, services::gameplay::Mode mode = services::gameplay::Mode::Ordered);

    /**
     * @brief Records a hit only when it matches the next target in the configured sequence.
     * @param playerPosition Zero-based index of an existing player history.
     * @param number One-based target number.
     * @return True when the required target was hit and the sequence advanced.
     */
    bool targetTouched(int playerPosition, int number) override;

    /**
     * @brief Identifies the next target in the configured sequence.
     * @param playerPosition Zero-based index of an existing player history.
     * @return One-based number of the next target, or zero when the sequence is complete.
     */
    int nextTarget(int playerPosition) const override;
};
