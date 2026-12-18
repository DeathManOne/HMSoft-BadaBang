/*
 * include/core/game.h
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

#include <map>
#include <vector>

/** @brief Stores target state and per-player histories of accepted hits. */
class game {
    private:
        std::map<int, bool> targets;
        std::vector<std::vector<int>> playerTargets;
    protected:
        /**
         * @param number One-based target number to look up.
         * @return True when the target is configured.
         */
        bool hasTarget(int number) const;
    public:
        /**
         * @brief Creates a game with target numbers starting at one.
         * @param countTargets Number of targets.
         */
        explicit game(int countTargets);

        /** @brief Releases the state owned by the game. */
        virtual ~game();

        /**
         * @brief Initializes the first player history when needed.
         * @return Zero-based index of the last initialized history.
         */
        int getCurrentPlayerPosition();

        /**
         * @brief Counts accepted hits in an existing player history.
         * @param playerPosition Zero-based index of an existing player history.
         * @return Number of accepted hits recorded for that player.
         */
        int countPlayerTargets(int playerPosition) const;

        /** @return True when all configured targets have been marked as hit. */
        bool isOver() const;

        /**
         * @brief Records an accepted hit and marks the target as hit.
         * @param playerPosition Zero-based index of an existing player history.
         * @param number One-based configured target number.
         * @return True when the hit advances the game.
         */
        virtual bool targetTouched(int playerPosition, int number);

        /**
         * @return One-based required target number, or zero when no single target is required.
         * @note The base implementation ignores the player history index and returns zero.
         */
        virtual int nextTarget(int) const { return 0; }
};
