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
#include "screens/palette.h"
#include "screens/catalogLayout.h"
#include "screens/headerButton.h"
#include "screens/menuGrid.h"
#include "utilities/duration.h"
#include "utilities/targetMask.h"

#include <MSP4021.h>
#include <fonts/DejaVuSans_16.h>
#include <fonts/DejaVuSans_Bold_24.h>
#include <cstdio>
#include <cstring>

namespace {
    constexpr screens::menuGrid::Cell STATUS_AREA{
        174, screens::headerButton::Y, 110, screens::headerButton::HEIGHT
    };
    constexpr auto SUMMARY_AREA = screens::catalogLayout::ACTION_FOOTER;
    constexpr int SUMMARY_GAP = 12;
    constexpr int SUMMARY_COLUMN_WIDTH = (SUMMARY_AREA.width - SUMMARY_GAP) / 2;

    void drawSummaryLabel(ST7796S::MSP4021& tft, int x, int width, std::string label) {
        screens::catalogLayout::fitText(tft, label, width - 7);
        if (!label.empty()) { tft.textCenter(x, SUMMARY_AREA.y, width, SUMMARY_AREA.height, label.c_str()); }
    }

    constexpr int DURATION_ROW_HEIGHT = 34;
    constexpr int DURATION_LABEL_X = screens::menuGrid::BOTTOM_ACTION.x;
    constexpr int DURATION_LABEL_WIDTH = 275;
    constexpr int DURATION_VALUE_X = DURATION_LABEL_X + DURATION_LABEL_WIDTH;
    constexpr int DURATION_VALUE_WIDTH = screens::menuGrid::BOTTOM_ACTION.width - DURATION_LABEL_WIDTH;
    constexpr int INTERVAL_Y = 134;
    constexpr int DISTINCT_INTERVAL_Y = INTERVAL_Y + DURATION_ROW_HEIGHT;
    constexpr int TOTAL_TIME_Y = DISTINCT_INTERVAL_Y + DURATION_ROW_HEIGHT;

    bool durationChanged(bool available, unsigned long milliseconds,
                         bool previousAvailable, unsigned long previousMilliseconds) {
        return available != previousAvailable || (available && milliseconds != previousMilliseconds);
    }

    void drawDuration(ST7796S::MSP4021& tft, int y, uint16_t background,
                      bool available, unsigned long durationMs) {
        char text[24];
        const char* value = utilities::duration::formatIfAvailable(text, sizeof(text), durationMs, available);
        const screens::menuGrid::Cell area{DURATION_VALUE_X, y, DURATION_VALUE_WIDTH, DURATION_ROW_HEIGHT};
        tft.rectFill(area.x, area.y, area.width, area.height, background);
        tft.textCenterRight(area.x, area.y, area.width, area.height, value);
    }
}

