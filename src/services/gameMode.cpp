/*
 * src/services/gameMode.cpp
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

#include "services/gameMode.h"

#include <esp_random.h>
#include <cstring>
#include <limits>

namespace gameplay = services::gameplay;

namespace {
    /** @brief Stable archive IDs and their target sequences in numerical mode order. */
    constexpr gameplay::ModeDefinition MODE_DEFINITIONS[] = {
        {"01", nullptr},
        {"02", "1234"},
        {"03", "1243"},
        {"04", "1324"},
        {"05", "1342"},
        {"06", "1423"},
        {"07", "1432"},
        {"08", "2134"},
        {"09", "2143"},
        {"10", "2314"},
        {"11", "2341"},
        {"12", "2413"},
        {"13", "2431"},
        {"14", "3124"},
        {"15", "3142"},
        {"16", "3214"},
        {"17", "3241"},
        {"18", "3412"},
        {"19", "3421"},
        {"20", "4123"},
        {"21", "4132"},
        {"22", "4213"},
        {"23", "4231"},
        {"24", "4312"},
        {"25", "4321"},
        {"26", nullptr}
    };
    static_assert(sizeof(MODE_DEFINITIONS) / sizeof(MODE_DEFINITIONS[0]) == gameplay::MODE_COUNT,
                  "The mode catalogue must contain all supported modes");
}

const gameplay::ModeDefinition& gameplay::modeDefinition(Mode mode) {
    return MODE_DEFINITIONS[modeIndex(isValidMode(mode) ? mode : Mode::FreeOrder)];
}

const char* gameplay::modeCode(Mode mode) {
    return modeDefinition(mode).code;
}

bool gameplay::parseModeCode(const char* code, Mode& mode) {
    if (!code) { return false; }
    for (unsigned id = 1; id <= MODE_COUNT; ++id) {
        const auto candidate = static_cast<Mode>(id);
        if (std::strcmp(code, modeCode(candidate)) == 0) {
            mode = candidate;
            return true;
        }
    }
    return false;
}

gameplay::Mode gameplay::randomFixedMode() {
    constexpr uint32_t first = static_cast<uint32_t>(Mode::Ordered);
    constexpr uint32_t count = static_cast<uint32_t>(Mode::Random) - first;
    constexpr uint32_t maximum = (std::numeric_limits<uint32_t>::max)();
    constexpr uint32_t limit = maximum - maximum % count;

    // Reject the incomplete final group so every fixed mode has the same selection probability.
    uint32_t sample;
    do {
        sample = esp_random();
    } while (sample >= limit);

    return static_cast<Mode>(first + sample % count);
}
