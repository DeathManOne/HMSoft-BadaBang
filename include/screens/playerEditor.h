/*
 * include/screens/playerEditor.h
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

#include "database/players.h"

namespace ST7796S { class MSP4021; }

namespace screens {
    /** @brief Edits player and weapon catalogue entries with the TFT library keypad. */
    class PlayerEditor final {
        enum class Field { None, Firstname, Lastname, Surname, MaxShots, Energy };
        database::players::Draft playerDraft;
        Field field = Field::None;
        const char* message = "";
        bool dirty = true;
        bool keyboardWasDrawn = false;
        bool weaponMode = false;
        bool editing = false;
        std::string shotsText;
        uint64_t maxShots = 0;
        std::string energyText;
        uint32_t energyMilliJoules = 0;
        bool energyValid = true;

        std::string& fieldValue();
        const char* fieldLabel() const;

    public:
        /** @brief Result of a form or keypad touch. */
        enum class Action { None, Redraw, Back, Save };

        /**
         * @brief Opens an empty form for a new catalogue entry.
         * @param weapon True for a weapon entry and false for a player entry.
         */
        void reset(bool weapon = false);
        /**
         * @brief Opens the weapon form with the current catalogue values.
         * @param name Current entry name.
         * @param shots Maximum shot count, or zero when unspecified.
         * @param milliJoules Energy in millijoules, or zero when unspecified.
         */
        void editWeapon(const std::string& name, uint64_t shots, uint32_t milliJoules);
        /**
         * @brief Opens the player form with the current names and nickname.
         * @param player Registered player to edit.
         */
        void editPlayer(const database::players::Player& player);
        /** @brief Marks the save error message for display on the next draw. */
        void showSaveError();
        /** @return Current draft. The weapon form stores its name in firstname. */
        const database::players::Draft& draft() const;
        /** @return Maximum shot count for the weapon draft, or zero when unspecified. */
        uint64_t weaponMaxShots() const { return maxShots; }
        /** @return Energy in millijoules for the weapon draft, or zero when unspecified. */
        uint32_t weaponEnergyMilliJoules() const { return energyMilliJoules; }
        /**
         * @brief Draws the form or the library keypad for the selected field.
         * @param tft Initialized display instance.
         * @param fullRedraw Whether to repaint the entire screen.
         */
        void draw(ST7796S::MSP4021& tft, bool fullRedraw);
        /**
         * @brief Handles a form control or forwards the touch to the active keypad.
         * @param tft Initialized display instance.
         * @param x Horizontal coordinate in pixels.
         * @param y Vertical coordinate in pixels.
         * @return The selected action. Action::Save requests persistence by the caller.
         */
        Action handleTouch(ST7796S::MSP4021& tft, int x, int y);
    };
}
