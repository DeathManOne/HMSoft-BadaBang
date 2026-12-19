/*
 * src/games/ordered.cpp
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

#include "games/ordered.h"
#include <cstring>

gameModeOrdered::gameModeOrdered(int countTargets, services::gameplay::Mode mode)
    : game(countTargets), sequence(services::gameplay::modeDefinition(mode).sequence) {}

bool gameModeOrdered::targetTouched(int playerPosition, int number) {
    const int required = nextTarget(playerPosition);
    return required != 0 && number == required && game::targetTouched(playerPosition, number);
}

int gameModeOrdered::nextTarget(int playerPosition) const {
    const int position = countPlayerTargets(playerPosition);
    if (!sequence || static_cast<std::size_t>(position) >= std::strlen(sequence)) { return 0; }
    const int required = sequence[position] - '0';
    return hasTarget(required) ? required : 0;
}
