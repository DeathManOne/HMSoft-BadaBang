/*
 * include/utilities/version.h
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

namespace utilities::version {
    /** @brief Capacity of a normalized version string, including its terminator. */
    constexpr size_t TEXT_SIZE = 16;

    /** @brief Relative ordering returned when comparing two valid versions. */
    enum class Comparison : uint8_t {
        OLDER, /**< The left version precedes the right version. */
        EQUAL, /**< Both versions have the same numeric representation. */
        NEWER  /**< The left version follows the right version. */
    };

    /**
     * Converts a version string to its numeric build representation.
     * @param value Version in major.minor.patch form, with one to three decimal digits per component.
     * @param build Receives the base-1000 encoding of the three components, or zero on failure.
     * @return `true` when the conversion succeeded, otherwise `false`.
     */
    bool toBuild(const char* value, uint32_t &build);

    /**
     * Compares two version strings.
     * @param left   Left version string.
     * @param right  Right version string.
     * @param result Receives the ordering of left relative to right. Modified only on success.
     * @return `true` when both version strings are valid, otherwise `false`.
     */
    bool compare(const char* left, const char* right, Comparison &result);
}
