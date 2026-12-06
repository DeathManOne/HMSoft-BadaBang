/*
 * src/services/gameplay.cpp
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

#include "services/gameplay.h"
#include "services/storage.h"
#include "games/01.h"
#include "games/02.h"

#include <Arduino.h>
#include <algorithm>
#include <memory>
#include <utility>

namespace gameplay = services::gameplay;

namespace {
    // Divide the recording budget among passages so every player gets the same limit.
    constexpr std::size_t GAME_INTERVAL_BUDGET = 4096;
    // Reserve room for JSON metadata, a fully escaped equipment name, and first-hit intervals.
    constexpr std::size_t ARCHIVE_HEADER_BYTES = 700;
    constexpr std::size_t ARCHIVE_PASSAGE_BYTES = 176;
    constexpr std::size_t INTERVAL_BYTES = 11; // Ten decimal digits and a separator.
    constexpr std::size_t ARCHIVE_PAYLOAD_BYTES = services::storage::MAX_GAME_FILE_BYTES - ARCHIVE_HEADER_BYTES;
    constexpr std::size_t MAX_GAME_PASSAGES =
        ARCHIVE_PAYLOAD_BYTES / (ARCHIVE_PASSAGE_BYTES + (COUNT_TARGET - 1) * INTERVAL_BYTES);
    std::unique_ptr<game> activeGame;
    gameplay::Mode selectedMode = gameplay::Mode::FreeOrder;
    unsigned long gameStartMs = 0;
    unsigned long previousGameHitMs = 0;
    unsigned long previousDistinctHitMs = 0;
    bool hasPreviousGameHit = false;
    bool hasPreviousDistinctHit = false;
    gameplay::Snapshot state;
    unsigned roundCount = 1;
    std::vector<gameplay::Participant> participants;
    gameplay::WeaponSelection selectedWeapon;
    std::vector<gameplay::PassageResult> completedPassages;
    std::vector<unsigned long> passageIntervalsMs;
    std::vector<unsigned long> passageDistinctIntervalsMs;
    std::size_t passageIntervalLimit = 0;

    void resetSnapshot(unsigned round = 1, unsigned player = 1) {
        const bool continuing = round > 1 || player > 1;
        const bool playerCounterSaveFailed = continuing && state.playerCounterSaveFailed;
        const bool weaponCounterSaveFailed = continuing && state.weaponCounterSaveFailed;
        state = {};
        state.mode = selectedMode;
        state.playerCounterSaveFailed = playerCounterSaveFailed;
        state.weaponCounterSaveFailed = weaponCounterSaveFailed;
        if (!participants.empty()) { state.playerName = participants[player - 1].name; }
        state.weaponName = selectedWeapon.name;
        state.round = round;
        state.roundCount = roundCount;
        state.player = player;
        state.playerCount = participants.empty() ? 1 : static_cast<unsigned>(participants.size());
    }
}

bool gameplay::isRunning() {
    return activeGame != nullptr;
}

unsigned long gameplay::elapsedMs() {
    return activeGame ? millis() - gameStartMs : 0;
}

const gameplay::Snapshot& gameplay::snapshot() {
    return state;
}

void gameplay::setArchiveResult(ArchiveStatus result) {
    if (state.gameComplete()) { state.archiveStatus = result; }
}

void gameplay::recordCounterSaveResults(bool playersSaved, bool weaponSaved) {
    state.playerCounterSaveFailed = state.playerCounterSaveFailed || !playersSaved;
    state.weaponCounterSaveFailed = state.weaponCounterSaveFailed || !weaponSaved;
}

const std::vector<gameplay::PassageResult>& gameplay::passageResults() {
    return completedPassages;
}

std::vector<gameplay::PlayerResult> gameplay::gameResults() {
    if (!state.gameComplete()) { return {}; }

    std::vector<PlayerResult> results(state.playerCount);
    for (std::size_t index = 0; index < results.size(); ++index) {
        auto& result = results[index];
        result.name = participants.empty() ? "Guest" : participants[index].name;
        result.rounds.reserve(state.roundCount);
        for (std::size_t passage = index; passage < completedPassages.size(); passage += results.size()) {
            const auto time = completedPassages[passage].totalMs;
            result.rounds.push_back({time, passage});
            result.totalMs += time;
            if (passage == index || time < result.bestMs) { result.bestMs = time; }
        }
    }
    std::stable_sort(results.begin(), results.end(), [](const PlayerResult& left, const PlayerResult& right) {
        if (left.totalMs != right.totalMs) { return left.totalMs < right.totalMs; }
        return left.bestMs < right.bestMs;
    });
    for (std::size_t index = 0; index < results.size(); ++index) {
        auto& current = results[index];
        current.rank = index + 1;
        if (index > 0) {
            const auto& previous = results[index - 1];
            if (current.totalMs == previous.totalMs && current.bestMs == previous.bestMs) {
                current.rank = previous.rank;
            }
        }
    }
    return results;
}

const gameplay::WeaponSelection& gameplay::weapon() {
    return selectedWeapon;
}

bool gameplay::canConfigure(unsigned rounds, std::size_t players) {
    return rounds > 0 && rounds <= MAX_ROUNDS && players > 0 && players <= MAX_GAME_PASSAGES / rounds;
}

void gameplay::configure(unsigned rounds, const std::vector<Participant>& players, const WeaponSelection& weapon,
                         Mode mode) {
    if (activeGame || !canConfigure(rounds, std::max<std::size_t>(1, players.size()))) { return; }
    roundCount = rounds;
    participants = players;
    selectedWeapon = weapon;
    selectedMode = mode;
    completedPassages.clear();
    resetSnapshot();
}

void gameplay::start() {
    unsigned round = 1;
    unsigned player = 1;
    if (state.complete && state.player < state.playerCount) {
        round = state.round;
        player = state.player + 1;
    } else if (state.complete && state.round < state.roundCount) {
        round = state.round + 1;
    }

    if (round == 1 && player == 1) {
        completedPassages.clear();
    }
    resetSnapshot(round, player);
    const auto passages = static_cast<std::size_t>(state.roundCount) * state.playerCount;
    const auto archiveIntervals = (ARCHIVE_PAYLOAD_BYTES / passages - ARCHIVE_PASSAGE_BYTES) / INTERVAL_BYTES;
    passageIntervalLimit = std::min(GAME_INTERVAL_BUDGET / passages, archiveIntervals);
    passageIntervalsMs.clear();
    passageDistinctIntervalsMs.clear();
    hasPreviousGameHit = false;
    hasPreviousDistinctHit = false;
    gameStartMs = millis();
    if (selectedMode == Mode::Ordered) { activeGame.reset(new gameMode02(COUNT_TARGET)); }
    else { activeGame.reset(new gameMode01(COUNT_TARGET)); }
}

bool gameplay::cancel() {
    if (!activeGame) { return false; }
    activeGame.reset();
    completedPassages.clear();
    resetSnapshot();
    return true;
}

bool gameplay::recordBleLoss() {
    if (!activeGame) { return false; }
    const bool displayChanged = !state.bleDataLost || state.hasInterval || state.hasDistinctInterval;
    state.bleDataLost = true;
    state.intervalsTruncated = true;
    state.hasInterval = false;
    state.hasDistinctInterval = false;
    hasPreviousGameHit = false;
    hasPreviousDistinctHit = false;
    return displayChanged;
}

bool gameplay::recordHit(int target, unsigned long timeMs) {
    if (!activeGame || target < 1 || target > COUNT_TARGET) { return false; }
    const unsigned long elapsedMs = timeMs - gameStartMs;
    if (elapsedMs > millis() - gameStartMs) { return false; }
    if (state.count > 0 && elapsedMs < previousGameHitMs - gameStartMs) { return false; }

    const int player = activeGame->getCurrentPlayerPosition();
    const int previousCount = activeGame->countPlayerTargets(player);
    if (hasPreviousGameHit) {
        state.hasInterval = true;
        state.intervalMs = timeMs - previousGameHitMs;
        if (passageIntervalsMs.size() < passageIntervalLimit) {
            passageIntervalsMs.push_back(state.intervalMs);
        } else {
            state.intervalsTruncated = true;
        }
    }
    previousGameHitMs = timeMs;
    hasPreviousGameHit = true;

    activeGame->targetTouched(player, target);
    const int count = activeGame->countPlayerTargets(player);
    if (count != previousCount) {
        if (hasPreviousDistinctHit) {
            state.hasDistinctInterval = true;
            state.distinctMs = timeMs - previousDistinctHitMs;
            passageDistinctIntervalsMs.push_back(state.distinctMs);
        }
        state.count = count;
        state.touchedMask |= 1U << (target - 1);
        previousDistinctHitMs = timeMs;
        hasPreviousDistinctHit = true;
        if (activeGame->isOver()) {
            state.complete = true;
            state.totalMs = elapsedMs;
            const bool guest = participants.empty();
            const uint64_t playerId = guest ? 0 : participants[state.player - 1].id;
            completedPassages.push_back({
                playerId,
                state.round,
                elapsedMs,
                std::move(passageIntervalsMs),
                std::move(passageDistinctIntervalsMs),
                guest,
                state.intervalsTruncated
            });
            activeGame.reset();
        }
    }
    return true;
}
