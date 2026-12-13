/*
 * include/database/games.h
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

#include "services/gameplay.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace database::games {
    constexpr char ARCHIVE_KEY[] = "games";
    constexpr char EMPTY_ARCHIVE[] = "{\"games\":[]}";

    /** @brief Aggregate timings for a registered player's archived passages. */
    struct PlayerStats {
        unsigned passages = 0;
        /** @brief Shortest passage duration in milliseconds, available when passages is positive. */
        uint64_t fastestMs = 0;
        /** @brief Sum of the archived passage durations in milliseconds. */
        uint64_t totalMs = 0;

        uint64_t averageMs() const {
            return passages == 0 ? 0 : totalMs / passages;
        }
    };

    /** @brief A passage descriptor used to look up interval details in the current archive. */
    struct ArchivedPassage {
        /** @brief One-based position of the game in the archive. */
        unsigned gameNumber;
        /** @brief One-based round number within that game. */
        uint64_t round;
        /** @brief Passage duration in milliseconds. */
        uint64_t totalMs;
    };

    /** @brief Result of preparing an archive update in memory. */
    enum class AppendResult { Appended, Invalid, Full, GameTooLarge };

    /**
     * @brief Adds one game to the JSON archive. An empty document starts a new archive.
     * @param content Archive text. Modified only on success.
     * @param passages Completed passages in play order.
     * @param weaponName Selected catalogue label, or an empty string.
     * @param maxBytes Maximum size of the updated document in bytes.
     * @param mode Mode written to the game entry.
     * @return Appended on success, Full when the game would fit an empty archive, GameTooLarge when it would
     * exceed the limit on its own, or Invalid when the document or input cannot be serialized.
     */
    AppendResult append(std::string& content, const std::vector<services::gameplay::PassageResult>& passages,
                        const std::string& weaponName, std::size_t maxBytes, services::gameplay::Mode mode);
    /**
     * @brief Computes timing statistics for a registered player from the archive.
     * @param content Archive text.
     * @param playerId Registered player ID.
     * @param result Output statistics. Modified only on success.
     * @return True when the archive can be read. An empty archive yields zero passages.
     */
    bool playerStats(const std::string& content, uint64_t playerId, PlayerStats& result);
    /**
     * @brief Lists archived passages for a registered player from newest to oldest in file order.
     * @param content Archive text.
     * @param playerId Registered player ID.
     * @param result Output descriptors. Modified only on success.
     * @return True when the archive can be read, including when it has no passages for this player.
     */
    bool playerHistory(const std::string& content, uint64_t playerId, std::vector<ArchivedPassage>& result);
    /**
     * @brief Reads the interval series for one archived passage.
     * @param content Archive text.
     * @param playerId Registered player ID.
     * @param entry Descriptor obtained from playerHistory().
     * @param result Output details in milliseconds. Modified only on success.
     * @return True when a unique passage matches the game position, player ID, round and total time.
     */
    bool passageDetails(const std::string& content, uint64_t playerId, const ArchivedPassage& entry,
                        services::gameplay::PassageResult& result);
}
