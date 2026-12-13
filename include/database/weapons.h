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

namespace database::weapons {
    constexpr std::size_t MAX_NAME_BYTES = 95;
    constexpr uint8_t ENERGY_DECIMALS = 3;
    constexpr char CATALOG_KEY[] = "weapons";
    constexpr char EMPTY_CATALOG[] = "{\"weapons\":[]}";

    constexpr bool hasConfiguredValue(uint64_t value) {
        return value != 0;
    }

    struct Draft {
        std::string name;
        uint64_t maxShots = 0;
        uint32_t energyMilliJoules = 0;
    };

    /** @brief A weapon catalogue entry loaded from JSON. */
    struct Weapon {
        std::string name;
        /** @brief Whether the document supplied a valid round counter. */
        bool hasRoundCount = false;
        /** @brief Number of completed rounds recorded for this entry. */
        uint64_t roundCount = 0;
        /** @brief Configured maximum shot count. Zero represents an unspecified count. */
        uint64_t maxShots = 0;
        /** @brief Recorded energy in millijoules. Zero represents an unspecified value. */
        uint32_t energyMilliJoules = 0;
    };

    /**
     * @brief Reads the catalogue in file order.
     * @param content Catalogue JSON. An empty document yields an empty catalogue.
     * @param weapons Output catalogue. Modified only on success.
     * @return True when the catalogue can be read.
     */
    bool parse(const std::string& content, std::vector<Weapon>& weapons);
    /**
     * @param milliJoules Energy to format.
     * @return A decimal value in joules with up to three fractional digits and no unit suffix.
     */
    std::string formatEnergy(uint32_t milliJoules);
    bool parseEnergy(const std::string& text, uint32_t& result);
    bool parseMaxShots(const std::string& text, uint64_t& result);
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
    bool update(std::string& content, std::size_t index, const std::string& expectedName,
                const Draft& draft);
    /**
     * @brief Adds one to the round counter, starting an absent counter at one.
     * @param content Catalogue JSON to update.
     * @param index Zero-based index in file order.
     * @param expectedName Name expected at that index.
     * @return True when the matching entry's counter was incremented.
     */
    bool incrementRoundCount(std::string& content, std::size_t index, const std::string& expectedName);
}
