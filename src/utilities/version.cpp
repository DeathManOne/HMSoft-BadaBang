/*
 * src/utilities/version.cpp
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

#include "utilities/version.h"
#include "utilities/text.h"

namespace version = utilities::version;

namespace {
    constexpr uint8_t COMPONENT_COUNT = 3;
    constexpr uint8_t COMPONENT_DIGITS = 3;
    constexpr uint32_t COMPONENT_BASE = 1000;
}

bool version::toBuild(const char* const value, uint32_t& build) {
    build = 0;
    if (value == nullptr || value[0] == '\0') { return false; }

    uint32_t parsed = 0;
    uint16_t part = 0;
    uint8_t partIndex = 0;
    uint8_t digits    = 0;

    for (size_t index = 0; value[index] != '\0'; ++index) {
        const char character = value[index];
        if (character == '.') {
            if (digits == 0 || partIndex + 1 >= COMPONENT_COUNT)
                { return false; }
            parsed = parsed * COMPONENT_BASE + part;
            part = 0;
            ++partIndex;
            digits = 0;
            continue;
        }
        if (!utilities::text::isDecimalDigit(character) || digits >= COMPONENT_DIGITS)
            { return false; }
        part = static_cast<uint16_t>(part * 10U + static_cast<uint16_t>(character - '0'));
        ++digits;
    }

    if (partIndex + 1 != COMPONENT_COUNT || digits == 0) { return false; }
    build = parsed * COMPONENT_BASE + part;
    return true;
}

bool version::compare(const char* const left, const char* const right, Comparison& result) {
    uint32_t leftBuild  = 0;
    uint32_t rightBuild = 0;

    if (!toBuild(left, leftBuild) || !toBuild(right, rightBuild)) { return false; }

    if (leftBuild < rightBuild)      { result = Comparison::OLDER; }
    else if (leftBuild > rightBuild) { result = Comparison::NEWER; }
    else                             { result = Comparison::EQUAL; }

    return true;
}
