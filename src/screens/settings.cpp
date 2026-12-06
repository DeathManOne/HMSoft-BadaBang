/*
 * src/screens/settings.cpp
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

#include "screens/settings.h"
#include "screens/headerButton.h"
#include "screens/menuGrid.h"

#include <MSP4021.h>
#include <fonts/DejaVuSans_16.h>
#include <fonts/DejaVuSans_Bold_24.h>

namespace {
    using namespace screens::menuGrid;

    constexpr Cell PREVIOUS{TOP_LEFT.x, 272, TOP_LEFT.width, 36};
    constexpr Cell NEXT{TOP_RIGHT.x, 272, TOP_RIGHT.width, 36};

    void drawButton(ST7796S::MSP4021& tft, const Cell& cell, uint16_t color, const char* text) {
        tft.rectFill(cell.x, cell.y, cell.width, cell.height, color);
        tft.textCenter(cell.x, cell.y, cell.width, cell.height, text);
    }
}

void screens::Settings::setCalibrationStatus(const char* label) {
    calibrationLabel = label;
    statusDirty = true;
}

void screens::Settings::setSdStatus(const char* label) {
    sdLabel = label;
    statusDirty = true;
}

void screens::Settings::draw(ST7796S::MSP4021& tft, bool autoConnect, bool saveFailed, bool sdMounted,
                             bool autoWifi, bool fullRedraw) {
    const uint16_t background = tft.rgb(17, 26, 38);
    const uint16_t tile = tft.rgb(40, 54, 72);
    const uint16_t accent = tft.rgb(0, 112, 99);
    const uint16_t text = tft.rgb(245, 248, 252);
    const bool pageChanged = fullRedraw || page != previousPage;
    const bool managementPage = page == Page::Data;
    const bool updatesPage = page == Page::Updates;
    tft.setTextColor(text);
    if (fullRedraw) {
        tft.fillScreen(background);
        tft.setFont(ST7796S::DejaVuSans_Bold_24);
        tft.textCenterLeft(24, 20, 260, 40, "Settings");
    }

    tft.setFont(ST7796S::DejaVuSans_16);
    if (fullRedraw) {
#ifdef PROJECT_VERSION
        tft.textCenterLeft(TOP_LEFT.x, 66, TOP_LEFT.width, 26, "Firmware " PROJECT_VERSION);
#endif
        tft.rectFill(headerButton::X, headerButton::Y, headerButton::WIDTH, headerButton::HEIGHT, tile);
        tft.textCenter(headerButton::X, headerButton::Y, headerButton::WIDTH, headerButton::HEIGHT, "Home");
    }
    if (updatesPage) {
        if (pageChanged) {
            tft.rectFill(TOP_LEFT.x, TOP_LEFT.y, 432, 154, background);
            drawButton(tft, TOP_LEFT, tile, "Firmware update");
            drawButton(tft, TOP_RIGHT, tile, "Wi-Fi");
        }
        if (pageChanged || updateDirty) {
            drawButton(tft, BOTTOM_LEFT, autoWifi ? accent : tile, autoWifi ? "Auto Wi-Fi: ON" : "Auto Wi-Fi: OFF");
            if (updateAvailable) { drawButton(tft, BOTTOM_RIGHT, accent, "Install update"); }
            else { tft.rectFill(BOTTOM_RIGHT.x, BOTTOM_RIGHT.y, BOTTOM_RIGHT.width, BOTTOM_RIGHT.height, background); }
        }
    } else if (managementPage) {
        if (pageChanged) {
            const uint16_t destructive = tft.rgb(143, 57, 48);
            drawButton(tft, TOP_LEFT, destructive, "Delete all weapons");
            drawButton(tft, TOP_RIGHT, destructive, "Delete all players");
            drawButton(tft, BOTTOM_LEFT, destructive, "Clear history");
            drawButton(tft, BOTTOM_RIGHT, destructive, "Clear all statistics");
        }
    } else {
        if (pageChanged || autoConnect != previousAutoConnect || saveFailed != previousSaveFailed) {
            const char* label = saveFailed ? "NVS save failed" : autoConnect ? "Auto BLE: ON" : "Auto BLE: OFF";
            drawButton(tft, TOP_LEFT, autoConnect ? accent : tile, label);
        }
        if (pageChanged || statusDirty) {
            drawButton(tft, TOP_RIGHT, tile, calibrationLabel);
            drawButton(tft, BOTTOM_LEFT, tile, sdLabel);
            statusDirty = false;
        }
        if (pageChanged) { drawButton(tft, BOTTOM_RIGHT, tile, "Test targets"); }
    }
    if (pageChanged || (updatesPage && updateDirty) || (!managementPage && sdMounted != previousSdMounted)) {
        tft.rectFill(TOP_RIGHT.x, 66, TOP_RIGHT.width, 26, background);
        const char* status = sdMounted ? "SD card mounted" : "SD card unavailable";
        if (updatesPage) { status = dataStatus ? dataStatus : updateStatus; }
        else if (managementPage) { status = dataStatus ? dataStatus : archiveUsage.c_str(); }
        if (status) {
            const bool successful = managementPage ? dataStatus != nullptr || sdMounted : sdMounted;
            tft.setTextColor(updatesPage ? text : successful ? tft.rgb(102, 221, 175) : tft.rgb(245, 181, 107));
            tft.textCenterRight(TOP_RIGHT.x, 66, TOP_RIGHT.width, 26, status);
            tft.setTextColor(text);
        }
    }
    if (pageChanged) {
        const uint16_t muted = tft.rgb(141, 153, 167);
        tft.setTextColor(page == Page::Device ? muted : text);
        drawButton(tft, PREVIOUS, page == Page::Device ? background : tile, "Previous");
        tft.setTextColor(updatesPage ? muted : text);
        drawButton(tft, NEXT, updatesPage ? background : tile, "Next");
        tft.setTextColor(text);
    }
    previousAutoConnect = autoConnect;
    previousSaveFailed = saveFailed;
    previousSdMounted = sdMounted;
    previousPage = page;
    updateDirty = false;
}

screens::Settings::Action screens::Settings::handleTouch(int x, int y) {
    if (headerButton::contains(x, y)) { return Action::Home; }
    if (page != Page::Device && PREVIOUS.contains(x, y)) {
        page = page == Page::Updates ? Page::Data : Page::Device;
        return Action::PageChanged;
    }
    if (page != Page::Updates && NEXT.contains(x, y)) {
        page = page == Page::Device ? Page::Data : Page::Updates;
        return Action::PageChanged;
    }
    if (page == Page::Updates) {
        if (TOP_RIGHT.contains(x, y)) { return Action::ConfigureWifi; }
        if (BOTTOM_LEFT.contains(x, y)) { return Action::ToggleAutoWifi; }
        if (updateAvailable && BOTTOM_RIGHT.contains(x, y)) { return Action::InstallFirmware; }
        return TOP_LEFT.contains(x, y) ? Action::FirmwareUpdate : Action::None;
    }
    const bool managementPage = page == Page::Data;
    if (TOP_LEFT.contains(x, y)) { return managementPage ? Action::ClearWeapons : Action::ToggleAutoConnect; }
    if (TOP_RIGHT.contains(x, y)) { return managementPage ? Action::ClearPlayers : Action::Calibrate; }
    if (BOTTOM_LEFT.contains(x, y)) { return managementPage ? Action::ClearHistory : Action::RemountSd; }
    if (BOTTOM_RIGHT.contains(x, y)) { return managementPage ? Action::ClearStats : Action::TestTargets; }
    return Action::None;
}
