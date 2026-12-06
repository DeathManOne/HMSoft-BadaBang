/*
 * src/screens/bluetooth.cpp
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

#include "screens/bluetooth.h"
#include "screens/palette.h"
#include "screens/headerButton.h"
#include "screens/menuGrid.h"

#include <MSP4021.h>
#include <fonts/DejaVuSans_16.h>
#include <cstdio>

namespace {
    using screens::menuGrid::Cell;
    using screens::menuGrid::drawButton;

    constexpr Cell CONNECT{24, 178, 432, 50};
    constexpr Cell SCAN{24, 246, 208, 50};
    constexpr Cell NEXT{248, 246, 208, 50};
}

void screens::Bluetooth::draw(ST7796S::MSP4021& tft,
                              const services::bluetooth::ScanResult* result,
                              size_t selection, size_t count, const char* status, bool fullRedraw) {
    const uint16_t background = screens::palette::background(tft);
    const uint16_t tile = screens::palette::tile(tft);
    const uint16_t accent = screens::palette::accent(tft);
    tft.setTextColor(screens::palette::text(tft));
    if (fullRedraw) {
        tft.fillScreen(background);
        screens::menuGrid::drawTitle(tft, "Bluetooth");
    }
    tft.setFont(ST7796S::DejaVuSans_16);
    if (fullRedraw) {
        headerButton::draw(tft, tile, "Back");
        drawButton(tft, SCAN, tile, "Scan");
    }

    const auto updateText = [&](int y, int height, const char* value, std::string& previous) {
        if (fullRedraw || previous != value) {
            tft.rectFill(24, y, 432, height, background);
            if (*value != '\0') { tft.textCenter(24, y, 432, height, value); }
            previous = value;
        }
    };
    const bool canConnect = result != nullptr;
    const bool canNext = count > 1;
    std::string name;
    char details[64] = {};
    if (canConnect) {
        name = result->name.empty() ? "(unnamed)" : result->name.substr(0, 24);
        std::snprintf(details, sizeof(details), "%s   %d dBm   %u/%u", result->address.c_str(),
                      result->rssi, static_cast<unsigned>(selection), static_cast<unsigned>(count));
    } else if (status == nullptr) {
        name = "No BLE devices found";
    }
    updateText(62, 26, status != nullptr ? status : "", previousStatus);
    updateText(88, 34, name.c_str(), previousName);
    updateText(128, 34, details, previousDetails);

    if (fullRedraw || canConnect != previousCanConnect) {
        if (canConnect) { drawButton(tft, CONNECT, accent, "Connect"); }
        else { tft.rectFill(CONNECT.x, CONNECT.y, CONNECT.width, CONNECT.height, background); }
    }
    if (fullRedraw || canNext != previousCanNext) {
        if (canNext) { drawButton(tft, NEXT, tile, "Next"); }
        else { tft.rectFill(NEXT.x, NEXT.y, NEXT.width, NEXT.height, background); }
    }
    previousCanConnect = canConnect;
    previousCanNext = canNext;
}

screens::Bluetooth::Action screens::Bluetooth::handleTouch(int x, int y) const {
    if (headerButton::contains(x, y)) { return Action::Back; }
    if (SCAN.contains(x, y)) { return Action::Scan; }
    if (NEXT.contains(x, y)) { return Action::Next; }
    if (CONNECT.contains(x, y)) { return Action::Connect; }
    return Action::None;
}
