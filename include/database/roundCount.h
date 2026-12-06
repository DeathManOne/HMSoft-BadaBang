/*
 * include/database/roundCount.h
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

#include "utilities/json/reader.h"

#include <limits>
#include <string>

namespace database::roundCount {
    constexpr char KEY[] = "count_game_played";

    struct Edit {
        const char* begin = nullptr;
        const char* end = nullptr;
        std::string replacement;
    };

    inline bool prepareIncrement(const utilities::json::Reader& object, Edit& edit) {
        bool duplicate = false;
        if (!object.valueRange(KEY, edit.begin, edit.end, &duplicate)) {
            if (duplicate) { return false; }
            edit.begin = edit.end = object.closingBrace();
            edit.replacement = ",\"";
            edit.replacement += KEY;
            edit.replacement += "\":1";
            return true;
        }

        uint64_t count = 0;
        if (!object.unsignedInteger(KEY, count) ||
            count == std::numeric_limits<uint64_t>::max()) {
            return false;
        }
        edit.replacement = std::to_string(count + 1);
        return true;
    }
}
