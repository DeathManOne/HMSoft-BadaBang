/*
 * include/screens/players.h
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

#include <cstddef>

namespace ST7796S { class MSP4021; }
namespace services::storage { enum class Status; }

namespace screens {
    /** @brief Renders the paginated player roster and its management controls. */
    class Players final {
        unsigned previousPlayersRevision = 0;
        std::size_t playersPage          = 0;
        std::size_t previousPage         = 0;
        bool previousDeleting            = false;

        /**
         * @brief Renders the current roster page or an explanatory message for an empty list.
         * @param tft Display used to draw the rows.
         * @param storageStatus Current SD card and roster status.
         */
        void drawEntries(ST7796S::MSP4021& tft, services::storage::Status storageStatus) const;

    public:
        /** @brief Navigation result or request concerning the selected player. */
        enum class Action {
            None,               /**< No enabled control was pressed. */
            Home,               /**< Return to the home screen. */
            PlayersPageChanged, /**< Refresh the roster after pagination or a change in removal mode. */
            AddPlayer,          /**< Open the form for a new player. */
            PlayerStats,        /**< Open statistics for the selected player. */
            RemovePlayer        /**< Ask for confirmation before removing the selected player. */
        };
        /** @return The zero-based roster index captured for Action::PlayerStats or Action::RemovePlayer. */
        std::size_t selectedPlayerIndex() const { return playerIndex; }

        /**
         * @brief Draws the roster and updates rows or controls when their state changes.
         * @param tft Initialized display instance.
         * @param storageStatus Current SD card and roster status.
         * @param fullRedraw Whether to repaint the entire screen.
         */
        void draw(ST7796S::MSP4021& tft, services::storage::Status storageStatus, bool fullRedraw);

        /**
         * @brief Handles pagination, removal mode and player selection.
         * @param x Horizontal coordinate in pixels.
         * @param y Vertical coordinate in pixels.
         * @return The selected action, or Action::None when no enabled control was pressed.
         */
        Action handleTouch(int x, int y);

        /** @brief Selects the page that contains the active player with the highest ID. */
        void showNewestPlayer();
    private:
        std::size_t playerIndex = 0;
        bool deleting = false;
    };
}
