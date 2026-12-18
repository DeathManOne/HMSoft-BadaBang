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

#include <string>

namespace ST7796S { class MSP4021; }
namespace services::wifi { enum class Status; }

namespace screens {
    /** @brief Displays Wi-Fi setup and edits network details using the MSP4021 keyboard. */
    class Wifi final {
        /** @brief Network form field currently edited by the keypad, or None when the form is open. */
        enum class Field { None, Network, Password };
        Field field         = Field::None;
        std::string ssid;
        std::string password;
        bool passwordEdited = false;
        std::string error;

    public:
        /** @brief Requests returned by the Wi-Fi screen controls. */
        enum class Action {
            None,       /**< No action is required from the display service. */
            Back,       /**< Return to Settings. */
            Redraw,     /**< Refresh the form or keyboard after a change. */
            Connect,    /**< Connect using the network name and the current password selection. */
            Disconnect  /**< Disconnect from the current Wi-Fi network. */
        };

        /**
         * @brief Opens the screen with the saved network name and a fresh password field.
         * @param savedNetwork Network name to display, or an empty string when none is saved.
         */
        void open(const std::string& savedNetwork);

        /**
         * @brief Draws the active keyboard or the Wi-Fi form with the current connection state.
         * @param tft Display used to render the screen.
         * @param status Current Wi-Fi connection state.
         */
        void draw(ST7796S::MSP4021& tft, services::wifi::Status status);

        /**
         * @brief Handles Wi-Fi controls and passes key presses to the active keyboard.
         * @param tft Display and keyboard instance receiving the touch.
         * @param x Horizontal touch coordinate in pixels.
         * @param y Vertical touch coordinate in pixels.
         * @param status Current Wi-Fi connection state.
         * @return The requested action, or Action::None when no application action is needed.
         */
        Action handleTouch(ST7796S::MSP4021& tft, int x, int y, services::wifi::Status status);

        /** @return The selected network name, valid until the name changes or the screen reopens. */
        const char* network() const { return ssid.c_str(); }

        /** @return The entered password, valid until the password changes or is cleared. */
        const char* passphrase() const { return password.c_str(); }

        /** @return True when the user explicitly entered a password, including a blank one. */
        bool hasPasswordOverride() const { return passwordEdited; }

        /** @brief Clears the password draft and restores eligibility to use stored credentials. */
        void clearPassword() { password.clear(); passwordEdited = false; }
    };
}
