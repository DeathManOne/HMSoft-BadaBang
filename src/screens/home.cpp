/*
 * src/screens/home.cpp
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

#include "screens/home.h"
#include "screens/headerButton.h"
#include "screens/menuGrid.h"

#include <MSP4021.h>
#include <fonts/DejaVuSans_16.h>
#include <fonts/DejaVuSans_Bold_24.h>

namespace {
    using namespace screens::menuGrid;

    void drawButton(ST7796S::MSP4021& tft, const Cell& cell, uint16_t color, const char* text) {
        tft.rectFill(cell.x, cell.y, cell.width, cell.height, color);
        tft.textCenter(cell.x, cell.y, cell.width, cell.height, text);
    }
}

void screens::Home::draw(ST7796S::MSP4021& tft, bool connected, bool touchReady, bool autoConnectPending,
                         bool targetSignal, bool fullRedraw) {
    const uint16_t background = tft.rgb(17, 26, 38);
    const uint16_t tile = tft.rgb(40, 54, 72);
    const uint16_t accent = tft.rgb(0, 112, 99);
    tft.setTextColor(tft.rgb(245, 248, 252));
    if (fullRedraw) {
        tft.fillScreen(background);
        tft.setFont(ST7796S::DejaVuSans_Bold_24);
        tft.textCenterLeft(24, 20, 260, 40, "HMSoft");
    }

    tft.setFont(ST7796S::DejaVuSans_16);
    if (fullRedraw || touchReady != previousTouchReady) {
        drawButton(tft, TOP_LEFT, tile, "Players and stats");
        drawButton(tft, TOP_RIGHT, tile, "Weapons");
        drawButton(tft, BOTTOM_LEFT, touchReady ? accent : tile,
                   touchReady ? "Play" : "Retrying calibration");
        tft.rectFill(headerButton::X, headerButton::Y, headerButton::WIDTH, headerButton::HEIGHT,
                     touchReady ? tile : background);
        if (touchReady) {
            tft.textCenter(headerButton::X, headerButton::Y, headerButton::WIDTH, headerButton::HEIGHT, "Settings");
        }
    }
    if (fullRedraw || touchReady != previousTouchReady || connected != previousConnected ||
        autoConnectPending != previousAutoConnectPending) {
        const char* label = connected ? "Disconnect Bluetooth" : autoConnectPending ? "Connecting..." : "Connect Bluetooth";
        drawButton(tft, BOTTOM_RIGHT, tile, label);
    }
    if (fullRedraw || connected != previousConnected || targetSignal != previousTargetSignal) {
        tft.rectFill(24, 66, 432, 26, background);
        if (connected) {
            tft.textCenterLeft(24, 66, 432, 26, targetSignal ? "Target signal received" : "Waiting for a target signal");
        }
    }
    previousConnected = connected;
    previousTouchReady = touchReady;
    previousAutoConnectPending = autoConnectPending;
    previousTargetSignal = targetSignal;
}

screens::Home::Action screens::Home::handleTouch(int x, int y, bool connected) const {
    if (headerButton::contains(x, y)) {
        return Action::Settings;
    }
    if (TOP_LEFT.contains(x, y)) { return Action::Players; }
    if (TOP_RIGHT.contains(x, y)) { return Action::Weapons; }
    if (BOTTOM_LEFT.contains(x, y)) { return Action::Play; }
    if (BOTTOM_RIGHT.contains(x, y)) {
        return connected ? Action::Disconnect : Action::Connect;
    }
    return Action::None;
}
