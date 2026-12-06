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
#include "screens/palette.h"
#include "screens/headerButton.h"
#include "screens/menuGrid.h"

#include <MSP4021.h>
#include <fonts/DejaVuSans_16.h>

namespace layout = screens::catalogLayout;

namespace {
    constexpr int LIST_X = 24;
    constexpr int LIST_WIDTH = 432;

    void drawPageArrows(ST7796S::MSP4021& tft, bool hasPrevious, bool hasNext) {
        if (hasPrevious) { layout::drawBottomButton(tft, layout::PREVIOUS_X, layout::NAV_W, "<"); }
        if (hasNext) { layout::drawBottomButton(tft, layout::NEXT_X, layout::NAV_W, ">"); }
    }
}

void layout::drawBottomButton(ST7796S::MSP4021& tft, int x, int width, const char* text) {
    screens::menuGrid::drawButton(tft, {x, BUTTON_Y, width, BUTTON_H}, screens::palette::tile(tft), text);
}

void layout::drawFrame(ST7796S::MSP4021& tft, const char* title, const char* prompt, const char* navigationLabel) {
    tft.fillScreen(screens::palette::background(tft));
    tft.setTextColor(screens::palette::text(tft));
    screens::menuGrid::drawTitle(tft, title);
    tft.setFont(ST7796S::DejaVuSans_16);
    screens::headerButton::draw(tft, screens::palette::tile(tft), navigationLabel);
    if (prompt) { drawPrompt(tft, prompt); }
    clearList(tft);
}

void layout::drawPrompt(ST7796S::MSP4021& tft, const char* prompt) {
    tft.rectFill(24, 60, 432, 17, screens::palette::background(tft));
    if (prompt) { tft.textCenterLeft(24, 60, 432, 17, prompt); }
}

std::size_t layout::rowAt(int x, int y, int firstRowY, int rowHeight) {
    if (x < LIST_X || x >= LIST_X + LIST_WIDTH ||
        y < firstRowY || y >= rowY(ROWS, firstRowY, rowHeight)) {
        return ROWS;
    }
    return static_cast<std::size_t>((y - firstRowY) / rowHeight);
}

void layout::clearList(ST7796S::MSP4021& tft) {
    tft.rectFill(LIST_X, 77, LIST_WIDTH, 150, screens::palette::tile(tft));
}

void layout::clearResultRows(ST7796S::MSP4021& tft) {
    tft.rectFill(LIST_X, RESULT_ROW_Y, LIST_WIDTH, 117, screens::palette::tile(tft));
}

bool layout::changePageAt(int x, std::size_t& page, std::size_t count) {
    if (x >= PREVIOUS_X && x < PREVIOUS_X + NAV_W && hasPreviousPage(page)) {
        --page;
        return true;
    }
    if (x >= NEXT_X && x < NEXT_X + NAV_W && hasNextPage(page, count)) {
        ++page;
        return true;
    }
    return false;
}

void layout::drawNavigation(ST7796S::MSP4021& tft, std::size_t page, std::size_t count) {
    tft.rectFill(PREVIOUS_X, BUTTON_Y, NEXT_X + NAV_W - PREVIOUS_X, BUTTON_H, screens::palette::background(tft));
    drawPageArrows(tft, hasPreviousPage(page), hasNextPage(page, count));
}

void layout::fitText(ST7796S::MSP4021& tft, std::string& text, int width) {
    while (!text.empty() && tft.textWidth(text.c_str()) > width) {
        auto end = text.size() - 1;
        while (end > 0 && (static_cast<unsigned char>(text[end]) & 0xC0U) == 0x80U) { --end; }
        text.resize(end);
    }
}

void layout::drawRow(ST7796S::MSP4021& tft, std::size_t row, std::string name, const char* details) {
    const int nameWidth = 390 - tft.textWidth(details);
    fitText(tft, name, nameWidth);
    const int y = rowY(row);
    if (!name.empty()) { tft.textCenterLeft(40, y, nameWidth, 32, name.c_str()); }
    tft.textCenterRight(40, y, 400, 32, details);
}

void layout::drawButtons(ST7796S::MSP4021& tft, bool canAdd, bool hasEntries, bool deleting,
                         bool hasPrevious, bool hasNext) {
    tft.rectFill(24, BUTTON_Y, 432, BUTTON_H, screens::palette::background(tft));
    if (canAdd) { drawBottomButton(tft, ADD_X, ADD_W, "Add"); }
    if (hasEntries) { drawBottomButton(tft, REMOVE_X, REMOVE_W, deleting ? "Cancel" : "Delete"); }
    drawPageArrows(tft, hasPrevious, hasNext);
}
