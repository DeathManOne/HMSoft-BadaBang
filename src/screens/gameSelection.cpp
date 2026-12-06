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

    constexpr Cell FEWER{250, 146, 50, 42};
    constexpr Cell MORE{406, 146, 50, 42};
    constexpr Cell FEWER_PLAYERS{250, 96, 50, 42};
    constexpr Cell MORE_PLAYERS{406, 96, 50, 42};
    constexpr Cell PREVIOUS_PLAYER{24, 198, 50, 38};
    constexpr Cell NEXT_PLAYER{406, 198, 50, 38};
    constexpr int WEAPON_Y = 64;
    constexpr int WEAPON_HEIGHT = 28;
    constexpr Cell PREVIOUS_WEAPON{24, WEAPON_Y, 50, WEAPON_HEIGHT};
    constexpr Cell NEXT_WEAPON{406, WEAPON_Y, 50, WEAPON_HEIGHT};
    using screens::menuGrid::BOTTOM_ACTION;
    constexpr Cell MODE{24, 20, 248, 40};

    void drawSelection(ST7796S::MSP4021& tft, uint16_t background, int y, int height, std::string label) {
        screens::catalogLayout::fitText(tft, label, 315);
        tft.rectFill(80, y, 320, height, background);
        tft.textCenter(80, y, 320, height, label.c_str());
    }
}

void screens::GameSelection::draw(ST7796S::MSP4021& tft, unsigned rounds, unsigned playerCount,
                                   unsigned playerSlot, const std::string& player,
                                   bool canSelectPlayer, bool canChangeCount, bool canAddPlayer, bool canAddRound,
                                   const std::string& weapon, bool canSelectWeapon, bool fullRedraw,
                                   services::gameplay::Mode mode) {
    const uint16_t background = screens::palette::background(tft);
    const uint16_t tile = screens::palette::tile(tft);
    const uint16_t accent = screens::palette::accent(tft);
    tft.setTextColor(screens::palette::text(tft));
    if (fullRedraw) {
        tft.fillScreen(background);
    }
    if (fullRedraw || mode != previousMode) {
        char label[24];
        std::snprintf(label, sizeof(label), "Mode %s  >", services::gameplay::modeCode(mode));
        tft.setFont(ST7796S::DejaVuSans_Bold_24);
        drawButton(tft, MODE, tile, label);
        tft.setFont(ST7796S::DejaVuSans_16);
        tft.rectFill(24, 298, 432, 22, background);
        static const std::string orderedTargets = [] {
            std::string order = "Target order: 1";
            for (int target = 2; target <= COUNT_TARGET; ++target) { order += " > " + std::to_string(target); }
            return order;
        }();
        tft.textCenter(24, 298, 432, 22, mode == services::gameplay::Mode::Ordered
            ? orderedTargets.c_str() : "Hit targets in any order");
    }
    tft.setFont(ST7796S::DejaVuSans_16);
    if (fullRedraw) {
        tft.textCenterLeft(24, 96, 220, 42, "Number of players");
        tft.textCenterLeft(24, 146, 220, 42, "Number of rounds");
        drawButton(tft, FEWER, tile, "-");
    }
    if (fullRedraw || canAddRound != previousCanAddRound) {
        drawButton(tft, MORE, canAddRound ? tile : background, canAddRound ? "+" : "");
    }
    if (fullRedraw || canSelectWeapon != previousCanSelectWeapon) {
        drawButton(tft, PREVIOUS_WEAPON, canSelectWeapon ? tile : background, canSelectWeapon ? "<" : "");
        drawButton(tft, NEXT_WEAPON, canSelectWeapon ? tile : background, canSelectWeapon ? ">" : "");
    }
    if (fullRedraw || weapon != previousWeapon) {
        drawSelection(tft, background, WEAPON_Y, WEAPON_HEIGHT, weapon.empty() ? "No weapon" : "Weapon: " + weapon);
    }
    if (fullRedraw || canChangeCount != previousCanChangeCount) {
        if (canChangeCount) {
            drawButton(tft, FEWER_PLAYERS, tile, "-");
        } else {
            tft.rectFill(FEWER_PLAYERS.x, FEWER_PLAYERS.y, FEWER_PLAYERS.width, FEWER_PLAYERS.height, background);
        }
    }
    if (fullRedraw || canAddPlayer != previousCanAddPlayer) {
        drawButton(tft, MORE_PLAYERS, canAddPlayer ? tile : background, canAddPlayer ? "+" : "");
    }
    if (fullRedraw || playerCount != previousPlayerCount) {
        char number[12];
        std::snprintf(number, sizeof(number), "%u", playerCount);
        tft.rectFill(300, 96, 106, 42, background);
        tft.textCenter(300, 96, 106, 42, number);
    }
    if (fullRedraw || playerSlot != previousPlayerSlot || playerCount != previousPlayerCount) {
        headerButton::draw(tft, tile, playerSlot > 1 ? "Previous" : "Home");
        drawButton(tft, BOTTOM_ACTION, accent, playerSlot < playerCount ? "Confirm player" : "Continue");
    }
    if (fullRedraw || canSelectPlayer != previousCanSelectPlayer) {
        if (canSelectPlayer) {
            drawButton(tft, PREVIOUS_PLAYER, tile, "<");
            drawButton(tft, NEXT_PLAYER, tile, ">");
        } else {
            tft.rectFill(24, 198, 432, 38, background);
        }
    }
    if (fullRedraw || player != previousPlayer || canSelectPlayer != previousCanSelectPlayer) {
        drawSelection(tft, background, 198, 38, player);
    }
    if (fullRedraw || rounds != previousRounds) {
        char number[4];
        std::snprintf(number, sizeof(number), "%u", rounds);
        tft.rectFill(300, 146, 106, 42, background);
        tft.textCenter(300, 146, 106, 42, number);
    }
    previousRounds = rounds;
    previousPlayerCount = playerCount;
    previousPlayerSlot = playerSlot;
    previousPlayer = player;
    previousCanSelectPlayer = canSelectPlayer;
    previousCanChangeCount = canChangeCount;
    previousCanAddPlayer = canAddPlayer;
    previousCanAddRound = canAddRound;
    previousWeapon = weapon;
    previousCanSelectWeapon = canSelectWeapon;
    previousMode = mode;
}

screens::GameSelection::Action screens::GameSelection::handleTouch(int x, int y) const {
    if (headerButton::contains(x, y)) { return Action::Back; }
    if (MODE.contains(x, y)) { return Action::ChangeMode; }
    if (PREVIOUS_WEAPON.contains(x, y)) { return Action::PreviousWeapon; }
    if (NEXT_WEAPON.contains(x, y)) { return Action::NextWeapon; }
    if (FEWER.contains(x, y)) { return Action::FewerRounds; }
    if (MORE.contains(x, y)) { return Action::MoreRounds; }
    if (FEWER_PLAYERS.contains(x, y)) { return Action::FewerPlayers; }
    if (MORE_PLAYERS.contains(x, y)) { return Action::MorePlayers; }
    if (PREVIOUS_PLAYER.contains(x, y)) { return Action::PreviousPlayer; }
    if (NEXT_PLAYER.contains(x, y)) { return Action::NextPlayer; }
    if (BOTTOM_ACTION.contains(x, y)) { return Action::Continue; }
    return Action::None;
}
