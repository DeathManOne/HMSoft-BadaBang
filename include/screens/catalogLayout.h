/*
 * include/screens/catalogLayout.h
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

#pragma once

#include "screens/menuGrid.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace ST7796S { class MSP4021; }

/** @brief Shared drawing and pagination for TFT lists and results. */
namespace screens::catalogLayout {
    /** @brief Maximum number of rows per page. */
    constexpr std::size_t ROWS = 4;
    constexpr int BUTTON_Y = menuGrid::BOTTOM_ACTION.y;
    constexpr int BUTTON_H = menuGrid::BOTTOM_ACTION.height;
    constexpr int ACTION_BUTTON_GAP = 12;
    constexpr menuGrid::Cell FIRST_ACTION_BUTTON{menuGrid::BOTTOM_ACTION.x, BUTTON_Y, 136, BUTTON_H};
    constexpr menuGrid::Cell SECOND_ACTION_BUTTON{
        FIRST_ACTION_BUTTON.x + FIRST_ACTION_BUTTON.width + ACTION_BUTTON_GAP,
        FIRST_ACTION_BUTTON.y, FIRST_ACTION_BUTTON.width, FIRST_ACTION_BUTTON.height
    };
    constexpr auto ADD_BUTTON = FIRST_ACTION_BUTTON;
    constexpr int ROW_Y = 84;
    constexpr int ROW_H = 34;

    constexpr int RESULT_HEADING_Y = 79;
    constexpr int RESULT_HEADING_HEIGHT = 28;
    constexpr int RESULT_HEADING_GAP = 3;
    constexpr int RESULT_ROW_Y = RESULT_HEADING_Y + RESULT_HEADING_HEIGHT + RESULT_HEADING_GAP;
    constexpr int RESULT_ROW_HEIGHT = 28;
    constexpr int RESULT_ROW_TEXT_HEIGHT = RESULT_ROW_HEIGHT - 1;
    constexpr int TIME_COLUMN_WIDTH = 108;
    constexpr int LIST_X = menuGrid::BOTTOM_ACTION.x;
    constexpr int LIST_WIDTH = menuGrid::BOTTOM_ACTION.width;
    constexpr int LIST_TEXT_PADDING = 16;
    constexpr int LIST_TEXT_X = LIST_X + LIST_TEXT_PADDING;
    constexpr int LIST_TEXT_WIDTH = LIST_WIDTH - 2 * LIST_TEXT_PADDING;
    constexpr int LIST_TEXT_RIGHT = LIST_TEXT_X + LIST_TEXT_WIDTH;
    constexpr int LIST_BOTTOM = 227;
    constexpr int ACTION_FOOTER_GAP = 2;
    constexpr menuGrid::Cell ACTION_FOOTER{LIST_X, BUTTON_Y + BUTTON_H + ACTION_FOOTER_GAP, LIST_WIDTH, 22};

    constexpr std::size_t firstEntryIndex(std::size_t page) {
        return page * ROWS;
    }

    constexpr int rowY(std::size_t row, int firstRowY = ROW_Y, int rowHeight = ROW_H) {
        return firstRowY + static_cast<int>(row) * rowHeight;
    }

    std::size_t visibleRows(std::size_t first, std::size_t count);
    std::size_t entryAt(int x, int y, std::size_t page, std::size_t count,
                        int firstRowY = ROW_Y, int rowHeight = ROW_H);
    void drawEmptyListMessage(ST7796S::MSP4021& tft, const char* message);

    bool changePageAt(int x, int y, std::size_t& page, std::size_t count);
    bool changeCatalogAt(int x, int y, std::size_t& page, std::size_t count, bool& deleting);

    void fitText(ST7796S::MSP4021& tft, std::string& text, int width);
    void drawFittedText(ST7796S::MSP4021& tft, const menuGrid::Cell& area, std::string text);
    void formatCount(char* buffer, std::size_t size, uint64_t count, const char* unit, bool available = true);
    std::string playerLabel(std::string name, unsigned position, unsigned count);
    std::string weaponLabel(const std::string& name, const char* emptyLabel = "");
    void drawTimeColumn(ST7796S::MSP4021& tft, int right, int y, uint64_t ms, bool available = true);
    void drawTimeHeading(ST7796S::MSP4021& tft, int right, const char* label, int width = TIME_COLUMN_WIDTH);
    void drawTimeSummary(ST7796S::MSP4021& tft, uint64_t ms, const char* prefix);
    void refreshCatalogFrame(ST7796S::MSP4021& tft, const char* title, const char* prompt,
                             bool fullRedraw, bool listChanged, bool promptChanged);

    /**
     * @brief Draws the screen background, header and empty list area.
     * @param tft Display used to render the screen.
     * @param title Screen title.
     * @param prompt Optional text below the title, or nullptr to omit it.
     * @param navigationLabel Label for the top-right button.
     */
    void drawFrame(ST7796S::MSP4021& tft, const char* title, const char* prompt, const char* navigationLabel);

    /** @brief Clears the entire list area on the display. */
    void clearList(ST7796S::MSP4021& tft);

    /** @brief Clears the result rows below the column headings. */
    void clearResultRows(ST7796S::MSP4021& tft);

    /**
     * @brief Refreshes the pagination buttons for the current page.
     * @param tft Display used to render the screen.
     * @param page Zero-based index of the current page.
     * @param count Total number of entries across all pages.
     */
    void drawNavigation(ST7796S::MSP4021& tft, std::size_t page, std::size_t count);

    /**
     * @brief Draws a list row, shortening the name to leave room for the details.
     * @param tft Display used to render the screen.
     * @param row Zero-based row index on the current page.
     * @param name Entry name displayed on the left.
     * @param details Text displayed on the right.
     */
    void drawRow(ST7796S::MSP4021& tft, std::size_t row, std::string name, const char* details);

    /**
     * @brief Refreshes the catalogue's management and pagination buttons.
     * @param tft Display used to render the screen.
     * @param canAdd Whether to show Add.
     * @param deleting Whether to label the removal control Cancel instead of Delete.
     * @param page Zero-based index of the current page.
     * @param count Total number of catalogue entries.
     */
    void drawButtons(ST7796S::MSP4021& tft, bool canAdd, bool deleting, std::size_t page, std::size_t count);
}
