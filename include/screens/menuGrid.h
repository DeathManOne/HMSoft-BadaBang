/*
 * include/screens/menuGrid.h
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

#include <cstdint>

namespace ST7796S { class MSP4021; }

/** @brief Shared two-by-two button layout for the Home and Settings screens. */
namespace screens::menuGrid {
    /** @brief Rectangular bounds of a menu button in pixels. */
    struct Cell {
        int x;      ///< Left edge.
        int y;      ///< Top edge.
        int width;  ///< Horizontal span.
        int height; ///< Vertical span.

        /**
         * @brief Tests whether a touch falls within the cell.
         * @param px Horizontal touch coordinate in pixels.
         * @param py Vertical touch coordinate in pixels.
         * @return True when the point is inside, with the right and bottom edges excluded.
         */
        bool contains(int px, int py) const {
            return px >= x && px < x + width && py >= y && py < y + height;
        }
    };

    constexpr Cell TOP_LEFT{24, 102, 208, 66};      ///< Upper-left button bounds.
    constexpr Cell TOP_RIGHT{248, 102, 208, 66};    ///< Upper-right button bounds.
    constexpr Cell BOTTOM_LEFT{24, 190, 208, 66};   ///< Lower-left button bounds.
    constexpr Cell BOTTOM_RIGHT{248, 190, 208, 66}; ///< Lower-right button bounds.
    constexpr Cell BOTTOM_ACTION{24, 246, 432, 50};
    constexpr Cell BOTTOM_ACTION_LEFT{TOP_LEFT.x, BOTTOM_ACTION.y, TOP_LEFT.width, BOTTOM_ACTION.height};
    constexpr Cell BOTTOM_ACTION_RIGHT{TOP_RIGHT.x, BOTTOM_ACTION.y, TOP_RIGHT.width, BOTTOM_ACTION.height};

    constexpr int TARGET_WIDTH = 102;
    constexpr int TARGET_GAP = 8;

    constexpr Cell targetCell(int index, int y) {
        return {BOTTOM_ACTION.x + index * (TARGET_WIDTH + TARGET_GAP), y, TARGET_WIDTH, 62};
    }

    void drawButton(ST7796S::MSP4021& tft, const Cell& cell, uint16_t color, const char* text);
    void drawOptionalButton(ST7796S::MSP4021& tft, const Cell& cell, uint16_t color, const char* text);
    void drawTitle(ST7796S::MSP4021& tft, const char* title);
}
