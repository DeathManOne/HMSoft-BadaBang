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
#include "services/gameplay.h"

#include <MSP4021.h>
#include <algorithm>
#include <cstdio>

namespace {
    using namespace screens::catalogLayout;

    constexpr int NUMBER_X = LIST_TEXT_X;
    constexpr int NUMBER_WIDTH = 64;
    constexpr int ALL_HITS_RIGHT = 258;
    constexpr int ALL_HITS_HEADING_WIDTH = 142;
    constexpr int FIRST_HITS_HEADING_WIDTH = 156;

    void drawTime(ST7796S::MSP4021& tft, int right, int y, const std::vector<unsigned long>& values, std::size_t index) {
        const bool available = index < values.size();
        drawTimeColumn(tft, right, y, available ? values[index] : 0, available);
    }
}

std::size_t screens::passageIntervals::count(const services::gameplay::PassageResult* passage) {
    return passage ? std::max(passage->intervalsMs.size(), passage->distinctIntervalsMs.size()) : 0U;
}

void screens::passageIntervals::draw(ST7796S::MSP4021& tft, const char* subtitle,
                                     const services::gameplay::PassageResult* passage, std::size_t page,
                                     bool fullRedraw) {
    if (fullRedraw) {
        char heading[80];
        if (subtitle) { std::snprintf(heading, sizeof(heading), "%s | Seconds", subtitle); }
        drawFrame(tft, "Round intervals", subtitle ? heading : nullptr, "Back");
        tft.textCenterLeft(NUMBER_X, RESULT_HEADING_Y, NUMBER_WIDTH, RESULT_HEADING_HEIGHT, "#");
        drawTimeHeading(tft, ALL_HITS_RIGHT,
                        passage && passage->intervalsTruncated ? "All hits (partial)" : "All hits",
                        ALL_HITS_HEADING_WIDTH);
        drawTimeHeading(tft, LIST_TEXT_RIGHT, "First hits", FIRST_HITS_HEADING_WIDTH);
        if (passage) { drawTimeSummary(tft, passage->totalMs, "Round time: "); }
    } else {
        clearResultRows(tft);
    }

    const auto entries = count(passage);
    const auto first = firstEntryIndex(page);
    const auto rows = visibleRows(first, entries);
    for (std::size_t row = 0; row < rows; ++row) {
        const auto index = first + row;
        const int y = rowY(row, RESULT_ROW_Y, RESULT_ROW_HEIGHT);
        char number[24];
        std::snprintf(number, sizeof(number), "%u", static_cast<unsigned>(index + 1));
        tft.textCenterLeft(NUMBER_X, y, NUMBER_WIDTH, RESULT_ROW_TEXT_HEIGHT, number);
        drawTime(tft, ALL_HITS_RIGHT, y, passage->intervalsMs, index);
        drawTime(tft, LIST_TEXT_RIGHT, y, passage->distinctIntervalsMs, index);
    }
    if (entries == 0) {
        tft.textCenterLeft(LIST_TEXT_X, RESULT_ROW_Y, LIST_TEXT_WIDTH, RESULT_ROW_TEXT_HEIGHT,
                           passage ? "No intervals recorded" : "Passage unavailable");
    }
    drawNavigation(tft, page, entries);
}
