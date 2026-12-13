/*
 * src/utilities/text.cpp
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

#include <cstring>
#include <limits>
#include "utilities/text.h"

namespace text = utilities::text;

std::size_t text::utf8PrefixSize(const std::string& value, std::size_t maxBytes) {
    if (maxBytes >= value.size()) { return value.size(); }
    while (maxBytes > 0 && (static_cast<unsigned char>(value[maxBytes]) & 0xC0U) == 0x80U) {
        --maxBytes;
    }
    return maxBytes;
}

bool text::parseUnsigned(const char* begin, const char* end, uint64_t& value) {
    if (!begin || !end || begin >= end) { return false; }
    uint64_t parsed = 0;
    for (auto cursor = begin; cursor < end; ++cursor) {
        if (!isDecimalDigit(*cursor)) { return false; }
        const auto digit = static_cast<unsigned>(*cursor - '0');
        if (parsed > ((std::numeric_limits<uint64_t>::max)() - digit) / 10) { return false; }
        parsed = parsed * 10 + digit;
    }
    value = parsed;
    return true;
}

bool text::copy(char* const destination, const size_t destinationSize, const char* const source) {
    if (destination == nullptr || destinationSize == 0U)
        { return false; }
    destination[0] = '\0';

    if (source == nullptr)
        { return false; }
    size_t copyIndex = 0U;

    while (copyIndex + 1U < destinationSize && source[copyIndex] != '\0') {
        destination[copyIndex] = source[copyIndex];
        ++copyIndex;
    }

    destination[copyIndex] = '\0';
    return source[copyIndex] == '\0';
}

bool text::isTerminated(const char* const value, const size_t capacity) {
    return value != nullptr && capacity > 0U && std::memchr(value, '\0', capacity) != nullptr;
}

bool text::equals(const char* const left, const char* const right) {
    if (left == right)                       { return true; }
    if (left == nullptr || right == nullptr) { return false; }

    size_t characterIndex = 0U;
    while (left[characterIndex] != '\0' && right[characterIndex] != '\0') {
        if (left[characterIndex] != right[characterIndex])
            { return false; }
        ++characterIndex;
    }
    return left[characterIndex] == '\0' && right[characterIndex] == '\0';
}
