/*
 * include/screens/wifi.h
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

#include "services/wifi.h"
#include <string>

namespace ST7796S { class MSP4021; }

namespace screens {
    class Wifi final {
        enum class Field { None, Network, Password };
        Field field = Field::None;
        std::string ssid;
        std::string password;
        bool passwordEdited = false;
        const char* error = nullptr;

    public:
        enum class Action { None, Back, Redraw, Connect, Disconnect };

        void open(const std::string& savedNetwork);
        void draw(ST7796S::MSP4021& tft, services::wifi::Status status);
        Action handleTouch(ST7796S::MSP4021& tft, int x, int y, services::wifi::Status status);
        const char* network() const { return ssid.c_str(); }
        const char* passphrase() const { return password.c_str(); }
        bool hasPasswordOverride() const { return passwordEdited; }
        void clearPassword() { password.clear(); passwordEdited = false; }
    };
}
