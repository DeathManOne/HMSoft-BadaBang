/*
 * include/database/players.h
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

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

/** @brief Reads and updates the JSON player roster. */
namespace database::players {
    /** @brief Maximum length of each name field in bytes. */
    constexpr std::size_t MAX_NAME_BYTES = 63;

    /** @brief JSON key for the player array. */
    constexpr char ROSTER_KEY[]          = "players";

    /** @brief JSON document representing an empty roster. */
    constexpr char EMPTY_ROSTER[]        = "{\"players\":[]}";

    /**
     * @param firstname First name to check.
     * @param lastname Last name to check.
     * @return True when either name is nonempty.
     */
    inline bool hasRequiredName(const std::string& firstname, const std::string& lastname) {
        return !firstname.empty() || !lastname.empty();
    }

    /** @brief Player names from the editor. At least one of firstname and lastname must be present. */
    struct Draft {
        std::string firstname; /**< First name, which may be empty when a last name is supplied. */
        std::string lastname;  /**< Last name, which may be empty when a first name is supplied. */
        std::string surname;   /**< Optional nickname. */
    };

    /**
     * @brief Checks whether a draft meets the roster's name requirements.
     * @param draft Names and optional nickname to validate.
     * @return True when at least one of the first and last names is supplied and each field fits MAX_NAME_BYTES.
     */
    bool isValidDraft(const Draft& draft);

    /** @brief A registered player loaded from the roster. */
    struct Player {
        uint64_t id;              /**< Player ID used in the roster and game archive. */
        std::string firstname;    /**< Stored first name. */
        std::string lastname;     /**< Stored last name. */
        std::string surname;      /**< Optional nickname. */
        uint64_t countGamePlayed; /**< Number of completed rounds stored in count_game_played. */
    };

    /**
     * @brief Reads active players and sorts them by last name, then first name.
     * @param content Null-terminated roster JSON.
     * @param players Output roster. Modified only on success.
     * @return True when the roster is valid.
     */
    bool parse(const char* content, std::vector<Player>& players);

    /**
     * @param player Player to format.
     * @return Last name followed by first name, with the nickname in parentheses when present.
     */
    std::string displayName(const Player& player);

    /**
     * @brief Adds a player with a new ID and a zero round counter.
     * @param content Existing roster JSON to update.
     * @param draft Names and optional nickname.
     * @param players Output roster after successful validation of the update.
     * @return True when the updated roster is valid.
     */
    bool append(std::string& content, const Draft& draft, std::vector<Player>& players);

    /**
     * @brief Increments the round counter of each specified player.
     * @param content Roster JSON. Modified only on success.
     * @param participantIds Unique registered player IDs for the completed round.
     * @param players Output roster. Modified only on success.
     * @return True when all requested counters were incremented.
     */
    bool incrementRoundCounts(std::string& content, const std::vector<uint64_t>& participantIds, std::vector<Player>& players);

    /**
     * @brief Replaces an active player entry with a deletion record that reserves its ID.
     * @param content Roster JSON to update.
     * @param id ID of the player to remove.
     * @param players Output roster after successful validation of the update.
     * @return True when the player was removed from the roster.
     */
    bool remove(std::string& content, uint64_t id, std::vector<Player>& players);

    /**
     * @brief Changes a player's names while preserving their ID and round counter.
     * @param content Roster JSON to update.
     * @param id ID of the player to edit.
     * @param draft Replacement names and nickname.
     * @param players Output roster after successful validation of the update.
     * @return True when the updated roster is valid.
     */
    bool update(std::string& content, uint64_t id, const Draft& draft, std::vector<Player>& players);

    /**
     * @brief Clears active entries while retaining the highest positive ID for future allocations.
     * @param content Roster JSON to update.
     * @return True when the roster could be cleared.
     */
    bool clear(std::string& content);
}
