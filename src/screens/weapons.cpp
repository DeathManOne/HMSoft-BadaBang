/*
 * src/screens/weapons.cpp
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

#include "screens/weapons.h"
#include "screens/catalogLayout.h"
#include "screens/headerButton.h"
#include "services/storage.h"

#include <MSP4021.h>
#include <cstdio>

namespace {
    using namespace screens::catalogLayout;
}

void screens::Weapons::open() {
    entries.clear();
    page = 0;
    deleting = false;
    available = services::storage::loadWeapons(entries);
}

void screens::Weapons::draw(ST7796S::MSP4021& tft, bool fullRedraw) {
    const bool listChanged = page != previousPage;
    const bool modeChanged = deleting != previousDeleting;
    const char* prompt = deleting ? "Select a weapon" : nullptr;
    if (fullRedraw) {
        drawFrame(tft, "Weapons", prompt, "Home");
    } else {
        if (listChanged) { clearList(tft); }
        if (modeChanged) { drawPrompt(tft, prompt); }
    }
    if (fullRedraw || listChanged) { drawEntries(tft); }
    if (fullRedraw || listChanged || modeChanged) {
        drawButtons(tft, available, !entries.empty(), deleting, page > 0, (page + 1) * ROWS < entries.size());
    }
    previousPage = page;
    previousDeleting = deleting;
}

void screens::Weapons::drawEntries(ST7796S::MSP4021& tft) const {
    if (entries.empty()) {
        tft.textCenterLeft(40, 90, 400, 36, available ? "No weapons registered" : "Catalogue unavailable");
    }

    const size_t first = page * ROWS;
    for (size_t row = 0; row < ROWS && first + row < entries.size(); ++row) {
        const auto& weapon = entries[first + row];
        char rounds[32] = "-- rounds";
        if (weapon.hasRoundCount) {
            std::snprintf(rounds, sizeof(rounds), "%llu round%s",
                          static_cast<unsigned long long>(weapon.roundCount), weapon.roundCount == 1 ? "" : "s");
        }
        char shots[32] = "-- shots";
        if (weapon.maxShots != 0) {
            std::snprintf(shots, sizeof(shots), "%llu shot%s",
                          static_cast<unsigned long long>(weapon.maxShots), weapon.maxShots == 1 ? "" : "s");
        }
        const auto energy = weapon.energyMilliJoules == 0
            ? std::string("--") : database::weapons::formatEnergy(weapon.energyMilliJoules);
        char details[96];
        std::snprintf(details, sizeof(details), "%s | %s | %s J", rounds, shots, energy.c_str());
        drawRow(tft, row, weapon.name, details);
    }

}

screens::Weapons::Action screens::Weapons::handleTouch(int x, int y) {
    if (headerButton::contains(x, y)) { return Action::Home; }
    if (x >= 24 && x < 456 && y >= ROW_Y && y < ROW_Y + static_cast<int>(ROWS) * ROW_H) {
        selection = page * ROWS + (y - ROW_Y) / ROW_H;
        if (selection < entries.size()) {
            if (!deleting) { return Action::Edit; }
            deleting = false;
            return Action::Remove;
        }
    }
    if (y < BUTTON_Y || y >= BUTTON_Y + BUTTON_H) { return Action::None; }
    if (x >= ADD_X && x < ADD_X + ADD_W && available) { return Action::Add; }
    if (x >= REMOVE_X && x < REMOVE_X + REMOVE_W && !entries.empty()) {
        deleting = !deleting;
        return Action::PageChanged;
    }
    if (x >= PREVIOUS_X && x < PREVIOUS_X + NAV_W && page > 0) {
        --page;
        return Action::PageChanged;
    }
    if (x >= NEXT_X && x < NEXT_X + NAV_W && (page + 1) * ROWS < entries.size()) {
        ++page;
        return Action::PageChanged;
    }
    return Action::None;
}
