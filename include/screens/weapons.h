/*
 * include/screens/weapons.h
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

#include "database/weapons.h"

namespace ST7796S { class MSP4021; }

namespace screens {
    /** @brief Renders the weapon catalogue and its management controls. */
    class Weapons final {
        std::vector<database::weapons::Weapon> entries;
        std::size_t page         = 0;
        bool available           = false;
        bool deleting            = false;
        std::size_t selection    = 0;
        std::size_t previousPage = 0;
        bool previousDeleting    = false;

        /**
         * @brief Renders the current catalogue page or an explanatory message for an empty list.
         * @param tft Display used to draw the rows.
         */
        void drawEntries(ST7796S::MSP4021& tft) const;

    public:
        /** @brief Navigation result or request concerning the selected entry. */
        enum class Action {
            None,        /**< No enabled control was pressed. */
            Home,        /**< Return to the home screen. */
            PageChanged, /**< Refresh the catalogue after pagination or a change in removal mode. */
            Add,         /**< Open the form for a new weapon. */
            Edit,        /**< Open the form for the selected weapon. */
            Remove       /**< Ask for confirmation before removing the selected weapon. */
        };

        /** @brief Reloads the catalogue from SD and opens its first page. */
        void open();

        /**
         * @brief Draws the catalogue or updates the changed rows and controls.
         * @param tft Initialized display instance.
         * @param fullRedraw Whether to repaint the entire screen.
         */
        void draw(ST7796S::MSP4021& tft, bool fullRedraw);

        /**
         * @brief Handles pagination, removal mode and entry selection.
         * @param x Horizontal coordinate in pixels.
         * @param y Vertical coordinate in pixels.
         * @return The selected action, or Action::None when no enabled control was pressed.
         */
        Action handleTouch(int x, int y);

        /** @return The zero-based catalogue index captured for Action::Edit or Action::Remove. */
        std::size_t selectedIndex() const { return selection; }

        /**
         * @pre handleTouch() returned Action::Edit or Action::Remove.
         * @return Selected entry. The reference remains valid until open() reloads the list.
         */
        const database::weapons::Weapon& selectedWeapon() const { return entries[selection]; }
    };
}
