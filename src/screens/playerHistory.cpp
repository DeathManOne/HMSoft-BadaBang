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
#include "database/players.h"
#include "screens/catalogLayout.h"
#include "screens/headerButton.h"
#include "screens/passageIntervals.h"
#include "services/storage.h"
#include "utilities/duration.h"

#include <MSP4021.h>
#include <cstdio>

namespace {
    using namespace screens::catalogLayout;

    void formatPassageLabel(char* buffer, std::size_t size, const database::games::ArchivedPassage& entry) {
        if (entry.mode == services::gameplay::Mode::Random) {
            std::snprintf(buffer, size, "Mode %s (%s) | G%u R%llu",
                          services::gameplay::modeCode(entry.mode),
                          services::gameplay::modeCode(entry.sequenceMode), entry.gameNumber,
                          static_cast<unsigned long long>(entry.round));
            return;
        }
        std::snprintf(buffer, size, "Mode %s | Game %u | Round %llu",
                      services::gameplay::modeCode(entry.mode), entry.gameNumber,
                      static_cast<unsigned long long>(entry.round));
    }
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

const services::gameplay::PassageResult* screens::PlayerHistory::selectedIntervals() const {
    return passageAvailable ? &intervals : nullptr;
}

void screens::PlayerHistory::draw(ST7796S::MSP4021& tft, bool fullRedraw) {
    if (!fullRedraw && !pageDirty) { return; }
    pageDirty = false;
    if (showingPassage) {
        const auto& entry = entries[selectedPassage];
        char subtitle[80];
        formatPassageLabel(subtitle, sizeof(subtitle), entry);
        passageIntervals::draw(tft, subtitle, selectedIntervals(), intervalPage, fullRedraw);
        return;
    }

    if (fullRedraw) {
        drawFrame(tft, "Player history", name.c_str(), "Back");
    } else {
        clearList(tft);
    }

    if (entries.empty()) {
        drawEmptyListMessage(tft, available ? "No archived passages" : "History unavailable");
    }
    const auto first = firstEntryIndex(page);
    const auto rows = visibleRows(first, entries.size());
    for (std::size_t row = 0; row < rows; ++row) {
        const auto& entry = entries[first + row];
        char passage[64];
        formatPassageLabel(passage, sizeof(passage), entry);
        char time[40];
        utilities::duration::format(time, sizeof(time), entry.totalMs);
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
    auto& currentPage = showingPassage ? intervalPage : page;
    const auto count = showingPassage
        ? passageIntervals::count(selectedIntervals())
        : entries.size();
    if (!showingPassage) {
        const auto index = entryAt(x, y, currentPage, count);
        if (index < count) {
            selectedPassage = index;
            showingPassage = true;
            intervalPage = 0;
            passageAvailable = services::storage::passageDetails(playerId, entries[index], intervals);
            return Action::ViewChanged;
        }
    }
    if (changePageAt(x, y, currentPage, count)) {
        pageDirty = true;
        return Action::PageChanged;
    }
    return Action::None;
}
