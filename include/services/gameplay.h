/*
 * include/services/gameplay.h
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

#include <cstdint>
#include <string>
#include <vector>

namespace services::gameplay {
    constexpr uint64_t GUEST_PLAYER_ID = 0;
    constexpr char GUEST_NAME[] = "Guest";

    /** @brief Rules that determine which target hits advance a passage. */
    enum class Mode {
        FreeOrder, ///< Mode 01 accepts the first hit on each target in any order.
        Ordered    ///< Mode 02 accepts targets in ascending order.
    };
    /**
     * @brief Maps a game mode to its touchscreen and archive identifier.
     * @param mode Rules selected for the game.
     * @return The two-character identifier, either "01" or "02".
     */
    inline const char* modeCode(Mode mode) { return mode == Mode::Ordered ? "02" : "01"; }
    /** @brief Maximum number of rounds accepted by configure(). */
    constexpr unsigned MAX_ROUNDS = 9;
    /**
     * @brief Checks whether the requested game fits the passage budget for an empty archive.
     * @param rounds Number of rounds.
     * @param players Number of participants, including one for solo guest play.
     * @return True when both counts are positive and within the supported limits.
     */
    bool canConfigure(unsigned rounds, std::size_t players);

    /** @brief A registered player in the configured turn order. */
    struct Participant {
        uint64_t id;
        std::string name;
    };

    /** @brief The catalogue entry selected for the game. An empty name represents no selection. */
    struct WeaponSelection {
        std::string name;
        /** @brief Zero-based index in the catalogue at the time of selection. */
        std::size_t index = 0;
        /** @brief Catalogue revision used to verify the entry before updating its round counter. */
        unsigned catalogRevision = 0;
    };

    /** @brief Recorded timings for one completed passage. All durations are in milliseconds. */
    struct PassageResult {
        uint64_t playerId;
        /** @brief One-based round number. */
        unsigned round;
        unsigned long totalMs;
        /** @brief Intervals between accepted hits, including hits on previously counted targets. */
        std::vector<unsigned long> intervalsMs;
        /** @brief Intervals between the first hits on distinct targets. */
        std::vector<unsigned long> distinctIntervalsMs;
        /** @brief Whether the passage belongs to a guest. */
        bool guest;
        /** @brief Whether some all-hit intervals were omitted from this passage record. */
        bool intervalsTruncated;
    };

    /**
     * @return Completed passages in play order, grouped by round.
     * @note Reconfiguration, cancellation and starting a new game clear the stored passages.
     */
    const std::vector<PassageResult>& passageResults();

    /** @brief A player's time for one round, in milliseconds. */
    struct RoundResult {
        unsigned long totalMs;
        /** @brief Zero-based index in passageResults(). */
        std::size_t passageIndex;
    };

    /** @brief A player's final ranking and passage times. */
    struct PlayerResult {
        std::string name;
        /** @brief One-based rank shared by players with equal total and best times. */
        std::size_t rank = 0;
        /** @brief Sum of the player's passage durations in milliseconds. */
        uint64_t totalMs = 0;
        /** @brief Shortest passage duration in milliseconds. */
        unsigned long bestMs = 0;
        std::vector<RoundResult> rounds;
    };

    /**
     * @return Players ordered by total time, then by fastest passage. Returns an empty list until the game is complete.
     * @note Players tied on both times remain in the configured turn order.
     */
    std::vector<PlayerResult> gameResults();

    /** @brief Archive write outcome for the completed game. */
    enum class ArchiveStatus { Pending, Saved, CardUnavailable, ReadFailed, InvalidHistory, Full, GameTooLarge, WriteFailed };

    constexpr bool canRetryArchive(ArchiveStatus status) {
        return status != ArchiveStatus::Pending && status != ArchiveStatus::Saved &&
               status != ArchiveStatus::GameTooLarge;
    }

    /** @brief Progress and timing values for the current or most recently completed passage. */
    struct Snapshot {
        /** @brief Rules used for the current or most recently completed passage. */
        Mode mode = Mode::FreeOrder;
        std::string playerName;
        std::string weaponName;
        unsigned round = 1;
        unsigned roundCount = 1;
        unsigned player = 1;
        unsigned playerCount = 1;
        /** @brief One bit per distinct target hit, starting with target 1 in bit zero. */
        unsigned touchedMask = 0;
        /** @brief Number of distinct targets hit. */
        int count = 0;
        /** @brief One-based required target, or zero when there is no next target to highlight. */
        int nextTarget = 0;
        /** @brief Whether two successive hits have provided an interval since the last BLE loss. */
        bool hasInterval = false;
        /** @brief Most recent interval between successive decoded impacts, in milliseconds. */
        unsigned long intervalMs = 0;
        /** @brief Whether the active passage has exceeded its all-hit history limit. */
        bool intervalsTruncated = false;
        bool bleDataLost = false;
        /** @brief Whether two first hits have provided an interval since the last BLE loss. */
        bool hasDistinctInterval = false;
        /** @brief Most recent interval between new targets, in milliseconds. */
        unsigned long distinctMs = 0;
        /** @brief Whether all targets were hit in the current player's passage. */
        bool complete = false;
        /** @brief Archive status for the completed game. */
        ArchiveStatus archiveStatus = ArchiveStatus::Pending;
        /** @brief Whether a player counter write failed in any round of this game. */
        bool playerCounterSaveFailed = false;
        /** @brief Whether the selected weapon counter write failed in any round of this game. */
        bool weaponCounterSaveFailed = false;
        /** @brief Milliseconds from start to completion. Available when complete is true. */
        unsigned long totalMs = 0;

        bool roundComplete() const { return complete && player == playerCount; }
        bool canAdvancePlayer() const { return complete && player < playerCount; }
        bool canAdvanceRound() const { return roundComplete() && round < roundCount; }

        /** @return True when the last player has finished the last round. */
        bool gameComplete() const { return roundComplete() && round == roundCount; }
    };

    /** @return True while a passage is actively being timed. */
    bool isRunning();
    /** @return Milliseconds since the current passage started, or zero when idle. */
    unsigned long elapsedMs();
    /** @return Read-only reference to the live game snapshot, updated on the application loop. */
    const Snapshot& snapshot();
    /**
     * @brief Records an archive write outcome if the game is complete.
     * @param result Outcome of the current attempt.
     */
    void setArchiveResult(ArchiveStatus result);
    /**
     * @brief Retains counter write failures for display at the end of the game.
     * @param playersSaved Whether all applicable player counters were saved.
     * @param weaponSaved Whether the applicable weapon counter was saved.
     */
    void recordCounterSaveResults(bool playersSaved, bool weaponSaved);
    /**
     * @brief Configures a game while idle.
     * @param rounds Number of rounds from 1 to MAX_ROUNDS.
     * @param players Participants in turn order, or an empty list for a solo guest.
     * @param weapon Catalogue selection for the game, or an empty selection.
     * @param mode Rules used to determine which hits advance the passage.
     * @note The configuration is applied only when canConfigure() accepts the requested counts.
     */
    void configure(unsigned rounds, const std::vector<Participant>& players, const WeaponSelection& weapon = {},
                   Mode mode = Mode::FreeOrder);
    /** @return The catalogue selection currently configured for the game. */
    const WeaponSelection& weapon();
    /** @brief Starts the next passage, or starts a new game after the final passage. */
    void start();
    /**
     * @brief Cancels an active passage and discards the in-memory results for its game.
     * @return True if a running game was cancelled.
     */
    bool cancel();
    /**
     * @brief Records a decoded impact and updates the selected mode's timing values.
     * @param target One-based target number in the configured range.
     * @param timeMs Impact timestamp from millis().
     * @return True if the running passage accepted the event. Invalid target numbers, timestamps outside the
     * current passage, and events older than the last accepted hit are rejected.
     */
    bool recordHit(int target, unsigned long timeMs);
    bool recordBleLoss();
}
