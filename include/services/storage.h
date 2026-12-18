/*
 * include/services/storage.h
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

#include "database/players.h"
#include "database/games.h"
#include "database/weapons.h"
#include "services/gameplay.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

/** @brief Manages SD card access, player and weapon catalogues, and the game archive. */
namespace services::storage {
    /** @brief Number of bytes in one kilobyte. */
    constexpr std::size_t BYTES_PER_KIB       = 1024U;

    /** @brief Maximum size of the game archive in kilobytes. */
    constexpr unsigned MAX_GAME_FILE_KIB      = 64U;

    /** @brief Maximum size of the game archive in bytes. */
    constexpr std::size_t MAX_GAME_FILE_BYTES = MAX_GAME_FILE_KIB * BYTES_PER_KIB;

    /** @brief Mount and player roster status. A mounted card can have a missing or invalid roster. */
    enum class Status {
        Unavailable,    /**< No SD card is mounted. */
        MissingPlayers, /**< The card is mounted but the player roster is absent. */
        InvalidPlayers, /**< The card is mounted but the player roster could not be loaded. */
        PlayersLoaded   /**< The card is mounted and the roster was loaded, possibly with no active players. */
    };

    /** @brief Outcome of a statistics reset, including the first stage that failed. */
    enum class ClearStatisticsResult {
        Cleared,        /**< The reset and cleanup succeeded. */
        Unavailable,    /**< Storage was unavailable or a required file could not be recovered. */
        InvalidCatalog, /**< A catalogue could not be read or prepared for the reset. */
        PlayersFailed,  /**< The updated player counters could not be saved. */
        WeaponsFailed,  /**< The updated weapon counters could not be saved. */
        HistoryFailed,  /**< The empty game archive could not be saved. */
        CleanupFailed   /**< The empty archive could not be verified or a leftover file could not be removed. */
    };

    /** @brief Remounts the card, reloads the player roster and attempts to recover interrupted file replacements. */
    void begin();

    /** @return The current card and roster status. */
    Status status();

    /** @return True when the card was mounted successfully, regardless of the player roster status. */
    bool isMounted();

    /** @return The cached roster sorted by last name, then first name. */
    const std::vector<database::players::Player>& players();

    /** @return A revision that changes on remount and successful roster or player counter updates. */
    unsigned playersRevision();

    /** @return True when the card is mounted and the roster is loaded or absent. */
    bool canAddPlayer();

    /**
     * @brief Adds a registered player with a new ID and a zero round counter.
     * @param draft Player names and optional nickname.
     * @return True when the updated roster was saved and loaded into memory.
     */
    bool addPlayer(const database::players::Draft& draft);

    /**
     * @brief Removes a player from the roster and reserves their ID.
     * @param id ID of the registered player.
     * @return True when the updated roster was saved.
     */
    bool removePlayer(uint64_t id);

    /**
     * @brief Updates the player's names and nickname while preserving their ID and round counter.
     * @param id ID of the registered player.
     * @param draft Replacement names and nickname.
     * @return True when the updated roster was saved.
     */
    bool updatePlayer(uint64_t id, const database::players::Draft& draft);

    /**
     * @brief Increments each registered participant's round count once.
     * @param participants Registered players who completed the round.
     * @note IDs and display names must match the roster read from the card.
     * @return True when the counters were saved or this round had no registered participants.
     */
    bool countCompletedRound(const std::vector<gameplay::Participant>& participants);

    /**
     * @brief Appends a completed game to the SD archive.
     * @param passages All completed passages in play order.
     * @param participants Registered players whose IDs and display names must match the SD catalogue.
     *                     Pass an empty list for a guest game.
     * @param weaponName Selected catalogue label, or an empty string.
     * @param mode Rules used for the completed game.
     * @param sequenceMode Fixed sequence chosen for Mode 26, or mode for all other games.
     * @return The archive write outcome, including capacity and file errors.
     */
    gameplay::ArchiveStatus saveGame(
        const std::vector<gameplay::PassageResult>& passages,
        const std::vector<gameplay::Participant>& participants,
        const std::string& weaponName,
        gameplay::Mode mode, gameplay::Mode sequenceMode
    );

    /**
     * @brief Computes timing statistics from the player's archived passages.
     * @param playerId Registered player ID.
     * @param result Output statistics.
     * @return True when the archive was read or no archive exists.
     */
    bool playerStats(uint64_t playerId, database::games::PlayerStats& result);

    /**
     * @brief Lists archived passages for a registered player from newest to oldest.
     * @param playerId Registered player ID.
     * @param result Output history.
     * @return True when the archive was read or no archive exists.
     */
    bool playerHistory(
        uint64_t playerId,
        std::vector<database::games::ArchivedPassage>& result
    );

    /**
     * @brief Loads both interval series for a passage selected from the archive.
     * @param playerId Registered player ID.
     * @param entry Passage descriptor from playerHistory().
     * @param result Output passage details.
     * @return True when the matching passage was read.
     */
    bool passageDetails(
        uint64_t playerId,
        const database::games::ArchivedPassage& entry,
        gameplay::PassageResult& result
    );

    /**
     * @brief Loads the weapon catalogue in file order.
     * @param weapons Output catalogue.
     * @return True when the catalogue was read or the file is absent.
     */
    bool loadWeapons(std::vector<database::weapons::Weapon>& weapons);

    /** @return A revision that changes on remount and catalogue edits. */
    unsigned weaponsRevision();

    /**
     * @brief Increments the selected catalogue entry's counter for one completed round.
     * @param weapon Selection with the catalogue revision recorded at setup.
     * @return True when the counter was saved or the game has no selection.
     */
    bool countWeaponRound(const gameplay::WeaponSelection& weapon);

    /**
     * @brief Adds a catalogue entry with a zero round counter.
     * @param draft Editable values for the new entry.
     * @return True when the entry was saved.
     */
    bool addWeapon(const database::weapons::Draft& draft);

    /**
     * @brief Removes a catalogue entry if its index and name still match.
     * @param index Zero-based catalogue index.
     * @param expectedName Name read before the removal was requested.
     * @return True when the updated catalogue was saved.
     */
    bool removeWeapon(std::size_t index, const std::string& expectedName);

    /**
     * @brief Updates a catalogue entry while preserving its round counter.
     * @param index Zero-based catalogue index.
     * @param expectedName Name read before editing.
     * @param draft Replacement editable values.
     * @return True when the updated catalogue was saved.
     */
    bool updateWeapon(
        std::size_t index,
        const std::string& expectedName,
        const database::weapons::Draft& draft
    );

    /** @return True when an empty weapon catalogue was saved. */
    bool clearWeapons();

    /** @return True when all players were removed or the roster was absent. Previously allocated IDs remain reserved. */
    bool clearPlayers();

    /** @return True when the game archive was emptied and its backup removed. */
    bool clearGameHistory();

    /**
     * @brief Queries the archive and backup sizes in bytes.
     * @param archiveBytes Size reported for the current archive.
     * @param backupBytes Optional destination for the backup size, or nullptr to skip it.
     * @return False when the card is unavailable. A missing file can report a size of zero.
     */
    bool gameHistorySizes(std::size_t& archiveBytes, std::size_t* backupBytes = nullptr );

    /**
     * @brief Resets catalogue counters and empties the game archive while keeping catalogue entries.
     * @note Backups and leftover temporary files are removed after the active files are updated.
     * @return The result and, on failure, the stage where processing stopped.
     * @note Files are updated separately. If a later write fails, earlier updates can remain saved.
     */
    ClearStatisticsResult clearStatistics();
}
