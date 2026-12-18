/*
 * include/screens/palette.h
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

/** @brief Shared TFT colors encoded in the display's 16-bit format. */
namespace screens::palette {
    /**
     * @param tft Display used to encode the color.
     * @return Screen background color.
     */
    uint16_t background(ST7796S::MSP4021& tft);

    /**
     * @param tft Display used to encode the color.
     * @return Default fill color for buttons and panels.
     */
    uint16_t tile(ST7796S::MSP4021& tft);

    /**
     * @param tft Display used to encode the color.
     * @return Default foreground color for text.
     */
    uint16_t text(ST7796S::MSP4021& tft);

    /**
     * @param tft Display used to encode the color.
     * @return Highlight color for primary actions and selected elements.
     */
    uint16_t accent(ST7796S::MSP4021& tft);

    /**
     * @param tft Display used to encode the color.
     * @return Fill color for controls that delete or clear data.
     */
    uint16_t destructive(ST7796S::MSP4021& tft);
}
