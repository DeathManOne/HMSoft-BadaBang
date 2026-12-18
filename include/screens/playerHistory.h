/*
 * include/screens/playerHistory.h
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
#include "services/gameplay.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace ST7796S { class MSP4021; }
namespace database::players { struct Player; }

namespace screens {
    /** @brief Displays a registered player's archived passages and interval details. */
    class PlayerHistory final {
        std::string name;
        std::vector<database::games::ArchivedPassage> entries;
        std::size_t page            = 0;
        bool available              = false;
        uint64_t playerId           = 0;
        bool showingPassage         = false;
        bool passageAvailable       = false;
        bool pageDirty              = false;
        std::size_t selectedPassage = 0;
        std::size_t intervalPage    = 0;
        services::gameplay::PassageResult intervals{};

        /** @brief Returns loaded interval details, or nullptr when unavailable. */
        const services::gameplay::PassageResult* selectedIntervals() const;

    public:
        /** @brief Navigation result for the list or passage detail view. */
        enum class Action {
            None,        /**< No enabled control was pressed. */
            Back,        /**< Leave the history list and return to player statistics. */
            PageChanged, /**< Refresh the rows after pagination within the active view. */
            ViewChanged  /**< Redraw after moving between the history list and passage intervals. */
        };

        /**
         * @brief Loads the player's archive list and opens its first page.
         * @param player Registered player whose ID is used to look up passages.
         */
        void open(const database::players::Player& player);

        /**
         * @brief Draws the active view or refreshes its changed page.
         * @param tft Initialized display instance.
         * @param fullRedraw Whether to repaint the entire screen, including after a view change.
         */
        void draw(ST7796S::MSP4021& tft, bool fullRedraw);

        /**
         * @brief Handles pagination and loads interval details when a passage is selected.
         * @param x Horizontal coordinate in pixels.
         * @param y Vertical coordinate in pixels.
         * @return The navigation action, or Action::None when no enabled control was pressed.
         */
        Action handleTouch(int x, int y);
    };
}
