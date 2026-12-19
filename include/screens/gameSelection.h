/*
 * include/screens/gameSelection.h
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

#include "services/gameMode.h"
#include <string>

namespace ST7796S { class MSP4021; }

namespace screens {
    /** @brief Renders setup for the mode, player order, round count and equipment selection. */
    class GameSelection final {
        unsigned previousRounds      = 0;
        unsigned previousPlayerCount = 0;
        unsigned previousPlayerSlot  = 0;
        std::string previousPlayer;
        bool previousCanSelectPlayer = false;
        bool previousCanAddPlayer    = false;
        bool previousCanAddRound     = false;

        services::gameplay::Mode previousMode = services::gameplay::Mode::FreeOrder;
        std::string previousWeapon;
        bool previousCanSelectWeapon = false;

    public:
        /** @brief Setup control selected on the touchscreen. */
        enum class Action {
            None,           /**< No enabled control was pressed. */
            Back,           /**< Return to the previous player slot or leave setup. */
            PreviousMode,   /**< Select the preceding game mode. */
            NextMode,       /**< Select the following game mode. */
            FewerRounds,    /**< Decrease the configured number of rounds. */
            MoreRounds,     /**< Increase the configured number of rounds. */
            FewerPlayers,   /**< Decrease the configured number of players. */
            MorePlayers,    /**< Increase the configured number of players. */
            PreviousPlayer, /**< Browse backward through eligible player options. */
            NextPlayer,     /**< Browse forward through eligible player options. */
            PreviousWeapon, /**< Browse backward through weapon options. */
            NextWeapon,     /**< Browse forward through weapon options. */
            Continue        /**< Confirm the current player and advance to the next slot or the game screen. */
        };

        /**
         * @brief Draws the setup and refreshes the controls whose values have changed.
         * @param tft Initialized display instance.
         * @param rounds Configured number of rounds.
         * @param playerCount Configured number of players.
         * @param playerSlot One-based position currently being assigned in the turn order.
         * @param player Display label for the current player or guest selection.
         * @param canSelectPlayer Whether to show player selection arrows.
         * @param canAddPlayer Whether another player fits in the configured game.
         * @param canAddRound Whether another round fits in the configured game.
         * @param weapon Selected catalogue label, or an empty string for no selection.
         * @param canSelectWeapon Whether to show equipment selection arrows.
         * @param fullRedraw Whether to repaint the entire screen.
         * @param mode Selected game mode.
         */
        void draw(
            ST7796S::MSP4021& tft,     unsigned rounds,
            unsigned playerCount,      unsigned playerSlot,
            const std::string& player, bool canSelectPlayer,
            bool canAddPlayer,         bool canAddRound,
            const std::string& weapon, bool canSelectWeapon,
            bool fullRedraw,           services::gameplay::Mode mode
        );

        /**
         * @brief Identifies the control at the given coordinates. The caller checks whether the action is available.
         * @param x Horizontal coordinate in pixels.
         * @param y Vertical coordinate in pixels.
         * @return The selected action, or Action::None outside the controls.
         */
        Action handleTouch(int x, int y) const;
    };
}
