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
#include "screens/catalogLayout.h"
#include "screens/palette.h"
#include "screens/headerButton.h"
#include "screens/menuGrid.h"
#include "database/weapons.h"

#include <MSP4021.h>
#include <fonts/DejaVuSans_16.h>

namespace {
    using screens::menuGrid::BOTTOM_ACTION;
    using screens::menuGrid::Cell;
    constexpr int ROW_X = BOTTOM_ACTION.x;
    constexpr int ROW_WIDTH = BOTTOM_ACTION.width;
    constexpr int ROW_HEIGHT = 42;
    constexpr Cell FIELD_ROWS[] = {
        {ROW_X, 64, ROW_WIDTH, ROW_HEIGHT},
        {ROW_X, 109, ROW_WIDTH, ROW_HEIGHT},
        {ROW_X, 160, ROW_WIDTH, ROW_HEIGHT}
    };
    constexpr std::size_t FIELD_ROW_COUNT = sizeof(FIELD_ROWS) / sizeof(FIELD_ROWS[0]);
    constexpr Cell MESSAGE_AREA{ROW_X, 206, ROW_WIDTH, 32};

    void drawField(ST7796S::MSP4021& tft, const Cell& cell, uint16_t color, const char* label,
                   const std::string& value) {
        constexpr int textPadding = 16;
        constexpr int labelWidth = 108;
        constexpr int columnGap = 12;
        const int labelX = cell.x + textPadding;
        const int valueX = labelX + labelWidth;
        const int valueWidth = cell.width - 2 * textPadding - labelWidth;
        tft.rectFill(cell.x, cell.y, cell.width, cell.height, color);
        tft.textCenterLeft(labelX, cell.y, labelWidth, cell.height, label);
        std::string preview = value;
        screens::catalogLayout::fitText(tft, preview, valueWidth - columnGap);
        tft.textCenterRight(valueX, cell.y, valueWidth, cell.height, preview.empty() ? "--" : preview.c_str());
    }
}

void screens::PlayerEditor::reset(bool weapon) {
    weaponMode = weapon;
    editing = false;
    setMaxShots(0);
    setEnergy(0);
    energyValid = true;
    playerDraft = {};
    weaponDraft.name.clear();
    field = Field::None;
    message = "";
    dirty = true;
    keyboardWasDrawn = false;
}

void screens::PlayerEditor::editWeapon(const database::weapons::Weapon& weapon) {
    reset(true);
    editing = true;
    weaponDraft.name = weapon.name;
    setMaxShots(weapon.maxShots);
    setEnergy(weapon.energyMilliJoules);
}

void screens::PlayerEditor::setMaxShots(uint64_t shots) {
    weaponDraft.maxShots = shots;
    shotsText = database::weapons::hasConfiguredValue(shots) ? std::to_string(shots) : std::string{};
}

