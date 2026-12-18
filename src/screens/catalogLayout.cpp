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
#include "utilities/duration.h"
#include "utilities/text.h"

#include <MSP4021.h>
#include <algorithm>
#include <cstdio>
#include <utility>
#include <fonts/DejaVuSans_16.h>

namespace layout = screens::catalogLayout;

namespace {
    using layout::LIST_X;
    using layout::LIST_WIDTH;
    constexpr screens::menuGrid::Cell PROMPT{LIST_X, 60, LIST_WIDTH, 17};
    constexpr int LIST_TOP = PROMPT.y + PROMPT.height;
    constexpr int ROW_COLUMN_GAP = 10;
    constexpr int NAV_WIDTH = 44;
    constexpr int NAV_GAP = 8;
    constexpr auto REMOVE_BUTTON = layout::SECOND_ACTION_BUTTON;
    constexpr screens::menuGrid::Cell NEXT_PAGE{LIST_X + LIST_WIDTH - NAV_WIDTH, layout::BUTTON_Y,
                                                NAV_WIDTH, layout::BUTTON_H};
    constexpr screens::menuGrid::Cell PREVIOUS_PAGE{NEXT_PAGE.x - NAV_GAP - NAV_WIDTH, NEXT_PAGE.y,
                                                    NAV_WIDTH, NEXT_PAGE.height};

    bool hasPreviousPage(std::size_t page) {
        return page > 0;
    }

    bool hasNextPage(std::size_t page, std::size_t count) {
        return layout::firstEntryIndex(page + 1) < count;
    }

