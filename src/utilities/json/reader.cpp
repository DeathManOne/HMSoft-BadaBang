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
#include <limits>
#include "utilities/json/reader.h"

using utilities::json::Reader;

std::size_t utilities::json::utf8BomSize(const char* content) {
    return content && std::strncmp(content, "\xEF\xBB\xBF", 3) == 0 ? 3U : 0U;
}

namespace {
    bool isJsonSpace(char value) {
        return value == ' ' || value == '\t' || value == '\r' || value == '\n';
    }

    bool parseUnsigned(const char* begin, const char* end, uint64_t& value) {
        if (begin == end) { return false; }
        uint64_t parsed = 0;
        for (auto cursor = begin; cursor < end; ++cursor) {
            if (*cursor < '0' || *cursor > '9') { return false; }
            const auto digit = static_cast<unsigned>(*cursor - '0');
            if (parsed > (std::numeric_limits<uint64_t>::max() - digit) / 10) { return false; }
            parsed = parsed * 10 + digit;
        }
        value = parsed;
        return true;
    }
}

bool utilities::json::isBlank(const std::string& content, std::size_t offset) {
    for (; offset < content.size(); ++offset) {
        if (!isJsonSpace(content[offset])) { return false; }
    }
    return true;
}

bool utilities::json::setEncodedField(std::string& object, const char* key, const std::string& value,
                                      bool insertIfMissing) {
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
            end = destination.closingBrace();
            begin = destination.openingBrace() + 1;
            while (begin < end && isJsonSpace(*begin)) { ++begin; }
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

Reader::Reader(const char* const begin, const char* const end) : _begin(begin), _end(end), _valid(false) {
    if (begin == nullptr || end == nullptr || end - begin < 2 || *begin != '{' || end[-1] != '}')
        { return; }
    const char* cursor = begin;

    if (!_skipObject(cursor, end, 1U) || cursor != end)
        { return; }
    _valid = true;
}

bool Reader::_findValue(const char* const key, const char*& begin, const char*& end, bool* duplicate) const {
    if (duplicate) { *duplicate = false; }
    if (!_valid || key == nullptr || key[0] == '\0') { return false; }

    const char* cursor          = _begin + 1;
    const char* const objectEnd = _end - 1;
    const char* foundBegin      = nullptr;
    const char* foundEnd        = nullptr;

    while (cursor < objectEnd) {
        _skipSpaces(cursor, objectEnd);
        if (cursor >= objectEnd) { break; }

        const char* keyCursor = cursor;
        const bool matches    = _matchString(keyCursor, objectEnd, key);

        if (!_skipString(cursor, objectEnd))       { return false; }
        _skipSpaces(cursor, objectEnd);

        if (cursor >= objectEnd || *cursor != ':') { return false; }
        ++cursor;
        _skipSpaces(cursor, objectEnd);

        const char* const valueBegin = cursor;
        if (!_skipValue(cursor, objectEnd, 0U))    { return false; }

        const char* valueEnd = cursor;
        while (valueEnd > valueBegin && (
            valueEnd[-1] == ' '  || valueEnd[-1] == '\t' ||
            valueEnd[-1] == '\r' || valueEnd[-1] == '\n'
        )) { --valueEnd; }

        if (matches) {
            if (foundBegin != nullptr) {
                if (duplicate) { *duplicate = true; }
                return false;
            }
            foundBegin = valueBegin;
            foundEnd   = valueEnd;
        }

        _skipSpaces(cursor, objectEnd);
        if (cursor >= objectEnd) { break; }
        if (*cursor != ',')      { return false; }

        ++cursor;
        const char* next = cursor;
        _skipSpaces(next, objectEnd);

        if (next >= objectEnd) { return false; }
    }

    if (foundBegin == nullptr) { return false; }
    begin = foundBegin;
    end   = foundEnd;
    return true;
}

void Reader::_skipSpaces(const char*& cursor, const char* const end) {
    while (cursor < end && isJsonSpace(*cursor)) { ++cursor; }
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
                if (end - cursor < 5)
                    { return false; }
                for (size_t index = 1U; index <= 4U; ++index) {
                    if (!_isHexDigit(cursor[index]))
                        { return false; }
                }
                cursor += 5;
                continue;
            }

            switch (*cursor) {
                case '"':
                case '\\':
                case '/':
                case 'b':
                case 'f':
                case 'n':
                case 'r':
                case 't':
                    ++cursor;
                    continue;
                default:
                    return false;
            }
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
        if (current < end && _isDigit(*current))
            { return false; }
    } else {
        if (*current < '1' || *current > '9')
            { return false; }
        do { ++current; }
        while (current < end && _isDigit(*current));
    }

    if (current < end && *current == '.') {
        ++current;
        if (current >= end || !_isDigit(*current))
            { return false; }
        do { ++current; }
        while (current < end && _isDigit(*current));
    }

    if (current < end &&(*current == 'e' || *current == 'E')) {
        ++current;
        if (current < end && (*current == '+' || *current == '-'))
            { ++current; }
        if (current >= end || !_isDigit(*current))
            { return false; }
        do { ++current; }
        while (current < end && _isDigit(*current));
    }

    cursor = current;
    return true;
}

