#include "services/gameplay.h"
#include "games/01.h"

#include <Arduino.h>
#include <algorithm>
#include <memory>
#include <utility>

namespace gameplay = services::gameplay;

namespace {
    std::unique_ptr<gameMode01> activeGame;
    unsigned long gameStartMs = 0;
    unsigned long previousGameHitMs = 0;
    unsigned long previousDistinctHitMs = 0;
    gameplay::Snapshot state;
    unsigned roundCount = 1;
    std::vector<gameplay::Participant> participants;
    gameplay::WeaponSelection selectedWeapon;
    std::vector<gameplay::PassageResult> completedPassages;
    std::vector<unsigned long> passageIntervalsMs;
    std::vector<unsigned long> passageDistinctIntervalsMs;

    void resetSnapshot(unsigned round = 1, unsigned player = 1) {
        const bool continuing = round > 1 || player > 1;
        const bool playerCounterSaveFailed = continuing && state.playerCounterSaveFailed;
        const bool weaponCounterSaveFailed = continuing && state.weaponCounterSaveFailed;
        state = {};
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

void gameplay::configure(unsigned rounds, const std::vector<Participant>& players, const WeaponSelection& weapon) {
    if (activeGame || rounds == 0 || rounds > MAX_ROUNDS) { return; }
    roundCount = rounds;
    participants = players;
    selectedWeapon = weapon;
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
    passageIntervalsMs.clear();
    passageDistinctIntervalsMs.clear();
    gameStartMs = millis();
    activeGame.reset(new gameMode01(COUNT_TARGET, {state.playerName.empty() ? "Player" : state.playerName},
                                   "", COUNT_TARGET));
}

bool gameplay::cancel() {
    if (!activeGame) { return false; }
    activeGame.reset();
    completedPassages.clear();
    resetSnapshot();
    return true;
}

bool gameplay::recordHit(int target, unsigned long timeMs) {
    if (!activeGame || target < 1 || target > COUNT_TARGET) { return false; }
    const unsigned long elapsedMs = timeMs - gameStartMs;
    if (elapsedMs > millis() - gameStartMs) { return false; }
    if (state.count > 0 && elapsedMs < previousGameHitMs - gameStartMs) { return false; }

    const int player = activeGame->getCurrentPlayerPosition();
    const int previousCount = activeGame->countPlayerTargets(player);
    if (previousCount > 0) {
        state.hasInterval = true;
        state.intervalMs = timeMs - previousGameHitMs;
        passageIntervalsMs.push_back(state.intervalMs);
    }
    previousGameHitMs = timeMs;

    activeGame->targetTouched(player, target);
    const int count = activeGame->countPlayerTargets(player);
    if (count != previousCount) {
        if (previousCount > 0) {
            state.distinctMs = timeMs - previousDistinctHitMs;
            passageDistinctIntervalsMs.push_back(state.distinctMs);
        }
        state.count = count;
        state.touchedMask |= 1U << (target - 1);
        previousDistinctHitMs = timeMs;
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
                guest
            });
            activeGame.reset();
        }
    }
    return true;
}
