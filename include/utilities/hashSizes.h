/*
 * include/utilities/hashSizes.h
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

namespace utilities::hash {
    /**
     * Size of a SHA-256 digest in bytes.
     */
    constexpr size_t SHA256_DIGEST_SIZE = 32;

    /** @brief Number of hexadecimal digits in a SHA-256 digest, excluding the null terminator. */
    constexpr size_t SHA256_HEX_LENGTH  = SHA256_DIGEST_SIZE * 2;

    /**
     * Size of a null-terminated SHA-256 hexadecimal string.
     */
    constexpr size_t SHA256_TEXT_SIZE   = SHA256_HEX_LENGTH  + 1;
}
