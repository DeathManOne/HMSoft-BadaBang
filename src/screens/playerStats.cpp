/*
 * src/screens/playerStats.cpp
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

#include "screens/playerStats.h"
#include "database/players.h"
#include "screens/palette.h"
#include "screens/catalogLayout.h"
#include "screens/headerButton.h"
#include "screens/menuGrid.h"
#include "services/storage.h"
#include "utilities/duration.h"

#include <MSP4021.h>
#include <fonts/DejaVuSans_16.h>
#include <cstdio>

namespace {
    using screens::menuGrid::Cell;
    using namespace screens::catalogLayout;

    constexpr int STAT_ROW_HEIGHT = 27;
    constexpr int MODE_ARROW_WIDTH = 40;
    constexpr int MODE_ARROW_GAP = 8;
    constexpr Cell MODE_ROWS{LIST_X, 162, LIST_WIDTH, 2 * STAT_ROW_HEIGHT};
    constexpr Cell PREVIOUS_MODES{MODE_ROWS.x, MODE_ROWS.y, MODE_ARROW_WIDTH, MODE_ROWS.height};
    constexpr Cell NEXT_MODES{
        MODE_ROWS.x + MODE_ROWS.width - MODE_ARROW_WIDTH, MODE_ROWS.y, MODE_ARROW_WIDTH, MODE_ROWS.height
    };
    constexpr Cell MODE_TIMES{
        PREVIOUS_MODES.x + PREVIOUS_MODES.width + MODE_ARROW_GAP, MODE_ROWS.y,
        MODE_ROWS.width - 2 * (MODE_ARROW_WIDTH + MODE_ARROW_GAP), MODE_ROWS.height
    };

    void drawStat(ST7796S::MSP4021& tft, const char* label, const char* value, int y,
                  int x = LIST_TEXT_X, int width = LIST_TEXT_WIDTH) {
        const int labelWidth = width / 2 + 8;
        tft.textCenterLeft(x, y, labelWidth, STAT_ROW_HEIGHT, label);
        tft.textCenterRight(x + labelWidth, y, width - labelWidth, STAT_ROW_HEIGHT, value);
    }

    void drawBestTime(ST7796S::MSP4021& tft, const char* label,
                      const database::games::PlayerStats::BestTime& best, int y) {
        char value[48];
        const char* text = utilities::duration::formatIfAvailable(
            value, sizeof(value), best.ms, best.available);
        drawStat(tft, label, text, y, MODE_TIMES.x, MODE_TIMES.width);
    }
}

void screens::PlayerStats::open(const database::players::Player& player) {
    name = database::players::displayName(player);
    rounds = player.countGamePlayed;
    historyAvailable = services::storage::playerStats(player.id, stats);
    modePage = 0;
}

void screens::PlayerStats::drawModeTimes(ST7796S::MSP4021& tft) const {
    using namespace services::gameplay;
    for (std::size_t row = 0; row < 2; ++row) {
        const auto index = modePage * 2 + row;
        const auto mode = static_cast<Mode>(index + 1);
        const int y = MODE_TIMES.y + static_cast<int>(row) * STAT_ROW_HEIGHT;
        char label[32];
        std::snprintf(label, sizeof(label), "Best Mode %s", modeCode(mode));
        drawBestTime(tft, label, stats.bestTimes[index], y);
    }
}

void screens::PlayerStats::handleModeTouch(ST7796S::MSP4021& tft, int x, int y) {
    if (!historyAvailable || stats.passages == 0) { return; }
    constexpr std::size_t pageCount = services::gameplay::MODE_COUNT / 2;
    if (PREVIOUS_MODES.contains(x, y)) {
        modePage = (modePage + pageCount - 1) % pageCount;
    } else if (NEXT_MODES.contains(x, y)) {
        modePage = (modePage + 1) % pageCount;
    } else { return; }
    tft.rectFill(MODE_TIMES.x, MODE_TIMES.y, MODE_TIMES.width, MODE_TIMES.height, screens::palette::tile(tft));
    tft.setFont(ST7796S::DejaVuSans_16);
    tft.setTextColor(screens::palette::text(tft));
    drawModeTimes(tft);
}

void screens::PlayerStats::draw(ST7796S::MSP4021& tft) const {
    const uint16_t tile = screens::palette::tile(tft);
    tft.fillScreen(screens::palette::background(tft));
    tft.setTextColor(screens::palette::text(tft));
    screens::menuGrid::drawTitle(tft, "Player statistics");
    tft.setFont(ST7796S::DejaVuSans_16);
    headerButton::draw(tft, tile, "Back");

    catalogLayout::drawFittedText(tft, {catalogLayout::LIST_X, 62, catalogLayout::LIST_WIDTH, 34}, name);

    tft.rectFill(24, 103, 432, 140, tile);
    char value[32];
    std::snprintf(value, sizeof(value), "%llu", static_cast<unsigned long long>(rounds));
    drawStat(tft, "Rounds played", value, 108);

    if (!historyAvailable || stats.passages == 0) {
        tft.textCenterLeft(40, 148, 400, 36, historyAvailable
                          ? "No archived passages" : "History unavailable");
    } else {
        std::snprintf(value, sizeof(value), "%u", stats.passages);
        drawStat(tft, "Archived passages", value, 135);
        menuGrid::drawButton(tft, PREVIOUS_MODES, screens::palette::accent(tft), "<");
        menuGrid::drawButton(tft, NEXT_MODES, screens::palette::accent(tft), ">");
        drawModeTimes(tft);
        utilities::duration::format(value, sizeof(value), stats.averageMs());
        drawStat(tft, "Overall average", value, 216);
    }

    menuGrid::drawButton(tft, menuGrid::BOTTOM_ACTION_LEFT, tile, "History");
    menuGrid::drawButton(tft, menuGrid::BOTTOM_ACTION_RIGHT, screens::palette::accent(tft), "Edit");
}

bool screens::PlayerStats::wantsEdit(int x, int y) const {
    return menuGrid::BOTTOM_ACTION_RIGHT.contains(x, y);
}

bool screens::PlayerStats::wantsBack(int x, int y) const {
    return headerButton::contains(x, y);
}

bool screens::PlayerStats::wantsHistory(int x, int y) const {
    return menuGrid::BOTTOM_ACTION_LEFT.contains(x, y);
}
