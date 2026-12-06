/*
 * src/screens/wifi.cpp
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

#include "screens/wifi.h"
#include "screens/headerButton.h"
#include "screens/menuGrid.h"

#include <MSP4021.h>
#include <fonts/DejaVuSans_16.h>
#include <fonts/DejaVuSans_Bold_24.h>

namespace {
    using screens::menuGrid::Cell;
    using services::wifi::Status;
    constexpr Cell NETWORK{24, 94, 432, 45};
    constexpr Cell PASSWORD{24, 151, 432, 45};
    constexpr Cell CONNECT{24, 246, 432, 50};

    bool isConnected(Status status) {
        return status == Status::Connected || status == Status::ConnectedSaveFailed;
    }

    void button(ST7796S::MSP4021& tft, const Cell& cell, const char* text) {
        tft.rectFill(cell.x, cell.y, cell.width, cell.height, tft.rgb(40, 54, 72));
        tft.textCenter(cell.x, cell.y, cell.width, cell.height, text);
    }
}

void screens::Wifi::open(const std::string& savedNetwork) {
    field = Field::None;
    error = nullptr;
    ssid = savedNetwork;
    clearPassword();
}

void screens::Wifi::draw(ST7796S::MSP4021& tft, services::wifi::Status status) {
    if (field != Field::None) {
        tft.KDraw(field == Field::Network ? "Wi-Fi network name" : "Wi-Fi password");
        return;
    }

    tft.fillScreen(tft.rgb(17, 26, 38));
    tft.setTextColor(tft.rgb(245, 248, 252));
    tft.setFont(ST7796S::DejaVuSans_Bold_24);
    tft.textCenterLeft(24, 20, 260, 40, "Wi-Fi");
    tft.setFont(ST7796S::DejaVuSans_16);
    button(tft, {headerButton::X, headerButton::Y, headerButton::WIDTH, headerButton::HEIGHT}, "Back");
    button(tft, NETWORK, ssid.empty() ? "Network name" : ssid.c_str());
    button(tft, PASSWORD, password.empty() ? "Password" : "Password entered");
    if (status != Status::Connecting) {
        button(tft, CONNECT, isConnected(status) ? "Disconnect" : "Connect");
    }
    const char* message = error;
    if (!message) {
        switch (status) {
            case Status::Connecting: message = "Connecting..."; break;
            case Status::Connected: message = "Connected"; break;
            case Status::ConnectedSaveFailed: message = "Connected - could not save Wi-Fi settings"; break;
            case Status::Failed: message = "Connection failed"; break;
            case Status::Offline: message = "Wi-Fi disconnected"; break;
        }
    }
    tft.textCenter(24, 204, 432, 35, message);
}

screens::Wifi::Action screens::Wifi::handleTouch(ST7796S::MSP4021& tft, int x, int y, Status status) {
    if (field != Field::None) {
        if (!tft.KUpdate(x, y)) { return Action::None; }
        const std::string value = tft.KRead();
        tft.KSetText("");
        if (field == Field::Network) {
            if (value.size() <= 32) {
                if (ssid != value) { clearPassword(); }
                ssid = value;
            }
            else { error = "Network name must be at most 32 bytes"; }
        } else {
            if (value.size() <= 64) {
                password = value;
                passwordEdited = true;
            }
            else { error = "Password must be at most 64 bytes"; }
        }
        field = Field::None;
        return Action::Redraw;
    }
    if (headerButton::contains(x, y)) {
        clearPassword();
        return Action::Back;
    }
    if (CONNECT.contains(x, y)) {
        if (status == Status::Connecting) { return Action::None; }
        if (isConnected(status)) {
            error = nullptr;
            return Action::Disconnect;
        }
        if (ssid.empty()) {
            error = "Enter a network name";
            return Action::Redraw;
        }
        error = nullptr;
        return Action::Connect;
    }
    if (NETWORK.contains(x, y)) { field = Field::Network; }
    else if (PASSWORD.contains(x, y)) { field = Field::Password; }
    else { return Action::None; }

    error = nullptr;
    tft.KSetText(field == Field::Network ? ssid.c_str() : "");
    return Action::Redraw;
}
