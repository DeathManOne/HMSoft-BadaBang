/*
 * src/screens/gameSelection.cpp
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

#include "screens/gameSelection.h"
#include "screens/palette.h"
#include "screens/catalogLayout.h"
#include "screens/headerButton.h"
#include "screens/menuGrid.h"

#include <MSP4021.h>
#include <fonts/DejaVuSans_16.h>
#include <fonts/DejaVuSans_Bold_24.h>
#include <cstdio>

namespace {
    using screens::menuGrid::Cell;
    using screens::menuGrid::drawButton;
    using screens::menuGrid::BOTTOM_ACTION;

    constexpr int CONTROL_WIDTH = 50;
    constexpr int RIGHT_CONTROL_X = BOTTOM_ACTION.x + BOTTOM_ACTION.width - CONTROL_WIDTH;
    constexpr int SELECTION_GAP = 6;
    constexpr int SELECTION_X = BOTTOM_ACTION.x + CONTROL_WIDTH + SELECTION_GAP;
    constexpr int SELECTION_WIDTH = RIGHT_CONTROL_X - SELECTION_X - SELECTION_GAP;
    constexpr int FEWER_X = 250;
    constexpr int COUNT_CONTROL_HEIGHT = 42;
    constexpr Cell FEWER{FEWER_X, 146, CONTROL_WIDTH, COUNT_CONTROL_HEIGHT};
    constexpr Cell MORE{RIGHT_CONTROL_X, FEWER.y, CONTROL_WIDTH, COUNT_CONTROL_HEIGHT};
    constexpr Cell FEWER_PLAYERS{FEWER_X, 96, CONTROL_WIDTH, COUNT_CONTROL_HEIGHT};
    constexpr Cell MORE_PLAYERS{RIGHT_CONTROL_X, FEWER_PLAYERS.y, CONTROL_WIDTH, COUNT_CONTROL_HEIGHT};
    constexpr int PLAYER_Y = 198;
    constexpr int PLAYER_HEIGHT = 38;
    constexpr Cell PREVIOUS_PLAYER{BOTTOM_ACTION.x, PLAYER_Y, CONTROL_WIDTH, PLAYER_HEIGHT};
    constexpr Cell NEXT_PLAYER{RIGHT_CONTROL_X, PLAYER_Y, CONTROL_WIDTH, PLAYER_HEIGHT};
    constexpr int WEAPON_Y = 64;
    constexpr int WEAPON_HEIGHT = 28;
    constexpr Cell PREVIOUS_WEAPON{BOTTOM_ACTION.x, WEAPON_Y, CONTROL_WIDTH, WEAPON_HEIGHT};
    constexpr Cell NEXT_WEAPON{RIGHT_CONTROL_X, WEAPON_Y, CONTROL_WIDTH, WEAPON_HEIGHT};
    constexpr Cell MODE{24, 20, 248, 40};
    constexpr Cell PREVIOUS_MODE{MODE.x, MODE.y, CONTROL_WIDTH, MODE.height};
    constexpr Cell NEXT_MODE{MODE.x + MODE.width - CONTROL_WIDTH, MODE.y, CONTROL_WIDTH, MODE.height};
    constexpr Cell MODE_LABEL{
        PREVIOUS_MODE.x + PREVIOUS_MODE.width + SELECTION_GAP, MODE.y,
        MODE.width - 2 * (CONTROL_WIDTH + SELECTION_GAP), MODE.height
    };

    void drawCount(ST7796S::MSP4021& tft, uint16_t background, const Cell& fewer, const Cell& more,
                   unsigned count) {
        const int x = fewer.x + fewer.width;
        const Cell area{x, fewer.y, more.x - x, fewer.height};
        char number[12];
        std::snprintf(number, sizeof(number), "%u", count);
        tft.rectFill(area.x, area.y, area.width, area.height, background);
        tft.textCenter(area.x, area.y, area.width, area.height, number);
    }

    void drawSelection(ST7796S::MSP4021& tft, uint16_t background, int y, int height, std::string label) {
        constexpr int textMargin = 5;
        screens::catalogLayout::fitText(tft, label, SELECTION_WIDTH - textMargin);
        tft.rectFill(SELECTION_X, y, SELECTION_WIDTH, height, background);
        tft.textCenter(SELECTION_X, y, SELECTION_WIDTH, height, label.c_str());
    }
}

void screens::GameSelection::draw(ST7796S::MSP4021& tft, unsigned rounds, unsigned playerCount,
                                   unsigned playerSlot, const std::string& player,
                                   bool canSelectPlayer, bool canAddPlayer, bool canAddRound,
                                   const std::string& weapon, bool canSelectWeapon, bool fullRedraw,
                                   services::gameplay::Mode mode) {
    const uint16_t background = screens::palette::background(tft);
    const uint16_t tile = screens::palette::tile(tft);
    const uint16_t accent = screens::palette::accent(tft);
    const auto drawOptionalButton = [&](const Cell& cell, const char* label, bool visible) {
        menuGrid::drawOptionalButton(tft, cell, tile, visible ? label : nullptr);
    };
    tft.setTextColor(screens::palette::text(tft));
    if (fullRedraw) {
        tft.fillScreen(background);
        tft.setFont(ST7796S::DejaVuSans_Bold_24);
        drawButton(tft, PREVIOUS_MODE, tile, "<");
        drawButton(tft, NEXT_MODE, tile, ">");
    }
    if (fullRedraw || mode != previousMode) {
        char label[24];
        std::snprintf(label, sizeof(label), "Mode %s", services::gameplay::modeCode(mode));
        tft.setFont(ST7796S::DejaVuSans_Bold_24);
        tft.rectFill(MODE_LABEL.x, MODE_LABEL.y, MODE_LABEL.width, MODE_LABEL.height, background);
        tft.textCenter(MODE_LABEL.x, MODE_LABEL.y, MODE_LABEL.width, MODE_LABEL.height, label);
        tft.setFont(ST7796S::DejaVuSans_16);
        const auto& footer = catalogLayout::ACTION_FOOTER;
        tft.rectFill(footer.x, footer.y, footer.width, footer.height, background);
        const auto* sequence = services::gameplay::modeDefinition(mode).sequence;
        std::string description = mode == services::gameplay::Mode::Random
            ? "Random target order" : "Hit targets in any order";
        if (sequence) {
            description = "Target order: ";
            for (const char* target = sequence; *target; ++target) {
                if (target != sequence) { description += " > "; }
                description += *target;
            }
        }
        tft.textCenter(footer.x, footer.y, footer.width, footer.height, description.c_str());
    }
    tft.setFont(ST7796S::DejaVuSans_16);
    const bool canRemoveRound = rounds > 1;
    const bool canRemovePlayer = playerCount > 1;
    if (fullRedraw) {
        tft.textCenterLeft(BOTTOM_ACTION.x, FEWER_PLAYERS.y, 220, FEWER_PLAYERS.height, "Number of players");
        tft.textCenterLeft(BOTTOM_ACTION.x, FEWER.y, 220, FEWER.height, "Number of rounds");
    }
    if (fullRedraw || canRemoveRound != (previousRounds > 1)) {
        drawOptionalButton(FEWER, "-", canRemoveRound);
    }
    if (fullRedraw || canAddRound != previousCanAddRound) {
        drawOptionalButton(MORE, "+", canAddRound);
    }
    if (fullRedraw || canSelectWeapon != previousCanSelectWeapon) {
        drawOptionalButton(PREVIOUS_WEAPON, "<", canSelectWeapon);
        drawOptionalButton(NEXT_WEAPON, ">", canSelectWeapon);
    }
    if (fullRedraw || weapon != previousWeapon) {
        drawSelection(tft, background, WEAPON_Y, WEAPON_HEIGHT, catalogLayout::weaponLabel(weapon, "No weapon"));
    }
    if (fullRedraw || canRemovePlayer != (previousPlayerCount > 1)) {
        drawOptionalButton(FEWER_PLAYERS, "-", canRemovePlayer);
    }
    if (fullRedraw || canAddPlayer != previousCanAddPlayer) {
        drawOptionalButton(MORE_PLAYERS, "+", canAddPlayer);
    }
    if (fullRedraw || playerCount != previousPlayerCount) {
        drawCount(tft, background, FEWER_PLAYERS, MORE_PLAYERS, playerCount);
    }
    if (fullRedraw || playerSlot != previousPlayerSlot || playerCount != previousPlayerCount) {
        headerButton::draw(tft, tile, playerSlot > 1 ? "Previous" : "Home");
        drawButton(tft, BOTTOM_ACTION, accent, playerSlot < playerCount ? "Confirm player" : "Continue");
    }
    if (fullRedraw || canSelectPlayer != previousCanSelectPlayer) {
        drawOptionalButton(PREVIOUS_PLAYER, "<", canSelectPlayer);
        drawOptionalButton(NEXT_PLAYER, ">", canSelectPlayer);
    }
    if (fullRedraw || player != previousPlayer) {
        drawSelection(tft, background, PLAYER_Y, PLAYER_HEIGHT, player);
    }
    if (fullRedraw || rounds != previousRounds) {
        drawCount(tft, background, FEWER, MORE, rounds);
    }
    previousRounds = rounds;
    previousPlayerCount = playerCount;
    previousPlayerSlot = playerSlot;
    previousPlayer = player;
    previousCanSelectPlayer = canSelectPlayer;
    previousCanAddPlayer = canAddPlayer;
    previousCanAddRound = canAddRound;
    previousWeapon = weapon;
    previousCanSelectWeapon = canSelectWeapon;
    previousMode = mode;
}

screens::GameSelection::Action screens::GameSelection::handleTouch(int x, int y) const {
    if (headerButton::contains(x, y)) { return Action::Back; }
    if (PREVIOUS_MODE.contains(x, y)) { return Action::PreviousMode; }
    if (NEXT_MODE.contains(x, y)) { return Action::NextMode; }
    if (previousCanSelectWeapon) {
        if (PREVIOUS_WEAPON.contains(x, y)) { return Action::PreviousWeapon; }
        if (NEXT_WEAPON.contains(x, y)) { return Action::NextWeapon; }
    }
    if (previousRounds > 1 && FEWER.contains(x, y)) { return Action::FewerRounds; }
    if (previousCanAddRound && MORE.contains(x, y)) { return Action::MoreRounds; }
    if (previousPlayerCount > 1 && FEWER_PLAYERS.contains(x, y)) { return Action::FewerPlayers; }
    if (previousCanAddPlayer && MORE_PLAYERS.contains(x, y)) { return Action::MorePlayers; }
    if (previousCanSelectPlayer) {
        if (PREVIOUS_PLAYER.contains(x, y)) { return Action::PreviousPlayer; }
        if (NEXT_PLAYER.contains(x, y)) { return Action::NextPlayer; }
    }
    if (BOTTOM_ACTION.contains(x, y)) { return Action::Continue; }
    return Action::None;
}
