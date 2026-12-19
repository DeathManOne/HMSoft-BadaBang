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

#include "services/gameMode.h"

#include <cstdint>
#include <string>
#include <vector>

namespace services::gameplay {
    constexpr uint64_t GUEST_PLAYER_ID = 0;       /**< Player ID written for a guest together with the guest flag. */
    constexpr char GUEST_NAME[]        = "Guest"; /**< Display name for solo guest play. */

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
        uint64_t id;      /**< Registered player ID from the catalogue. */
        std::string name; /**< Display name captured when the game was configured. */
    };

    /** @brief The catalogue entry selected for the game. An empty name represents no selection. */
    struct WeaponSelection {
        std::string name;             /**< Catalogue label captured at setup, or empty when no weapon was selected. */
        std::size_t index        = 0; /**< Zero-based index in the catalogue at the time of selection. */
        unsigned catalogRevision = 0; /**< Catalogue revision used to verify the entry before updating its round counter. */
    };

    /** @brief Recorded timings for one completed passage. All durations are in milliseconds. */
    struct PassageResult {
        uint64_t playerId;                              /**< Registered player ID, or GUEST_PLAYER_ID for a guest. */
        unsigned round;                                 /**< One-based round number. */
        unsigned long totalMs;                          /**< Time from the passage start to the completing hit. */
        std::vector<unsigned long> intervalsMs;         /**< Intervals between accepted hits. */
        std::vector<unsigned long> distinctIntervalsMs; /**< Intervals between the first hits on distinct targets. */
        bool guest;                                     /**< Whether the passage belongs to a guest. */
        bool intervalsTruncated;                        /**< Whether the interval history is incomplete. */
    };

    /**
     * @return Completed passages in play order, grouped by round.
     * @note Reconfiguration, cancellation and starting a new game clear the stored passages.
     */
    const std::vector<PassageResult>& passageResults();

    /** @return Registered participants in the configured turn order. */
    const std::vector<Participant>& registeredParticipants();

    /** @brief A player's time for one round, in milliseconds. */
    struct RoundResult {
        unsigned long totalMs;    /**< Passage duration in milliseconds. */
        std::size_t passageIndex; /**< Zero-based index in passageResults(). */
    };

    /** @brief A player's final ranking and passage times. */
    struct PlayerResult {
        std::string name;                /**< Player display name or the guest label. */
        std::size_t rank = 0;            /**< One-based rank. */
        uint64_t totalMs = 0;            /**< Sum of the player's passage durations in milliseconds. */
        unsigned long bestMs = 0;        /**< Shortest passage duration in milliseconds. */
        std::vector<RoundResult> rounds; /**< Passage times in round order. */
    };

    /**
     * @return Players ordered by total time, then by fastest passage. Returns an empty list until the game is complete.
     * @note Players tied on both times remain in the configured turn order.
     */
    std::vector<PlayerResult> gameResults();

    /** @brief Archive write outcome for the completed game. */
    enum class ArchiveStatus {
        Pending,          /**< No archive save outcome has been recorded yet, or a retry is in progress. */
        Saved,            /**< The completed game was saved to the archive. */
        CardUnavailable,  /**< The SD card is unavailable. */
        RosterReadFailed, /**< The player catalogue could not be read. */
        RosterMismatch,   /**< The player catalogue is missing, invalid, or does not match the participants. */
        ReadFailed,       /**< The game archive could not be read. */
        InvalidHistory,   /**< The archive or game data failed validation. */
        Full,             /**< The game would fit an empty archive but exceeds the remaining capacity. */
        GameTooLarge,     /**< The game exceeds the capacity of an empty archive. */
        WriteFailed       /**< File recovery or writing the archive failed. */
    };

    /**
     * @param status Current archive write outcome.
     * @return True when the results screen can offer another save attempt.
     */
    constexpr bool canRetryArchive(ArchiveStatus status) {
        return
            status != ArchiveStatus::Pending      &&
            status != ArchiveStatus::Saved        &&
            status != ArchiveStatus::GameTooLarge;
    }

    /** @brief Progress and timing values for the current or most recently completed passage. */
    struct Snapshot {
        Mode mode = Mode::FreeOrder;      /**< Rules for the current or most recently completed passage. */
        Mode sequenceMode = Mode::FreeOrder; /**< Drawn sequence for Mode 26, or the selected mode before a draw or in other modes. */
        std::string playerName;           /**< Registered player's display name, or empty for a guest. */
        std::string weaponName;           /**< Selected catalogue label, or empty when there is no selection. */
        unsigned round           = 1;     /**< One-based current round. */
        unsigned roundCount      = 1;     /**< Configured number of rounds. */
        unsigned player          = 1;     /**< One-based position in the turn order. */
        unsigned playerCount     = 1;     /**< Number of participants, including one for solo guest play. */
        unsigned touchedMask     = 0;     /**< One bit per distinct target hit. */
        int count                = 0;     /**< Number of distinct targets hit. */
        int nextTarget           = 0;     /**< One-based required target, or zero when there is no next target to highlight. */
        bool hasInterval         = false; /**< Whether the passage has an interval since the last BLE loss. */
        unsigned long intervalMs = 0;     /**< Most recent interval between successive decoded impacts, in milliseconds. */
        bool intervalsTruncated  = false; /**< Whether BLE loss or the recording limit left the passage's interval history incomplete. */
        bool bleDataLost         = false; /**< Whether the passage experienced BLE data loss. */
        bool hasDistinctInterval = false; /**< Whether two first hits have provided an interval since the last BLE loss. */
        unsigned long distinctMs = 0;     /**< Most recent interval between new targets, in milliseconds. */
        bool complete            = false; /**< Whether all targets were hit in the current player's passage. */

        /** @brief Archive status for the completed game. */
        ArchiveStatus archiveStatus = ArchiveStatus::Pending;

        bool playerCounterSaveFailed = false; /**< Whether a player counter write failed in any round of this game. */
        bool weaponCounterSaveFailed = false; /**< Whether the selected weapon counter write failed in any round of this game. */
        unsigned long totalMs        = 0;     /**< Milliseconds from start to completion. Available when complete is true. */

        /** @return True when the last player has finished the current round. */
        bool roundComplete() const { return complete && player == playerCount; }

        /** @return True when the current player finished and another player remains in the round. */
        bool canAdvancePlayer() const { return complete && player < playerCount; }

        /** @return True when the current round is complete and another round remains. */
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
     * @return True when the game is idle and canConfigure() accepts the requested counts.
     */
    bool configure(
        unsigned rounds,
        const std::vector<Participant>& players,
        const WeaponSelection& weapon = {},
        Mode mode = Mode::FreeOrder
    );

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
     * @param frameStartMs Reception time of the first BLE fragment, from millis().
     * @param timeMs Reception time of the completed frame, used to time the impact.
     * @return True if the running passage accepted the event. Invalid target numbers, timestamps outside the
     * current passage, and events older than the last accepted hit are rejected.
     */
    bool recordHit(int target, unsigned long frameStartMs, unsigned long timeMs);

    /**
     * @brief Marks the active passage as partial and interrupts both interval series.
     * @return True when the loss status or the availability of an interval changed on the game screen.
     */
    bool recordBleLoss();
}
