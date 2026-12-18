/*
 * src/screens/targetTest.cpp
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

#include "screens/targetTest.h"
#include "screens/palette.h"
#include "screens/headerButton.h"
#include "screens/menuGrid.h"
#include "utilities/targetMask.h"

#include <MSP4021.h>
#include <fonts/DejaVuSans_16.h>
#include <cstdio>
#include <limits>

bool screens::TargetTest::recordTarget(int target) {
    if (!utilities::targetMask::isValidTarget(target)) { return false; }
    auto& count = hits[target - 1];
    if (count == (std::numeric_limits<unsigned>::max)()) { return false; }
    ++count;
    return true;
}

void screens::TargetTest::draw(ST7796S::MSP4021& tft, bool connected, unsigned rearming, bool fullRedraw) {
    if (!connected) { reset(); }
    const bool redrawConnection = fullRedraw || connected != previousConnected;
    const unsigned changedRearming = rearming ^ previousRearming;
    if (!redrawConnection && hits == previousHits && changedRearming == 0) {
        return;
    }

    const uint16_t background = screens::palette::background(tft);
    const uint16_t tile = screens::palette::tile(tft);
    const uint16_t accent = screens::palette::accent(tft);
    tft.setTextColor(screens::palette::text(tft));
    if (fullRedraw) {
        tft.fillScreen(background);
        screens::menuGrid::drawTitle(tft, "Test targets");
    }
    tft.setFont(ST7796S::DejaVuSans_16);
    if (fullRedraw) {
        headerButton::draw(tft, tile, "Back");
    }

    unsigned detectedCount = 0;
    unsigned previousDetectedCount = 0;
    for (int target = 0; target < COUNT_TARGET; ++target) {
        const int targetNumber = target + 1;
        const auto count = hits[target];
        const bool detected = count != 0;
        if (detected) { ++detectedCount; }
        if (previousHits[target] != 0) { ++previousDetectedCount; }
        const auto cell = menuGrid::targetCell(target, 132);
        if (fullRedraw || count != previousHits[target]) {
            char label[16];
            std::snprintf(label, sizeof(label), "Target %d", targetNumber);
            char countText[16];
            std::snprintf(countText, sizeof(countText), "%u", count);
            const int rowHeight = cell.height / 2;
            tft.rectFill(cell.x, cell.y, cell.width, cell.height, detected ? accent : tile);
            tft.textCenter(cell.x, cell.y, cell.width, rowHeight, label);
            tft.textCenter(cell.x, cell.y + rowHeight, cell.width, rowHeight, countText);
        }
        const unsigned bit = utilities::targetMask::bitForTarget(targetNumber);
        if (redrawConnection || (changedRearming & bit) != 0) {
            constexpr int statusGap = 5;
            const menuGrid::Cell statusArea{cell.x, cell.y + cell.height + statusGap, cell.width, 28};
            tft.rectFill(statusArea.x, statusArea.y, statusArea.width, statusArea.height, background);
            if (connected) {
                tft.textCenter(statusArea.x, statusArea.y, statusArea.width, statusArea.height,
                               (rearming & bit) != 0 ? "Rearming" : "Ready");
            }
        }
    }

    if (redrawConnection || detectedCount != previousDetectedCount) {
        constexpr menuGrid::Cell summaryArea{menuGrid::BOTTOM_ACTION.x, 78, menuGrid::BOTTOM_ACTION.width, 40};
        tft.rectFill(summaryArea.x, summaryArea.y, summaryArea.width, summaryArea.height, background);
        char status[48];
        std::snprintf(status, sizeof(status), "%u/%u targets detected", detectedCount,
                      static_cast<unsigned>(COUNT_TARGET));
        const char* message = !connected ? "Bluetooth disconnected"
                            : detectedCount == 0 ? "Press each target" : status;
        tft.textCenterLeft(summaryArea.x, summaryArea.y, summaryArea.width, summaryArea.height, message);
    }
    const bool resetAvailable = hasHits(hits);
    if (redrawConnection || resetAvailable != hasHits(previousHits)) {
        const bool enabled = !connected || resetAvailable;
        menuGrid::drawButton(tft, menuGrid::BOTTOM_ACTION,
                             enabled ? accent : tile, connected ? "Reset test" : "Connect Bluetooth");
    }
    previousConnected = connected;
    previousRearming = rearming;
    previousHits = hits;
}

screens::TargetTest::Action screens::TargetTest::handleTouch(int x, int y, bool connected) const {
    if (headerButton::contains(x, y)) { return Action::Back; }
    if (!menuGrid::BOTTOM_ACTION.contains(x, y)) {
        return Action::None;
    }
    if (!connected) { return Action::Connect; }
    return hasHits(hits) ? Action::Reset : Action::None;
}
