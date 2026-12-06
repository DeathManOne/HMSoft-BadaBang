/*
 * src/screens/catalogLayout.cpp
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

#include "screens/catalogLayout.h"
#include "screens/headerButton.h"

#include <MSP4021.h>
#include <fonts/DejaVuSans_16.h>
#include <fonts/DejaVuSans_Bold_24.h>

namespace layout = screens::catalogLayout;

namespace {
    void drawButton(ST7796S::MSP4021& tft, int x, int width, const char* text) {
        tft.rectFill(x, layout::BUTTON_Y, width, layout::BUTTON_H, tft.rgb(40, 54, 72));
        tft.textCenter(x, layout::BUTTON_Y, width, layout::BUTTON_H, text);
    }
}

void layout::drawFrame(ST7796S::MSP4021& tft, const char* title, const char* prompt, const char* navigationLabel) {
    tft.fillScreen(tft.rgb(17, 26, 38));
    tft.setTextColor(tft.rgb(245, 248, 252));
    tft.setFont(ST7796S::DejaVuSans_Bold_24);
    tft.textCenterLeft(24, 20, 260, 40, title);
    tft.setFont(ST7796S::DejaVuSans_16);
    namespace button = screens::headerButton;
    tft.rectFill(button::X, button::Y, button::WIDTH, button::HEIGHT, tft.rgb(40, 54, 72));
    tft.textCenter(button::X, button::Y, button::WIDTH, button::HEIGHT, navigationLabel);
    if (prompt) { drawPrompt(tft, prompt); }
    clearList(tft);
}

void layout::drawPrompt(ST7796S::MSP4021& tft, const char* prompt) {
    tft.rectFill(24, 60, 432, 17, tft.rgb(17, 26, 38));
    if (prompt) { tft.textCenterLeft(24, 60, 432, 17, prompt); }
}

void layout::clearList(ST7796S::MSP4021& tft) {
    tft.rectFill(24, 77, 432, 150, tft.rgb(40, 54, 72));
}

void layout::clearResultRows(ST7796S::MSP4021& tft) {
    tft.rectFill(24, 110, 432, 117, tft.rgb(40, 54, 72));
}

void layout::drawNavigation(ST7796S::MSP4021& tft, std::size_t page, std::size_t count) {
    tft.rectFill(PREVIOUS_X, BUTTON_Y, NEXT_X + NAV_W - PREVIOUS_X, BUTTON_H, tft.rgb(17, 26, 38));
    if (page > 0) { drawButton(tft, PREVIOUS_X, NAV_W, "<"); }
    if ((page + 1) * ROWS < count) { drawButton(tft, NEXT_X, NAV_W, ">"); }
}

void layout::drawRow(ST7796S::MSP4021& tft, std::size_t row, std::string name, const char* details) {
    const int nameWidth = 390 - tft.textWidth(details);
    while (!name.empty() && tft.textWidth(name.c_str()) > nameWidth) {
        auto end = name.size() - 1;
        while (end > 0 && (static_cast<unsigned char>(name[end]) & 0xC0U) == 0x80U) { --end; }
        name.resize(end);
    }
    const int y = ROW_Y + static_cast<int>(row) * ROW_H;
    if (!name.empty()) { tft.textCenterLeft(40, y, nameWidth, 32, name.c_str()); }
    tft.textCenterRight(40, y, 400, 32, details);
}

void layout::drawButtons(ST7796S::MSP4021& tft, bool canAdd, bool hasEntries, bool deleting,
                         bool hasPrevious, bool hasNext) {
    tft.rectFill(24, BUTTON_Y, 432, BUTTON_H, tft.rgb(17, 26, 38));
    if (canAdd) { drawButton(tft, ADD_X, ADD_W, "Add"); }
    if (hasEntries) { drawButton(tft, REMOVE_X, REMOVE_W, deleting ? "Cancel" : "Delete"); }
    if (hasPrevious) { drawButton(tft, PREVIOUS_X, NAV_W, "<"); }
    if (hasNext) { drawButton(tft, NEXT_X, NAV_W, ">"); }
}
