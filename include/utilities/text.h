/*
 * include/utilities/text.h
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

namespace utilities::text {
    /**
     * @brief Copies a null-terminated string into a fixed-size buffer.
     *
     * A non-null destination with positive capacity is always null-terminated.
     * If the source does not fit, the copied value is truncated and
     * the function returns `false`. A null source is rejected and clears
     * the destination.
     * @param destination     Destination buffer.
     * @param destinationSize Total destination capacity in bytes, including the terminator.
     * @param source          Null-terminated source string.
     * @return `true` when the complete source was copied, otherwise `false`.
     */
    bool copy(char* destination, size_t destinationSize, const char* source);

    /**
     * @brief Checks whether a buffer contains a null terminator within its capacity.
     * @param text     String buffer to inspect.
     * @param capacity Maximum number of bytes to inspect.
     * @return `true` when a null terminator is present within the supplied capacity,
     * otherwise `false`.
     */
    bool isTerminated(const char* text, size_t capacity);

    /**
     * @brief Checks whether a string begins with the supplied prefix.
     *
     * An empty prefix matches every valid string.
     * A null string or prefix returns `false`.
     * @param text   Null-terminated string to inspect.
     * @param prefix Null-terminated prefix to match.
     * @return `true` when the string begins with the complete prefix, otherwise `false`.
     */
    bool startsWith(const char* text, const char* prefix);

    /**
     * @brief Compares two null-terminated strings.
     *
     * Two identical pointers, including two null pointers, are considered
     * equal. A single null pointer is never equal to a valid string.
     * @param left  First string.
     * @param right Second string.
     * @return `true` when both strings are equal, otherwise `false`.
     */
    bool equals(const char* left, const char* right);
}
