/*
 * include/database/weapons.h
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

/** @brief Reads and updates the weapon catalogue. */
namespace database::weapons {
    /** @brief Maximum weapon name length in bytes. */
    constexpr std::size_t MAX_NAME_BYTES = 95;

    /** @brief Maximum number of fractional digits for energy in joules. */
    constexpr uint8_t ENERGY_DECIMALS    = 3;

    /** @brief JSON key for the catalogue array. */
    constexpr char CATALOG_KEY[]         = "weapons";

    /** @brief JSON document representing an empty catalogue. */
    constexpr char EMPTY_CATALOG[]       = "{\"weapons\":[]}";

    /**
     * @param value Optional shot count or energy in millijoules.
     * @return True when the value is nonzero and therefore configured.
     */
    constexpr bool hasConfiguredValue(uint64_t value) {
        return value != 0;
    }

    /** @brief Editable values for a new or existing weapon entry. */
    struct Draft {
        std::string name;               /**< Weapon name. */
        uint64_t maxShots = 0;          /**< Maximum shot count, or zero when unspecified. */
        uint32_t energyMilliJoules = 0; /**< Energy in millijoules, or zero when unspecified. */
    };

    /** @brief A weapon catalogue entry loaded from JSON. */
    struct Weapon {
        std::string name;                   /**< Weapon name. */
        bool hasRoundCount         = false; /**< Whether the document supplied a valid round counter. */
        uint64_t roundCount        = 0;     /**< Number of completed rounds recorded for this entry. */
        uint64_t maxShots          = 0;     /**< Configured maximum shot count. Zero represents an unspecified count. */
        uint32_t energyMilliJoules = 0;     /**< Recorded energy in millijoules. Zero represents an unspecified value. */
    };

    /**
     * @brief Reads the catalogue in file order.
     * @param content Catalogue JSON. An empty document yields an empty catalogue.
     * @param weapons Output catalogue. Modified only on success.
     * @return True when the catalogue can be read.
     */
    bool parse(const std::string& content, std::vector<Weapon>& weapons);

    /**
     * @brief Formats energy as a decimal value in joules.
     * @param milliJoules Energy to format.
     * @return A decimal value in joules with up to three fractional digits and no unit suffix.
     */
    std::string formatEnergy(uint32_t milliJoules);

    /**
     * @brief Parses an optional positive energy value in joules.
     * @param text Decimal value with up to three fractional digits and a period or comma separator.
     *             Empty input means unspecified.
     * @param result Energy in millijoules, or zero for empty input. Modified only on success.
     * @return True when the input is empty or represents a positive value that fits in uint32_t millijoules.
     */
    bool parseEnergy(const std::string& text, uint32_t& result);

    /**
     * @brief Parses an optional maximum shot count.
     * @param text Positive decimal integer, or an empty string for an unspecified count.
     * @param result Parsed count, or zero for empty input. Modified only on success.
     * @return True when the input is empty or represents a positive value that fits in uint64_t.
     */
    bool parseMaxShots(const std::string& text, uint64_t& result);

    /**
     * @brief Checks whether the name meets the catalogue's length requirement.
     * @param name Weapon name to check.
     * @return True when the name contains between 1 and MAX_NAME_BYTES bytes.
     */
    bool isValidName(const std::string& name);

    /**
     * @brief Appends an entry with a zero round counter.
     * @param content Catalogue JSON to update.
     * @param draft Editable values for the new entry.
     * @return True when the entry was appended.
     */
    bool append(std::string& content, const Draft& draft);

    /**
     * @brief Removes an entry when its index and name both match.
     * @param content Catalogue JSON to update.
     * @param index Zero-based index in file order.
     * @param expectedName Name read before the removal was requested.
     * @return True when the entry was removed.
     */
    bool remove(std::string& content, std::size_t index, const std::string& expectedName);

    /**
     * @brief Replaces editable values while preserving the round counter.
     * @param content Catalogue JSON to update.
     * @param index Zero-based index in file order.
     * @param expectedName Name read before editing.
     * @param draft Replacement editable values.
     * @return True when the matching entry was updated.
     */
    bool update(std::string& content, std::size_t index, const std::string& expectedName, const Draft& draft);

    /**
     * @brief Adds one to the round counter, starting an absent counter at one.
     * @param content Catalogue JSON to update.
     * @param index Zero-based index in file order.
     * @param expectedName Name expected at that index.
     * @return True when the matching entry's counter was incremented.
     */
    bool incrementRoundCount(std::string& content, std::size_t index, const std::string& expectedName);
}
