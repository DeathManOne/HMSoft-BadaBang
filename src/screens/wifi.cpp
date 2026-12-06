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
#include "screens/palette.h"
#include "database/nvs.h"
#include "screens/headerButton.h"
#include "screens/menuGrid.h"

#include <MSP4021.h>
#include <fonts/DejaVuSans_16.h>

namespace {
    using screens::menuGrid::Cell;
    using screens::menuGrid::drawButton;
    using services::wifi::Status;
    constexpr Cell NETWORK{24, 94, 432, 45};
    constexpr Cell PASSWORD{24, 151, 432, 45};
    using screens::menuGrid::BOTTOM_ACTION;

}

void screens::Wifi::open(const std::string& savedNetwork) {
    field = Field::None;
    error.clear();
    ssid = savedNetwork;
    clearPassword();
}

void screens::Wifi::draw(ST7796S::MSP4021& tft, services::wifi::Status status) {
    if (field != Field::None) {
        tft.KDraw(field == Field::Network ? "Wi-Fi network name" : "Wi-Fi password");
        return;
    }

    tft.fillScreen(screens::palette::background(tft));
    tft.setTextColor(screens::palette::text(tft));
    screens::menuGrid::drawTitle(tft, "Wi-Fi");
    tft.setFont(ST7796S::DejaVuSans_16);
    const uint16_t tile = screens::palette::tile(tft);
    headerButton::draw(tft, tile, "Back");
    drawButton(tft, NETWORK, tile, ssid.empty() ? "Network name" : ssid.c_str());
    drawButton(tft, PASSWORD, tile, password.empty() ? "Password" : "Password entered");
    if (status != Status::Connecting) {
        drawButton(tft, BOTTOM_ACTION, tile, services::wifi::isConnected(status) ? "Disconnect" : "Connect");
    }
    const char* message = error.c_str();
    if (error.empty()) {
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
            if (value.size() <= database::nvs::WIFI_SSID_MAX_BYTES) {
                if (ssid != value) { clearPassword(); }
                ssid = value;
            }
            else {
                error = "Network name must be at most " + std::to_string(database::nvs::WIFI_SSID_MAX_BYTES) + " bytes";
            }
        } else {
            if (value.size() <= database::nvs::WIFI_PASSWORD_MAX_BYTES) {
                password = value;
                passwordEdited = true;
            }
            else {
                error = "Password must be at most " + std::to_string(database::nvs::WIFI_PASSWORD_MAX_BYTES) + " bytes";
            }
        }
        field = Field::None;
        return Action::Redraw;
    }
    if (headerButton::contains(x, y)) {
        clearPassword();
        return Action::Back;
    }
    if (BOTTOM_ACTION.contains(x, y)) {
        if (status == Status::Connecting) { return Action::None; }
        if (services::wifi::isConnected(status)) {
            error.clear();
            return Action::Disconnect;
        }
        if (ssid.empty()) {
            error = "Enter a network name";
            return Action::Redraw;
        }
        error.clear();
        return Action::Connect;
    }
    if (NETWORK.contains(x, y)) { field = Field::Network; }
    else if (PASSWORD.contains(x, y)) { field = Field::Password; }
    else { return Action::None; }

    error.clear();
    tft.KSetText(field == Field::Network ? ssid.c_str() : "");
    return Action::Redraw;
}
