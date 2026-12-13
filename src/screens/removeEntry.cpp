/*
 * src/screens/removeEntry.cpp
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

#include "screens/removeEntry.h"
#include "screens/palette.h"
#include "screens/catalogLayout.h"
#include "screens/headerButton.h"
#include "screens/menuGrid.h"

#include <MSP4021.h>
#include <fonts/DejaVuSans_16.h>

void screens::RemoveEntry::open(const std::string& entryName, const std::string& description) {
    name = entryName;
    details = description;
    errorMessage = nullptr;
    errorDirty = false;
}

void screens::RemoveEntry::showError(const char* message) {
    errorDirty = errorDirty || errorMessage != message;
    errorMessage = message;
}

void screens::RemoveEntry::draw(ST7796S::MSP4021& tft, bool fullRedraw) {
    if (!fullRedraw && !errorDirty) { return; }
    errorDirty = false;
    constexpr auto actionArea = menuGrid::BOTTOM_ACTION;
    constexpr menuGrid::Cell nameArea{actionArea.x, 80, actionArea.width, 40};
    constexpr menuGrid::Cell detailsArea{actionArea.x, 125, actionArea.width, 32};
    constexpr menuGrid::Cell errorArea{actionArea.x, 162, actionArea.width, 36};
    const auto background = screens::palette::background(tft);
    if (fullRedraw) {
        tft.fillScreen(background);
        tft.setTextColor(screens::palette::text(tft));
        menuGrid::drawTitle(tft, "Confirm deletion");
        tft.setFont(ST7796S::DejaVuSans_16);
        headerButton::draw(tft, screens::palette::tile(tft), "Cancel");
        catalogLayout::drawFittedText(tft, nameArea, name);
        catalogLayout::drawFittedText(tft, detailsArea, details);
        menuGrid::drawButton(tft, actionArea, screens::palette::destructive(tft), "Delete");
    } else {
        tft.rectFill(errorArea.x, errorArea.y, errorArea.width, errorArea.height, background);
    }
    if (errorMessage) {
        tft.textCenterLeft(errorArea.x, errorArea.y, errorArea.width, errorArea.height, errorMessage);
    }
}

screens::RemoveEntry::Action screens::RemoveEntry::handleTouch(int x, int y) const {
    if (headerButton::contains(x, y)) { return Action::Cancel; }
    return menuGrid::BOTTOM_ACTION.contains(x, y) ? Action::Confirm : Action::None;
}
