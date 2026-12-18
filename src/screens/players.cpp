/*
 * src/screens/players.cpp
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

#include "screens/players.h"
#include "screens/catalogLayout.h"
#include "screens/headerButton.h"
#include "services/storage.h"

#include <MSP4021.h>
#include <algorithm>

namespace {
    using namespace screens::catalogLayout;
}

void screens::Players::draw(ST7796S::MSP4021& tft, services::storage::Status storageStatus, bool fullRedraw) {
    const unsigned revision = services::storage::playersRevision();
    const bool rosterChanged = revision != previousPlayersRevision;
    if (rosterChanged) {
        playersPage = 0;
        deleting = false;
        previousPlayersRevision = revision;
    }

    const bool listChanged = rosterChanged || playersPage != previousPage;
    const bool redrawList = fullRedraw || listChanged;
    const bool modeChanged = deleting != previousDeleting;
    const char* prompt = deleting ? "Select a player" : nullptr;
    refreshCatalogFrame(tft, "Players and stats", prompt, fullRedraw, listChanged, modeChanged);
    if (redrawList) { drawEntries(tft, storageStatus); }
    if (redrawList || modeChanged) {
        const auto count = services::storage::players().size();
        drawButtons(tft, services::storage::canAddPlayer(), deleting, playersPage, count);
    }
    previousPage = playersPage;
    previousDeleting = deleting;
}

void screens::Players::drawEntries(ST7796S::MSP4021& tft, services::storage::Status storageStatus) const {
    const auto& roster = services::storage::players();
    const size_t first = firstEntryIndex(playersPage);
    if (roster.empty()) {
        const char* status = "SD card unavailable";
        if (storageStatus == services::storage::Status::MissingPlayers) {
            status = "players.json missing";
        } else if (storageStatus == services::storage::Status::InvalidPlayers) {
            status = "Invalid players.json";
        } else if (storageStatus == services::storage::Status::PlayersLoaded) {
            status = "No players registered";
        }
        drawEmptyListMessage(tft, status);
    }
    const auto rows = visibleRows(first, roster.size());
    for (size_t row = 0; row < rows; ++row) {
        const auto& player = roster[first + row];
        char details[48];
        formatCount(details, sizeof(details), player.countGamePlayed, "round");
        drawRow(tft, row, database::players::displayName(player), details);
    }
}

screens::Players::Action screens::Players::handleTouch(int x, int y) {
    if (headerButton::contains(x, y)) {
        deleting = false;
        return Action::Home;
    }
    const auto count = services::storage::players().size();
    const auto index = entryAt(x, y, playersPage, count);
    if (index < count) {
        playerIndex = index;
        if (!deleting) { return Action::PlayerStats; }
        deleting = false;
        return Action::RemovePlayer;
    }
    if (ADD_BUTTON.contains(x, y) && services::storage::canAddPlayer()) {
        deleting = false;
        return Action::AddPlayer;
    }
    if (changeCatalogAt(x, y, playersPage, count, deleting)) {
        return Action::PlayersPageChanged;
    }
    return Action::None;
}

void screens::Players::showNewestPlayer() {
    const auto& roster = services::storage::players();
    const auto newest = std::max_element(roster.begin(), roster.end(), [](const database::players::Player& left,
                                                                       const database::players::Player& right) {
        return left.id < right.id;
    });
    playersPage = newest == roster.end() ? 0 : static_cast<size_t>(newest - roster.begin()) / ROWS;
    previousPlayersRevision = services::storage::playersRevision();
}
