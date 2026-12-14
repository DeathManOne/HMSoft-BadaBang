/*
 * include/screens/headerButton.h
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

#include "screens/menuGrid.h"

/** @brief Shared bounds of the top-right button on TFT screens. */
namespace screens::headerButton {
    /** @brief Left edge in pixels. */
    constexpr int X = 296;

    /** @brief Top edge in pixels. */
    constexpr int Y = 20;

    /** @brief Button width in pixels. */
    constexpr int WIDTH = 160;

    /** @brief Button height in pixels. */
    constexpr int HEIGHT = 40;

    /** @brief Rectangle used for both rendering and hit testing. */
    constexpr menuGrid::Cell BOUNDS{X, Y, WIDTH, HEIGHT};

    /**
     * @brief Draws the shared top-right button.
     * @param tft Display used to render the button.
     * @param color Button fill color in the display's 16-bit format.
     * @param text Null-terminated button label.
     */
    inline void draw(ST7796S::MSP4021& tft, uint16_t color, const char* text) {
        menuGrid::drawButton(tft, BOUNDS, color, text);
    }

    /**
     * @brief Tests whether a touch falls within the button bounds.
     * @param x Horizontal touch coordinate in pixels.
     * @param y Vertical touch coordinate in pixels.
     * @return True for points inside the bounds, including the left and top edges
     *         and excluding the right and bottom edges.
     */
    inline bool contains(int x, int y) {
        return BOUNDS.contains(x, y);
    }
}
