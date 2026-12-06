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

#include <Arduino.h>
#include <map>
#include <vector>

/** @brief Stores target state and per-player attempt histories for game modes. */
class game {
    protected:
        std::map<int, bool> *_TARGETS;
        std::vector<std::vector<int>> *_PLAYERS_TARGETS;
        /**
         * @brief Updates the hit flag for a configured target.
         * @param number One-based target number.
         * @param touched New hit flag.
         */
        void changeTargetValue(int number, bool touched = false);
        /**
         * @brief Appends an attempt to an existing player history.
         * @param playerPosition Zero-based player index.
         * @param number One-based target number recorded for the hit.
         */
        void addPlayerTarget(int playerPosition, int number);
        /** @brief Appends an empty player history. */
        void addPlayersTargets();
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
         * @brief Counts recorded attempts for an existing player history.
         * @param playerPosition Zero-based player index.
         * @return Number of recorded entries.
         */
        int countPlayerTargets(int playerPosition) const;
        /** @return True when all configured targets have been marked as hit. */
        bool isOver() const;
        /**
         * @brief Records the target in the player history and marks it as hit.
         * @param playerPosition Zero-based index of an existing player history.
         * @param number One-based configured target number.
         */
        virtual void targetTouched(int playerPosition, int number);
        /** @return The required target number, or zero when no single target is required. */
        virtual int nextTarget(int) const { return 0; }
};