void screens::PlayerEditor::setEnergy(uint32_t milliJoules) {
    weaponDraft.energyMilliJoules = milliJoules;
    energyText = database::weapons::hasConfiguredValue(milliJoules)
        ? database::weapons::formatEnergy(milliJoules) : std::string{};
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

screens::PlayerEditor::Field screens::PlayerEditor::fieldForRow(std::size_t row) const {
    constexpr Field playerFields[FIELD_ROW_COUNT] = {Field::Firstname, Field::Lastname, Field::Surname};
    constexpr Field weaponFields[FIELD_ROW_COUNT] = {Field::Firstname, Field::MaxShots, Field::Energy};
    return weaponMode ? weaponFields[row] : playerFields[row];
}

std::string& screens::PlayerEditor::fieldValue(Field selectedField) {
    if (selectedField == Field::Energy) { return energyText; }
    if (selectedField == Field::MaxShots) { return shotsText; }
    if (selectedField == Field::Firstname) { return weaponMode ? weaponDraft.name : playerDraft.firstname; }
    if (selectedField == Field::Lastname) { return playerDraft.lastname; }
    return playerDraft.surname;
}

const char* screens::PlayerEditor::fieldLabel(Field selectedField) const {
    if (selectedField == Field::Energy) { return "Energy (J)"; }
    if (selectedField == Field::MaxShots) { return "Max shots"; }
    if (weaponMode) { return "Name"; }
    if (selectedField == Field::Firstname) { return "First name"; }
    if (selectedField == Field::Lastname) { return "Last name"; }
    return "Nickname";
}

void screens::PlayerEditor::draw(ST7796S::MSP4021& tft, bool fullRedraw) {
    if (!fullRedraw && !dirty) { return; }
    dirty = false;

    const uint16_t background = screens::palette::background(tft);
    const uint16_t tile = screens::palette::tile(tft);
    const uint16_t accent = screens::palette::accent(tft);
    const uint16_t white = screens::palette::text(tft);
    if (field != Field::None) {
        tft.KDraw(fieldLabel(field));
        keyboardWasDrawn = true;
        return;
    }

    tft.setTextColor(white);
    if (fullRedraw || keyboardWasDrawn) {
        keyboardWasDrawn = false;
        tft.fillScreen(background);
        const char* title = weaponMode
            ? (editing ? "Edit weapon" : "Add weapon")
            : (editing ? "Edit player" : "Add player");
        screens::menuGrid::drawTitle(tft, title);
        tft.setFont(ST7796S::DejaVuSans_16);
        headerButton::draw(tft, tile, "Cancel");
        for (std::size_t row = 0; row < FIELD_ROW_COUNT; ++row) {
            const auto selectedField = fieldForRow(row);
            drawField(tft, FIELD_ROWS[row], tile, fieldLabel(selectedField), fieldValue(selectedField));
        }
        menuGrid::drawButton(tft, BOTTOM_ACTION, accent, "Save");
    }
    tft.setFont(ST7796S::DejaVuSans_16);
    tft.rectFill(MESSAGE_AREA.x, MESSAGE_AREA.y, MESSAGE_AREA.width, MESSAGE_AREA.height, background);
    tft.textCenterLeft(MESSAGE_AREA.x, MESSAGE_AREA.y, MESSAGE_AREA.width, MESSAGE_AREA.height, message.c_str());
}

screens::PlayerEditor::Action screens::PlayerEditor::handleTouch(ST7796S::MSP4021& tft, int x, int y) {
    if (field != Field::None) {
        if (!tft.KUpdate(x, y)) { return Action::None; }
        const std::string value = tft.KRead();
        if (field == Field::Energy) {
            uint32_t milliJoules = 0;
            energyValid = database::weapons::parseEnergy(value, milliJoules);
            if (energyValid) {
                setEnergy(milliJoules);
            } else {
                message = "Enter a positive value with up to " +
                          std::to_string(database::weapons::ENERGY_DECIMALS) + " decimals";
            }
        } else if (field == Field::MaxShots) {
            uint64_t shots = 0;
            if (database::weapons::parseMaxShots(value, shots)) {
                setMaxShots(shots);
            } else {
                message = "Enter a positive whole number";
            }
        } else {
            const auto maxNameBytes = weaponMode ? database::weapons::MAX_NAME_BYTES : database::players::MAX_NAME_BYTES;
            if (value.size() <= maxNameBytes) {
                fieldValue(field) = value;
            } else {
                message = std::to_string(maxNameBytes) + " bytes maximum";
            }
        }
        field = Field::None;
        dirty = true;
        return Action::Redraw;
    }

    if (headerButton::contains(x, y)) { return Action::Back; }
    if (BOTTOM_ACTION.contains(x, y)) {
        if (!energyValid) {
            message = "Correct Energy (J) before saving";
        } else {
            const bool validDraft = weaponMode ? database::weapons::isValidName(weaponDraft.name)
                : database::players::isValidDraft(playerDraft);
            if (validDraft) { return Action::Save; }
            message = weaponMode ? "Enter a name" : "Enter a first or last name";
        }
        dirty = true;
        return Action::Redraw;
    }

    for (std::size_t row = 0; row < FIELD_ROW_COUNT; ++row) {
        if (!FIELD_ROWS[row].contains(x, y)) { continue; }
        field = fieldForRow(row);
        message.clear();
        tft.KSetText(fieldValue(field).c_str());
        dirty = true;
        return Action::Redraw;
    }
    return Action::None;
}
