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
    void drawStat(ST7796S::MSP4021& tft, const char* label, const char* value, int y) {
        using namespace screens::catalogLayout;
        constexpr int labelWidth = 208;
        constexpr int rowHeight = 27;
        tft.textCenterLeft(LIST_TEXT_X, y, labelWidth, rowHeight, label);
        tft.textCenterRight(LIST_TEXT_X + labelWidth, y, LIST_TEXT_WIDTH - labelWidth, rowHeight, value);
    }

    void drawBestTime(ST7796S::MSP4021& tft, const char* label,
                      const database::games::PlayerStats::BestTime& best, int y) {
        char value[48];
        const char* text = utilities::duration::formatIfAvailable(
            value, sizeof(value), best.ms, best.available);
        drawStat(tft, label, text, y);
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
        drawBestTime(tft, "Best time (Mode 01)", stats.freeOrder, 162);
        drawBestTime(tft, "Best time (Mode 02)", stats.ordered, 189);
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
