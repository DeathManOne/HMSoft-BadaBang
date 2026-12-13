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
#include "services/wifi.h"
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
    using screens::menuGrid::BOTTOM_ACTION;
    constexpr Cell NETWORK{BOTTOM_ACTION.x, 94, BOTTOM_ACTION.width, 45};
    constexpr Cell PASSWORD{NETWORK.x, 151, NETWORK.width, NETWORK.height};
    constexpr Cell STATUS_AREA{BOTTOM_ACTION.x, 204, BOTTOM_ACTION.width, 35};

    screens::Wifi::Action connectionAction(Status status) {
        using Action = screens::Wifi::Action;
        if (status == Status::Connecting) { return Action::None; }
        return services::wifi::isConnected(status) ? Action::Disconnect : Action::Connect;
    }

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
    const auto action = connectionAction(status);
    if (action != Action::None) {
        drawButton(tft, BOTTOM_ACTION, tile, action == Action::Disconnect ? "Disconnect" : "Connect");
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
    tft.textCenter(STATUS_AREA.x, STATUS_AREA.y, STATUS_AREA.width, STATUS_AREA.height, message);
}

screens::Wifi::Action screens::Wifi::handleTouch(ST7796S::MSP4021& tft, int x, int y, Status status) {
    if (field != Field::None) {
        if (!tft.KUpdate(x, y)) { return Action::None; }
        const std::string value = tft.KRead();
        tft.KSetText("");
        const bool editingNetwork = field == Field::Network;
        const auto maxBytes = editingNetwork ? database::nvs::WIFI_SSID_MAX_BYTES
                                             : database::nvs::WIFI_PASSWORD_MAX_BYTES;
        if (value.size() > maxBytes) {
            const char* label = editingNetwork ? "Network name" : "Password";
            error = std::string(label) + " must be at most " + std::to_string(maxBytes) + " bytes";
        } else if (editingNetwork) {
            if (ssid != value) { clearPassword(); }
            ssid = value;
        } else {
            password = value;
            passwordEdited = true;
        }
        field = Field::None;
        return Action::Redraw;
    }
    if (headerButton::contains(x, y)) {
        clearPassword();
        return Action::Back;
    }
    if (BOTTOM_ACTION.contains(x, y)) {
        const auto action = connectionAction(status);
        if (action == Action::None) { return action; }
        if (action == Action::Connect && ssid.empty()) {
            error = "Enter a network name";
            return Action::Redraw;
        }
        error.clear();
        return action;
    }
    if (NETWORK.contains(x, y)) { field = Field::Network; }
    else if (PASSWORD.contains(x, y)) { field = Field::Password; }
    else { return Action::None; }

    error.clear();
    tft.KSetText(field == Field::Network ? ssid.c_str() : "");
    return Action::Redraw;
}