    void drawPrompt(ST7796S::MSP4021& tft, const char* prompt) {
        tft.rectFill(PROMPT.x, PROMPT.y, PROMPT.width, PROMPT.height, screens::palette::background(tft));
        if (prompt) { layout::drawFittedText(tft, PROMPT, prompt); }
    }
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

void layout::refreshCatalogFrame(ST7796S::MSP4021& tft, const char* title, const char* prompt,
                                 bool fullRedraw, bool listChanged, bool promptChanged) {
    if (fullRedraw) {
        drawFrame(tft, title, prompt, "Home");
        return;
    }
    if (listChanged) { clearList(tft); }
    if (promptChanged) { drawPrompt(tft, prompt); }
}

void layout::clearList(ST7796S::MSP4021& tft) {
    tft.rectFill(LIST_X, LIST_TOP, LIST_WIDTH, LIST_BOTTOM - LIST_TOP, screens::palette::tile(tft));
}

void layout::clearResultRows(ST7796S::MSP4021& tft) {
    tft.rectFill(LIST_X, RESULT_ROW_Y, LIST_WIDTH, LIST_BOTTOM - RESULT_ROW_Y, screens::palette::tile(tft));
}

std::size_t layout::visibleRows(std::size_t first, std::size_t count) {
    return first < count ? std::min(ROWS, count - first) : 0;
}

std::size_t layout::entryAt(int x, int y, std::size_t page, std::size_t count, int firstRowY, int rowHeight) {
    if (x < LIST_X || x >= LIST_X + LIST_WIDTH ||
        y < firstRowY || y >= rowY(ROWS, firstRowY, rowHeight)) {
        return count;
    }
    const auto row = static_cast<std::size_t>((y - firstRowY) / rowHeight);
    const auto first = firstEntryIndex(page);
    return row < visibleRows(first, count) ? first + row : count;
}

bool layout::changeCatalogAt(int x, int y, std::size_t& page, std::size_t count, bool& deleting) {
    if (count != 0 && REMOVE_BUTTON.contains(x, y)) {
        deleting = !deleting;
        return true;
    }
    return changePageAt(x, y, page, count);
}

bool layout::changePageAt(int x, int y, std::size_t& page, std::size_t count) {
    if (PREVIOUS_PAGE.contains(x, y) && hasPreviousPage(page)) {
        --page;
        return true;
    }
    if (NEXT_PAGE.contains(x, y) && hasNextPage(page, count)) {
        ++page;
        return true;
    }
    return false;
}

void layout::drawNavigation(ST7796S::MSP4021& tft, std::size_t page, std::size_t count) {
    const auto tile = screens::palette::tile(tft);
    menuGrid::drawOptionalButton(tft, PREVIOUS_PAGE, tile, hasPreviousPage(page) ? "<" : nullptr);
    menuGrid::drawOptionalButton(tft, NEXT_PAGE, tile, hasNextPage(page, count) ? ">" : nullptr);
}

void layout::fitText(ST7796S::MSP4021& tft, std::string& text, int width) {
    while (!text.empty() && tft.textWidth(text.c_str()) > width) {
        text.resize(utilities::text::utf8PrefixSize(text, text.size() - 1));
    }
}

void layout::drawFittedText(ST7796S::MSP4021& tft, const menuGrid::Cell& area, std::string text) {
    fitText(tft, text, area.width);
    if (!text.empty()) {
        tft.textCenterLeft(area.x, area.y, area.width, area.height, text.c_str());
    }
}

void layout::formatCount(char* buffer, std::size_t size, uint64_t count, const char* unit, bool available) {
    if (!available) {
        std::snprintf(buffer, size, "-- %ss", unit);
        return;
    }
    std::snprintf(buffer, size, "%llu %s%s", static_cast<unsigned long long>(count), unit, count == 1 ? "" : "s");
}

std::string layout::playerLabel(std::string name, unsigned position, unsigned count) {
    if (count > 1 && !name.empty()) {
        char prefix[36];
        std::snprintf(prefix, sizeof(prefix), "Player %u/%u: ", position, count);
        name.insert(0, prefix);
    }
    return name;
}

std::string layout::weaponLabel(const std::string& name, const char* emptyLabel) {
    return name.empty() ? std::string(emptyLabel) : "Weapon: " + name;
}

void layout::drawTimeHeading(ST7796S::MSP4021& tft, int right, const char* label, int width) {
    tft.textCenterRight(right - width, RESULT_HEADING_Y, width, RESULT_HEADING_HEIGHT, label);
}

void layout::drawTimeColumn(ST7796S::MSP4021& tft, int right, int y, uint64_t ms, bool available) {
    char text[32];
    const char* value = utilities::duration::formatIfAvailable(text, sizeof(text), ms, available, false);
    tft.textCenterRight(right - TIME_COLUMN_WIDTH, y, TIME_COLUMN_WIDTH, RESULT_ROW_TEXT_HEIGHT, value);
}

void layout::drawTimeSummary(ST7796S::MSP4021& tft, uint64_t ms, const char* prefix) {
    char text[48];
    utilities::duration::format(text, sizeof(text), ms, prefix);
    const auto& footer = ACTION_FOOTER;
    tft.textCenterLeft(footer.x, footer.y, footer.width, footer.height, text);
}

void layout::drawEmptyListMessage(ST7796S::MSP4021& tft, const char* message) {
    tft.textCenterLeft(LIST_TEXT_X, 90, LIST_TEXT_WIDTH, 36, message);
}

void layout::drawRow(ST7796S::MSP4021& tft, std::size_t row, std::string name, const char* details) {
    const int nameWidth = LIST_TEXT_WIDTH - ROW_COLUMN_GAP - tft.textWidth(details);
    const menuGrid::Cell textArea{LIST_TEXT_X, rowY(row), LIST_TEXT_WIDTH, 32};
    drawFittedText(tft, {textArea.x, textArea.y, nameWidth, textArea.height}, std::move(name));
    tft.textCenterRight(textArea.x, textArea.y, textArea.width, textArea.height, details);
}

void layout::drawButtons(ST7796S::MSP4021& tft, bool canAdd, bool deleting, std::size_t page, std::size_t count) {
    const auto tile = screens::palette::tile(tft);
    menuGrid::drawOptionalButton(tft, ADD_BUTTON, tile, canAdd ? "Add" : nullptr);
    const char* removeLabel = deleting ? "Cancel" : "Delete";
    menuGrid::drawOptionalButton(tft, REMOVE_BUTTON, tile, count != 0 ? removeLabel : nullptr);
    drawNavigation(tft, page, count);
}