void screens::Main::draw(ST7796S::MSP4021& tft, const services::gameplay::Snapshot& gameDisplay, bool connected,
                         bool running, unsigned long liveElapsedMs, bool touchReady, bool targetSignal, const char* reconnectStatus,
                         bool setupNeedsRefresh, bool fullRedraw) {
    const uint16_t background = screens::palette::background(tft);
    const uint16_t tile = screens::palette::tile(tft);
    const uint16_t accent = screens::palette::accent(tft);
    const uint16_t white = screens::palette::text(tft);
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
        tft.textCenterLeft(DURATION_LABEL_X, DISTINCT_INTERVAL_Y, DURATION_LABEL_WIDTH,
                           DURATION_ROW_HEIGHT, "Distinct-target interval");
        tft.textCenterLeft(DURATION_LABEL_X, TOTAL_TIME_Y, DURATION_LABEL_WIDTH, DURATION_ROW_HEIGHT, "Total time");
    }
    if (fullRedraw || gameDisplay.intervalsTruncated != previousState.intervalsTruncated ||
        gameDisplay.bleDataLost != previousState.bleDataLost) {
        tft.rectFill(DURATION_LABEL_X, INTERVAL_Y, DURATION_LABEL_WIDTH, DURATION_ROW_HEIGHT, background);
        const char* label = gameDisplay.bleDataLost ? "Latest interval (BLE interrupted)"
            : gameDisplay.intervalsTruncated ? "Latest interval (history limited)" : "Latest interval";
        tft.textCenterLeft(DURATION_LABEL_X, INTERVAL_Y, DURATION_LABEL_WIDTH, DURATION_ROW_HEIGHT, label);
    }
    const bool showResults = gameDisplay.gameComplete() && touchReady && !running;
    if (fullRedraw || showResults != previousShowResults ||
        (!showResults && (connected != previousConnected || targetSignal != previousTargetSignal))) {
        tft.rectFill(STATUS_AREA.x, STATUS_AREA.y, STATUS_AREA.width, STATUS_AREA.height,
                     showResults ? accent : background);
        const char* status = !connected ? "No BLE link" : targetSignal ? "Hit received" : "Awaiting hit";
        tft.textCenter(STATUS_AREA.x, STATUS_AREA.y, STATUS_AREA.width, STATUS_AREA.height,
                       showResults ? "Results" : status);
    }
    if (fullRedraw || running != previousRunning) {
        headerButton::draw(tft, tile, running ? "Cancel game" : "Home");
    }

    const unsigned nextTarget = utilities::targetMask::bitForTarget(gameDisplay.nextTarget);
    const unsigned previousNextTarget = utilities::targetMask::bitForTarget(previousState.nextTarget);
    const unsigned changedTargets =
        (gameDisplay.touchedMask ^ previousState.touchedMask) | (nextTarget ^ previousNextTarget);
    for (int target = 0; target < COUNT_TARGET; ++target) {
        const int targetNumber = target + 1;
        const unsigned bit = utilities::targetMask::bitForTarget(targetNumber);
        if (!fullRedraw && (changedTargets & bit) == 0) { continue; }
        const bool touched = (gameDisplay.touchedMask & bit) != 0;
        const char label[] = {static_cast<char>('0' + targetNumber), '\0'};
        const uint16_t color = touched ? accent : (nextTarget & bit) ? tft.rgb(42, 84, 150) : tile;
        menuGrid::drawButton(tft, menuGrid::targetCell(target, 62), color, label);
    }

    if (fullRedraw || durationChanged(gameDisplay.hasInterval, gameDisplay.intervalMs,
                                      previousState.hasInterval, previousState.intervalMs)) {
        drawDuration(tft, INTERVAL_Y, background, gameDisplay.hasInterval, gameDisplay.intervalMs);
    }
    if (fullRedraw || durationChanged(gameDisplay.hasDistinctInterval, gameDisplay.distinctMs,
                                      previousState.hasDistinctInterval, previousState.distinctMs)) {
        drawDuration(tft, DISTINCT_INTERVAL_Y, background, gameDisplay.hasDistinctInterval, gameDisplay.distinctMs);
    }
    const bool totalAvailable = running || gameDisplay.complete;
    const unsigned long totalMs = running ? liveElapsedMs : gameDisplay.totalMs;
    if (fullRedraw || durationChanged(totalAvailable, totalMs, previousTotalAvailable, previousTotalMs)) {
        drawDuration(tft, TOTAL_TIME_Y, background, totalAvailable, totalMs);
    }

    const char* button = "Start";
    if (!touchReady)               { button = "Calibration required"; }
    else if (running && !connected) { button = reconnectStatus ? reconnectStatus : "Reconnect Bluetooth"; }
    else if (running)              { button = "Game in progress"; }
    else if (setupNeedsRefresh)    { button = "Game setup"; }
    else if (!connected)           { button = reconnectStatus ? reconnectStatus : "Scan for Bluetooth"; }
    else if (gameDisplay.complete) {
        if (gameDisplay.canAdvancePlayer()) { button = "Next player"; }
        else { button = gameDisplay.canAdvanceRound() ? "Next round" : "Play again"; }
    }
    const bool actionEnabled = touchReady && (!running || !connected);
    if (fullRedraw || actionEnabled != previousActionEnabled || std::strcmp(button, previousAction) != 0) {
        menuGrid::drawButton(tft, menuGrid::BOTTOM_ACTION, actionEnabled ? accent : tile, button);
    }
    if (fullRedraw || gameDisplay.playerName != previousState.playerName ||
        gameDisplay.weaponName != previousState.weaponName ||
        gameDisplay.player != previousState.player || gameDisplay.playerCount != previousState.playerCount) {
        tft.rectFill(SUMMARY_AREA.x, SUMMARY_AREA.y, SUMMARY_AREA.width, SUMMARY_AREA.height, background);
        const auto player = catalogLayout::playerLabel(gameDisplay.playerName, gameDisplay.player, gameDisplay.playerCount);
        const auto weapon = catalogLayout::weaponLabel(gameDisplay.weaponName);
        if (weapon.empty() || player.empty()) {
            drawSummaryLabel(tft, SUMMARY_AREA.x, SUMMARY_AREA.width, weapon.empty() ? player : weapon);
        } else {
            drawSummaryLabel(tft, SUMMARY_AREA.x, SUMMARY_COLUMN_WIDTH, player);
            drawSummaryLabel(tft, SUMMARY_AREA.x + SUMMARY_COLUMN_WIDTH + SUMMARY_GAP, SUMMARY_COLUMN_WIDTH, weapon);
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
    return previousShowResults && STATUS_AREA.contains(x, y);
}

bool screens::Main::handleTouch(int x, int y) const {
    return previousActionEnabled && menuGrid::BOTTOM_ACTION.contains(x, y);
}
