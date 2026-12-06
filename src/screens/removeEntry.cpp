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
#include "screens/headerButton.h"

#include <MSP4021.h>
#include <fonts/DejaVuSans_16.h>
#include <fonts/DejaVuSans_Bold_24.h>

namespace {
    constexpr int CONFIRM_X = 24;
    constexpr int BUTTON_Y = 246;
    constexpr int WIDTH = 432;
    constexpr int HEIGHT = 50;
}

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
    if (!fullRedraw) {
        if (errorDirty) {
            tft.rectFill(24, 162, 432, 36, tft.rgb(17, 26, 38));
            if (errorMessage) { tft.textCenterLeft(24, 162, 432, 36, errorMessage); }
        }
        errorDirty = false;
        return;
    }
    errorDirty = false;
    tft.fillScreen(tft.rgb(17, 26, 38));
    tft.setTextColor(tft.rgb(245, 248, 252));
    tft.setFont(ST7796S::DejaVuSans_Bold_24);
    tft.textCenterLeft(24, 20, 260, 40, "Confirm deletion");
    tft.setFont(ST7796S::DejaVuSans_16);
    tft.rectFill(headerButton::X, headerButton::Y, headerButton::WIDTH, headerButton::HEIGHT, tft.rgb(40, 54, 72));
    tft.textCenter(headerButton::X, headerButton::Y, headerButton::WIDTH, headerButton::HEIGHT, "Cancel");
    auto label = name;
    while (!label.empty() && tft.textWidth(label.c_str()) > 432) {
        auto end = label.size() - 1;
        while (end > 0 && (static_cast<unsigned char>(label[end]) & 0xC0U) == 0x80U) { --end; }
        label.resize(end);
    }
    tft.textCenterLeft(24, 80, 432, 40, label.c_str());
    if (!details.empty()) { tft.textCenterLeft(24, 125, 432, 32, details.c_str()); }
    if (errorMessage) { tft.textCenterLeft(24, 162, 432, 36, errorMessage); }
    tft.rectFill(CONFIRM_X, BUTTON_Y, WIDTH, HEIGHT, tft.rgb(143, 57, 48));
    tft.textCenter(CONFIRM_X, BUTTON_Y, WIDTH, HEIGHT, "Delete");
}

screens::RemoveEntry::Action screens::RemoveEntry::handleTouch(int x, int y) const {
    if (headerButton::contains(x, y)) { return Action::Cancel; }
    if (y < BUTTON_Y || y >= BUTTON_Y + HEIGHT) { return Action::None; }
    if (x >= CONFIRM_X && x < CONFIRM_X + WIDTH) { return Action::Confirm; }
    return Action::None;
}
