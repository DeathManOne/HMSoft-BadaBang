/*
 * include/utilities/targetMask.h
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

#include <limits>

namespace utilities::targetMask {
    static_assert(COUNT_TARGET <= std::numeric_limits<unsigned>::digits, "Target mask is too small");

    /**
     * @param target Target number to test.
     * @return True when target is a one-based number in the configured range.
     */
    constexpr bool isValidTarget(int target) {
        return target >= 1 && target <= COUNT_TARGET;
    }

    /**
     * @param target One-based target number.
     * @return The corresponding bit mask, with target one in the least significant bit, or zero for an invalid target.
     */
    constexpr unsigned bitForTarget(int target) {
        return isValidTarget(target) ? 1U << (target - 1) : 0U;
    }
}
