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
    constexpr int HISTORY_X = 24;
    constexpr int EDIT_X = 248;
    constexpr int BUTTON_Y = 246;
    constexpr int BUTTON_WIDTH = 208;
    constexpr int BUTTON_HEIGHT = 50;

    void drawTime(ST7796S::MSP4021& tft, const char* label, uint64_t ms, int y) {
        char value[48];
        utilities::duration::format(value, sizeof(value), ms);
        tft.textCenterLeft(40, y, 208, 30, label);
        tft.textCenterRight(248, y, 192, 30, value);
    }
}

void screens::PlayerStats::open(const database::players::Player& player) {
    name = database::players::displayName(player);
    rounds = player.countGamePlayed;
    historyAvailable = services::storage::playerStats(player.id, stats);
}

void screens::PlayerStats::draw(ST7796S::MSP4021& tft) const {
    const uint16_t tile = screens::palette::tile(tft);
    tft.fillScreen(screens::palette::background(tft));
    tft.setTextColor(screens::palette::text(tft));
    screens::menuGrid::drawTitle(tft, "Player statistics");
    tft.setFont(ST7796S::DejaVuSans_16);
    headerButton::draw(tft, tile, "Back");

    std::string visibleName = name;
    screens::catalogLayout::fitText(tft, visibleName, 432);
    tft.textCenterLeft(24, 62, 432, 34, visibleName.c_str());

    tft.rectFill(24, 103, 432, 128, tile);
    char value[32];
    std::snprintf(value, sizeof(value), "%llu", static_cast<unsigned long long>(rounds));
    tft.textCenterLeft(40, 108, 208, 30, "Rounds played");
    tft.textCenterRight(248, 108, 192, 30, value);

    if (!historyAvailable || stats.passages == 0) {
        tft.textCenterLeft(40, 148, 400, 36, historyAvailable
                          ? "No archived passages" : "History unavailable");
    } else {
        std::snprintf(value, sizeof(value), "%u", stats.passages);
        tft.textCenterLeft(40, 138, 208, 30, "Archived passages");
        tft.textCenterRight(248, 138, 192, 30, value);
        drawTime(tft, "Best time", stats.fastestMs, 168);
        drawTime(tft, "Average time", stats.totalMs / stats.passages, 198);
    }

    tft.rectFill(HISTORY_X, BUTTON_Y, BUTTON_WIDTH, BUTTON_HEIGHT, tile);
    tft.textCenter(HISTORY_X, BUTTON_Y, BUTTON_WIDTH, BUTTON_HEIGHT, "History");
    tft.rectFill(EDIT_X, BUTTON_Y, BUTTON_WIDTH, BUTTON_HEIGHT, screens::palette::accent(tft));
    tft.textCenter(EDIT_X, BUTTON_Y, BUTTON_WIDTH, BUTTON_HEIGHT, "Edit");
}

bool screens::PlayerStats::wantsEdit(int x, int y) const {
    return x >= EDIT_X && x < EDIT_X + BUTTON_WIDTH && y >= BUTTON_Y && y < BUTTON_Y + BUTTON_HEIGHT;
}

bool screens::PlayerStats::wantsBack(int x, int y) const {
    return headerButton::contains(x, y);
}

bool screens::PlayerStats::wantsHistory(int x, int y) const {
    return x >= HISTORY_X && x < HISTORY_X + BUTTON_WIDTH && y >= BUTTON_Y && y < BUTTON_Y + BUTTON_HEIGHT;
}
