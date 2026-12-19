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

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

/** @brief Reads and updates the JSON game archive. */
namespace database::games {
    /** @brief JSON key for the array of archived games. */
    constexpr char ARCHIVE_KEY[]   = "games";

    /** @brief JSON document representing an empty game archive. */
    constexpr char EMPTY_ARCHIVE[] = "{\"games\":[]}";

    /** @brief Aggregate timings for a registered player's archived passages. */
    struct PlayerStats {
        unsigned passages  = 0;     /**< Number of archived passages across all modes. */
        uint64_t totalMs   = 0;     /**< Sum of passage durations in milliseconds. */
        /** @brief Shortest archived passage duration for one mode. */
        struct BestTime {
            bool available = false; /**< Whether the player has an archived passage in this mode. */
            uint64_t ms    = 0;     /**< Shortest duration in milliseconds when available. */
        };
        std::array<BestTime, services::gameplay::MODE_COUNT> bestTimes{}; /**< Best duration for each mode identifier. */

        /** @return Mean duration across all modes in whole milliseconds, or zero when no passages are archived. */
        uint64_t averageMs() const {
            return passages == 0 ? 0 : totalMs / passages;
        }
    };

    /** @brief A passage descriptor used to look up interval details in the current archive. */
    struct ArchivedPassage {
        unsigned gameNumber;           /**< One-based position of the game in the archive. */
        uint64_t round;                /**< One-based round number within that game.  */
        uint64_t totalMs;              /**< Passage duration in milliseconds.  */
        services::gameplay::Mode mode; /**< Rules used for the passage. Legacy games without a mode use Mode 01. */
        services::gameplay::Mode sequenceMode; /**< Fixed sequence actually used by Mode 26, or the game mode. */
    };

    /** @brief Result of preparing an archive update in memory. */
    enum class AppendResult {
        Appended,     /**< The game was appended to the archive text. */
        Invalid,      /**< The archive or game data could not be validated or serialized. */
        Full,         /**< The game fits an empty archive but exceeds the remaining capacity. */
        GameTooLarge  /**< The game cannot fit in an empty archive within the size limit. */
    };

    /**
     * @brief Adds one game to the JSON archive. An empty document starts a new archive.
     * @param content Archive text. Modified only on success.
     * @param passages Completed passages in play order.
     * @param weaponName Selected catalogue label, or an empty string.
     * @param maxBytes Maximum size of the updated document in bytes.
     * @param mode Mode written to the game entry.
     * @param sequenceMode Actual fixed sequence selected for Mode 26, or mode for all other games.
     * @return Appended on success, Full when the game would fit an empty archive, GameTooLarge when it would
     * exceed the limit on its own, or Invalid when the document or input cannot be serialized.
     */
    AppendResult append(
        std::string& content,          const std::vector<services::gameplay::PassageResult>& passages,
        const std::string& weaponName, std::size_t maxBytes,
        services::gameplay::Mode mode, services::gameplay::Mode sequenceMode
    );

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
     * @return True when a unique passage matches the game position, mode, sequence, player ID, round, and total time.
     */
    bool passageDetails(
        const std::string& content,   uint64_t playerId,
        const ArchivedPassage& entry, services::gameplay::PassageResult& result
    );
}
