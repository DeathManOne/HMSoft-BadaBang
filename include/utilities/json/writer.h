/*
 * include/utilities/json/writer.h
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

namespace utilities::json {
    /**
     * @brief Allocation-free JSON writer backed by a caller-owned buffer.
     * @note A failed write invalidates the writer. Use complete() before consuming the generated text.
     */
    class Writer {
        private:
            /** @brief Maximum number of simultaneously open objects. */
            static constexpr size_t MAX_DEPTH = 8U;
            /** @brief Tracks whether the next property needs a preceding comma. */
            struct Context { bool first; };

            char* _buffer;
            bool _valid;
            bool _hasRoot;
            size_t _size;
            size_t _length;
            size_t _depth;
            Context _contexts[MAX_DEPTH];

            /**
             * @brief Checks whether a value may be written and emits its property prefix when nested.
             * @param key Property name, or nullptr for the root value.
             * @return True when writing the value may proceed.
             */
            bool _beforeValue    (const char* key);
            /**
             * @brief Appends a single character while preserving null termination.
             * @param value Character to append.
             * @return True when the character was appended.
             */
            bool _append         (char value);
            /**
             * @brief Appends a null-terminated string while preserving buffer bounds.
             * @param value Null-terminated text to append.
             * @return True when the complete text was appended.
             */
            bool _append         (const char* value);
            /**
             * @brief Appends formatted text using the remaining buffer capacity.
             * @param format Null-terminated printf-style format string.
             * @param ... Arguments matching the format specifiers.
             * @return True when the formatted text fit in the remaining capacity.
             */
            bool _appendFormatted(const char* format, ...);
            /**
             * @brief Appends a quoted JSON string with the required escapes.
             * @param value Null-terminated text to encode.
             * @return True when the complete quoted string was written.
             */
            bool _appendQuoted   (const char* value);
            /**
             * @brief Appends a bounded byte range and updates the generated length.
             * @param data Bytes to append.
             * @param length Number of bytes to append.
             * @return True when the complete range was written.
             */
            bool _write          (const char* data, size_t length);
            /** @brief Marks the writer invalid and keeps the available buffer null-terminated. */
            void _invalidate();
        public:
            /**
             * Creates a JSON Writer using a caller-provided buffer.
             * The buffer must remain valid for the entire lifetime of the Writer.
             * No dynamic memory allocation is performed.
             * @param buffer Destination buffer for the generated JSON.
             * @param size   Total buffer capacity, including the null terminator.
             */
            Writer(char* buffer, size_t size);

            /**
             * Creates a JSON object.
             * @param key Null for the root object, or a null-terminated property name for a nested object.
             * @return `true` when the object was started successfully, otherwise `false`.
             */
            bool beginObject(const char* key = nullptr);

            /**
             * Closes the current JSON object.
             * @return `true` when the object was closed successfully, otherwise `false`.
             */
            bool endObject();

            /**
             * Writes a JSON string value.
             * @param key   Property name.
             * @param value UTF-8 string to serialize.
             * @return `true` when the string was written successfully, otherwise `false`.
             */
            bool string(const char* key, const char* value);

            /**
             * Writes a JSON boolean value.
             * @param key   Property name.
             * @param value Boolean value.
             * @return `true` when the boolean was written successfully, otherwise `false`.
             */
            bool boolean(const char* key, bool value);

            /**
             * Writes an unsigned integer value.
             * @param key   Property name.
             * @param value Unsigned integer.
             * @return `true` when the unsigned integer was written successfully, otherwise `false`.
             */
            bool unsignedInteger(const char* key, uint64_t value);

            /**
             * Writes a floating-point value.
             * Only finite values are accepted.
             * @param key      Property name.
             * @param value    Floating-point value.
             * @param decimals Number of decimal places (0-9).
             * @return `true` when the number was written successfully, otherwise `false`.
             */
            bool number(const char* key, double value, uint8_t decimals);

            /**
             * Indicates whether the generated JSON is complete and valid.
             * @return `true` when the root value is complete and the Writer remains valid,
             * otherwise `false`.
             */
            bool complete() const;

            /**
             * Returns the length of the generated JSON.
             * @return Generated JSON length in bytes, excluding the null terminator, or zero when incomplete.
             */
            size_t length() const;
    };
}
