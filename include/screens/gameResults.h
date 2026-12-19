/*
 * include/screens/gameResults.h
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

#include "services/gameplay.h"

namespace ST7796S { class MSP4021; }

namespace screens {
    /** @brief Renders the final ranking, player round times and passage intervals. */
    class GameResults final {
        /** @brief Active level of the results screen. */
        enum class View { Ranking, Rounds, Intervals };

        std::vector<services::gameplay::PlayerResult> results;
        std::size_t page           = 0;
        std::size_t selectedPlayer = 0;
        std::size_t roundPage      = 0;
        std::size_t selectedRound  = 0;
        std::size_t intervalPage   = 0;
        View view                  = View::Ranking;
        unsigned rounds            = 0;

        services::gameplay::Mode mode                   = services::gameplay::Mode::FreeOrder;
        services::gameplay::Mode sequenceMode           = services::gameplay::Mode::FreeOrder; /**< Actual sequence shown for a random game. */
        services::gameplay::ArchiveStatus archiveStatus = services::gameplay::ArchiveStatus::Pending;

        bool pageDirty               = false;
        bool playerCounterSaveFailed = false;
        bool weaponCounterSaveFailed = false;

        /**
         * @brief Renders the selected player's round times and pagination.
         * @param tft Display used to render the view.
         * @param fullRedraw Whether to repaint the frame and headings.
         */
        void drawRoundTimes(ST7796S::MSP4021& tft, bool fullRedraw) const;

        /**
         * @brief Renders the selected passage's interval series.
         * @param tft Display used to render the view.
         * @param fullRedraw Whether to repaint the frame and headings.
         */
        void drawIntervals(ST7796S::MSP4021& tft, bool fullRedraw) const;

        /**
         * @brief Refreshes the archive status and recovery controls.
         * @param tft Display used to render the controls.
         */
        void drawArchiveStatus(ST7796S::MSP4021& tft) const;

        /** @brief Returns the ranking entry at the selected player index. Requires a valid selection. */
        const services::gameplay::PlayerResult& selectedPlayerResult() const;

        /** @brief Returns the selected passage, or nullptr if its passage index is unavailable. */
        const services::gameplay::PassageResult* selectedPassage() const;
    public:
        /** @brief Navigation result or request for an archive operation. */
        enum class Action {
            None,         /**< No enabled control was pressed. */
            Back,         /**< Leave the ranking and return to the game screen. */
            PageChanged,  /**< Refresh the rows after pagination within the active view. */
            ViewChanged,  /**< Redraw after moving between the ranking, round times, and intervals. */
            RetryArchive, /**< Request another attempt to save the completed game. */
            ClearHistory  /**< Request confirmation before clearing the archive so the game can be saved. */
        };

        /**
         * @brief Loads the completed game's ranking and opens its first page.
         * @param state Final gameplay snapshot with round count and SD outcomes.
         * @note Passage details require the game's results to remain in memory.
         */
        void open(const services::gameplay::Snapshot& state);

        /**
         * @brief Stores the latest archive status for the ranking.
         * @param status Current archive write outcome.
         * @return True when the status changed.
         */
        bool setArchiveStatus(services::gameplay::ArchiveStatus status);

        /**
         * @brief Draws the active view or updates its changed rows and archive message.
         * @param tft Initialized display instance.
         * @param fullRedraw Whether to repaint the entire screen, including after a view change.
         * @param archiveChanged Whether the ranking's archive controls and message need refreshing.
         */
        void draw(ST7796S::MSP4021& tft, bool fullRedraw, bool archiveChanged);

        /**
         * @brief Handles page and view navigation or identifies an archive command.
         * @param x Horizontal coordinate in pixels.
         * @param y Vertical coordinate in pixels.
         * @return The selected action, or Action::None when no enabled control was pressed.
         */
        Action handleTouch(int x, int y);
    };
}
