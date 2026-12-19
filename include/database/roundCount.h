/*
 * include/database/roundCount.h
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

#include "utilities/json/reader.h"

#include <limits>
#include <string>
#include <vector>

/** @brief Shared JSON edits for completed-round counters. */
namespace database::roundCount {
    /** @brief JSON key used by both catalogues for the completed-round counter. */
    constexpr char KEY[] = "count_game_played";

    /** @brief A replacement or insertion within the original catalogue text. */
    struct Edit {
        const char* begin = nullptr; /**< First byte to replace. */
        const char* end   = nullptr; /**< Exclusive end of the range. Equal to begin for an insertion. */
        std::string replacement;     /**< JSON text to insert in place of the range. */
    };

    /**
     * @param content Original text that owns the edit ranges.
     * @param edits Nonoverlapping edits in source order.
     * @return A copy of the text with the edits applied.
     */
    inline std::string applyEdits(const std::string& content, const std::vector<Edit>& edits) {
        const char* source = content.c_str();
        const char* cursor = source;

        std::string updated;
        updated.reserve(content.size());

        for (const auto& edit : edits) {
            updated.append(cursor, edit.begin - cursor);
            updated += edit.replacement;
            cursor = edit.end;
        }

        updated.append(cursor, source + content.size() - cursor);
        return updated;
    }

    /**
     * @brief Replaces existing counters with zero in the specified array.
     * @param content Catalogue JSON. Modified only after all edits have been collected successfully.
     * @param array JSON key for the catalogue array.
     * @param changed Set to true when a replacement is made. Otherwise left unchanged.
     * @return True on success, including blank catalogues. Duplicate counter fields fail validation.
     */
    inline bool resetAll(std::string& content, const char* array, bool& changed) {
        const auto first = utilities::json::utf8BomSize(content.c_str());

        if (utilities::json::isBlank(content, first))
            { return true; }
        std::vector<Edit> edits;

        const auto collectReset = [](const utilities::json::Reader& entry, void* context) {
            bool duplicate = false;
            Edit edit;

            if (entry.valueRange(KEY, edit.begin, edit.end, &duplicate) &&
                (edit.end - edit.begin != 1 || *edit.begin != '0')) {
                auto& resets = *static_cast<std::vector<Edit>*>(context);
                edit.replacement = "0";
                resets.push_back(edit);
            }
            return !duplicate;
        };

        const utilities::json::Reader reader(content.c_str() + first);

        if (!reader.visitObjects(array, collectReset, &edits)) { return false; }
        if (edits.empty())                                     { return true; }

        content = applyEdits(content, edits);
        changed = true;
        return true;
    }

    /**
     * @brief Prepares the edit that increments one entry's counter or inserts a counter of one.
     * @param object Catalogue entry to inspect.
     * @param edit Output range and replacement. Use only on success while the original text is valid.
     * @return True when the counter is absent or can be incremented without overflow.
     */
    inline bool prepareIncrement(const utilities::json::Reader& object, Edit& edit) {
        bool duplicate = false;

        if (!object.valueRange(KEY, edit.begin, edit.end, &duplicate)) {
            if (duplicate)
                { return false; }
            edit.begin = edit.end = object.closingBrace();
            edit.replacement      = ",\"";
            edit.replacement     += KEY;
            edit.replacement     += "\":1";
            return true;
        }

        uint64_t count = 0;
        if (!object.unsignedInteger(KEY, count) ||
            count == std::numeric_limits<uint64_t>::max()) {
            return false;
        }

        edit.replacement = std::to_string(count + 1);
        return true;
    }
}
