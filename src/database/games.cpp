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
#include "utilities/json/reader.h"
#include "utilities/json/writer.h"
#include <algorithm>
#include <limits>
#include <utility>

namespace {
    constexpr char EMPTY_ARCHIVE[] = "{\"games\":[]}";

    struct StatsQuery {
        explicit StatsQuery(uint64_t id) : playerId(id) {}

        uint64_t playerId;
        database::games::PlayerStats stats;
        unsigned gameNumber = 0;
        std::vector<database::games::ArchivedPassage>* history = nullptr;
        const database::games::ArchivedPassage* selected = nullptr;
        services::gameplay::PassageResult details{};
        bool found = false;
    };

    bool appendInterval(uint64_t value, void* context) {
        if (value > std::numeric_limits<unsigned long>::max()) { return false; }
        static_cast<std::vector<unsigned long>*>(context)->push_back(static_cast<unsigned long>(value));
        return true;
    }

    bool readIntervals(const utilities::json::Reader& passage, const char* key,
                       std::vector<unsigned long>& intervals) {
        const char* begin = nullptr;
        const char* end = nullptr;
        bool duplicate = false;
        const bool present = passage.valueRange(key, begin, end, &duplicate);
        return !duplicate && (!present || passage.visitUnsigned(key, appendInterval, &intervals));
    }

    bool readOptionalFlag(const utilities::json::Reader& passage, const char* key, bool& value) {
        const char* begin = nullptr;
        const char* end = nullptr;
        bool duplicate = false;
        const bool present = passage.valueRange(key, begin, end, &duplicate);
        return !duplicate && (!present || passage.boolean(key, value));
    }

    bool readPassage(const utilities::json::Reader& passage, void* context) {
        auto& query = *static_cast<StatsQuery*>(context);
        uint64_t id = 0;
        if (!passage.unsignedInteger("player_id", id)) { return false; }
        if (id != query.playerId) { return true; }
        bool guest = id == 0;
        if (!readOptionalFlag(passage, "guest", guest)) { return false; }
        if (guest) { return true; }
        uint64_t totalMs = 0;
        auto& stats = query.stats;
        if (!passage.unsignedInteger("total_ms", totalMs)) { return false; }
        if (query.history || query.selected) {
            uint64_t round = 0;
            if (!passage.unsignedInteger("round", round) || round == 0) { return false; }
            if (query.history) {
                query.history->push_back({query.gameNumber, round, totalMs});
            } else if (round == query.selected->round && totalMs == query.selected->totalMs) {
                if (query.found || round > std::numeric_limits<unsigned>::max() ||
                    totalMs > std::numeric_limits<unsigned long>::max()) {
                    return false;
                }
                query.details.playerId = id;
                query.details.round = static_cast<unsigned>(round);
                query.details.totalMs = static_cast<unsigned long>(totalMs);
                query.found = readOptionalFlag(passage, "intervals_truncated", query.details.intervalsTruncated) &&
                              readIntervals(passage, "intervals_ms", query.details.intervalsMs) &&
                              readIntervals(passage, "distinct_intervals_ms", query.details.distinctIntervalsMs);
                return query.found;
            }
            return true;
        }
        if (totalMs > std::numeric_limits<uint64_t>::max() - stats.totalMs) {
            return false;
        }
        if (stats.passages == 0 || totalMs < stats.fastestMs) { stats.fastestMs = totalMs; }
        stats.totalMs += totalMs;
        ++stats.passages;
        return true;
    }

    bool readGame(const utilities::json::Reader& game, void* context) {
        auto& query = *static_cast<StatsQuery*>(context);
        ++query.gameNumber;
        if (query.selected && query.selected->gameNumber != query.gameNumber) { return true; }
        return game.visitObjects("passages", readPassage, context);
    }

    std::size_t jsonOffset(const std::string& content) {
        return content.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3U : 0U;
    }

    bool readHistory(const std::string& content, StatsQuery& query) {
        const auto offset = jsonOffset(content);
        return content.find_first_not_of(" \t\r\n", offset) == std::string::npos ||
               utilities::json::Reader(content.c_str() + offset).visitObjects("games", readGame, &query);
    }

    bool countGame(const utilities::json::Reader&, void* context) {
        *static_cast<bool*>(context) = true;
        return true;
    }

    bool appendPart(std::string& entry, const std::string& part, std::size_t maxBytes) {
        if (part.size() > maxBytes - entry.size()) { return false; }
        entry += part;
        return true;
    }

