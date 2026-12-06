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

#include <MSP4021.h>
#include <algorithm>
#include <cstdio>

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
    const bool modeChanged = deleting != previousDeleting;
    const char* prompt = deleting ? "Select a player" : nullptr;
    if (fullRedraw) {
        drawFrame(tft, "Players and stats", prompt, "Home");
    } else {
        if (listChanged) { clearList(tft); }
        if (modeChanged) { drawPrompt(tft, prompt); }
    }
    if (fullRedraw || listChanged) { drawEntries(tft, storageStatus); }
    if (fullRedraw || listChanged || modeChanged) {
        const auto count = services::storage::players().size();
        drawButtons(tft, services::storage::canAddPlayer(), count != 0, deleting,
                    playersPage > 0, (playersPage + 1) * ROWS < count);
    }
    previousPage = playersPage;
    previousDeleting = deleting;
}

void screens::Players::drawEntries(ST7796S::MSP4021& tft, services::storage::Status storageStatus) const {
    const auto& roster = services::storage::players();
    const size_t first = playersPage * ROWS;
    if (roster.empty()) {
        const char* status = "SD card unavailable";
        if (storageStatus == services::storage::Status::MissingPlayers) {
            status = "players.json missing";
        } else if (storageStatus == services::storage::Status::InvalidPlayers) {
            status = "Invalid players.json";
        } else if (storageStatus == services::storage::Status::PlayersLoaded) {
            status = "No players registered";
        }
        tft.textCenterLeft(40, 90, 400, 36, status);
    }
    for (size_t row = 0; row < ROWS && first + row < roster.size(); ++row) {
        const auto& player = roster[first + row];
        char details[48];
        std::snprintf(details, sizeof(details), "%llu round%s",
                      static_cast<unsigned long long>(player.countGamePlayed),
                      player.countGamePlayed == 1 ? "" : "s");
        drawRow(tft, row, database::players::displayName(player), details);
    }
}

screens::Players::Action screens::Players::handleTouch(int x, int y) {
    if (headerButton::contains(x, y)) {
        deleting = false;
        return Action::Home;
    }
    const auto count = services::storage::players().size();
    if (x >= 24 && x < 456 && y >= ROW_Y && y < ROW_Y + static_cast<int>(ROWS) * ROW_H) {
        playerIndex = playersPage * ROWS + (y - ROW_Y) / ROW_H;
        if (playerIndex < count) {
            if (!deleting) { return Action::PlayerStats; }
            deleting = false;
            return Action::RemovePlayer;
        }
    }
    if (y < BUTTON_Y || y >= BUTTON_Y + BUTTON_H) { return Action::None; }
    if (x >= ADD_X && x < ADD_X + ADD_W && services::storage::canAddPlayer()) {
        deleting = false;
        return Action::AddPlayer;
    }
    if (x >= REMOVE_X && x < REMOVE_X + REMOVE_W && count != 0) {
        deleting = !deleting;
        return Action::PlayersPageChanged;
    }
    if (x >= PREVIOUS_X && x < PREVIOUS_X + NAV_W && playersPage > 0) {
        --playersPage;
        return Action::PlayersPageChanged;
    }
    if (x >= NEXT_X && x < NEXT_X + NAV_W && (playersPage + 1) * ROWS < count) {
        ++playersPage;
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
