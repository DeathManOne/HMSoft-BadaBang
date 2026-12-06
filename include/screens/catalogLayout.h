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

#include <cstddef>
#include <string>

namespace ST7796S { class MSP4021; }

/** @brief Shared drawing and pagination for TFT lists and results. */
namespace screens::catalogLayout {
    /** @brief Maximum number of rows per page. */
    constexpr std::size_t ROWS = 4;
    constexpr int BUTTON_Y = 246;
    constexpr int BUTTON_H = 50;
    constexpr int ADD_X = 24;
    constexpr int ADD_W = 136;
    constexpr int REMOVE_X = 172;
    constexpr int REMOVE_W = 136;
    constexpr int PREVIOUS_X = 360;
    constexpr int NEXT_X = 412;
    constexpr int NAV_W = 44;
    constexpr int ROW_Y = 84;
    constexpr int ROW_H = 34;

    constexpr int RESULT_ROW_Y = 110;
    constexpr int RESULT_ROW_HEIGHT = 28;

    constexpr int rowY(std::size_t row, int firstRowY = ROW_Y, int rowHeight = ROW_H) {
        return firstRowY + static_cast<int>(row) * rowHeight;
    }

    std::size_t rowAt(int x, int y, int firstRowY = ROW_Y, int rowHeight = ROW_H);

    constexpr bool hasPreviousPage(std::size_t page) {
        return page > 0;
    }

    constexpr bool hasNextPage(std::size_t page, std::size_t count) {
        return (page + 1) * ROWS < count;
    }

    bool changePageAt(int x, std::size_t& page, std::size_t count);

    constexpr bool isBottomButtonRow(int y) {
        return y >= BUTTON_Y && y < BUTTON_Y + BUTTON_H;
    }

    void drawBottomButton(ST7796S::MSP4021& tft, int x, int width, const char* text);

    void fitText(ST7796S::MSP4021& tft, std::string& text, int width);

    /**
     * @brief Draws the screen background, header and empty list area.
     * @param tft Display used to render the screen.
     * @param title Screen title.
     * @param prompt Optional text below the title, or nullptr to omit it.
     * @param navigationLabel Label for the top-right button.
     */
    void drawFrame(ST7796S::MSP4021& tft, const char* title, const char* prompt, const char* navigationLabel);

    /**
     * @brief Replaces the text below the title.
     * @param tft Display used to render the screen.
     * @param prompt Text to display, or nullptr to clear the area.
     */
    void drawPrompt(ST7796S::MSP4021& tft, const char* prompt);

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
     * @param hasEntries Whether to show the Delete or Cancel button.
     * @param deleting Whether to label the removal control Cancel instead of Delete.
     * @param hasPrevious Whether to show the previous-page button.
     * @param hasNext Whether to show the next-page button.
     */
    void drawButtons(ST7796S::MSP4021& tft, bool canAdd, bool hasEntries, bool deleting,
                     bool hasPrevious, bool hasNext);
}
