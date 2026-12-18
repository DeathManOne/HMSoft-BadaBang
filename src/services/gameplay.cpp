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
#include "utilities/duration.h"
#include "utilities/targetMask.h"
#include "services/storage.h"
#include "games/freeOrder.h"
#include "games/ordered.h"

#include <esp32-hal.h>
#include <algorithm>
#include <memory>
#include <tuple>
#include <utility>

namespace gameplay = services::gameplay;

namespace {
    static_assert(COUNT_TARGET == 4, "The mode catalogue requires four targets");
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
    unsigned long passageStartMs = 0;

    unsigned long elapsedSincePassageStart(unsigned long timeMs) {
        return timeMs - passageStartMs;
    }

    struct HitInterval {
        enum class State { Empty, Continuous, Interrupted };
        unsigned long previousMs = 0;
        State state = State::Empty;

        bool hasTimestamp() const { return state != State::Empty; }

        void interrupt() {
            if (hasTimestamp()) { state = State::Interrupted; }
        }

        bool record(unsigned long timeMs, unsigned long& intervalMs) {
            const bool available = state == State::Continuous;
            if (available) { intervalMs = timeMs - previousMs; }
            previousMs = timeMs;
            state = State::Continuous;
            return available;
        }
    };

    HitInterval hitInterval;
    HitInterval distinctHitInterval;
    gameplay::Snapshot state;
    unsigned roundCount = 1;
    std::vector<gameplay::Participant> participants;
    gameplay::WeaponSelection selectedWeapon;
    std::vector<gameplay::PassageResult> completedPassages;
    std::vector<unsigned long> passageIntervalsMs;
    std::vector<unsigned long> passageDistinctIntervalsMs;
    std::size_t passageIntervalLimit = 0;

    std::size_t effectivePlayerCount(std::size_t registeredPlayers) {
        return std::max<std::size_t>(1, registeredPlayers);
    }

    void resetSnapshot(unsigned round = 1, unsigned player = 1) {
        const bool continuing = round > 1 || player > 1;
        const auto sequenceMode = continuing ? state.sequenceMode : selectedMode;
        if (!continuing) { completedPassages.clear(); }
        passageIntervalsMs.clear();
        passageDistinctIntervalsMs.clear();
        hitInterval = {};
        distinctHitInterval = {};
        const bool playerCounterSaveFailed = continuing && state.playerCounterSaveFailed;
        const bool weaponCounterSaveFailed = continuing && state.weaponCounterSaveFailed;
        state = {};
        state.mode = selectedMode;
        state.sequenceMode = sequenceMode;
        state.playerCounterSaveFailed = playerCounterSaveFailed;
        state.weaponCounterSaveFailed = weaponCounterSaveFailed;
        if (!participants.empty()) { state.playerName = participants[player - 1].name; }
        state.weaponName = selectedWeapon.name;
        state.round = round;
        state.roundCount = roundCount;
        state.player = player;
        state.playerCount = static_cast<unsigned>(effectivePlayerCount(participants.size()));
    }
}

bool gameplay::isRunning() {
    return activeGame != nullptr;
}

