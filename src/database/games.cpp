/*
 * src/database/games.cpp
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

#include "database/games.h"
#include "utilities/duration.h"
#include "utilities/json/reader.h"
#include "utilities/json/writer.h"
#include <algorithm>
#include <limits>
#include <utility>

namespace {
    constexpr char MODE_KEY[]               = "mode";
    constexpr char SEQUENCE_MODE_KEY[]      = "sequence_mode";
    constexpr char PASSAGES_KEY[]           = "passages";
    constexpr char PLAYER_ID_KEY[]          = "player_id";
    constexpr char GUEST_KEY[]              = "guest";
    constexpr char ROUND_KEY[]              = "round";
    constexpr char TOTAL_MS_KEY[]           = "total_ms";
    constexpr char INTERVALS_KEY[]          = "intervals_ms";
    constexpr char DISTINCT_INTERVALS_KEY[] = "distinct_intervals_ms";
    constexpr char TRUNCATED_KEY[]          = "intervals_truncated";

    std::string fieldPrefix(const char* key) {
        return std::string("\"") + key + "\":";
    }

    struct StatsQuery {
        explicit StatsQuery(uint64_t id) : playerId(id) {}

        uint64_t playerId;
        database::games::PlayerStats stats;

        unsigned gameNumber           = 0;
        services::gameplay::Mode mode = services::gameplay::Mode::FreeOrder;
        services::gameplay::Mode sequenceMode = services::gameplay::Mode::FreeOrder;
    
        std::vector<database::games::ArchivedPassage>* history = nullptr;
        const database::games::ArchivedPassage* selected       = nullptr;
    
        services::gameplay::PassageResult details{};
        bool found = false;
    };

    bool appendInterval(uint64_t value, void* context) {
        if (value > std::numeric_limits<unsigned long>::max()) { return false; }
        if (context)
            { static_cast<std::vector<unsigned long>*>(context)->push_back(static_cast<unsigned long>(value)); }
        return true;
    }

    template <typename ReadValue>
    bool readOptionalField(const utilities::json::Reader& passage, const char* key, ReadValue readValue) {
        const char* begin  = nullptr;
        const char* end    = nullptr;
        bool duplicate     = false;
        const bool present = passage.valueRange(key, begin, end, &duplicate);

        return !duplicate && (!present || readValue());
    }

    bool readIntervals(const utilities::json::Reader& passage, const char* key, std::vector<unsigned long>* intervals) {
        return readOptionalField(passage, key, [&] {
            return passage.visitUnsigned(key, appendInterval, intervals);
        });
    }

    bool readOptionalFlag(const utilities::json::Reader& passage, const char* key, bool& value) {
        return readOptionalField(passage, key, [&] {
            return passage.boolean(key, value);
        });
    }

    bool readPassageFields(const utilities::json::Reader& passage, uint64_t id, services::gameplay::PassageResult& result) {
        uint64_t round   = 0;
        uint64_t totalMs = 0;

        if (
            !passage.unsignedInteger(ROUND_KEY, round)      ||
            round == 0                                      ||
            round > std::numeric_limits<unsigned>::max()    ||
            !passage.unsignedInteger(TOTAL_MS_KEY, totalMs) ||
            totalMs > std::numeric_limits<unsigned long>::max()
        ) { return false; }

        result.playerId = id;
        result.round    = static_cast<unsigned>(round);
        result.totalMs  = static_cast<unsigned long>(totalMs);
        result.guest    = id == services::gameplay::GUEST_PLAYER_ID;

        return readOptionalFlag(passage, GUEST_KEY, result.guest);
    }

    bool readTimingDetails(const utilities::json::Reader& passage, services::gameplay::PassageResult& result, bool collectIntervals) {
        return readOptionalFlag(passage, TRUNCATED_KEY,          result.intervalsTruncated)                                &&
               readIntervals(   passage, INTERVALS_KEY,          collectIntervals ? &result.intervalsMs         : nullptr) &&
               readIntervals(   passage, DISTINCT_INTERVALS_KEY, collectIntervals ? &result.distinctIntervalsMs : nullptr);
    }

    bool readPassage(const utilities::json::Reader& passage, void* context) {
        auto& query = *static_cast<StatsQuery*>(context);
        uint64_t id = 0;

        if (!passage.unsignedInteger(PLAYER_ID_KEY, id)) { return false; }
        if (id != query.playerId)                        { return true; }

        services::gameplay::PassageResult fields{};
        if (!readPassageFields(passage, id, fields))     { return false; }
        if (fields.guest)                                { return true; }

        const uint64_t totalMs = fields.totalMs;
        auto& stats            = query.stats;

        if (query.history || query.selected) {
            if (query.history)
                { query.history->push_back({query.gameNumber, fields.round, totalMs, query.mode, query.sequenceMode}); }
            else if (fields.round == query.selected->round && totalMs == query.selected->totalMs) {
                if (query.found) { return false; }
                query.details = std::move(fields);
                query.found   = readTimingDetails(passage, query.details, true);
                return query.found;
            }
            return true;
        }

        auto& best = stats.bestTimes[services::gameplay::modeIndex(query.mode)];
        if (!utilities::duration::accumulate(totalMs, !best.available, stats.totalMs, best.ms))
            {  return false; }
        best.available = true;
        ++stats.passages;
        return true;
    }

    bool readGameMode(const utilities::json::Reader& game, services::gameplay::Mode& mode,
                      services::gameplay::Mode& sequenceMode) {
        using namespace services::gameplay;
        mode = Mode::FreeOrder;

        if (!readOptionalField(game, MODE_KEY, [&] {
            char code[3];
            return game.string(MODE_KEY, code, sizeof(code)) && parseModeCode(code, mode);
        })) { return false; }
        sequenceMode = mode;
        if (!readOptionalField(game, SEQUENCE_MODE_KEY, [&] {
            char code[3];
            return game.string(SEQUENCE_MODE_KEY, code, sizeof(code)) && parseModeCode(code, sequenceMode);
        })) { return false; }
        return mode == Mode::Random ? isFixedMode(sequenceMode) : sequenceMode == mode;
    }

    bool readGame(const utilities::json::Reader& game, void* context) {
        auto& query = *static_cast<StatsQuery*>(context);
        ++query.gameNumber;

        if (query.selected && query.selected->gameNumber != query.gameNumber)                          { return true; }
        if (!readGameMode(game, query.mode, query.sequenceMode) ||
            (query.selected && (query.selected->mode != query.mode || query.selected->sequenceMode != query.sequenceMode))) {
            return false;
        }

        return game.visitObjects(PASSAGES_KEY, readPassage, context);
    }

    bool readHistory(const std::string& content, StatsQuery& query) {
        const auto offset = utilities::json::utf8BomSize(content.c_str());
        return
            utilities::json::isBlank(content, offset) ||
            utilities::json::Reader(content.c_str() + offset)
                .visitObjects(database::games::ARCHIVE_KEY, readGame, &query);
    }

    bool validatePassage(const utilities::json::Reader& passage, void*) {
        uint64_t id = 0;
        services::gameplay::PassageResult fields{};

        return
            passage.unsignedInteger(PLAYER_ID_KEY, id) &&
            readPassageFields(passage, id,     fields) &&
            readTimingDetails(passage, fields, false);
    }

    bool validateGame(const utilities::json::Reader& game, void* context) {
        services::gameplay::Mode mode;
        services::gameplay::Mode sequenceMode;
        if (
            !readGameMode(game, mode, sequenceMode) ||
            !game.visitObjects(PASSAGES_KEY, validatePassage, nullptr)
        ) { return false; }

        *static_cast<bool*>(context) = true;
        return true;
    }

    bool fitsWithin(std::size_t usedBytes, std::size_t addedBytes, std::size_t maxBytes) {
        return
            usedBytes  <= maxBytes             &&
            addedBytes <= maxBytes - usedBytes;
    }

    bool appendPart(std::string& entry, const std::string& part, std::size_t maxBytes) {
        if (!fitsWithin(entry.size(), part.size(), maxBytes)) { return false; }
        entry += part;
        return true;
    }

    bool appendIntervals(std::string& entry, const std::vector<unsigned long>& intervals, std::size_t maxBytes) {
        if (!appendPart(entry, "[", maxBytes)) { return false; }
        bool first = true;

        for (const auto interval : intervals) {
            if (!first && !appendPart(entry, ",", maxBytes))            { return false; }
            if (!appendPart(entry, std::to_string(interval), maxBytes)) { return false; }
            first = false;
        }
        return appendPart(entry, "]", maxBytes);
    }
}

bool database::games::playerStats(const std::string& content, uint64_t playerId, PlayerStats& result) {
    StatsQuery query(playerId);
    if (!readHistory(content, query)) { return false; }
    result = query.stats;
    return true;
}

bool database::games::playerHistory(const std::string& content, uint64_t playerId, std::vector<ArchivedPassage>& result) {
    std::vector<ArchivedPassage> history;
    StatsQuery query(playerId);

    query.history = &history;
    if (!readHistory(content, query)) { return false; }

    std::reverse(history.begin(), history.end());
    result.swap(history);
    return true;
}

bool database::games::passageDetails(const std::string& content, uint64_t playerId, const ArchivedPassage& entry, services::gameplay::PassageResult& result) {
    StatsQuery query(playerId);

    query.selected = &entry;
    if (!readHistory(content, query) || !query.found) { return false; }

    result = std::move(query.details);
    return true;
}

database::games::AppendResult database::games::append(std::string& content, const std::vector<services::gameplay::PassageResult>& passages, const std::string& weaponName, std::size_t maxBytes, services::gameplay::Mode mode, services::gameplay::Mode sequenceMode) {
    using namespace services::gameplay;
    if (passages.empty() || !isValidMode(mode) ||
        (mode == Mode::Random ? !isFixedMode(sequenceMode) : sequenceMode != mode)) {
        return AppendResult::Invalid;
    }

    const auto jsonStart  = utilities::json::utf8BomSize(content.c_str());
    const bool initialize = utilities::json::isBlank(content, jsonStart);

    bool hasGames              = false;
    const char* closingBracket = nullptr;
    const char* const source   = initialize ? EMPTY_ARCHIVE : content.c_str() + jsonStart;

    const utilities::json::Reader archive(source);
    if (!archive.visitObjects(ARCHIVE_KEY, validateGame, &hasGames, &closingBracket))
        { return AppendResult::Invalid; }
    char header[640];

    utilities::json::Writer writer(header, sizeof(header));
    if (
        !writer.beginObject() ||
        !writer.string(MODE_KEY, services::gameplay::modeCode(mode)) ||
        (mode == Mode::Random && !writer.string(SEQUENCE_MODE_KEY, modeCode(sequenceMode))) ||
        (
            !weaponName.empty() &&
            !writer.string("weapon_name", weaponName.c_str())
        ) ||
        !writer.endObject()
    ) { return AppendResult::Invalid; }

    constexpr auto emptyArchiveBytes = sizeof(EMPTY_ARCHIVE) - 1;
    if (maxBytes < emptyArchiveBytes) { return AppendResult::GameTooLarge; }

    const auto entryLimit = maxBytes - emptyArchiveBytes;
    std::string entry;

    if (
        !appendPart(entry, std::string(header, writer.length() - 1), entryLimit) ||
        !appendPart(entry, "," + fieldPrefix(PASSAGES_KEY) + "[", entryLimit)
    ) { return AppendResult::GameTooLarge; }

    const char* separator = "";
    for (const auto& passage : passages) {
        std::string fields = std::string(separator) + "{" + fieldPrefix(PLAYER_ID_KEY) + std::to_string(passage.playerId);
        if (passage.playerId == services::gameplay::GUEST_PLAYER_ID)
            { fields += "," + fieldPrefix(GUEST_KEY) + (passage.guest ? "true" : "false"); }

        fields += "," + fieldPrefix(ROUND_KEY)    + std::to_string(passage.round);
        fields += "," + fieldPrefix(TOTAL_MS_KEY) + std::to_string(passage.totalMs);
        fields += "," + fieldPrefix(INTERVALS_KEY);

        if (
            !appendPart(entry, fields, entryLimit)                                    ||
            !appendIntervals(entry, passage.intervalsMs, entryLimit)                  ||
            !appendPart(entry, "," + fieldPrefix(DISTINCT_INTERVALS_KEY), entryLimit) ||
            !appendIntervals(entry, passage.distinctIntervalsMs, entryLimit)          ||
            (
                passage.intervalsTruncated &&
                !appendPart(entry, "," + fieldPrefix(TRUNCATED_KEY) + "true", entryLimit)
            ) ||
            !appendPart(entry, "}", entryLimit)
        ) { return AppendResult::GameTooLarge; }
        separator = ",";
    }
    if (!appendPart(entry, "]}", entryLimit)) { return AppendResult::GameTooLarge; }

    const auto archiveBytes = initialize ? jsonStart + emptyArchiveBytes : content.size();
    const auto addedBytes   = entry.size() + (hasGames ? 1U : 0U);
    if (!fitsWithin(archiveBytes, addedBytes, maxBytes)) { return AppendResult::Full; }

    const auto offset = jsonStart + (closingBracket - source);
    if (hasGames)   { entry.insert(0, 1, ','); }
    if (initialize) { content.replace(jsonStart, std::string::npos, EMPTY_ARCHIVE); }

    content.insert(offset, entry);
    return AppendResult::Appended;
}
