/*
 * src/core/game.cpp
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

#include "core/game.h"

#include <algorithm>

game::game(int countTargets) {
    for (int c = 0; c < countTargets; c++)
        { targets.insert({c + 1, false}); }
}

game::~game() = default;

int game::getCurrentPlayerPosition() {
    if (playerTargets.empty())
        { playerTargets.emplace_back(); }
    return static_cast<int>(playerTargets.size() - 1);
}

int game::countPlayerTargets(int playerPosition) const {
    return playerTargets.at(playerPosition).size();
}

bool game::isOver() const {
    return std::all_of(targets.begin(), targets.end(), [](const std::map<int, bool>::value_type& target) {
        return target.second;
    });
}

bool game::hasTarget(int number) const {
    return targets.find(number) != targets.end();
}

bool game::targetTouched(int playerPosition, int number) {
    const auto target = targets.find(number);
    if (target == targets.end() || target->second) { return false; }

    playerTargets.at(playerPosition).push_back(number);
    target->second = true;
    return true;
}
