/*
 * include/screens/removeEntry.h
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

#include <string>

namespace ST7796S { class MSP4021; }

namespace screens {
    /** @brief Displays a confirmation prompt for deleting an entry or clearing stored data. */
    class RemoveEntry final {
        std::string name;
        std::string details;
        const char* errorMessage = nullptr;
        bool errorDirty          = false;

    public:
        /** @brief Requests returned by the confirmation controls. */
        enum class Action {
            None,    /**< No confirmation control was pressed. */
            Cancel,  /**< Return to the previous screen without applying the operation. */
            Confirm  /**< Request that the caller perform the confirmed operation. */
        };

        /**
         * @brief Sets the entry to display and clears any previous deletion error.
         * @param entryName Display name of the selected entry.
         * @param description Optional details shown beneath the name.
         */
        void open(const std::string& entryName, const std::string& description = {});

        /**
         * @brief Sets the error to show on the confirmation screen.
         * @param message Text that remains valid until the error is replaced or the screen is reopened.
         */
        void showError(const char* message);

        /**
         * @brief Draws the confirmation screen or renders a newly reported error.
         * @param tft Display used to render the screen.
         * @param fullRedraw Whether to repaint the entire screen.
         */
        void draw(ST7796S::MSP4021& tft, bool fullRedraw);

        /**
         * @brief Maps a touch position to a confirmation action.
         * @param x Horizontal touch coordinate in pixels.
         * @param y Vertical touch coordinate in pixels.
         * @return Action::Confirm on Delete, Action::Cancel on Cancel, or Action::None elsewhere.
         */
        Action handleTouch(int x, int y) const;
    };
}
