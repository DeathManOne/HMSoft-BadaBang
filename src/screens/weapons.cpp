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
    const bool redrawList = fullRedraw || listChanged;
    const bool modeChanged = deleting != previousDeleting;
    const char* prompt = deleting ? "Select a weapon" : nullptr;
    refreshCatalogFrame(tft, "Weapons", prompt, fullRedraw, listChanged, modeChanged);
    if (redrawList) { drawEntries(tft); }
    if (redrawList || modeChanged) {
        drawButtons(tft, available, deleting, page, entries.size());
    }
    previousPage = page;
    previousDeleting = deleting;
}

void screens::Weapons::drawEntries(ST7796S::MSP4021& tft) const {
    if (entries.empty()) {
        drawEmptyListMessage(tft, available ? "No weapons registered" : "Catalogue unavailable");
    }

    const size_t first = firstEntryIndex(page);
    const auto rows = visibleRows(first, entries.size());
    for (size_t row = 0; row < rows; ++row) {
        const auto& weapon = entries[first + row];
        char rounds[32];
        formatCount(rounds, sizeof(rounds), weapon.roundCount, "round", weapon.hasRoundCount);
        char shots[32];
        formatCount(shots, sizeof(shots), weapon.maxShots, "shot", database::weapons::hasConfiguredValue(weapon.maxShots));
        const auto energy = database::weapons::hasConfiguredValue(weapon.energyMilliJoules)
            ? database::weapons::formatEnergy(weapon.energyMilliJoules) : std::string("--");
        char details[96];
        std::snprintf(details, sizeof(details), "%s | %s | %s J", rounds, shots, energy.c_str());
        drawRow(tft, row, weapon.name, details);
    }

}

screens::Weapons::Action screens::Weapons::handleTouch(int x, int y) {
    if (headerButton::contains(x, y)) { return Action::Home; }
    const auto count = entries.size();
    const auto index = entryAt(x, y, page, count);
    if (index < count) {
        selection = index;
        if (!deleting) { return Action::Edit; }
        deleting = false;
        return Action::Remove;
    }
    if (ADD_BUTTON.contains(x, y) && available) {
        deleting = false;
        return Action::Add;
    }
    if (changeCatalogAt(x, y, page, count, deleting)) {
        return Action::PageChanged;
    }
    return Action::None;
}
