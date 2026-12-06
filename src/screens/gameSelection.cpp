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
#include "screens/headerButton.h"

#include <MSP4021.h>
#include <fonts/DejaVuSans_16.h>
#include <fonts/DejaVuSans_Bold_24.h>
#include <cstdio>

namespace {
    struct Button {
        int x;
        int y;
        int width;
        int height;

        bool contains(int px, int py) const {
            return px >= x && px < x + width && py >= y && py < y + height;
        }

        void draw(ST7796S::MSP4021& tft, uint16_t color, const char* label) const {
            tft.rectFill(x, y, width, height, color);
            tft.textCenter(x, y, width, height, label);
        }
    };

    constexpr Button FEWER{250, 146, 50, 42};
    constexpr Button MORE{406, 146, 50, 42};
    constexpr Button FEWER_PLAYERS{250, 96, 50, 42};
    constexpr Button MORE_PLAYERS{406, 96, 50, 42};
    constexpr Button PREVIOUS_PLAYER{24, 198, 50, 38};
    constexpr Button NEXT_PLAYER{406, 198, 50, 38};
    constexpr int WEAPON_Y = 64;
    constexpr int WEAPON_HEIGHT = 28;
    constexpr Button PREVIOUS_WEAPON{24, WEAPON_Y, 50, WEAPON_HEIGHT};
    constexpr Button NEXT_WEAPON{406, WEAPON_Y, 50, WEAPON_HEIGHT};
    constexpr Button BACK{screens::headerButton::X, screens::headerButton::Y,
                          screens::headerButton::WIDTH, screens::headerButton::HEIGHT};
    constexpr Button CONTINUE{24, 246, 432, 50};
    constexpr Button MODE{24, 20, 248, 40};

    void drawSelection(ST7796S::MSP4021& tft, uint16_t background, int y, int height, std::string label) {
        while (!label.empty() && tft.textWidth(label.c_str()) > 315) {
            size_t end = label.size() - 1;
            while (end > 0 && (static_cast<unsigned char>(label[end]) & 0xC0U) == 0x80U) { --end; }
            label.resize(end);
        }
        tft.rectFill(80, y, 320, height, background);
        tft.textCenter(80, y, 320, height, label.c_str());
    }
}

void screens::GameSelection::draw(ST7796S::MSP4021& tft, unsigned rounds, unsigned playerCount,
                                   unsigned playerSlot, const std::string& player,
                                   bool canSelectPlayer, bool canChangeCount, bool canAddPlayer, bool canAddRound,
                                   const std::string& weapon, bool canSelectWeapon, bool fullRedraw,
                                   services::gameplay::Mode mode) {
    const uint16_t background = tft.rgb(17, 26, 38);
    const uint16_t tile = tft.rgb(40, 54, 72);
    const uint16_t accent = tft.rgb(0, 112, 99);
    tft.setTextColor(tft.rgb(245, 248, 252));
    if (fullRedraw) {
        tft.fillScreen(background);
    }
    if (fullRedraw || mode != previousMode) {
        char label[24];
        std::snprintf(label, sizeof(label), "Mode %s  >", services::gameplay::modeCode(mode));
        tft.setFont(ST7796S::DejaVuSans_Bold_24);
        MODE.draw(tft, tile, label);
        tft.setFont(ST7796S::DejaVuSans_16);
        tft.rectFill(24, 298, 432, 22, background);
        tft.textCenter(24, 298, 432, 22, mode == services::gameplay::Mode::Ordered
            ? "Target order: 1 > 2 > 3 > 4" : "Hit targets in any order");
    }
    tft.setFont(ST7796S::DejaVuSans_16);
    if (fullRedraw) {
        tft.textCenterLeft(24, 96, 220, 42, "Number of players");
        tft.textCenterLeft(24, 146, 220, 42, "Number of rounds");
        FEWER.draw(tft, tile, "-");
    }
    if (fullRedraw || canAddRound != previousCanAddRound) {
        MORE.draw(tft, canAddRound ? tile : background, canAddRound ? "+" : "");
    }
    if (fullRedraw || canSelectWeapon != previousCanSelectWeapon) {
        PREVIOUS_WEAPON.draw(tft, canSelectWeapon ? tile : background, canSelectWeapon ? "<" : "");
        NEXT_WEAPON.draw(tft, canSelectWeapon ? tile : background, canSelectWeapon ? ">" : "");
    }
    if (fullRedraw || weapon != previousWeapon) {
        drawSelection(tft, background, WEAPON_Y, WEAPON_HEIGHT, weapon.empty() ? "No weapon" : "Weapon: " + weapon);
    }
    if (fullRedraw || canChangeCount != previousCanChangeCount) {
        if (canChangeCount) {
            FEWER_PLAYERS.draw(tft, tile, "-");
        } else {
            tft.rectFill(250, 96, 50, 42, background);
        }
    }
    if (fullRedraw || canAddPlayer != previousCanAddPlayer) {
        MORE_PLAYERS.draw(tft, canAddPlayer ? tile : background, canAddPlayer ? "+" : "");
    }
    if (fullRedraw || playerCount != previousPlayerCount) {
        char number[12];
        std::snprintf(number, sizeof(number), "%u", playerCount);
        tft.rectFill(300, 96, 106, 42, background);
        tft.textCenter(300, 96, 106, 42, number);
    }
    if (fullRedraw || playerSlot != previousPlayerSlot || playerCount != previousPlayerCount) {
        BACK.draw(tft, tile, playerSlot > 1 ? "Previous" : "Home");
        CONTINUE.draw(tft, accent, playerSlot < playerCount ? "Confirm player" : "Continue");
    }
    if (fullRedraw || canSelectPlayer != previousCanSelectPlayer) {
        if (canSelectPlayer) {
            PREVIOUS_PLAYER.draw(tft, tile, "<");
            NEXT_PLAYER.draw(tft, tile, ">");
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
    if (BACK.contains(x, y)) { return Action::Back; }
    if (MODE.contains(x, y)) { return Action::ChangeMode; }
    if (PREVIOUS_WEAPON.contains(x, y)) { return Action::PreviousWeapon; }
    if (NEXT_WEAPON.contains(x, y)) { return Action::NextWeapon; }
    if (FEWER.contains(x, y)) { return Action::FewerRounds; }
    if (MORE.contains(x, y)) { return Action::MoreRounds; }
    if (FEWER_PLAYERS.contains(x, y)) { return Action::FewerPlayers; }
    if (MORE_PLAYERS.contains(x, y)) { return Action::MorePlayers; }
    if (PREVIOUS_PLAYER.contains(x, y)) { return Action::PreviousPlayer; }
    if (NEXT_PLAYER.contains(x, y)) { return Action::NextPlayer; }
    if (CONTINUE.contains(x, y)) { return Action::Continue; }
    return Action::None;
}
