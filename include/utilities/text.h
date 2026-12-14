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
#include <cstdint>
#include <string>

namespace utilities::text {
    /**
     * @param value Character to test.
     * @return True when value is an ASCII digit from 0 to 9.
     */
    constexpr bool isDecimalDigit(char value) {
        return value >= '0' && value <= '9';
    }

    /**
     * @param value Numeric value of the digit.
     * @param uppercase Whether letters A through F should be uppercase.
     * @return The hexadecimal digit, or the null character when value exceeds 15.
     */
    constexpr char hexDigit(unsigned value, bool uppercase = false) {
        return value < 10
            ? static_cast<char>('0' + value)
            : value < 16
                ? static_cast<char>((uppercase ? 'A' : 'a') + value - 10)
                : '\0';
    }

    /**
     * @param digit Character to decode.
     * @return The numeric value of an ASCII hexadecimal digit in either case, or -1 for any other character.
     */
    inline int hexDigitValue(char digit) {
        if (isDecimalDigit(digit))        { return digit - '0'; }
        if (digit >= 'A' && digit <= 'F') { return digit - 'A' + 10; }
        if (digit >= 'a' && digit <= 'f') { return digit - 'a' + 10; }
        return -1;
    }

    /**
     * @brief Parses a nonempty range of ASCII decimal digits.
     * @param begin Pointer to the first digit.
     * @param end Pointer one past the last digit.
     * @param value Parsed value. Modified only on success.
     * @return True when the range contains only digits and the value fits in uint64_t.
     */
    bool parseUnsigned(const char* begin, const char* end, uint64_t& value);

    /**
     * @param value Well-formed UTF-8 text.
     * @param maxBytes Maximum prefix length in bytes.
     * @return Length of the longest prefix within the limit that ends on a character boundary.
     */
    std::size_t utf8PrefixSize(const std::string& value, std::size_t maxBytes);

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
