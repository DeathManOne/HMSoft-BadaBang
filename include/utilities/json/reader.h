/*
 * include/utilities/json/reader.h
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

namespace utilities::json {
    class Reader;

    /**
     * @param content Null-terminated text, or nullptr.
     * @return Three if the text starts with a UTF-8 byte order mark, otherwise zero.
     */
    std::size_t utf8BomSize(const char* content);

    /**
     * @param content Null-terminated text, or nullptr.
     * @return A pointer past the optional UTF-8 byte order mark, or nullptr for null input.
     */
    inline const char* skipUtf8Bom(const char* content) {
        return content ? content + utf8BomSize(content) : nullptr;
    }
    /**
     * @param content Text to inspect.
     * @param offset Starting byte position.
     * @return True when the remaining text contains only JSON whitespace or the offset is at or beyond the end.
     */
    bool isBlank(const std::string& content, std::size_t offset);

    /**
     * @brief Replaces a property with already encoded JSON, or optionally inserts it when missing.
     * @param object Destination JSON object. Modified only on success.
     * @param key Property name. Insertion requires a name that needs no JSON escaping.
     * @param value Encoded JSON value. The caller must supply valid JSON.
     * @param insertIfMissing Whether to insert a missing property.
     * @return True on success, including when a missing property is left absent.
     */
    bool setEncodedField(std::string& object, const char* key, const std::string& value, bool insertIfMissing);

    /**
     * @brief Copies a property's encoded value into another JSON object.
     * @param object Destination JSON object. Modified only on success.
     * @param source Reader for the source object.
     * @param key Property name in both objects.
     * @return True when a unique source property was copied by replacement or insertion.
     */
    bool copyEncodedField(std::string& object, const Reader& source, const char* key);

    /** @brief Allocation-free reader for validated JSON objects. */
    class Reader {
        private:
            static constexpr uint8_t MAX_DEPTH = 8U;

            const char* _begin;
            const char* _end;
            bool _valid;

            enum class Validation { Required, AlreadyValidated };
            Reader(const char* begin, const char* end, Validation validation = Validation::Required);
            bool _findValue(const char* key, const char* &begin, const char* &end, bool* duplicate = nullptr) const;
            template <typename ReadItem>
            bool _visitArray(const char* key, ReadItem readItem, const char** closingBracket) const;
            static bool _skipString  (const char* &cursor, const char* end);
            static bool _skipNumber  (const char* &cursor, const char* end);
            static bool _skipContainer(const char*& cursor, const char* end, uint8_t depth, char opening);
            static bool _skipValue   (const char* &cursor, const char* end, uint8_t depth);
            static bool _skipLiteral (const char* &cursor, const char* end, const char* literal);
            static bool _matchString (const char* &cursor, const char* end, const char* expected);
            static bool _decodeString(const char* begin,   const char* end, char* buffer, size_t size);
            static bool _readCodeUnit(const char*& cursor, const char* end, uint32_t& unit);
        public:
            /**
             * @brief Receives a validated array object and returns true to continue.
             * @note The Reader reference is valid only during the callback.
             */
            using ObjectVisitor = bool (*)(const Reader& object, void* context);

            /** @brief Receives a validated unsigned array element and returns true to continue. */
            using UnsignedVisitor = bool (*)(uint64_t value, void* context);

            /**
             * @brief Visits each element of a named array of unsigned integers in source order.
             * @param key Property name.
             * @param visitor Callback returning true to continue.
             * @param context State passed to the visitor.
             * @return True when the complete array was visited, including an empty array.
             * @note Earlier elements may have reached the visitor before an invalid element stops traversal.
             */
            bool visitUnsigned(const char* key, UnsignedVisitor visitor, void* context) const;

            /**
             * Creates a JSON Reader from a null-terminated object string.
             * The source string must remain valid and unchanged for the entire lifetime
             * of the Reader. The complete JSON object is validated during
             * construction. No dynamic memory allocation is performed.
             *
             * @param content Null-terminated JSON object to read.
             */
            explicit Reader(const char* content);

            /**
             * @brief Finds the raw JSON value of a unique property in the source object.
             * @param key Property name.
             * @param begin First byte of the value on success.
             * @param end First byte after the value on success.
             * @param duplicate Optional output set to true when the property occurs more than once.
             * @return True when the property was found exactly once.
             * @note The returned pointers refer to the input buffer and require it to remain unchanged.
             */
            bool valueRange(const char* key, const char*& begin, const char*& end, bool* duplicate = nullptr) const {
                return _findValue(key, begin, end, duplicate);
            }

            /** @return A pointer to the closing brace in the input buffer, or nullptr for an invalid object. */
            const char* closingBrace() const { return _valid ? _end - 1 : nullptr; }

            /** @return A pointer to the opening brace in the input buffer, or nullptr for an invalid object. */
            const char* openingBrace() const { return _valid ? _begin : nullptr; }

            /**
             * Indicates whether the complete JSON object is structurally valid.
             * @return `true` when the object is valid, otherwise `false`.
             */
            bool valid() const;

            /**
             * Visits each element of a named array of objects in source order.
             * @param key Property name.
             * @param visitor Callback returning true to continue.
             * @param context State passed to the visitor.
             * @param closingBracket Optionally receives the closing bracket address on success.
             * @return True when the complete array was visited.
             * @note Earlier objects may have reached the visitor before traversal fails.
             */
            bool visitObjects(const char* key, ObjectVisitor visitor, void* context, const char** closingBracket = nullptr) const;

            /**
             * Reads a finite floating-point value.
             * The output value is modified only after successful validation.
             * @param key   Property name.
             * @param value Variable receiving the number.
             * @return `true` when the number was read successfully, otherwise `false`.
             */
            bool number(const char* key, double &value) const;

            /**
             * Reads a JSON boolean value.
             * The output value is modified only when the property contains
             * exactly `true` or `false`.
             * @param key   Property name.
             * @param value Variable receiving the boolean.
             * @return `true` when the boolean was read successfully, otherwise `false`.
             */
            bool boolean(const char* key, bool &value) const;

            /**
             * Reads and decodes a JSON string.
             * The destination buffer is cleared before reading and remains
             * empty if the operation fails. The buffer size includes the
             * null terminator.
             * @param key    Property name.
             * @param buffer Destination buffer.
             * @param size   Total destination buffer capacity.
             * @return `true` when the string was read and decoded successfully, otherwise `false`.
             */
            bool string(const char* key, char* buffer, size_t size) const;

            /**
             * Reads an unsigned integer value.
             * Negative, fractional and out-of-range values are rejected.
             * The output value is modified only after successful validation.
             * @param key   Property name.
             * @param value Variable receiving the unsigned integer.
             * @return `true` when the unsigned integer was read successfully, otherwise `false`.
             */
            bool unsignedInteger(const char* key, uint64_t &value) const;
    };
}
