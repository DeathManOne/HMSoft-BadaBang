/*
 * src/screens/playerEditor.cpp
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

#include "screens/playerEditor.h"
#include "screens/headerButton.h"
#include "database/weapons.h"

#include <MSP4021.h>
#include <fonts/DejaVuSans_16.h>
#include <fonts/DejaVuSans_Bold_24.h>
#include <limits>

namespace {
    constexpr int ROW_X = 24;
    constexpr int ROW_WIDTH = 432;
    constexpr int ROW_HEIGHT = 42;
    constexpr int FIRST_Y = 64;
    constexpr int LAST_Y = 109;
    constexpr int SURNAME_Y = 160;
    constexpr int ACTION_Y = 246;
    constexpr int ACTION_HEIGHT = 50;

    bool inside(int x, int y, int left, int top, int width, int height) {
        return x >= left && x < left + width && y >= top && y < top + height;
    }

    bool parseMaxShots(const std::string& text, uint64_t& result) {
        uint64_t value = 0;
        for (const char digit : text) {
            if (digit < '0' || digit > '9') { return false; }
            const auto number = static_cast<unsigned>(digit - '0');
            if (value > ((std::numeric_limits<uint64_t>::max)() - number) / 10) { return false; }
            value = value * 10 + number;
        }
        if (!text.empty() && value == 0) { return false; }
        result = value;
        return true;
    }

    bool parseEnergy(const std::string& text, uint32_t& result) {
        uint64_t value = 0;
        unsigned fractionalDigits = 0;
        bool separator = false;
        bool hasDigit = false;
        const auto limit = (std::numeric_limits<uint32_t>::max)();
        for (const char digit : text) {
            if ((digit == '.' || digit == ',') && !separator) {
                separator = true;
                continue;
            }
            if (digit < '0' || digit > '9') { return false; }
            hasDigit = true;
            if (separator && ++fractionalDigits > 3) { return false; }
            value = value * 10 + static_cast<unsigned>(digit - '0');
            if (value > limit) { return false; }
        }
        if (!text.empty() && (!hasDigit || value == 0)) { return false; }
        while (fractionalDigits++ < 3) { value *= 10; }
        if (value > limit) { return false; }
        result = static_cast<uint32_t>(value);
        return true;
    }

    void drawField(ST7796S::MSP4021& tft, int y, uint16_t color, const char* label, const std::string& value) {
        tft.rectFill(ROW_X, y, ROW_WIDTH, ROW_HEIGHT, color);
        tft.textCenterLeft(40, y, 108, ROW_HEIGHT, label);
        std::string preview = value;
        while (!preview.empty() && tft.textWidth(preview.c_str()) > 280) { preview.pop_back(); }
        tft.textCenterRight(148, y, 292, ROW_HEIGHT, preview.empty() ? "--" : preview.c_str());
    }
}

void screens::PlayerEditor::reset(bool weapon) {
    weaponMode = weapon;
    editing = false;
    shotsText.clear();
    maxShots = 0;
    energyText.clear();
    energyMilliJoules = 0;
    energyValid = true;
    playerDraft = {};
    field = Field::None;
    message = "";
    dirty = true;
    keyboardWasDrawn = false;
}

void screens::PlayerEditor::editWeapon(const std::string& name, uint64_t shots, uint32_t milliJoules) {
    reset(true);
    editing = true;
    playerDraft.firstname = name;
    maxShots = shots;
    if (maxShots != 0) { shotsText = std::to_string(maxShots); }
    energyMilliJoules = milliJoules;
    if (milliJoules != 0) { energyText = database::weapons::formatEnergy(milliJoules); }
}

void screens::PlayerEditor::editPlayer(const database::players::Player& player) {
    reset();
    editing = true;
    playerDraft = {player.firstname, player.lastname, player.surname};
}

void screens::PlayerEditor::showSaveError() {
    message = "Could not save";
    dirty = true;
}

const database::players::Draft& screens::PlayerEditor::draft() const {
    return playerDraft;
}

std::string& screens::PlayerEditor::fieldValue() {
    if (field == Field::Energy) { return energyText; }
    if (field == Field::MaxShots) { return shotsText; }
    if (field == Field::Firstname) { return playerDraft.firstname; }
    if (field == Field::Lastname) { return playerDraft.lastname; }
    return playerDraft.surname;
}

const char* screens::PlayerEditor::fieldLabel() const {
    if (field == Field::Energy) { return "Energy (J)"; }
    if (field == Field::MaxShots) { return "Max shots"; }
    if (weaponMode) { return "Name"; }
    if (field == Field::Firstname) { return "First name"; }
    if (field == Field::Lastname) { return "Last name"; }
    return "Nickname";
}

void screens::PlayerEditor::draw(ST7796S::MSP4021& tft, bool fullRedraw) {
    if (!fullRedraw && !dirty) { return; }
    dirty = false;

    const uint16_t background = tft.rgb(17, 26, 38);
    const uint16_t tile = tft.rgb(40, 54, 72);
    const uint16_t accent = tft.rgb(0, 112, 99);
    const uint16_t white = tft.rgb(245, 248, 252);
    if (field != Field::None) {
        tft.KDraw(fieldLabel());
        keyboardWasDrawn = true;
        return;
    }

    tft.setTextColor(white);
    if (fullRedraw || keyboardWasDrawn) {
        keyboardWasDrawn = false;
        tft.fillScreen(background);
        tft.setFont(ST7796S::DejaVuSans_Bold_24);
        const char* title = weaponMode
            ? (editing ? "Edit weapon" : "Add weapon")
            : (editing ? "Edit player" : "Add player");
        tft.textCenterLeft(ROW_X, 20, 260, 40, title);
        tft.setFont(ST7796S::DejaVuSans_16);
        tft.rectFill(headerButton::X, headerButton::Y, headerButton::WIDTH, headerButton::HEIGHT, tile);
        tft.textCenter(headerButton::X, headerButton::Y, headerButton::WIDTH, headerButton::HEIGHT, "Cancel");
        drawField(tft, FIRST_Y, tile, weaponMode ? "Name" : "First name", playerDraft.firstname);
        if (weaponMode) {
            drawField(tft, LAST_Y, tile, "Max shots", shotsText);
            drawField(tft, SURNAME_Y, tile, "Energy (J)", energyText);
        } else {
            drawField(tft, LAST_Y, tile, "Last name", playerDraft.lastname);
            drawField(tft, SURNAME_Y, tile, "Nickname", playerDraft.surname);
        }
        tft.rectFill(ROW_X, ACTION_Y, ROW_WIDTH, ACTION_HEIGHT, accent);
        tft.textCenter(ROW_X, ACTION_Y, ROW_WIDTH, ACTION_HEIGHT, "Save");
    }
    tft.setFont(ST7796S::DejaVuSans_16);
    tft.rectFill(ROW_X, 206, ROW_WIDTH, 32, background);
    tft.textCenterLeft(ROW_X, 206, ROW_WIDTH, 32, message);
}

screens::PlayerEditor::Action screens::PlayerEditor::handleTouch(ST7796S::MSP4021& tft, int x, int y) {
    if (field != Field::None) {
        if (!tft.KUpdate(x, y)) { return Action::None; }
        const std::string value = tft.KRead();
        if (field == Field::Energy) {
            energyValid = parseEnergy(value, energyMilliJoules);
            if (energyValid) {
                energyText = value.empty() ? std::string{} : database::weapons::formatEnergy(energyMilliJoules);
            } else {
                message = "Enter a positive value with up to 3 decimals";
            }
        } else if (field == Field::MaxShots) {
            if (parseMaxShots(value, maxShots)) {
                shotsText = value.empty() ? std::string{} : std::to_string(maxShots);
            } else {
                message = "Enter a positive whole number";
            }
        } else if (value.size() < 64) {
            fieldValue() = value;
        } else {
            message = "63 bytes maximum";
        }
        field = Field::None;
        dirty = true;
        return Action::Redraw;
    }

    if (headerButton::contains(x, y)) { return Action::Back; }
    if (inside(x, y, ROW_X, ACTION_Y, ROW_WIDTH, ACTION_HEIGHT)) {
        if (!energyValid) {
            message = "Correct Energy (J) before saving";
            dirty = true;
            return Action::Redraw;
        }
        if (!playerDraft.firstname.empty() || !playerDraft.lastname.empty()) { return Action::Save; }
        message = weaponMode ? "Enter a name" : "Enter a first or last name";
        dirty = true;
        return Action::Redraw;
    }

    if (inside(x, y, ROW_X, FIRST_Y, ROW_WIDTH, ROW_HEIGHT)) { field = Field::Firstname; }
    else if (weaponMode && inside(x, y, ROW_X, LAST_Y, ROW_WIDTH, ROW_HEIGHT)) { field = Field::MaxShots; }
    else if (weaponMode && inside(x, y, ROW_X, SURNAME_Y, ROW_WIDTH, ROW_HEIGHT)) { field = Field::Energy; }
    else if (!weaponMode && inside(x, y, ROW_X, LAST_Y, ROW_WIDTH, ROW_HEIGHT)) { field = Field::Lastname; }
    else if (!weaponMode && inside(x, y, ROW_X, SURNAME_Y, ROW_WIDTH, ROW_HEIGHT)) { field = Field::Surname; }
    else { return Action::None; }

    message = "";
    tft.KSetText(fieldValue().c_str());
    dirty = true;
    return Action::Redraw;
}
