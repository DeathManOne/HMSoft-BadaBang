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
    /**
     * @brief Adds a duration to a running total and updates the shortest duration.
     * @tparam Duration Unsigned integer type for individual durations.
     * @param milliseconds Duration to add, in milliseconds.
     * @param first Whether this is the first duration for the tracked minimum.
     * @param total Running sum in milliseconds.
     * @param best Shortest duration in milliseconds.
     * @return True when both outputs were processed successfully. On overflow, both are left unchanged.
     */
    template <typename Duration>
    bool accumulate(Duration milliseconds, bool first, uint64_t& total, Duration& best) {
        if (milliseconds > (std::numeric_limits<uint64_t>::max)() - total) { return false; }
        total += milliseconds;

        if (first || milliseconds < best) { best = milliseconds; }
        return true;
    }

    /**
     * @brief Formats a duration as seconds with three millisecond digits and a spaced decimal point.
     * @param buffer Destination for the formatted text.
     * @param size Destination capacity in bytes, including the null terminator.
     * @param milliseconds Duration to display.
     * @param prefix Null-terminated text prepended to the duration.
     * @param showUnit Whether to append the sec unit.
     */
    inline void format(char* buffer, std::size_t size, uint64_t milliseconds, const char* prefix = "", bool showUnit = true) {
        constexpr uint64_t millisecondsPerSecond = 1000;
        std::snprintf(
            buffer, size, "%s%llu . %03llu%s", prefix,
            static_cast<unsigned long long>(milliseconds / millisecondsPerSecond),
            static_cast<unsigned long long>(milliseconds % millisecondsPerSecond),
            showUnit ? " sec" : ""
        );
    }

    /**
     * @param buffer Destination for the formatted text when available.
     * @param size Destination capacity in bytes, including the null terminator.
     * @param milliseconds Duration to display.
     * @param available Whether the duration is available.
     * @param showUnit Whether to append the sec unit.
     * @return The destination buffer when available, or "--" without modifying the buffer.
     */
    inline const char* formatIfAvailable(char* buffer, std::size_t size, uint64_t milliseconds, bool available, bool showUnit = true) {
        if (!available) { return "--"; }
        format(buffer, size, milliseconds, "", showUnit);
        return buffer;
    }
}
