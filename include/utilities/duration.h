/*
 * include/utilities/duration.h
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

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <limits>

namespace utilities::duration {
    template <typename Duration>
    bool accumulate(Duration milliseconds, bool first, uint64_t& total, Duration& best) {
        if (milliseconds > (std::numeric_limits<uint64_t>::max)() - total) { return false; }
        total += milliseconds;
        if (first || milliseconds < best) { best = milliseconds; }
        return true;
    }

    /** @brief Formats a duration as seconds with a spaced millisecond separator. */
    inline void format(char* buffer, std::size_t size, uint64_t milliseconds, const char* prefix = "",
                       bool showUnit = true) {
        constexpr uint64_t millisecondsPerSecond = 1000;
        std::snprintf(buffer, size, "%s%llu . %03llu%s", prefix,
                      static_cast<unsigned long long>(milliseconds / millisecondsPerSecond),
                      static_cast<unsigned long long>(milliseconds % millisecondsPerSecond),
                      showUnit ? " sec" : "");
    }

    inline const char* formatIfAvailable(char* buffer, std::size_t size, uint64_t milliseconds,
                                         bool available, bool showUnit = true) {
        if (!available) { return "--"; }
        format(buffer, size, milliseconds, "", showUnit);
        return buffer;
    }
}
