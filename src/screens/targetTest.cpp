/*
 * src/screens/targetTest.cpp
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

#include "screens/targetTest.h"
#include "screens/headerButton.h"

#include <MSP4021.h>
#include <fonts/DejaVuSans_16.h>
#include <fonts/DejaVuSans_Bold_24.h>
#include <cstdio>
#include <limits>

namespace {
    constexpr int BUTTON_X = 24;
    constexpr int BUTTON_Y = 246;
    constexpr int BUTTON_WIDTH = 432;
    constexpr int BUTTON_HEIGHT = 50;
}

bool screens::TargetTest::recordTarget(int target) {
    if (target < 1 || target > COUNT_TARGET) { return false; }
    auto& count = hits[target - 1];
    if (count == (std::numeric_limits<unsigned>::max)()) { return false; }
    ++count;
    return true;
}

void screens::TargetTest::draw(ST7796S::MSP4021& tft, bool connected, unsigned rearming, bool fullRedraw) {
    if (!connected) { reset(); }
    if (!fullRedraw && connected == previousConnected && hits == previousHits && rearming == previousRearming) {
        return;
    }

    const uint16_t background = tft.rgb(17, 26, 38);
    const uint16_t tile = tft.rgb(40, 54, 72);
    const uint16_t accent = tft.rgb(0, 112, 99);
    tft.setTextColor(tft.rgb(245, 248, 252));
    if (fullRedraw) {
        tft.fillScreen(background);
        tft.setFont(ST7796S::DejaVuSans_Bold_24);
        tft.textCenterLeft(24, 20, 260, 40, "Test targets");
    }
    tft.setFont(ST7796S::DejaVuSans_16);
    if (fullRedraw) {
        tft.rectFill(headerButton::X, headerButton::Y, headerButton::WIDTH, headerButton::HEIGHT, tile);
        tft.textCenter(headerButton::X, headerButton::Y, headerButton::WIDTH, headerButton::HEIGHT, "Back");
    }

    unsigned detectedCount = 0;
    unsigned previousDetectedCount = 0;
    for (int target = 0; target < COUNT_TARGET; ++target) {
        const auto count = hits[target];
        const bool detected = count != 0;
        if (detected) { ++detectedCount; }
        if (previousHits[target] != 0) { ++previousDetectedCount; }
        const int x = 24 + target * 110;
        if (fullRedraw || count != previousHits[target]) {
            char label[16];
            std::snprintf(label, sizeof(label), "Target %d", target + 1);
            char countText[16];
            std::snprintf(countText, sizeof(countText), "%u", count);
            tft.rectFill(x, 132, 102, 62, detected ? accent : tile);
            tft.textCenter(x, 132, 102, 31, label);
            tft.textCenter(x, 163, 102, 31, countText);
        }
        const unsigned bit = 1U << target;
        if (fullRedraw || connected != previousConnected || ((rearming ^ previousRearming) & bit) != 0) {
            tft.rectFill(x, 199, 102, 28, background);
            if (connected) {
                tft.textCenter(x, 199, 102, 28, (rearming & bit) != 0 ? "Rearming" : "Ready");
            }
        }
    }

    if (fullRedraw || connected != previousConnected || detectedCount != previousDetectedCount) {
        tft.rectFill(24, 78, 432, 40, background);
        char status[48];
        std::snprintf(status, sizeof(status), "%u/%u targets detected", detectedCount,
                      static_cast<unsigned>(COUNT_TARGET));
        tft.textCenterLeft(24, 78, 432, 40, !connected ? "Bluetooth disconnected"
                          : detectedCount == 0 ? "Press each target" : status);
    }
    if (fullRedraw || connected != previousConnected || (detectedCount == 0) != (previousDetectedCount == 0)) {
        const bool enabled = !connected || detectedCount != 0;
        tft.rectFill(BUTTON_X, BUTTON_Y, BUTTON_WIDTH, BUTTON_HEIGHT, enabled ? accent : tile);
        tft.textCenter(BUTTON_X, BUTTON_Y, BUTTON_WIDTH, BUTTON_HEIGHT, connected ? "Reset test" : "Connect Bluetooth");
    }
    previousConnected = connected;
    previousRearming = rearming;
    previousHits = hits;
}

screens::TargetTest::Action screens::TargetTest::handleTouch(int x, int y, bool connected) const {
    if (headerButton::contains(x, y)) { return Action::Back; }
    if (x < BUTTON_X || x >= BUTTON_X + BUTTON_WIDTH || y < BUTTON_Y || y >= BUTTON_Y + BUTTON_HEIGHT) {
        return Action::None;
    }
    if (!connected) { return Action::Connect; }
    return hits != HitCounts{} ? Action::Reset : Action::None;
}
