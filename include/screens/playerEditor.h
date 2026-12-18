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
#include "database/weapons.h"

#include <string>

namespace ST7796S { class MSP4021; }

namespace screens {
    /** @brief Edits player and weapon catalogue entries with the TFT library keypad. */
    class PlayerEditor final {
        /** @brief Field currently edited by the keypad. Firstname also represents the weapon name. */
        enum class Field { None, Firstname, Lastname, Surname, MaxShots, Energy };
        database::players::Draft playerDraft;
        database::weapons::Draft weaponDraft;
        Field field           = Field::None;
        std::string message;
        bool dirty            = true;
        bool keyboardWasDrawn = false;
        bool weaponMode       = false;
        bool editing          = false;
        std::string shotsText;
        std::string energyText;
        bool energyValid      = true;

        /**
         * @param row Zero-based index of an existing row in the current form.
         * @return Field assigned to the row for the active player or weapon form.
         */
        Field fieldForRow(std::size_t row) const;
        /**
         * @brief Returns editable text for the selected form field.
         * @param selectedField Active player or weapon form field.
         * @return Reference to the editable string.
         */
        std::string& fieldValue(Field selectedField);
        /**
         * @brief Returns the label displayed for the selected form field.
         * @param selectedField Active player or weapon form field.
         * @return Null-terminated field label.
         */
        const char* fieldLabel(Field selectedField) const;
        /**
         * @brief Updates the draft shot count and its text representation, using empty text for zero.
         * @param shots Maximum shot count, or zero when unspecified.
         */
        void setMaxShots(uint64_t shots);
        /**
         * @brief Updates energy in millijoules and its text representation in joules, using empty text for zero.
         * @param milliJoules Energy in millijoules, or zero when unspecified.
         */
        void setEnergy(uint32_t milliJoules);

    public:
        /** @return True when the form edits an existing catalogue entry. */
        bool isEditing() const { return editing; }

        /** @return True when the form is configured for a weapon entry. */
        bool isWeapon() const { return weaponMode; }

        /** @brief Result of a form or keypad touch. */
        enum class Action {
            None,   /**< No action is required from the caller. */
            Redraw, /**< Refresh the form or keypad after a change. */
            Back,   /**< Leave the form. */
            Save    /**< Request that the caller save the current draft. */
        };

        /**
         * @brief Opens an empty form for a new catalogue entry.
         * @param weapon True for a weapon entry and false for a player entry.
         */
        void reset(bool weapon = false);

        /**
         * @brief Opens the weapon form with the current catalogue values.
         * @param weapon Registered weapon to edit.
         */
        void editWeapon(const database::weapons::Weapon& weapon);

        /**
         * @brief Opens the player form with the current names and nickname.
         * @param player Registered player to edit.
         */
        void editPlayer(const database::players::Player& player);

        /** @brief Marks the save error message for display on the next draw. */
        void showSaveError();

        /** @return Current player draft. */
        const database::players::Draft& draft() const;

        /** @return Current weapon draft, including the parsed shot count and energy in millijoules. */
        const database::weapons::Draft& weaponChanges() const { return weaponDraft; }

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
