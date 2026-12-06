/*
 * src/screens/passageIntervals.cpp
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

#include "screens/passageIntervals.h"
#include "screens/catalogLayout.h"

#include <MSP4021.h>
#include <algorithm>
#include <cstdio>

namespace {
    using namespace screens::catalogLayout;

    void drawTime(ST7796S::MSP4021& tft, int x, int y, const std::vector<unsigned long>& values, std::size_t index) {
        char text[32] = "--";
        if (index < values.size()) {
            std::snprintf(text, sizeof(text), "%lu . %03lu", values[index] / 1000UL, values[index] % 1000UL);
        }
        tft.textCenterRight(x, y, 108, 27, text);
    }
}

std::size_t screens::passageIntervals::count(const services::gameplay::PassageResult* passage) {
    return passage ? std::max(passage->intervalsMs.size(), passage->distinctIntervalsMs.size()) : 0U;
}

void screens::passageIntervals::draw(ST7796S::MSP4021& tft, const char* subtitle,
                                     const services::gameplay::PassageResult* passage, std::size_t page,
                                     bool fullRedraw) {
    if (fullRedraw) {
        drawFrame(tft, "Round intervals", subtitle, "Back");
        tft.textCenterLeft(40, 79, 64, 28, "#");
        tft.textCenterRight(116, 79, 142, 28,
                            passage && passage->intervalsTruncated ? "All hits (partial)" : "All hits");
        tft.textCenterRight(284, 79, 156, 28, "First hits");
        if (passage) {
            char summary[48];
            std::snprintf(summary, sizeof(summary), "Round time: %lu . %03lu sec",
                          passage->totalMs / 1000UL, passage->totalMs % 1000UL);
            tft.textCenterLeft(24, 298, 432, 22, summary);
        }
    } else {
        clearResultRows(tft);
    }

    const auto entries = count(passage);
    const auto first = page * ROWS;
    for (std::size_t row = 0; row < ROWS && first + row < entries; ++row) {
        const auto index = first + row;
        const int y = 110 + static_cast<int>(row) * 28;
        char number[24];
        std::snprintf(number, sizeof(number), "%u", static_cast<unsigned>(index + 1));
        tft.textCenterLeft(40, y, 64, 27, number);
        drawTime(tft, 150, y, passage->intervalsMs, index);
        drawTime(tft, 332, y, passage->distinctIntervalsMs, index);
    }
    if (entries == 0) {
        tft.textCenterLeft(40, 110, 400, 27, passage ? "No intervals recorded" : "Passage unavailable");
    }
    drawNavigation(tft, page, entries);
}
