/*
 * include/screens/passageIntervals.h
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
namespace services::gameplay { struct PassageResult; }

/** @brief Shared interval view for live game results and archived passages. */
namespace screens::passageIntervals {
    /**
     * @brief Counts the rows needed to display both interval lists side by side.
     * @param passage Round result, or nullptr when unavailable.
     * @return Length of the longer list, or zero when the result is unavailable.
     */
    std::size_t count(const services::gameplay::PassageResult* passage);

    /**
     * @brief Displays the intervals between all hits and between first hits on distinct targets.
     * @param tft Display used to render the screen.
     * @param subtitle Subtitle displayed beneath the title with the time unit, or nullptr to omit it.
     * @param passage Round result, or nullptr to display an unavailable message.
     * @param page Zero-based index of the page to display.
     * @param fullRedraw Whether to redraw the frame and round time along with the rows and navigation.
     */
    void draw(ST7796S::MSP4021& tft, const char* subtitle, const services::gameplay::PassageResult* passage, std::size_t page, bool fullRedraw);
}
