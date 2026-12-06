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
#include <cstddef>

namespace services::storage {
    /** @brief Maximum size of the game archive in bytes. */
    constexpr std::size_t MAX_GAME_FILE_BYTES = 64U * 1024U;

    /** @brief Mount and player roster status. A mounted card can have a missing or invalid roster. */
    enum class Status { Unavailable, MissingPlayers, InvalidPlayers, PlayersLoaded };

    /** @brief Remounts the card, reloads the player roster and attempts to recover interrupted file replacements. */
    void begin();
    /** @return The current card and roster status. */
    Status status();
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
     * @param round One-based number of the completed round.
     * @param passages Completed passages for the game so far.
     * @return True when the counters were saved or this round had no registered participants.
     */
    bool countCompletedRound(unsigned round, const std::vector<gameplay::PassageResult>& passages);
    /**
     * @brief Appends a completed game to the SD archive.
     * @param passages All completed passages in play order.
     * @param weaponName Selected catalogue label, or an empty string.
     * @param mode Rules used for the completed game.
     * @return The archive write outcome, including capacity and file errors.
     */
    gameplay::ArchiveStatus saveGame(const std::vector<gameplay::PassageResult>& passages,
                                     const std::string& weaponName, gameplay::Mode mode);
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
    bool playerHistory(uint64_t playerId, std::vector<database::games::ArchivedPassage>& result);
    /**
     * @brief Loads both interval series for a passage selected from the archive.
     * @param playerId Registered player ID.
     * @param entry Passage descriptor from playerHistory().
     * @param result Output passage details.
     * @return True when the matching passage was read.
     */
    bool passageDetails(uint64_t playerId, const database::games::ArchivedPassage& entry,
                        gameplay::PassageResult& result);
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
    /** @return True when the card is mounted and any required catalogue backup can be restored. */
    bool canAddWeapon();
    /**
     * @brief Adds a catalogue entry with a zero round counter.
     * @param name Entry name.
     * @param maxShots Configured count, or zero to omit it.
     * @param energyMilliJoules Energy in millijoules, or zero to omit it.
     * @return True when the entry was saved.
     */
    bool addWeapon(const std::string& name, uint64_t maxShots, uint32_t energyMilliJoules);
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
     * @param name Replacement name.
     * @param maxShots Replacement count, or zero to leave it unspecified.
     * @param energyMilliJoules Replacement energy in millijoules, or zero to leave it unspecified.
     * @return True when the updated catalogue was saved.
     */
    bool updateWeapon(std::size_t index, const std::string& expectedName,
                      const std::string& name, uint64_t maxShots, uint32_t energyMilliJoules);
    /** @return True when an empty weapon catalogue was saved. */
    bool clearWeapons();
    /** @return True when all players were removed or the roster was absent. Previously allocated IDs remain reserved. */
    bool clearPlayers();
    /** @return True when the game archive was emptied and its backup removed. */
    bool clearGameHistory();
    /**
     * @brief Queries the archive and backup sizes in bytes.
     * @param archiveBytes Size reported for the current archive.
     * @param backupBytes Size reported for the backup.
     * @return False when the card is unavailable. A missing file can report a size of zero.
     */
    bool gameHistorySizes(std::size_t& archiveBytes, std::size_t& backupBytes);
    /** @brief Outcome of a statistics reset, including the first stage that failed. */
    enum class ClearStatisticsResult {
        Cleared, Unavailable, InvalidCatalog, PlayersFailed, WeaponsFailed, HistoryFailed, CleanupFailed
    };

    /**
     * @brief Resets catalogue counters and empties the game archive while keeping catalogue entries.
     * @note Backups and leftover temporary files are removed after the active files are updated.
     * @return The result and, on failure, the stage where processing stopped.
     * @note Files are updated separately. If a later write fails, earlier updates can remain saved.
     */
    ClearStatisticsResult clearStatistics();
}