unsigned long gameplay::elapsedMs() {
    return activeGame ? elapsedSincePassageStart(millis()) : 0;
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

const std::vector<gameplay::Participant>& gameplay::registeredParticipants() {
    return participants;
}

std::vector<gameplay::PlayerResult> gameplay::gameResults() {
    if (!state.gameComplete()) { return {}; }

    std::vector<PlayerResult> results(state.playerCount);
    for (std::size_t index = 0; index < results.size(); ++index) {
        auto& result = results[index];
        result.name = participants.empty() ? GUEST_NAME : participants[index].name;
        result.rounds.reserve(state.roundCount);
        for (std::size_t passage = index; passage < completedPassages.size(); passage += results.size()) {
            const auto time = completedPassages[passage].totalMs;
            if (!utilities::duration::accumulate(time, result.rounds.empty(), result.totalMs, result.bestMs)) {
                return {};
            }
            result.rounds.push_back({time, passage});
        }
    }
    const auto rankingKey = [](const PlayerResult& result) {
        return std::tie(result.totalMs, result.bestMs);
    };
    std::stable_sort(results.begin(), results.end(), [&rankingKey](const PlayerResult& left, const PlayerResult& right) {
        return rankingKey(left) < rankingKey(right);
    });
    for (std::size_t index = 0; index < results.size(); ++index) {
        auto& current = results[index];
        current.rank = index + 1;
        if (index > 0) {
            const auto& previous = results[index - 1];
            if (rankingKey(current) == rankingKey(previous)) {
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

bool gameplay::configure(unsigned rounds, const std::vector<Participant>& players, const WeaponSelection& weapon,
                         Mode mode) {
    if (activeGame || !isValidMode(mode) || !canConfigure(rounds, effectivePlayerCount(players.size()))) { return false; }
    roundCount = rounds;
    participants = players;
    selectedWeapon = weapon;
    selectedMode = mode;
    resetSnapshot();
    return true;
}

void gameplay::start() {
    unsigned round = 1;
    unsigned player = 1;
    if (state.canAdvancePlayer()) {
        round = state.round;
        player = state.player + 1;
    } else if (state.canAdvanceRound()) {
        round = state.round + 1;
    }

    resetSnapshot(round, player);
    if (selectedMode == Mode::Random && !isFixedMode(state.sequenceMode)) {
        state.sequenceMode = randomFixedMode();
    }
    const auto passages = static_cast<std::size_t>(state.roundCount) * state.playerCount;
    const auto archiveIntervals = (ARCHIVE_PAYLOAD_BYTES / passages - ARCHIVE_PASSAGE_BYTES) / INTERVAL_BYTES;
    passageIntervalLimit = std::min(GAME_INTERVAL_BUDGET / passages, archiveIntervals);
    passageStartMs = millis();
    if (isFixedMode(state.sequenceMode)) { activeGame.reset(new gameModeOrdered(COUNT_TARGET, state.sequenceMode)); }
    else { activeGame.reset(new gameModeFreeOrder(COUNT_TARGET)); }
    state.nextTarget = activeGame->nextTarget(activeGame->getCurrentPlayerPosition());
}

bool gameplay::cancel() {
    if (!activeGame) { return false; }
    activeGame.reset();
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
    hitInterval.interrupt();
    distinctHitInterval.interrupt();
    return displayChanged;
}

bool gameplay::recordHit(int target, unsigned long frameStartMs, unsigned long timeMs) {
    if (!activeGame || !utilities::targetMask::isValidTarget(target)) { return false; }
    const unsigned long hitElapsedMs = elapsedSincePassageStart(timeMs);
    if (hitElapsedMs > elapsedMs() || elapsedSincePassageStart(frameStartMs) > hitElapsedMs) { return false; }
    if (hitInterval.hasTimestamp() && hitElapsedMs < elapsedSincePassageStart(hitInterval.previousMs)) { return false; }

    const int player = activeGame->getCurrentPlayerPosition();
    if (hitInterval.record(timeMs, state.intervalMs)) {
        state.hasInterval = true;
        if (passageIntervalsMs.size() < passageIntervalLimit) {
            passageIntervalsMs.push_back(state.intervalMs);
        } else {
            state.intervalsTruncated = true;
        }
    }

    if (activeGame->targetTouched(player, target)) {
        if (distinctHitInterval.record(timeMs, state.distinctMs)) {
            state.hasDistinctInterval = true;
            passageDistinctIntervalsMs.push_back(state.distinctMs);
        }
        state.count = activeGame->countPlayerTargets(player);
        state.touchedMask |= utilities::targetMask::bitForTarget(target);
        state.complete = activeGame->isOver();
        state.nextTarget = state.complete ? 0 : activeGame->nextTarget(player);
        if (state.complete) {
            state.totalMs = hitElapsedMs;
            const bool guest = participants.empty();
            const uint64_t playerId = guest ? GUEST_PLAYER_ID : participants[state.player - 1].id;
            completedPassages.push_back({
                playerId,
                state.round,
                hitElapsedMs,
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
