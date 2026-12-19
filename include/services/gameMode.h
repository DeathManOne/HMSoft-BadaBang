/*
 * include/services/gameMode.h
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

/** @brief Game mode identifiers, sequence lookup, and selection. */
namespace services::gameplay {
    /** @brief Rules that determine which target hits advance a passage. */
    enum class Mode : uint8_t {
        FreeOrder = 1, ///< Mode 01 accepts the first hit on each target in any order.
        Ordered   = 2, ///< First fixed sequence. Values 02 through 25 identify the 24 permutations.
        Random    = 26 ///< Selects a fixed sequence at the start of a game.
    };

    /** @brief Number of supported mode identifiers. */
    constexpr std::size_t MODE_COUNT = static_cast<std::size_t>(Mode::Random);

    /** @brief Stable archive identifier and fixed sequence, if applicable. */
    struct ModeDefinition {
        const char* code;     /**< Two-character archive identifier. */
        const char* sequence; /**< Four target digits for a fixed mode, or nullptr for a special mode. */
    };

    /**
     * @param mode Identifier to check.
     * @return True when the identifier represents a supported mode.
     */
    constexpr bool isValidMode(Mode mode) {
        return static_cast<unsigned>(mode) >= 1 && static_cast<unsigned>(mode) <= MODE_COUNT;
    }

    /**
     * @param mode Valid mode identifier.
     * @return Zero-based position in the mode catalogue.
     */
    constexpr std::size_t modeIndex(Mode mode) {
        return static_cast<std::size_t>(mode) - 1;
    }

    /**
     * @param mode Identifier to check.
     * @return True for modes 02 through 25.
     */
    constexpr bool isFixedMode(Mode mode) {
        return isValidMode(mode) && mode != Mode::FreeOrder && mode != Mode::Random;
    }

    /**
     * @param mode Supported game mode.
     * @return Definition from the stable mode catalogue, defaulting to Mode 01 for an invalid identifier.
     */
    const ModeDefinition& modeDefinition(Mode mode);

    /**
     * @brief Maps a game mode to its touchscreen and archive identifier.
     * @param mode Rules selected for the game.
     * @return The two-character identifier from "01" through "26", or "01" for an invalid identifier.
     */
    const char* modeCode(Mode mode);

    /**
     * @param code Null-terminated two-character mode identifier.
     * @param mode Decoded mode, modified only on success.
     * @return True when the identifier is supported.
     */
    bool parseModeCode(const char* code, Mode& mode);

    /** @return A uniformly selected fixed mode from 02 through 25. */
    Mode randomFixedMode();

    /**
     * @param mode Currently selected mode.
     * @return The next mode by identifier, wrapping from 26 to 01.
     */
    constexpr Mode nextMode(Mode mode) {
        return isValidMode(mode) && mode != Mode::Random
            ? static_cast<Mode>(static_cast<unsigned>(mode) + 1) : Mode::FreeOrder;
    }

    /**
     * @param mode Currently selected mode.
     * @return The previous mode by identifier, wrapping from 01 to 26.
     */
    constexpr Mode previousMode(Mode mode) {
        return isValidMode(mode) && mode != Mode::FreeOrder
            ? static_cast<Mode>(static_cast<unsigned>(mode) - 1) : Mode::Random;
    }
}
