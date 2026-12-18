/*
 * src/utilities/json/reader.cpp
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

#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include "utilities/json/reader.h"
#include "utilities/text.h"

using utilities::json::Reader;

std::size_t utilities::json::utf8BomSize(const char* content) {
    return content && std::strncmp(content, "\xEF\xBB\xBF", 3) == 0 ? 3U : 0U;
}

namespace {
    constexpr char TRUE_LITERAL[] = "true";
    constexpr char FALSE_LITERAL[] = "false";

    const char* booleanLiteral(char first) {
        return first == TRUE_LITERAL[0] ? TRUE_LITERAL : first == FALSE_LITERAL[0] ? FALSE_LITERAL : nullptr;
    }

    bool decodeSimpleEscape(char escaped, uint8_t& value) {
        switch (escaped) {
            case '"':
            case '\\':
            case '/': value = static_cast<uint8_t>(escaped); return true;
            case 'b': value = '\b'; return true;
            case 'f': value = '\f'; return true;
            case 'n': value = '\n'; return true;
            case 'r': value = '\r'; return true;
            case 't': value = '\t'; return true;
            default: return false;
        }
    }

    bool isJsonSpace(char value) {
        return value == ' ' || value == '\t' || value == '\r' || value == '\n';
    }

    bool hasKeyName(const char* key) {
        return key != nullptr && key[0] != '\0';
    }

    void skipJsonSpaces(const char*& cursor, const char* end) {
        while (cursor < end && isJsonSpace(*cursor)) { ++cursor; }
    }

    const char* trimTrailingSpaces(const char* begin, const char* end) {
        while (end > begin && isJsonSpace(end[-1])) { --end; }
        return end;
    }

}

bool utilities::json::isBlank(const std::string& content, std::size_t offset) {
    if (offset >= content.size()) { return true; }
    const char* cursor = content.data() + offset;
    const char* end = content.data() + content.size();
    skipJsonSpaces(cursor, end);
    return cursor == end;
}

bool utilities::json::setEncodedField(std::string& object, const char* key, const std::string& value,
                                      bool insertIfMissing) {
    if (!hasKeyName(key)) { return false; }
    const Reader destination(object.c_str());
    if (!destination.valid()) { return false; }

    const char* begin = nullptr;
    const char* end = nullptr;
    bool duplicate = false;
    if (destination.valueRange(key, begin, end, &duplicate)) {
        object.replace(begin - object.c_str(), end - begin, value);
    } else {
        if (duplicate) { return false; }
        if (insertIfMissing) {
            for (const char* character = key; *character != '\0'; ++character) {
                if (*character == '"' || *character == '\\' || static_cast<uint8_t>(*character) < 0x20U) {
                    return false;
                }
            }
            end = destination.closingBrace();
            begin = destination.openingBrace() + 1;
            skipJsonSpaces(begin, end);
            const char* separator = begin == end ? "" : ",";
            object.insert(end - object.c_str(), std::string(separator) + "\"" + key + "\":" + value);
        }
    }
    return true;
}

bool utilities::json::copyEncodedField(std::string& object, const Reader& source, const char* key) {
    const char* begin = nullptr;
    const char* end = nullptr;
    if (!source.valueRange(key, begin, end)) { return false; }
    return setEncodedField(object, key, std::string(begin, end), true);
}

Reader::Reader(const char* const begin, const char* const end, Validation validation)
    : _begin(begin), _end(end), _valid(false) {
    if (begin == nullptr || end == nullptr || end - begin < 2 || *begin != '{' || end[-1] != '}')
        { return; }
    const char* cursor = begin;
    if (validation == Validation::Required && (!_skipContainer(cursor, end, 1U, '{') || cursor != end))
        { return; }
    _valid = true;
}

bool Reader::_findValue(const char* const key, const char*& begin, const char*& end, bool* duplicate) const {
    if (duplicate) { *duplicate = false; }
    if (!_valid || !hasKeyName(key)) { return false; }

    const char* cursor          = _begin + 1;
    const char* const objectEnd = _end - 1;
    const char* foundBegin      = nullptr;
    const char* foundEnd        = nullptr;

    while (cursor < objectEnd) {
        skipJsonSpaces(cursor, objectEnd);
        if (cursor >= objectEnd) { break; }

        const char* keyCursor = cursor;
        const bool matches    = _matchString(keyCursor, objectEnd, key);

        if (!_skipString(cursor, objectEnd))       { return false; }
        skipJsonSpaces(cursor, objectEnd);

        if (cursor >= objectEnd || *cursor != ':') { return false; }
        ++cursor;
        skipJsonSpaces(cursor, objectEnd);

        const char* const valueBegin = cursor;
        if (!_skipValue(cursor, objectEnd, 0U))    { return false; }

        if (matches) {
            if (foundBegin != nullptr) {
                if (duplicate) { *duplicate = true; }
                return false;
            }
            foundBegin = valueBegin;
            foundEnd   = cursor;
        }

        skipJsonSpaces(cursor, objectEnd);
        if (cursor >= objectEnd) { break; }
        if (*cursor != ',')      { return false; }

        ++cursor;
        const char* next = cursor;
        skipJsonSpaces(next, objectEnd);

        if (next >= objectEnd) { return false; }
    }

    if (foundBegin == nullptr) { return false; }
    begin = foundBegin;
    end   = foundEnd;
    return true;
}

bool Reader::_readCodeUnit(const char*& cursor, const char* const end, uint32_t& unit) {
    if (end - cursor < 4) { return false; }
    uint32_t value = 0;
    for (size_t index = 0; index < 4; ++index) {
        const int digit = utilities::text::hexDigitValue(cursor[index]);
        if (digit < 0) { return false; }
        value = (value << 4U) | static_cast<uint32_t>(digit);
    }
    cursor += 4;
    unit = value;
    return true;
}

bool Reader::_skipString(const char*& cursor, const char* const end) {
    if (cursor >= end || *cursor != '"') { return false; }

    ++cursor;
    while (cursor < end) {
        if (*cursor == '\\') {
            ++cursor;
            if (cursor >= end)
                { return false; }
            if (*cursor == 'u') {
                ++cursor;
                uint32_t unit;
                if (!_readCodeUnit(cursor, end, unit)) { return false; }
                continue;
            }

            uint8_t ignored;
            if (!decodeSimpleEscape(*cursor++, ignored)) { return false; }
            continue;
        }

        if (*cursor == '"') {
            ++cursor;
            return true;
        }

        if (static_cast<uint8_t>(*cursor) < 0x20U)
            { return false; }
        ++cursor;
    }
    return false;
}

bool Reader::_skipNumber(const char*& cursor, const char* const end) {
    if (cursor == nullptr || cursor >= end) { return false; }

    const char* current = cursor;
    if (*current == '-') {
        ++current;
        if (current >= end)
            { return false; }
    }

    if (*current == '0') {
        ++current;
        if (current < end && text::isDecimalDigit(*current))
            { return false; }
    } else {
        if (!text::isDecimalDigit(*current))
            { return false; }
        do { ++current; }
        while (current < end && text::isDecimalDigit(*current));
    }

    if (current < end && *current == '.') {
        ++current;
        if (current >= end || !text::isDecimalDigit(*current))
            { return false; }
        do { ++current; }
        while (current < end && text::isDecimalDigit(*current));
    }

    if (current < end &&(*current == 'e' || *current == 'E')) {
        ++current;
        if (current < end && (*current == '+' || *current == '-'))
            { ++current; }
        if (current >= end || !text::isDecimalDigit(*current))
            { return false; }
        do { ++current; }
        while (current < end && text::isDecimalDigit(*current));
    }

    cursor = current;
    return true;
}

bool Reader::_skipContainer(const char*& cursor, const char* const end, uint8_t depth, char opening) {
    if (cursor >= end || *cursor != opening || depth > MAX_DEPTH) { return false; }

    const bool object = opening == '{';
    const char closing = object ? '}' : ']';
    ++cursor;
    skipJsonSpaces(cursor, end);
    if (cursor < end && *cursor == closing) {
        ++cursor;
        return true;
    }

    while (cursor < end) {
        if (object) {
            if (!_skipString(cursor, end)) { return false; }
            skipJsonSpaces(cursor, end);
            if (cursor >= end || *cursor != ':') { return false; }
            ++cursor;
        }
        if (!_skipValue(cursor, end, depth)) { return false; }

        skipJsonSpaces(cursor, end);
        if (cursor >= end)                   { return false; }
        if (*cursor == closing) {
            ++cursor;
            return true;
        }
        if (*cursor != ',')                  { return false; }

        ++cursor;
        skipJsonSpaces(cursor, end);
        if (cursor >= end || *cursor == closing) { return false; }
    }
    return false;
}

bool Reader::_skipValue(const char*& cursor, const char* const end, const uint8_t depth) {
    skipJsonSpaces(cursor, end);

    if (cursor >= end || depth > MAX_DEPTH) { return false; }
    if (*cursor == '"') { return _skipString(cursor, end); }
    if (const char* literal = booleanLiteral(*cursor)) { return _skipLiteral(cursor, end, literal); }
    if (*cursor == 'n') { return _skipLiteral(cursor, end, "null"); }

    if (*cursor == '-' || text::isDecimalDigit(*cursor)) { return _skipNumber(cursor, end); }
    if (*cursor == '{' || *cursor == '[') { return _skipContainer(cursor, end, depth + 1U, *cursor); }

    return false;
}

bool Reader::_skipLiteral(const char*& cursor, const char* const end, const char* const literal) {
    if (cursor == nullptr || literal == nullptr) { return false; }

    const char* current = cursor;
    size_t index        = 0U;

    while (literal[index] != '\0') {
        if (current >= end || *current != literal[index])
            { return false; }
        ++current;
        ++index;
    }

    cursor = current;
    return true;
}

bool Reader::_matchString(const char*& cursor, const char* const end, const char* const expected) {
    if (cursor >= end || *cursor != '"' || expected == nullptr) { return false; }

    ++cursor;
    size_t index = 0U;

    while (cursor < end && *cursor != '"') {
        uint8_t character = static_cast<uint8_t>(*cursor++);

        if (character == '\\') {
            if (cursor >= end)
                { return false; }
            const char escaped = *cursor++;

            if (escaped == 'u') {
                uint32_t code;
                if (!_readCodeUnit(cursor, end, code) || code == 0U || code > 0x00FFU) { return false; }
                character = static_cast<uint8_t>(code);
            } else if (!decodeSimpleEscape(escaped, character)) {
                return false;
            }
        } else if (character < 0x20U) { return false; }

        if (expected[index] == '\0' || character != static_cast<uint8_t>(expected[index]))
            { return false; }
        ++index;
    }

    if (cursor >= end || *cursor != '"' || expected[index] != '\0')
        { return false;}
    ++cursor;
    return true;
}

bool Reader::_decodeString(const char* const begin, const char* const end, char* const buffer, const size_t size) {
    if (begin == nullptr  || end == nullptr ||
        buffer == nullptr || size == 0U     ||
        end - begin < 2   || *begin != '"'  || end[-1] != '"'
    ) { return false; }

    size_t output                = 0U;
    const char* cursor           = begin + 1;
    const char* const contentEnd = end - 1;
    buffer[0] = '\0';

    while (cursor < contentEnd) {
        uint8_t character = static_cast<uint8_t>(*cursor++);
        if (character == '\\') {
            if (cursor >= contentEnd)
                { return false; }
            const char escaped = *cursor++;

            if (escaped == 'u') {
                uint32_t code;
                if (!_readCodeUnit(cursor, contentEnd, code) || code == 0) { return false; }
                if (code >= 0xD800U && code <= 0xDBFFU) {
                    if (contentEnd - cursor < 6 || cursor[0] != '\\' || cursor[1] != 'u') {
                        return false;
                    }
                    cursor += 2;
                    uint32_t low;
                    if (!_readCodeUnit(cursor, contentEnd, low) || low < 0xDC00U || low > 0xDFFFU) {
                        return false;
                    }
                    code = 0x10000U + ((code - 0xD800U) << 10U) + (low - 0xDC00U);
                } else if (code >= 0xDC00U && code <= 0xDFFFU) {
                    return false;
                }

                const size_t count = code < 0x80U ? 1U : code < 0x800U ? 2U : code < 0x10000U ? 3U : 4U;
                if (count >= size - output) { return false; }
                for (size_t index = count - 1; index > 0; --index) {
                    buffer[output + index] = static_cast<char>(0x80U | (code & 0x3FU));
                    code >>= 6U;
                }
                constexpr uint8_t prefix[] = {0, 0xC0U, 0xE0U, 0xF0U};
                buffer[output] = static_cast<char>(prefix[count - 1] | code);
                output += count;
                continue;
            } else if (!decodeSimpleEscape(escaped, character)) {
                return false;
            }
        } else if (character < 0x20U) { return false; }
        if (output + 1U >= size)      { return false; }
        buffer[output++] = static_cast<char>(character);
    }
    buffer[output] = '\0';
    return true;
}

Reader::Reader(const char* const content) : _begin(content), _end(content), _valid(false) {
    if (content == nullptr) { return; }
    const char* begin = content;
    const char* end = content + std::strlen(content);
    skipJsonSpaces(begin, end);
    *this = Reader(begin, trimTrailingSpaces(begin, end));
}

bool Reader::valid() const {
    return _valid;
}

template <typename ReadItem>
bool Reader::_visitArray(const char* key, ReadItem readItem, const char** closingBracket) const {
    const char* cursor = nullptr;
    const char* end = nullptr;
    if (!_findValue(key, cursor, end) || *cursor != '[') { return false; }

    const char* const closing = end - 1;
    ++cursor;
    skipJsonSpaces(cursor, end);
    while (cursor < closing) {
        if (!readItem(cursor, end)) { return false; }
        skipJsonSpaces(cursor, end);
        if (cursor == closing) { break; }
        if (cursor >= closing || *cursor++ != ',') { return false; }
        skipJsonSpaces(cursor, end);
        if (cursor >= closing) { return false; }
    }
    if (cursor != closing || *cursor != ']') { return false; }
    if (closingBracket != nullptr) { *closingBracket = cursor; }
    return true;
}

bool Reader::visitObjects(const char* key, ObjectVisitor visitor, void* context,
                          const char** closingBracket) const {
    if (!visitor) { return false; }
    return _visitArray(key, [&](const char*& cursor, const char* end) -> bool {
        const char* begin = cursor;
        if (!_skipContainer(cursor, end, 2U, '{')) { return false; }
        const Reader item(begin, cursor, Validation::AlreadyValidated);
        return item.valid() && visitor(item, context);
    }, closingBracket);
}

bool Reader::visitUnsigned(const char* key, UnsignedVisitor visitor, void* context) const {
    if (!visitor) { return false; }
    return _visitArray(key, [&](const char*& cursor, const char* end) -> bool {
        const char* begin = cursor;
        uint64_t value = 0;
        return _skipNumber(cursor, end) && text::parseUnsigned(begin, cursor, value) && visitor(value, context);
    }, nullptr);
}

bool Reader::number(const char* const key, double& value) const {
    const char* begin = nullptr;
    const char* end   = nullptr;

    if (!_findValue(key, begin, end))  { return false; }
    const size_t length = static_cast<size_t>(end - begin);

    char buffer[64];
    if (length == 0U || length >= sizeof(buffer)) { return false; }

    std::memcpy(buffer, begin, length);
    buffer[length] = '\0';

    errno               = 0;
    char* parseEnd      = nullptr;
    const double parsed = std::strtod(buffer, &parseEnd);

    if (parseEnd == buffer || *parseEnd != '\0' || errno == ERANGE || !std::isfinite(parsed))
        { return false; }
    value = parsed;
    return true;
}

bool Reader::boolean(const char* const key, bool& value) const {
    const char* begin = nullptr;
    const char* end   = nullptr;

    if (!_findValue(key, begin, end)) { return false; }
    const char* cursor = begin;
    const char* literal = booleanLiteral(*begin);
    if (!_skipLiteral(cursor, end, literal) || cursor != end) { return false; }
    value = literal == TRUE_LITERAL;
    return true;
}

bool Reader::string(const char* const key, char* const buffer, const size_t size) const {
    if (buffer == nullptr || size == 0U) { return false; }

    buffer[0]         = '\0';
    const char* begin = nullptr;
    const char* end   = nullptr;

    if (!_findValue(key, begin, end))             { return false; }
    if (!_decodeString(begin, end, buffer, size)) {
        buffer[0] = '\0';
        return false;
    }
    return true;
}

bool Reader::unsignedInteger(const char* const key, uint64_t& value) const {
    const char* begin = nullptr;
    const char* end   = nullptr;

    return _findValue(key, begin, end) && text::parseUnsigned(begin, end, value);
}
