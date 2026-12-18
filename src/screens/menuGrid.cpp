/*
 * src/screens/menuGrid.cpp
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

#include "screens/menuGrid.h"
#include "screens/headerButton.h"
#include "screens/palette.h"

#include <MSP4021.h>
#include <fonts/DejaVuSans_Bold_24.h>

void screens::menuGrid::drawTitle(ST7796S::MSP4021& tft, const char* title) {
    tft.setFont(ST7796S::DejaVuSans_Bold_24);
    tft.textCenterLeft(BOTTOM_ACTION.x, headerButton::Y, 260, headerButton::HEIGHT, title);
}

void screens::menuGrid::drawButton(ST7796S::MSP4021& tft, const Cell& cell, uint16_t color, const char* text) {
    tft.rectFill(cell.x, cell.y, cell.width, cell.height, color);
    tft.textCenter(cell.x, cell.y, cell.width, cell.height, text);
}

void screens::menuGrid::drawOptionalButton(ST7796S::MSP4021& tft, const Cell& cell, uint16_t color,
                                           const char* text) {
    if (text) { drawButton(tft, cell, color, text); }
    else { tft.rectFill(cell.x, cell.y, cell.width, cell.height, screens::palette::background(tft)); }
}
