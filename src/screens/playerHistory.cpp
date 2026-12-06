/*
 * src/screens/playerHistory.cpp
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

#include "screens/playerHistory.h"
#include "screens/catalogLayout.h"
#include "screens/headerButton.h"
#include "screens/passageIntervals.h"
#include "services/storage.h"

#include <MSP4021.h>
#include <cstdio>

namespace {
    using namespace screens::catalogLayout;
}

void screens::PlayerHistory::open(const database::players::Player& player) {
    name = database::players::displayName(player);
    playerId = player.id;
    showingPassage = false;
    intervals = {};
    entries.clear();
    page = 0;
    available = services::storage::playerHistory(player.id, entries);
}

void screens::PlayerHistory::draw(ST7796S::MSP4021& tft, bool fullRedraw) {
    if (!fullRedraw && !pageDirty) { return; }
    pageDirty = false;
    if (showingPassage) {
        const auto& entry = entries[selectedPassage];
        char subtitle[80];
        std::snprintf(subtitle, sizeof(subtitle), "Game %u | Round %llu | Seconds", entry.gameNumber,
                      static_cast<unsigned long long>(entry.round));
        passageIntervals::draw(tft, subtitle, passageAvailable ? &intervals : nullptr, intervalPage, fullRedraw);
        return;
    }

    if (fullRedraw) {
        drawFrame(tft, "Player history", nullptr, "Back");
        auto label = name;
        while (!label.empty() && tft.textWidth(label.c_str()) > 432) {
            auto end = label.size() - 1;
            while (end > 0 && (static_cast<unsigned char>(label[end]) & 0xC0U) == 0x80U) { --end; }
            label.resize(end);
        }
        drawPrompt(tft, label.c_str());
    } else {
        clearList(tft);
    }

    if (entries.empty()) {
        tft.textCenterLeft(40, 90, 400, 36, available ? "No archived passages" : "History unavailable");
    }
    const auto first = page * ROWS;
    for (std::size_t row = 0; row < ROWS && first + row < entries.size(); ++row) {
        const auto& entry = entries[first + row];
        char passage[64];
        std::snprintf(passage, sizeof(passage), "Game %u | Round %llu", entry.gameNumber,
                      static_cast<unsigned long long>(entry.round));
        char time[40];
        std::snprintf(time, sizeof(time), "%llu . %03llu sec",
                      static_cast<unsigned long long>(entry.totalMs / 1000),
                      static_cast<unsigned long long>(entry.totalMs % 1000));
        drawRow(tft, row, passage, time);
    }
    drawNavigation(tft, page, entries.size());
}

screens::PlayerHistory::Action screens::PlayerHistory::handleTouch(int x, int y) {
    if (headerButton::contains(x, y)) {
        if (!showingPassage) { return Action::Back; }
        showingPassage = false;
        intervals = {};
        return Action::ViewChanged;
    }
    if (!showingPassage && x >= 24 && x < 456 && y >= ROW_Y &&
        y < ROW_Y + static_cast<int>(ROWS) * ROW_H) {
        const auto index = page * ROWS + (y - ROW_Y) / ROW_H;
        if (index >= entries.size()) { return Action::None; }
        selectedPassage = index;
        showingPassage = true;
        intervalPage = 0;
        passageAvailable = services::storage::passageDetails(playerId, entries[index], intervals);
        return Action::ViewChanged;
    }
    if (y < BUTTON_Y || y >= BUTTON_Y + BUTTON_H) { return Action::None; }
    auto& currentPage = showingPassage ? intervalPage : page;
    const auto count = showingPassage
        ? passageIntervals::count(passageAvailable ? &intervals : nullptr)
        : entries.size();
    if (x >= PREVIOUS_X && x < PREVIOUS_X + NAV_W && currentPage > 0) {
        --currentPage;
        pageDirty = true;
        return Action::PageChanged;
    }
    if (x >= NEXT_X && x < NEXT_X + NAV_W && (currentPage + 1) * ROWS < count) {
        ++currentPage;
        pageDirty = true;
        return Action::PageChanged;
    }
    return Action::None;
}