    bool appendIntervals(std::string& entry, const std::vector<unsigned long>& intervals, std::size_t maxBytes) {
        if (!appendPart(entry, "[", maxBytes)) { return false; }
        bool first = true;
        for (const auto interval : intervals) {
            if (!first && !appendPart(entry, ",", maxBytes)) { return false; }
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

bool database::games::playerHistory(const std::string& content, uint64_t playerId,
                                    std::vector<ArchivedPassage>& result) {
    std::vector<ArchivedPassage> history;
    StatsQuery query(playerId);
    query.history = &history;
    if (!readHistory(content, query)) { return false; }
    std::reverse(history.begin(), history.end());
    result.swap(history);
    return true;
}

bool database::games::passageDetails(const std::string& content, uint64_t playerId, const ArchivedPassage& entry,
                                     services::gameplay::PassageResult& result) {
    StatsQuery query(playerId);
    query.selected = &entry;
    if (!readHistory(content, query) || !query.found) { return false; }
    result = std::move(query.details);
    return true;
}

database::games::AppendResult database::games::append(
    std::string& content, const std::vector<services::gameplay::PassageResult>& passages,
    const std::string& weaponName, std::size_t maxBytes, services::gameplay::Mode mode) {
    if (passages.empty()) { return AppendResult::Invalid; }
    const auto jsonStart = jsonOffset(content);
    const bool initialize = content.find_first_not_of(" \t\r\n", jsonStart) == std::string::npos;

    bool hasGames = false;
    const char* closingBracket = nullptr;
    const char* const source = initialize ? EMPTY_ARCHIVE : content.c_str() + jsonStart;
    const utilities::json::Reader archive(source);
    if (!archive.visitObjects("games", countGame, &hasGames, &closingBracket)) {
        return AppendResult::Invalid;
    }
    char header[640];
    utilities::json::Writer writer(header, sizeof(header));
    if (!writer.beginObject() || !writer.string("mode", services::gameplay::modeCode(mode)) ||
        (!weaponName.empty() && !writer.string("weapon_name", weaponName.c_str())) || !writer.endObject()) {
        return AppendResult::Invalid;
    }

    constexpr auto emptyArchiveBytes = sizeof(EMPTY_ARCHIVE) - 1;
    if (maxBytes < emptyArchiveBytes) { return AppendResult::GameTooLarge; }
    const auto entryLimit = maxBytes - emptyArchiveBytes;
    std::string entry;
    if (!appendPart(entry, std::string(header, writer.length() - 1), entryLimit) ||
        !appendPart(entry, ",\"passages\":[", entryLimit)) {
        return AppendResult::GameTooLarge;
    }
    const char* separator = "";
    for (const auto& passage : passages) {
        std::string fields = std::string(separator) + "{\"player_id\":" + std::to_string(passage.playerId);
        if (passage.playerId == 0) { fields += passage.guest ? ",\"guest\":true" : ",\"guest\":false"; }
        fields += ",\"round\":" + std::to_string(passage.round);
        fields += ",\"total_ms\":" + std::to_string(passage.totalMs);
        fields += ",\"intervals_ms\":";
        if (!appendPart(entry, fields, entryLimit) ||
            !appendIntervals(entry, passage.intervalsMs, entryLimit) ||
            !appendPart(entry, ",\"distinct_intervals_ms\":", entryLimit) ||
            !appendIntervals(entry, passage.distinctIntervalsMs, entryLimit) ||
            (passage.intervalsTruncated && !appendPart(entry, ",\"intervals_truncated\":true", entryLimit)) ||
            !appendPart(entry, "}", entryLimit)) {
            return AppendResult::GameTooLarge;
        }
        separator = ",";
    }
    if (!appendPart(entry, "]}", entryLimit)) { return AppendResult::GameTooLarge; }

    const auto archiveBytes = initialize ? jsonStart + emptyArchiveBytes : content.size();
    const auto addedBytes = entry.size() + (hasGames ? 1U : 0U);
    if (archiveBytes > maxBytes || addedBytes > maxBytes - archiveBytes) { return AppendResult::Full; }

    auto offset = jsonStart + (closingBracket - source);
    if (initialize) { content.replace(jsonStart, std::string::npos, EMPTY_ARCHIVE); }
    if (hasGames) {
        content.insert(offset, 1, ',');
        ++offset;
    }
    content.insert(offset, entry);
    return AppendResult::Appended;
}