bool Reader::_skipObject(const char*& cursor, const char* const end, const uint8_t depth) {
    if (cursor >= end || *cursor != '{' || depth > MAX_DEPTH) { return false; }

    ++cursor;
    _skipSpaces(cursor, end);

    if (cursor < end && *cursor == '}') {
        ++cursor;
        return true;
    }

    while (cursor < end) {
        if (!_skipString(cursor, end))       { return false; }

        _skipSpaces(cursor, end);
        if (cursor >= end || *cursor != ':') { return false; }

        ++cursor;
        if (!_skipValue(cursor, end, depth)) { return false; }

        _skipSpaces(cursor, end);
        if (cursor >= end)                   { return false; }
        if (*cursor == '}') {
            ++cursor;
            return true;
        }
        if (*cursor != ',')                  { return false; }

        ++cursor;
        _skipSpaces(cursor, end);
        if (cursor >= end || *cursor == '}') { return false; }
    }
    return false;
}

bool Reader::_skipArray(const char*& cursor, const char* const end, const uint8_t depth) {
    if (cursor >= end || *cursor != '[' || depth > MAX_DEPTH) { return false; }

    ++cursor;
    _skipSpaces(cursor, end);
    if (cursor < end && *cursor == ']') {
        ++cursor;
        return true;
    }

    while (cursor < end) {
        if (!_skipValue(cursor, end, depth)) { return false; }

        _skipSpaces(cursor, end);
        if (cursor >= end)                   { return false; }
        if (*cursor == ']') {
            ++cursor;
            return true;
        }
        if (*cursor != ',')                  { return false; }

        ++cursor;
        _skipSpaces(cursor, end);
        if (cursor >= end || *cursor == ']') { return false; }
    }
    return false;
}

bool Reader::_skipValue(const char*& cursor, const char* const end, const uint8_t depth) {
    _skipSpaces(cursor, end);

    if (cursor >= end || depth > MAX_DEPTH) { return false; }
    if (*cursor == '"') { return _skipString(cursor, end); }
    if (*cursor == 't') { return _skipLiteral(cursor, end, "true"); }
    if (*cursor == 'f') { return _skipLiteral(cursor, end, "false"); }
    if (*cursor == 'n') { return _skipLiteral(cursor, end, "null"); }

    if (*cursor == '-' || _isDigit(*cursor)) { return _skipNumber(cursor, end); }
    if (*cursor == '{') { return _skipObject(cursor, end, depth + 1U); }
    if (*cursor == '[') { return _skipArray(cursor, end, depth + 1U); }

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

            switch (escaped) {
                case '"':
                    character = '"';
                    break;
                case '\\':
                    character = '\\';
                    break;
                case '/':
                    character = '/';
                    break;
                case 'b':
                    character = '\b';
                    break;
                case 'f':
                    character = '\f';
                    break;
                case 'n':
                    character = '\n';
                    break;
                case 'r':
                    character = '\r';
                    break;
                case 't':
                    character = '\t';
                    break;
                case 'u': {
                    if (end - cursor < 4)
                        { return false; }
                    for (size_t hexIndex = 0U; hexIndex < 4U; ++hexIndex) {
                        if (!_isHexDigit(cursor[hexIndex]))
                            { return false; }
                    }
                    const uint16_t code =
                        static_cast<uint16_t>(_hexValue(cursor[0])) << 12U |
                        static_cast<uint16_t>(_hexValue(cursor[1])) << 8U  |
                        static_cast<uint16_t>(_hexValue(cursor[2])) << 4U  |
                        static_cast<uint16_t>(_hexValue(cursor[3]));
                    cursor += 4;
                    if (code == 0U || code > 0x00FFU)
                        { return false; }
                    character = static_cast<uint8_t>(code);
                    break;
                }
                default:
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

            switch (escaped) {
                case '"':
                    character = '"';
                    break;
                case '\\':
                    character = '\\';
                    break;
                case '/':
                    character = '/';
                    break;
                case 'b':
                    character = '\b';
                    break;
                case 'f':
                    character = '\f';
                    break;
                case 'n':
                    character = '\n';
                    break;
                case 'r':
                    character = '\r';
                    break;
                case 't':
                    character = '\t';
                    break;
                case 'u': {
                    const auto readCodeUnit = [&](uint32_t& unit) {
                        if (contentEnd - cursor < 4) { return false; }
                        unit = 0;
                        for (size_t index = 0; index < 4; ++index) {
                            if (!_isHexDigit(*cursor)) { return false; }
                            unit = (unit << 4U) | _hexValue(*cursor++);
                        }
                        return true;
                    };
                    uint32_t code;
                    if (!readCodeUnit(code) || code == 0) { return false; }
                    if (code >= 0xD800U && code <= 0xDBFFU) {
                        if (contentEnd - cursor < 6 || cursor[0] != '\\' || cursor[1] != 'u') {
                            return false;
                        }
                        cursor += 2;
                        uint32_t low;
                        if (!readCodeUnit(low) || low < 0xDC00U || low > 0xDFFFU) { return false; }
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
                }
                default:
                    return false;
            }
        } else if (character < 0x20U) { return false; }
        if (output + 1U >= size)      { return false; }
        buffer[output++] = static_cast<char>(character);
    }
    buffer[output] = '\0';
    return true;
}

