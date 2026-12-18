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
#include "database/roundCount.h"
#include "utilities/json/reader.h"
#include "utilities/json/writer.h"

#include <algorithm>
#include <utility>
#include <limits>

namespace players = database::players;
using utilities::json::Reader;

namespace {
    constexpr size_t MAX_PLAYERS   = 64;
    constexpr char ID_KEY[]        = "id";
    constexpr char DELETED_KEY[]   = "deleted";
    constexpr char FIRSTNAME_KEY[] = "firstname";
    constexpr char LASTNAME_KEY[]  = "lastname";
    constexpr char SURNAME_KEY[]   = "surname";

    std::string deletedPlayerEntry(uint64_t id) {
        return std::string("{\"") + ID_KEY + "\":" + std::to_string(id) + ",\"" + DELETED_KEY + "\":true}";
    }

    bool writePlayerFields(utilities::json::Writer& writer, const players::Draft& draft, uint64_t roundCount) {
        return writer.string(FIRSTNAME_KEY, draft.firstname.c_str()) &&
               writer.string(LASTNAME_KEY, draft.lastname.c_str()) &&
               writer.string(SURNAME_KEY, draft.surname.c_str()) &&
               writer.unsignedInteger(database::roundCount::KEY, roundCount);
    }

    std::string alphabeticalKey(const std::string& value) {
        std::string key;
        key.reserve(value.size());

        for (size_t index = 0; index < value.size(); ++index) {
            const auto byte = static_cast<unsigned char>(value[index]);
            if (index + 1 < value.size()) {
                const auto next = static_cast<unsigned char>(value[index + 1]);

                if (byte == 0xC3U && next >= 0x80U && next <= 0xBFU) {
                    constexpr const char* latin = "aaaaaa ceeeeiiiidnooooo ouuuuy  ";
                    const unsigned letter       = (next & 0x1FU);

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
            const auto leftLast   = alphabeticalKey(left.lastname.empty() ? left.firstname : left.lastname);
            const auto rightLast  = alphabeticalKey(right.lastname.empty() ? right.firstname : right.lastname);
            if (leftLast != rightLast) { return leftLast < rightLast; }

            const auto leftFirst  = alphabeticalKey(left.firstname);
            const auto rightFirst = alphabeticalKey(right.firstname);
            if (leftFirst != rightFirst) { return leftFirst < rightFirst; }

            return left.id < right.id;
        });
    }

    using utilities::json::skipUtf8Bom;

    bool readName(const Reader& object, const char* key, std::string& value) {
        char buffer[players::MAX_NAME_BYTES + 1];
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
        uint64_t maxId           = 0;
        bool hasEntries          = false;
        const uint64_t* targetId = nullptr;
        const char* targetBegin  = nullptr;
        const char* targetEnd    = nullptr;
    };

    bool isDeletedPlayer(const Reader& object) {
        bool deleted = false;
        return object.boolean(DELETED_KEY, deleted) && deleted;
    }

    bool readPlayer(const Reader& object, void* context) {
        auto& file   = *static_cast<PlayerFile*>(context);
        auto& roster = file.roster;
        players::Player player{};
        if (!object.unsignedInteger(ID_KEY, player.id)) { return false; }

        file.hasEntries = true;
        file.maxId = std::max(file.maxId, player.id);

        if (isDeletedPlayer(object))      { return true; }
        if (roster.size() >= MAX_PLAYERS) { return false; }
        if (file.targetId && *file.targetId == player.id) {
            file.targetBegin = object.openingBrace();
            file.targetEnd   = object.closingBrace() + 1;
        }

        const auto duplicate = std::find_if(roster.begin(), roster.end(), [&](const players::Player& saved) {
            return saved.id == player.id;
        });
        if (duplicate != roster.end()) { return false; }

        const bool hasFirstname = readName(object, FIRSTNAME_KEY, player.firstname);
        const bool hasLastname  = readName(object, LASTNAME_KEY, player.lastname);
        if (hasFirstname || hasLastname) {
            if (
                !hasFirstname ||
                !hasLastname  ||
                !players::hasRequiredName(player.firstname, player.lastname) ||
                !readName(object, SURNAME_KEY, player.surname)               ||
                !object.unsignedInteger(database::roundCount::KEY, player.countGamePlayed)
            ) { return false; }
        } else {
            if (
                (
                    !readName(object, "name", player.firstname)    &&
                    !readName(object, "username", player.firstname)
                ) ||
                player.firstname.empty()
            ) { return false; }
            object.unsignedInteger(database::roundCount::KEY, player.countGamePlayed);
        }
        roster.push_back(std::move(player));
        return true;
    }

    bool readRoster(const Reader& root, PlayerFile& file, const char** closingBracket = nullptr) {
        return root.visitObjects(players::ROSTER_KEY, readPlayer, &file, closingBracket);
    }

    bool findPlayerForEdit(const std::string& content, uint64_t id, PlayerFile& file) {
        file.targetId     = &id;
        const bool parsed = readRoster(Reader(skipUtf8Bom(content.c_str())), file);
        file.targetId     = nullptr;

        return parsed && file.targetBegin;
    }

    struct RoundCounts {
        const std::vector<uint64_t>& participantIds;
        std::vector<database::roundCount::Edit> edits;
    };

    bool editRoundCount(const Reader& object, void* context) {
        auto& round = *static_cast<RoundCounts*>(context);
        uint64_t id = 0;

        if (!object.unsignedInteger(ID_KEY, id)) { return false; }
        if (isDeletedPlayer(object))             { return true; }
        if (std::find(round.participantIds.begin(), round.participantIds.end(), id) == round.participantIds.end())
            { return true; }

        database::roundCount::Edit edit;
        if (!database::roundCount::prepareIncrement(object, edit)) { return false; }

        round.edits.push_back(std::move(edit));
        return true;
    }

}

bool players::isValidDraft(const Draft& draft) {
    return hasRequiredName(draft.firstname, draft.lastname) &&
           draft.firstname.size() <= MAX_NAME_BYTES &&
           draft.lastname.size() <= MAX_NAME_BYTES &&
           draft.surname.size() <= MAX_NAME_BYTES;
}

bool players::incrementRoundCounts(std::string& content, const std::vector<uint64_t>& participantIds, std::vector<Player>& roster) {
    RoundCounts round{participantIds, {}};
    if (!Reader(skipUtf8Bom(content.c_str())).visitObjects(ROSTER_KEY, editRoundCount, &round) ||
        round.edits.size() != participantIds.size()) {
        return false;
    }

    auto updated = database::roundCount::applyEdits(content, round.edits);
    if (!parse(updated.c_str(), roster)) { return false; }

    content.swap(updated);
    return true;
}

bool players::parse(const char* content, std::vector<Player>& roster) {
    std::vector<Player> candidate;
    PlayerFile file{candidate};
    if (!readRoster(Reader(skipUtf8Bom(content)), file)) { return false; }
    sortRoster(candidate);
    roster.swap(candidate);
    return true;
}

bool players::remove(std::string& content, uint64_t id, std::vector<Player>& roster) {
    std::vector<Player> candidate;
    PlayerFile file{candidate};
    if (!findPlayerForEdit(content, id, file)) { return false; }
    const size_t offset = file.targetBegin - content.c_str();
    const size_t length = file.targetEnd - file.targetBegin;
    content.replace(offset, length, deletedPlayerEntry(id));
    return parse(content.c_str(), roster);
}

bool players::update(std::string& content, uint64_t id, const Draft& draft, std::vector<Player>& roster) {
    if (!isValidDraft(draft)) { return false; }

    std::vector<Player> candidate;
    PlayerFile file{candidate};
    if (!findPlayerForEdit(content, id, file)) { return false; }
    const auto player = std::find_if(candidate.begin(), candidate.end(), [id](const Player& entry) {
        return entry.id == id;
    });
    if (player == candidate.end()) { return false; }

    char values[1536];
    utilities::json::Writer writer(values, sizeof(values));
    if (
        !writer.beginObject() ||
        !writePlayerFields(writer, draft, player->countGamePlayed) ||
        !writer.endObject()
    ) { return false; }

    std::string entry(file.targetBegin, file.targetEnd);
    const Reader fields(values);
    const auto keys = {FIRSTNAME_KEY, LASTNAME_KEY, SURNAME_KEY, database::roundCount::KEY};
    if (!std::all_of(keys.begin(), keys.end(), [&](const char* key) {
        return utilities::json::copyEncodedField(entry, fields, key);
    })) { return false; }
    content.replace(file.targetBegin - content.c_str(), file.targetEnd - file.targetBegin, entry);
    return parse(content.c_str(), roster);
}

bool players::clear(std::string& content) {
    std::vector<Player> candidate;
    PlayerFile file{candidate};
    const Reader root(skipUtf8Bom(content.c_str()));
    const char* begin = nullptr;
    const char* end   = nullptr;

    if (!readRoster(root, file) || !root.valueRange(ROSTER_KEY, begin, end)) {
        return false;
    }
    const std::string reserved = file.maxId == 0 ? "[]" : "[" + deletedPlayerEntry(file.maxId) + "]";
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
    if (!isValidDraft(draft)) { return false; }

    std::vector<Player> candidate;
    PlayerFile file{candidate};
    const char* const begin    = content.c_str();
    const char* closingBracket = nullptr;
    if (!readRoster(Reader(skipUtf8Bom(begin)), file, &closingBracket) ||
        candidate.size() >= MAX_PLAYERS) {
        return false;
    }

    if (file.maxId == std::numeric_limits<uint64_t>::max()) { return false; }

    char entry[1536];
    utilities::json::Writer writer(entry, sizeof(entry));
    if (
        !writer.beginObject()                           ||
        !writer.unsignedInteger(ID_KEY, file.maxId + 1) ||
        !writePlayerFields(writer, draft, 0)            ||
        !writer.endObject()
    ) { return false; }

    const size_t offset   = static_cast<size_t>(closingBracket - begin);
    std::string insertion = file.hasEntries ? ",\n    " : "\n    ";

    insertion += entry;
    insertion += '\n';

    content.insert(offset, insertion);
    return parse(content.c_str(), roster);
}
