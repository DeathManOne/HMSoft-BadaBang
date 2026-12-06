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

#include <cstdint>
#include <string>
#include <vector>

namespace database::weapons {
    constexpr char CATALOG_KEY[] = "weapons";
    constexpr char EMPTY_CATALOG[] = "{\"weapons\":[]}";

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
    /**
     * @brief Appends an entry with a zero round counter.
     * @param content Catalogue JSON to update.
     * @param name Entry name, up to 95 UTF-8 bytes.
     * @param maxShots Configured count, or zero to omit it.
     * @param energyMilliJoules Energy in millijoules, or zero to omit it.
     * @return True when the entry was appended.
     */
    bool append(std::string& content, const std::string& name, uint64_t maxShots, uint32_t energyMilliJoules);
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
     * @param name Replacement name, up to 95 UTF-8 bytes.
     * @param maxShots Replacement count, or zero to leave it unspecified.
     * @param energyMilliJoules Replacement energy in millijoules, or zero to leave it unspecified.
     * @return True when the matching entry was updated.
     */
    bool update(std::string& content, std::size_t index, const std::string& expectedName,
                const std::string& name, uint64_t maxShots, uint32_t energyMilliJoules);
    /**
     * @brief Adds one to the round counter, starting an absent counter at one.
     * @param content Catalogue JSON to update.
     * @param index Zero-based index in file order.
     * @param expectedName Name expected at that index.
     * @return True when the matching entry's counter was incremented.
     */
    bool incrementRoundCount(std::string& content, std::size_t index, const std::string& expectedName);
}