bool Reader::_isDigit(const char value) {
    return value >= '0' && value <= '9';
}

bool Reader::_isHexDigit(const char value) {
    return (value >= '0' && value <= '9') || (value >= 'A' && value <= 'F') || (value >= 'a' && value <= 'f');
}

uint8_t Reader::_hexValue(const char value) {
    if (value >= '0' && value <= '9') { return static_cast<uint8_t>(value - '0'); }
    if (value >= 'A' && value <= 'F') { return static_cast<uint8_t>(value - 'A' + 10); }
    return static_cast<uint8_t>(value - 'a' + 10);
}

Reader::Reader(const char* const content) : _begin(content), _end(content), _valid(false) {
    if (content == nullptr) { return; }
    while (*_end != '\0')   { ++_end; }

    const char* begin = _begin;
    const char* end   = _end;
    _skipSpaces(begin, end);

    while (end > begin && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r' || end[-1] == '\n'))
        { --end; }

    if (end - begin < 2 || *begin != '{' || end[-1] != '}')
        { return;}
    const char* cursor = begin;

    if (!_skipObject(cursor, end, 1U) || cursor != end)
        { return; }
    _begin = begin;
    _end   = end;
    _valid = true;
}

bool Reader::valid() const {
    return _valid;
}

bool Reader::visitObjects(const char* key, ObjectVisitor visitor, void* context,
                          const char** closingBracket) const {
    const char* cursor = nullptr;
    const char* end = nullptr;
    if (visitor == nullptr || !_findValue(key, cursor, end) || *cursor != '[') {
        return false;
    }

    ++cursor;
    _skipSpaces(cursor, end);
    while (cursor < end && *cursor != ']') {
        const char* begin = cursor;
        if (!_skipObject(cursor, end, 2U)) { return false; }
        const Reader item(begin, cursor);
        if (!item.valid() || !visitor(item, context)) { return false; }
        _skipSpaces(cursor, end);
        if (cursor < end && *cursor == ',') {
            ++cursor;
            _skipSpaces(cursor, end);
        }
    }
    if (cursor != end - 1 || *cursor != ']') { return false; }
    if (closingBracket != nullptr) { *closingBracket = cursor; }
    return true;
}

bool Reader::visitUnsigned(const char* key, UnsignedVisitor visitor, void* context) const {
    const char* cursor = nullptr;
    const char* end = nullptr;
    if (!visitor || !_findValue(key, cursor, end) || *cursor != '[') { return false; }
    ++cursor;
    _skipSpaces(cursor, end);

    while (cursor < end - 1) {
        const char* begin = cursor;
        uint64_t value = 0;
        if (!_skipNumber(cursor, end) || !parseUnsigned(begin, cursor, value) || !visitor(value, context)) {
            return false;
        }
        _skipSpaces(cursor, end);
        if (cursor == end - 1) { break; }
        if (cursor >= end || *cursor++ != ',') { return false; }
        _skipSpaces(cursor, end);
        if (cursor >= end - 1) { return false; }
    }
    return cursor == end - 1 && *cursor == ']';
}

bool Reader::number(const char* const key, double& value) const {
    const char* begin = nullptr;
    const char* end   = nullptr;

    if (!_findValue(key, begin, end))  { return false; }
    const size_t length = static_cast<size_t>(end - begin);

    if (length == 0U || length >= 64U) { return false; }
    char buffer[64];

    for (size_t index = 0U; index < length; ++index)
        { buffer[index] = begin[index]; }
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
    if (end - begin == 4 && begin[0] == 't' && begin[1] == 'r' && begin[2] == 'u' && begin[3] == 'e') {
        value = true;
        return true;
    }

    if (end - begin == 5 && begin[0] == 'f' && begin[1] == 'a' && begin[2] == 'l' && begin[3] == 's' && begin[4] == 'e') {
        value = false;
        return true;
    }

    return false;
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

    return _findValue(key, begin, end) && parseUnsigned(begin, end, value);
}
