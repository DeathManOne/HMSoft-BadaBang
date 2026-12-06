/*
 * src/database/players.cpp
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

#include "database/players.h"
#include "utilities/json/reader.h"
#include "utilities/json/writer.h"

#include <algorithm>
#include <utility>
#include <cstring>
#include <limits>

namespace players = database::players;
using utilities::json::Reader;

namespace {
    constexpr size_t MAX_PLAYERS = 64;

    std::string alphabeticalKey(const std::string& value) {
        std::string key;
        key.reserve(value.size());
        for (size_t index = 0; index < value.size(); ++index) {
            const auto byte = static_cast<unsigned char>(value[index]);
            if (index + 1 < value.size()) {
                const auto next = static_cast<unsigned char>(value[index + 1]);
                if (byte == 0xC3U && next >= 0x80U && next <= 0xBFU) {
                    constexpr const char* latin = "aaaaaa ceeeeiiiidnooooo ouuuuy  ";
                    const unsigned letter = (next & 0x1FU);
                    if (letter == 6) {
                        key += "ae";
                    } else if (next == 0xBFU) {
                        key += 'y';
                    } else if (latin[letter] != ' ') {
                        key += latin[letter];
                    } else {
                        key += value[index];
                        continue;
                    }
                    ++index;
                    continue;
                }
                if (byte == 0xC5U && (next == 0x92U || next == 0x93U)) {
                    key += "oe";
                    ++index;
                    continue;
                }
            }
            key += static_cast<char>(byte >= 'A' && byte <= 'Z' ? byte + ('a' - 'A') : byte);
        }
        return key;
    }

    void sortRoster(std::vector<players::Player>& roster) {
        std::sort(roster.begin(), roster.end(), [](const players::Player& left, const players::Player& right) {
            const auto leftLast = alphabeticalKey(left.lastname.empty() ? left.firstname : left.lastname);
            const auto rightLast = alphabeticalKey(right.lastname.empty() ? right.firstname : right.lastname);
            if (leftLast != rightLast) { return leftLast < rightLast; }
            const auto leftFirst = alphabeticalKey(left.firstname);
            const auto rightFirst = alphabeticalKey(right.firstname);
            if (leftFirst != rightFirst) { return leftFirst < rightFirst; }
            return left.id < right.id;
        });
    }

    const char* jsonStart(const char* content) {
        return content != nullptr && std::strncmp(content, "\xEF\xBB\xBF", 3) == 0 ? content + 3 : content;
    }

    bool readName(const Reader& object, const char* key, std::string& value) {
        char buffer[64];
        if (!object.string(key, buffer, sizeof(buffer))) { return false; }
        for (const char* cursor = buffer; *cursor != '\0'; ++cursor) {
            const auto character = static_cast<unsigned char>(*cursor);
            if (character < 0x20U || character == 0x7FU) { return false; }
        }
        value = buffer;
        return true;
    }

    struct PlayerFile {
        explicit PlayerFile(std::vector<players::Player>& candidate) : roster(candidate) {}

        std::vector<players::Player>& roster;
        uint64_t maxId = 0;
        bool hasEntries = false;
        const uint64_t* targetId = nullptr;
        const char* targetBegin = nullptr;
        const char* targetEnd = nullptr;
    };

    bool readPlayer(const Reader& object, void* context) {
        auto& file = *static_cast<PlayerFile*>(context);
        auto& roster = file.roster;
        players::Player player{};
        if (!object.unsignedInteger("id", player.id)) { return false; }
        file.hasEntries = true;
        file.maxId = std::max(file.maxId, player.id);
        bool deleted = false;
        if (object.boolean("deleted", deleted) && deleted) { return true; }
        if (roster.size() >= MAX_PLAYERS) { return false; }
        if (file.targetId && *file.targetId == player.id) {
            file.targetBegin = object.openingBrace();
            file.targetEnd = object.closingBrace() + 1;
        }

        const auto duplicate = std::find_if(roster.begin(), roster.end(), [&](const players::Player& saved) {
            return saved.id == player.id;
        });
        if (duplicate != roster.end()) { return false; }

        const bool hasFirstname = readName(object, "firstname", player.firstname);
        const bool hasLastname = readName(object, "lastname", player.lastname);
        if (hasFirstname || hasLastname) {
            if (!hasFirstname || !hasLastname || (player.firstname.empty() && player.lastname.empty()) ||
                !readName(object, "surname", player.surname) ||
                !object.unsignedInteger("count_game_played", player.countGamePlayed)) {
                return false;
            }
        } else {
            if ((!readName(object, "name", player.firstname) &&
                 !readName(object, "username", player.firstname)) || player.firstname.empty()) {
                return false;
            }
            object.unsignedInteger("count_game_played", player.countGamePlayed);
        }
        roster.push_back(std::move(player));
        return true;
    }

    struct CountEdit {
        const char* begin;
        const char* end;
        std::string replacement;
    };

    struct RoundCounts {
        const std::vector<uint64_t>& participantIds;
        std::vector<CountEdit> edits;
    };

    bool editRoundCount(const Reader& object, void* context) {
        auto& round = *static_cast<RoundCounts*>(context);
        uint64_t id = 0;
        if (!object.unsignedInteger("id", id)) { return false; }
        if (std::find(round.participantIds.begin(), round.participantIds.end(), id) ==
            round.participantIds.end()) {
            return true;
        }

        const char* begin = nullptr;
        const char* end = nullptr;
        bool duplicate = false;
        if (!object.valueRange("count_game_played", begin, end, &duplicate)) {
            if (duplicate) { return false; }
            const char* brace = object.closingBrace();
            round.edits.push_back({brace, brace, ",\"count_game_played\":1"});
            return true;
        }
        uint64_t count = 0;
        if (!object.unsignedInteger("count_game_played", count) ||
            count == std::numeric_limits<uint64_t>::max()) {
            return false;
        }
        round.edits.push_back({begin, end, std::to_string(count + 1)});
        return true;
    }

    bool copyField(std::string& entry, const Reader& source, const char* key) {
        const char* incomingBegin = nullptr;
        const char* incomingEnd = nullptr;
        if (!source.valueRange(key, incomingBegin, incomingEnd)) { return false; }

        const Reader destination(entry.c_str());
        const char* begin = nullptr;
        const char* end = nullptr;
        bool duplicate = false;
        if (destination.valueRange(key, begin, end, &duplicate)) {
            entry.replace(begin - entry.c_str(), end - begin, incomingBegin, incomingEnd - incomingBegin);
        } else {
            if (duplicate) { return false; }
            const size_t offset = destination.closingBrace() - entry.c_str();
            entry.insert(offset, std::string(",\"") + key + "\":" + std::string(incomingBegin, incomingEnd));
        }
        return true;
    }
}

bool players::incrementRoundCounts(std::string& content, const std::vector<uint64_t>& participantIds,
                                   std::vector<Player>& roster) {
    RoundCounts round{participantIds, {}};
    if (!Reader(jsonStart(content.c_str())).visitObjects("players", editRoundCount, &round) ||
        round.edits.size() != participantIds.size()) {
        return false;
    }
    const char* source = content.c_str();
    const char* cursor = source;
    std::string updated;
    updated.reserve(content.size());
    for (const auto& edit : round.edits) {
        updated.append(cursor, edit.begin - cursor);
        updated += edit.replacement;
        cursor = edit.end;
    }
    updated.append(cursor, source + content.size() - cursor);
    if (!parse(updated.c_str(), roster)) { return false; }
    content.swap(updated);
    return true;
}

bool players::parse(const char* content, std::vector<Player>& roster) {
    std::vector<Player> candidate;
    PlayerFile file{candidate};
    if (!Reader(jsonStart(content)).visitObjects("players", readPlayer, &file)) { return false; }
    sortRoster(candidate);
    roster.swap(candidate);
    return true;
}

bool players::remove(std::string& content, uint64_t id, std::vector<Player>& roster) {
    std::vector<Player> candidate;
    PlayerFile file{candidate};
    file.targetId = &id;
    if (!Reader(jsonStart(content.c_str())).visitObjects("players", readPlayer, &file) || !file.targetBegin) {
        return false;
    }
    const size_t offset = file.targetBegin - content.c_str();
    const size_t length = file.targetEnd - file.targetBegin;
    content.replace(offset, length, "{\"id\":" + std::to_string(id) + ",\"deleted\":true}");
    return parse(content.c_str(), roster);
}

bool players::update(std::string& content, uint64_t id, const Draft& draft, std::vector<Player>& roster) {
    if (draft.firstname.empty() && draft.lastname.empty()) { return false; }
    if (draft.firstname.size() >= 64 || draft.lastname.size() >= 64 || draft.surname.size() >= 64) { return false; }

    std::vector<Player> candidate;
    PlayerFile file{candidate};
    file.targetId = &id;
    if (!Reader(jsonStart(content.c_str())).visitObjects("players", readPlayer, &file) || !file.targetBegin) {
        return false;
    }
    const auto player = std::find_if(candidate.begin(), candidate.end(), [id](const Player& entry) {
        return entry.id == id;
    });
    if (player == candidate.end()) { return false; }

    char values[1536];
    utilities::json::Writer writer(values, sizeof(values));
    if (!writer.beginObject() || !writer.string("firstname", draft.firstname.c_str()) ||
        !writer.string("lastname", draft.lastname.c_str()) || !writer.string("surname", draft.surname.c_str()) ||
        !writer.unsignedInteger("count_game_played", player->countGamePlayed) || !writer.endObject()) {
        return false;
    }

    std::string entry(file.targetBegin, file.targetEnd);
    const Reader fields(values);
    for (const char* key : {"firstname", "lastname", "surname", "count_game_played"}) {
        if (!copyField(entry, fields, key)) { return false; }
    }
    content.replace(file.targetBegin - content.c_str(), file.targetEnd - file.targetBegin, entry);
    return parse(content.c_str(), roster);
}

bool players::clear(std::string& content) {
    std::vector<Player> candidate;
    PlayerFile file{candidate};
    const Reader root(jsonStart(content.c_str()));
    const char* begin = nullptr;
    const char* end = nullptr;
    if (!root.visitObjects("players", readPlayer, &file) || !root.valueRange("players", begin, end)) {
        return false;
    }
    const std::string reserved = file.maxId == 0 ? "[]" :
        "[{\"id\":" + std::to_string(file.maxId) + ",\"deleted\":true}]";
    content.replace(begin - content.c_str(), end - begin, reserved);
    return true;
}

std::string players::displayName(const Player& player) {
    std::string name = player.lastname;
    if (!player.firstname.empty()) {
        if (!name.empty()) { name += ' '; }
        name += player.firstname;
    }
    if (!player.surname.empty()) {
        name += " (" + player.surname + ")";
    }
    return name;
}

bool players::append(std::string& content, const Draft& draft, std::vector<Player>& roster) {
    if (draft.firstname.empty() && draft.lastname.empty()) { return false; }

    std::vector<Player> candidate;
    PlayerFile file{candidate};
    const char* const begin = content.c_str();
    const char* closingBracket = nullptr;
    if (!Reader(jsonStart(begin)).visitObjects("players", readPlayer, &file, &closingBracket) ||
        candidate.size() >= MAX_PLAYERS) {
        return false;
    }

    if (file.maxId == std::numeric_limits<uint64_t>::max()) { return false; }

    char entry[1536];
    utilities::json::Writer writer(entry, sizeof(entry));
    if (!writer.beginObject() || !writer.unsignedInteger("id", file.maxId + 1) ||
        !writer.string("firstname", draft.firstname.c_str()) ||
        !writer.string("lastname", draft.lastname.c_str()) ||
        !writer.string("surname", draft.surname.c_str()) ||
        !writer.unsignedInteger("count_game_played", 0) || !writer.endObject()) {
        return false;
    }
    const size_t offset = static_cast<size_t>(closingBracket - begin);
    std::string insertion = file.hasEntries ? ",\n    " : "\n    ";
    insertion += entry;
    insertion += '\n';
    content.insert(offset, insertion);
    return parse(content.c_str(), roster);
}
