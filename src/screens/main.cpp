/*
 * src/screens/main.cpp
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

#include "screens/main.h"
#include "screens/headerButton.h"

#include <MSP4021.h>
#include <fonts/DejaVuSans_16.h>
#include <fonts/DejaVuSans_Bold_24.h>
#include <cstdio>
#include <cstring>

namespace {
    constexpr int BUTTON_X = 24;
    constexpr int BUTTON_Y = 246;
    constexpr int BUTTON_WIDTH = 432;
    constexpr int BUTTON_HEIGHT = 50;
    constexpr int STATUS_X = 174;
    constexpr int STATUS_WIDTH = 110;
    constexpr int SUMMARY_Y = 298;
    constexpr int SUMMARY_HEIGHT = 22;

    void drawSummaryLabel(ST7796S::MSP4021& tft, int x, int width, std::string label) {
        while (!label.empty() && tft.textWidth(label.c_str()) > width - 7) {
            size_t end = label.size() - 1;
            while (end > 0 && (static_cast<unsigned char>(label[end]) & 0xC0U) == 0x80U) { --end; }
            label.resize(end);
        }
        if (!label.empty()) { tft.textCenter(x, SUMMARY_Y, width, SUMMARY_HEIGHT, label.c_str()); }
    }

    void drawDuration(ST7796S::MSP4021& tft, int y, uint16_t background,
                      bool available, unsigned long durationMs) {
        char value[24] = "--";
        if (available) {
            std::snprintf(value, sizeof(value), "%lu . %03lu sec",
                          durationMs / 1000UL, durationMs % 1000UL);
        }
        tft.rectFill(299, y, 157, 34, background);
        tft.textCenterRight(299, y, 157, 34, value);
    }
}

void screens::Main::draw(ST7796S::MSP4021& tft, const services::gameplay::Snapshot& gameDisplay, bool connected,
                         bool running, unsigned long liveElapsedMs, bool touchReady, bool targetSignal, const char* reconnectStatus,
                         bool fullRedraw) {
    const uint16_t background = tft.rgb(17, 26, 38);
    const uint16_t tile = tft.rgb(40, 54, 72);
    const uint16_t accent = tft.rgb(0, 112, 99);
    const uint16_t white = tft.rgb(245, 248, 252);
    tft.setTextColor(white);
    if (fullRedraw) {
        tft.fillScreen(background);
    }
    if (fullRedraw || gameDisplay.mode != previousState.mode || gameDisplay.round != previousState.round ||
        gameDisplay.roundCount != previousState.roundCount) {
        tft.rectFill(24, headerButton::Y, 144, headerButton::HEIGHT, background);
        const char* mode = services::gameplay::modeCode(gameDisplay.mode);
        char title[32];
        if (gameDisplay.roundCount > 1) {
            std::snprintf(title, sizeof(title), "Mode %s   %u/%u", mode, gameDisplay.round, gameDisplay.roundCount);
            tft.setFont(ST7796S::DejaVuSans_16);
        } else {
            std::snprintf(title, sizeof(title), "Mode %s", mode);
            tft.setFont(ST7796S::DejaVuSans_Bold_24);
        }
        tft.textCenterLeft(24, headerButton::Y, 144, headerButton::HEIGHT, title);
    }
    tft.setFont(ST7796S::DejaVuSans_16);
    if (fullRedraw) {
        tft.textCenterLeft(24, 168, 275, 34, "Distinct-target interval");
        tft.textCenterLeft(24, 202, 275, 34, "Total time");
    }
    if (fullRedraw || gameDisplay.intervalsTruncated != previousState.intervalsTruncated ||
        gameDisplay.bleDataLost != previousState.bleDataLost) {
        tft.rectFill(24, 134, 275, 34, background);
        const char* label = gameDisplay.bleDataLost ? "Latest interval (BLE interrupted)"
            : gameDisplay.intervalsTruncated ? "Latest interval (history limited)" : "Latest interval";
        tft.textCenterLeft(24, 134, 275, 34, label);
    }
    const bool showResults = gameDisplay.gameComplete() && touchReady && !running;
    if (fullRedraw || showResults != previousShowResults ||
        (!showResults && (connected != previousConnected || targetSignal != previousTargetSignal))) {
        tft.rectFill(STATUS_X, headerButton::Y, STATUS_WIDTH, headerButton::HEIGHT, showResults ? accent : background);
        const char* status = !connected ? "No BLE link" : targetSignal ? "Hit received" : "Awaiting hit";
        tft.textCenter(STATUS_X, headerButton::Y, STATUS_WIDTH, headerButton::HEIGHT,
                       showResults ? "Results" : status);
    }
    if (fullRedraw || running != previousRunning) {
        tft.rectFill(headerButton::X, headerButton::Y, headerButton::WIDTH, headerButton::HEIGHT, tile);
        tft.textCenter(headerButton::X, headerButton::Y, headerButton::WIDTH, headerButton::HEIGHT,
                       running ? "Cancel game" : "Home");
    }

    const unsigned nextTarget = running && gameDisplay.mode == services::gameplay::Mode::Ordered &&
        gameDisplay.count < COUNT_TARGET ? 1U << gameDisplay.count : 0U;
    const unsigned previousNextTarget = previousRunning && previousState.mode == services::gameplay::Mode::Ordered &&
        previousState.count < COUNT_TARGET ? 1U << previousState.count : 0U;
    const unsigned changedTargets =
        (gameDisplay.touchedMask ^ previousState.touchedMask) | (nextTarget ^ previousNextTarget);
    for (int target = 0; target < COUNT_TARGET; ++target) {
        const unsigned bit = 1U << target;
        if (!fullRedraw && (changedTargets & bit) == 0) { continue; }
        const int x = 24 + target * 110;
        const bool touched = (gameDisplay.touchedMask & bit) != 0;
        const char label[] = {static_cast<char>('1' + target), '\0'};
        const uint16_t color = touched ? accent : (nextTarget & bit) ? tft.rgb(42, 84, 150) : tile;
        tft.rectFill(x, 62, 102, 62, color);
        tft.textCenter(x, 62, 102, 62, label);
    }

    if (fullRedraw || gameDisplay.hasInterval != previousState.hasInterval ||
        (gameDisplay.hasInterval && gameDisplay.intervalMs != previousState.intervalMs)) {
        drawDuration(tft, 134, background, gameDisplay.hasInterval, gameDisplay.intervalMs);
    }
    if (fullRedraw || gameDisplay.hasDistinctInterval != previousState.hasDistinctInterval ||
        (gameDisplay.hasDistinctInterval && gameDisplay.distinctMs != previousState.distinctMs)) {
        drawDuration(tft, 168, background, gameDisplay.hasDistinctInterval, gameDisplay.distinctMs);
    }
    const bool totalAvailable = running || gameDisplay.complete;
    const unsigned long totalMs = running ? liveElapsedMs : gameDisplay.totalMs;
    if (fullRedraw || totalAvailable != previousTotalAvailable ||
        (totalAvailable && totalMs != previousTotalMs)) {
        drawDuration(tft, 202, background, totalAvailable, totalMs);
    }

    const char* button = "Start";
    if (!touchReady)               { button = "Calibration required"; }
    else if (running && !connected) { button = reconnectStatus ? reconnectStatus : "Reconnect Bluetooth"; }
    else if (running)              { button = "Game in progress"; }
    else if (!connected)           { button = reconnectStatus ? reconnectStatus : "Scan for Bluetooth"; }
    else if (gameDisplay.complete) {
        if (gameDisplay.player < gameDisplay.playerCount) { button = "Next player"; }
        else { button = gameDisplay.round < gameDisplay.roundCount ? "Next round" : "Play again"; }
    }
    const bool actionEnabled = touchReady && (!running || !connected);
    if (fullRedraw || actionEnabled != previousActionEnabled || std::strcmp(button, previousAction) != 0) {
        tft.rectFill(BUTTON_X, BUTTON_Y, BUTTON_WIDTH, BUTTON_HEIGHT, actionEnabled ? accent : tile);
        tft.textCenter(BUTTON_X, BUTTON_Y, BUTTON_WIDTH, BUTTON_HEIGHT, button);
    }
    if (fullRedraw || gameDisplay.playerName != previousState.playerName ||
        gameDisplay.weaponName != previousState.weaponName ||
        gameDisplay.player != previousState.player || gameDisplay.playerCount != previousState.playerCount) {
        tft.rectFill(24, SUMMARY_Y, 432, SUMMARY_HEIGHT, background);
        std::string player = gameDisplay.playerName;
        if (gameDisplay.playerCount > 1 && !player.empty()) {
            char position[36];
            std::snprintf(position, sizeof(position), "Player %u/%u: ",
                          gameDisplay.player, gameDisplay.playerCount);
            player.insert(0, position);
        }
        if (gameDisplay.weaponName.empty()) {
            drawSummaryLabel(tft, 24, 432, player);
        } else if (player.empty()) {
            drawSummaryLabel(tft, 24, 432, "Weapon: " + gameDisplay.weaponName);
        } else {
            drawSummaryLabel(tft, 24, 210, player);
            drawSummaryLabel(tft, 246, 210, "Weapon: " + gameDisplay.weaponName);
        }
    }

    previousState = gameDisplay;
    previousTotalMs = totalMs;
    previousTotalAvailable = totalAvailable;
    previousConnected = connected;
    previousTargetSignal = targetSignal;
    previousRunning = running;
    previousAction = button;
    previousActionEnabled = actionEnabled;
    previousShowResults = showResults;
}

bool screens::Main::handleHomeTouch(int x, int y) const {
    return headerButton::contains(x, y);
}

bool screens::Main::handleResultsTouch(int x, int y) const {
    return x >= STATUS_X && x < STATUS_X + STATUS_WIDTH &&
           y >= headerButton::Y && y < headerButton::Y + headerButton::HEIGHT;
}

bool screens::Main::handleTouch(int x, int y) const {
    return x >= BUTTON_X && x < BUTTON_X + BUTTON_WIDTH &&
           y >= BUTTON_Y && y < BUTTON_Y + BUTTON_HEIGHT;
}
