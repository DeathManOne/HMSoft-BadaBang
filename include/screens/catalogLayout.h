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
    constexpr std::size_t ROWS      = 4;
    constexpr int BUTTON_Y          = menuGrid::BOTTOM_ACTION.y;      /**< Top edge of the action buttons in pixels. */
    constexpr int BUTTON_H          = menuGrid::BOTTOM_ACTION.height; /**< Action button height in pixels. */
    constexpr int ACTION_BUTTON_GAP = 12;                             /**< Horizontal gap between action buttons in pixels. */

    /** @brief Bounds of the first catalogue action button. */
    constexpr menuGrid::Cell FIRST_ACTION_BUTTON{menuGrid::BOTTOM_ACTION.x, BUTTON_Y, 136, BUTTON_H};

    /** @brief Bounds of the second catalogue action button. */
    constexpr menuGrid::Cell SECOND_ACTION_BUTTON{
        FIRST_ACTION_BUTTON.x + FIRST_ACTION_BUTTON.width + ACTION_BUTTON_GAP,
        FIRST_ACTION_BUTTON.y, FIRST_ACTION_BUTTON.width, FIRST_ACTION_BUTTON.height
    };

    constexpr auto ADD_BUTTON = FIRST_ACTION_BUTTON; /**< Bounds of the Add button. */
    constexpr int ROW_Y       = 84;                  /**< Top edge of the first catalogue row in pixels. */
    constexpr int ROW_H       = 34;                  /**< Catalogue row height in pixels. */

    constexpr int RESULT_HEADING_Y       = 79;                                 /**< Top edge of result headings in pixels. */
    constexpr int RESULT_HEADING_HEIGHT  = 28;                                 /**< Height of result headings in pixels. */
    constexpr int RESULT_HEADING_GAP     = 3;                                  /**< Vertical gap below result headings in pixels. */
    constexpr int RESULT_ROW_Y           = RESULT_HEADING_Y + RESULT_HEADING_HEIGHT + RESULT_HEADING_GAP; /**< First result row top edge. */
    constexpr int RESULT_ROW_HEIGHT      = 28;                                 /**< Result row height in pixels. */
    constexpr int RESULT_ROW_TEXT_HEIGHT = RESULT_ROW_HEIGHT - 1;              /**< Height available for result row text. */
    constexpr int TIME_COLUMN_WIDTH      = 108;                                /**< Default time column width in pixels. */
    constexpr int LIST_X                 = menuGrid::BOTTOM_ACTION.x;          /**< Left edge of the list in pixels. */
    constexpr int LIST_WIDTH             = menuGrid::BOTTOM_ACTION.width;      /**< List width in pixels. */
    constexpr int LIST_TEXT_PADDING      = 16;                                 /**< Horizontal padding inside the list. */
    constexpr int LIST_TEXT_X            = LIST_X + LIST_TEXT_PADDING;         /**< Left edge of the text area. */
    constexpr int LIST_TEXT_WIDTH        = LIST_WIDTH - 2 * LIST_TEXT_PADDING; /**< Width of the padded text area. */
    constexpr int LIST_TEXT_RIGHT        = LIST_TEXT_X + LIST_TEXT_WIDTH;      /**< Right edge of the text area. */
    constexpr int LIST_BOTTOM            = 227;                                /**< Exclusive bottom edge of the list in pixels. */
    constexpr int ACTION_FOOTER_GAP      = 2;                                  /**< Vertical gap below the action buttons. */

    /** @brief Bounds of the message area below the action buttons. */
    constexpr menuGrid::Cell ACTION_FOOTER{LIST_X, BUTTON_Y + BUTTON_H + ACTION_FOOTER_GAP, LIST_WIDTH, 22};

    /**
     * @param page Zero-based page index.
     * @return The zero-based index of the first entry on the given zero-based page.
     */
    constexpr std::size_t firstEntryIndex(std::size_t page) {
        return page * ROWS;
    }

    /**
     * @param row Zero-based row within the page.
     * @param firstRowY Top edge of the first row in pixels.
     * @param rowHeight Vertical distance between row tops in pixels.
     * @return Top edge of the specified row in pixels.
     */
    constexpr int rowY(std::size_t row, int firstRowY = ROW_Y, int rowHeight = ROW_H) {
        return firstRowY + static_cast<int>(row) * rowHeight;
    }

    /**
     * @param first Zero-based index of the first entry on the page.
     * @param count Total number of entries.
     * @return Number of populated rows on the page, capped at ROWS.
     */
    std::size_t visibleRows(std::size_t first, std::size_t count);

    /**
     * @param x Horizontal touch coordinate in pixels.
     * @param y Vertical touch coordinate in pixels.
     * @param page Zero-based index of the current page.
     * @param count Total number of entries.
     * @param firstRowY Top edge of the first row in pixels.
     * @param rowHeight Height of a row in pixels.
     * @return Zero-based entry index at the touch position, or count if no populated row was touched.
     */
    std::size_t entryAt(int x, int y, std::size_t page, std::size_t count, int firstRowY = ROW_Y, int rowHeight = ROW_H);

    /**
     * @brief Draws a message in place of catalogue rows.
     * @param tft Display used to draw the message.
     * @param message Null-terminated text to display.
     */
    void drawEmptyListMessage(ST7796S::MSP4021& tft, const char* message);

    /**
     * @param x Horizontal touch coordinate in pixels.
     * @param y Vertical touch coordinate in pixels.
     * @param page Current zero-based page, updated when navigation succeeds.
     * @param count Total number of entries.
     * @return True when an available pagination control changed the page.
     */
    bool changePageAt(int x, int y, std::size_t& page, std::size_t count);

    /**
     * @param x Horizontal touch coordinate in pixels.
     * @param y Vertical touch coordinate in pixels.
     * @param page Current zero-based page, updated by pagination.
     * @param count Total number of entries.
     * @param deleting Removal mode, toggled when the removal control is available and pressed.
     * @return True when the page or removal mode changed.
     */
    bool changeCatalogAt(int x, int y, std::size_t& page, std::size_t count, bool& deleting);

    /**
     * @brief Shortens UTF-8 text in place at character boundaries to fit the width in pixels with the current font.
     * @param tft Display whose current font is used to measure the text.
     * @param text UTF-8 text to shorten in place.
     * @param width Available width in pixels.
     */
    void fitText(ST7796S::MSP4021& tft, std::string& text, int width);

    /**
     * @brief Draws a shortened copy of the text, left-aligned and vertically centered within the given area.
     * @param tft Display used to render the text.
     * @param area Text bounds in pixels.
     * @param text UTF-8 text to display.
     */
    void drawFittedText(ST7796S::MSP4021& tft, const menuGrid::Cell& area, std::string text);

    /**
     * @param buffer Destination for the formatted count.
     * @param size Buffer capacity in bytes, including the null terminator.
     * @param count Count to display when available.
     * @param unit Singular unit label. The formatter appends s for plural values.
     * @param available Whether to display the count instead of a placeholder.
     */
    void formatCount(char* buffer, std::size_t size, uint64_t count, const char* unit, bool available = true);

    /**
     * @param name Player display name.
     * @param position One-based position in the turn order.
     * @param count Number of players in the game.
     * @return The player name with a turn-position prefix when the name is present and the game has multiple players.
     */
    std::string playerLabel(std::string name, unsigned position, unsigned count);

    /**
     * @param name Selected weapon name, or an empty string.
     * @param emptyLabel Label to use when no weapon is selected.
     * @return The weapon name with its label prefix, or emptyLabel when no weapon is selected.
     */
    std::string weaponLabel(const std::string& name, const char* emptyLabel = "");

    /**
     * @brief Right-aligns a duration in seconds within a results column, or draws a placeholder when unavailable.
     * @param tft Display used to render the duration.
     * @param right Right edge of the column in pixels.
     * @param y Top edge of the row in pixels.
     * @param ms Duration in milliseconds.
     * @param available Whether the duration is available.
     */
    void drawTimeColumn(ST7796S::MSP4021& tft, int right, int y, uint64_t ms, bool available = true);

    /**
     * @brief Right-aligns a heading above a results column of the specified width in pixels.
     * @param tft Display used to render the heading.
     * @param right Right edge of the column in pixels.
     * @param label Null-terminated heading.
     * @param width Heading width in pixels.
     */
    void drawTimeHeading(ST7796S::MSP4021& tft, int right, const char* label, int width = TIME_COLUMN_WIDTH);

    /**
     * @brief Draws the prefix followed by the duration in seconds in the footer. The input duration is in milliseconds.
     * @param tft Display used to draw the footer.
     * @param ms Duration in milliseconds.
     * @param prefix Null-terminated text preceding the duration.
     */
    void drawTimeSummary(ST7796S::MSP4021& tft, uint64_t ms, const char* prefix);

    /**
     * @brief Redraws the catalogue frame or refreshes only the list area and prompt flagged as changed.
     * @param tft Display used to render the frame.
     * @param title Screen title used for a full redraw.
     * @param prompt Optional prompt text, or nullptr.
     * @param fullRedraw Whether to repaint the frame.
     * @param listChanged Whether to clear the list area during a partial redraw.
     * @param promptChanged Whether to refresh the prompt during a partial redraw.
     */
    void refreshCatalogFrame(ST7796S::MSP4021& tft, const char* title, const char* prompt, bool fullRedraw, bool listChanged, bool promptChanged);

    /**
     * @brief Draws the screen background, header and empty list area.
     * @param tft Display used to render the screen.
     * @param title Screen title.
     * @param prompt Optional text below the title, or nullptr to omit it.
     * @param navigationLabel Label for the top-right button.
     */
    void drawFrame(ST7796S::MSP4021& tft, const char* title, const char* prompt, const char* navigationLabel);

    /**
     * @brief Clears the entire list area on the display.
     * @param tft Display whose list area is cleared.
     */
    void clearList(ST7796S::MSP4021& tft);

    /**
     * @brief Clears the result rows below the column headings.
     * @param tft Display whose result rows are cleared.
     */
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
