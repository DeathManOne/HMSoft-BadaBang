/*
 * src/screens/gameResults.cpp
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

#include "screens/gameResults.h"
#include "screens/palette.h"
#include "screens/catalogLayout.h"
#include "screens/headerButton.h"
#include "screens/passageIntervals.h"
#include "services/storage.h"

#include <MSP4021.h>
#include <cstdio>

namespace {
    using namespace screens::catalogLayout;
    using services::gameplay::ArchiveStatus;

    constexpr int TOTAL_TIME_RIGHT = 328;
    constexpr int TOTAL_TIME_X = TOTAL_TIME_RIGHT - TIME_COLUMN_WIDTH;
    constexpr auto RETRY_BUTTON = FIRST_ACTION_BUTTON;
    constexpr auto CLEAR_HISTORY_BUTTON = SECOND_ACTION_BUTTON;

    const char* archiveMessage(ArchiveStatus status, char* buffer, std::size_t size) {
        switch (status) {
            case ArchiveStatus::Pending: return "Saving to SD card...";
            case ArchiveStatus::Saved: return "Game saved to SD card";
            case ArchiveStatus::CardUnavailable: return "SD card unavailable";
            case ArchiveStatus::RosterReadFailed: return "Could not read player catalogue";
            case ArchiveStatus::RosterMismatch: return "Player catalogue does not match";
            case ArchiveStatus::ReadFailed: return "Could not read game history";
            case ArchiveStatus::InvalidHistory: return "Invalid game history";
            case ArchiveStatus::Full:
            case ArchiveStatus::GameTooLarge:
                std::snprintf(buffer, size, "%s (%u KiB limit)",
                              status == ArchiveStatus::Full ? "Game history full" : "Game too large",
                              services::storage::MAX_GAME_FILE_KIB);
                return buffer;
            case ArchiveStatus::WriteFailed: return "Could not write to SD card";
        }
        return "SD save failed";
    }

    bool canClearHistory(ArchiveStatus status) {
        return status == ArchiveStatus::Full;
    }

    void formatRoundLabel(char* buffer, std::size_t size, std::size_t roundIndex) {
        std::snprintf(buffer, size, "Round %u", static_cast<unsigned>(roundIndex + 1));
    }

}

void screens::GameResults::open(const services::gameplay::Snapshot& state) {
    page = 0;
    view = View::Ranking;
    rounds = state.roundCount;
    mode = state.mode;
    sequenceMode = state.sequenceMode;
    archiveStatus = state.archiveStatus;
    playerCounterSaveFailed = state.playerCounterSaveFailed;
    weaponCounterSaveFailed = state.weaponCounterSaveFailed;
    results = services::gameplay::gameResults();
}

bool screens::GameResults::setArchiveStatus(ArchiveStatus status) {
    const bool changed = archiveStatus != status;
    archiveStatus = status;
    return changed;
}

void screens::GameResults::draw(ST7796S::MSP4021& tft, bool fullRedraw, bool archiveChanged) {
    if (!fullRedraw && !pageDirty) {
        if (view == View::Ranking && archiveChanged) { drawArchiveStatus(tft); }
        return;
    }
    pageDirty = false;
    if (view == View::Intervals) {
        drawIntervals(tft, fullRedraw);
        return;
    }
    if (view == View::Rounds) {
        drawRoundTimes(tft, fullRedraw);
        return;
    }
    if (fullRedraw) {
        char roundCount[32];
        formatCount(roundCount, sizeof(roundCount), rounds, "round");
        char subtitle[64];
        if (mode == services::gameplay::Mode::Random) {
            std::snprintf(subtitle, sizeof(subtitle), "%s | Sequence %s | Tap a player",
                          roundCount, services::gameplay::modeCode(sequenceMode));
        } else {
            std::snprintf(subtitle, sizeof(subtitle), "%s | Tap a player", roundCount);
        }
        char title[24];
        std::snprintf(title, sizeof(title), "Mode %s results", services::gameplay::modeCode(mode));
        drawFrame(tft, title, subtitle, "Back");
        tft.textCenterLeft(LIST_TEXT_X, RESULT_HEADING_Y, 165, RESULT_HEADING_HEIGHT, "Rank / Player");
        drawTimeHeading(tft, TOTAL_TIME_RIGHT, "Total (sec)");
        drawTimeHeading(tft, LIST_TEXT_RIGHT, "Best (sec)");
        if (playerCounterSaveFailed || weaponCounterSaveFailed) {
            const char* message = "Weapon round count incomplete";
            if (playerCounterSaveFailed) {
                message = weaponCounterSaveFailed ? "Player and weapon round counts incomplete"
                                                  : "Player round counts incomplete";
            }
            tft.textCenterLeft(LIST_X, LIST_BOTTOM + 1, LIST_WIDTH, 17, message);
        }
    } else {
        clearResultRows(tft);
    }

    const auto first = firstEntryIndex(page);
    const auto rows = visibleRows(first, results.size());
    for (std::size_t row = 0; row < rows; ++row) {
        const auto& result = results[first + row];
        const int y = rowY(row, RESULT_ROW_Y, RESULT_ROW_HEIGHT);
        drawFittedText(tft, {LIST_TEXT_X, y, 170, RESULT_ROW_TEXT_HEIGHT},
                       std::to_string(result.rank) + ". " + result.name);
        drawTimeColumn(tft, TOTAL_TIME_RIGHT, y, result.totalMs);
        drawTimeColumn(tft, LIST_TEXT_RIGHT, y, result.bestMs);
    }
    drawNavigation(tft, page, results.size());
    if (fullRedraw || archiveChanged) { drawArchiveStatus(tft); }
}

void screens::GameResults::drawArchiveStatus(ST7796S::MSP4021& tft) const {
    const uint16_t background = screens::palette::background(tft);
    const uint16_t tile = screens::palette::tile(tft);
    menuGrid::drawOptionalButton(tft, RETRY_BUTTON, tile,
                                 services::gameplay::canRetryArchive(archiveStatus) ? "Retry" : nullptr);
    menuGrid::drawOptionalButton(tft, CLEAR_HISTORY_BUTTON, tile,
                                 canClearHistory(archiveStatus) ? "Clear history" : nullptr);
    const auto& footer = ACTION_FOOTER;
    tft.rectFill(footer.x, footer.y, footer.width, footer.height, background);
    char message[48];
    tft.textCenterLeft(footer.x, footer.y, footer.width, footer.height,
                       archiveMessage(archiveStatus, message, sizeof(message)));
}

void screens::GameResults::drawRoundTimes(ST7796S::MSP4021& tft, bool fullRedraw) const {
    const auto& result = selectedPlayerResult();
    if (fullRedraw) {
        drawFrame(tft, "Round times", "Tap a round to view intervals", "Back");
        drawFittedText(tft, {LIST_TEXT_X, RESULT_HEADING_Y, 265, RESULT_ROW_TEXT_HEIGHT}, result.name);
        drawTimeHeading(tft, LIST_TEXT_RIGHT, "Time (sec)");
        drawTimeSummary(tft, result.totalMs, "Total time: ");
    } else {
        clearResultRows(tft);
    }

    const auto first = firstEntryIndex(roundPage);
    const auto rows = visibleRows(first, result.rounds.size());
    for (std::size_t row = 0; row < rows; ++row) {
        const auto timeMs = result.rounds[first + row].totalMs;
        const int y = rowY(row, RESULT_ROW_Y, RESULT_ROW_HEIGHT);
        char label[24];
        formatRoundLabel(label, sizeof(label), first + row);
        tft.textCenterLeft(LIST_TEXT_X, y, 165, RESULT_ROW_TEXT_HEIGHT, label);
        if (timeMs == result.bestMs) {
            tft.setTextColor(tft.rgb(102, 221, 175));
            tft.textCenter(TOTAL_TIME_X, y, TIME_COLUMN_WIDTH, RESULT_ROW_TEXT_HEIGHT, "Best");
            tft.setTextColor(screens::palette::text(tft));
        }
        drawTimeColumn(tft, LIST_TEXT_RIGHT, y, timeMs);
    }
    drawNavigation(tft, roundPage, result.rounds.size());
}

const services::gameplay::PlayerResult& screens::GameResults::selectedPlayerResult() const {
    return results[selectedPlayer];
}

const services::gameplay::PassageResult* screens::GameResults::selectedPassage() const {
    const auto& passages = services::gameplay::passageResults();
    const auto index = selectedPlayerResult().rounds[selectedRound].passageIndex;
    return index < passages.size() ? &passages[index] : nullptr;
}

void screens::GameResults::drawIntervals(ST7796S::MSP4021& tft, bool fullRedraw) const {
    char subtitle[48];
    formatRoundLabel(subtitle, sizeof(subtitle), selectedRound);
    passageIntervals::draw(tft, subtitle, selectedPassage(), intervalPage, fullRedraw);
}

screens::GameResults::Action screens::GameResults::handleTouch(int x, int y) {
    if (headerButton::contains(x, y)) {
        if (view == View::Ranking) { return Action::Back; }
        view = view == View::Intervals ? View::Rounds : View::Ranking;
        return Action::ViewChanged;
    }
    auto& currentPage = view == View::Intervals ? intervalPage : view == View::Rounds ? roundPage : page;
    const auto count = view == View::Intervals ? passageIntervals::count(selectedPassage())
                     : view == View::Rounds ? selectedPlayerResult().rounds.size()
                     : results.size();
    const auto index = view == View::Intervals ? count
        : entryAt(x, y, currentPage, count, RESULT_ROW_Y, RESULT_ROW_HEIGHT);
    if (index < count) {
        if (view == View::Ranking) {
            selectedPlayer = index;
            roundPage = 0;
            view = View::Rounds;
        } else {
            selectedRound = index;
            intervalPage = 0;
            view = View::Intervals;
        }
        return Action::ViewChanged;
    }
    if (view == View::Ranking && services::gameplay::canRetryArchive(archiveStatus) &&
        RETRY_BUTTON.contains(x, y)) {
        return Action::RetryArchive;
    }
    if (view == View::Ranking && canClearHistory(archiveStatus) && CLEAR_HISTORY_BUTTON.contains(x, y)) {
        return Action::ClearHistory;
    }
    if (changePageAt(x, y, currentPage, count)) {
        pageDirty = true;
        return Action::PageChanged;
    }
    return Action::None;
}
