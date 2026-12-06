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
#include "screens/catalogLayout.h"
#include "screens/headerButton.h"
#include "screens/passageIntervals.h"

#include <MSP4021.h>
#include <cstdio>

namespace {
    using namespace screens::catalogLayout;
    using services::gameplay::ArchiveStatus;

    constexpr int RESULT_ROW_Y = 110;
    constexpr int RESULT_ROW_HEIGHT = 28;
    constexpr int RETRY_X = 24;
    constexpr int RETRY_WIDTH = 136;
    constexpr int CLEAR_X = 172;
    constexpr int CLEAR_WIDTH = 136;

    const char* archiveMessage(ArchiveStatus status) {
        switch (status) {
            case ArchiveStatus::Pending: return "Saving to SD card...";
            case ArchiveStatus::Saved: return "Game saved to SD card";
            case ArchiveStatus::CardUnavailable: return "SD card unavailable";
            case ArchiveStatus::ReadFailed: return "Could not read game history";
            case ArchiveStatus::InvalidHistory: return "Invalid game history JSON";
            case ArchiveStatus::Full: return "Game history full (64 KiB limit)";
            case ArchiveStatus::GameTooLarge: return "Game too large (64 KiB limit)";
            case ArchiveStatus::WriteFailed: return "Could not write to SD card";
        }
        return "SD save failed";
    }

    bool canRetry(ArchiveStatus status) {
        return status != ArchiveStatus::Pending && status != ArchiveStatus::Saved && status != ArchiveStatus::GameTooLarge;
    }

    void drawTime(ST7796S::MSP4021& tft, int x, int y, uint64_t ms) {
        char text[32];
        std::snprintf(text, sizeof(text), "%llu . %03llu",
                      static_cast<unsigned long long>(ms / 1000), static_cast<unsigned long long>(ms % 1000));
        tft.textCenterRight(x, y, 108, 27, text);
    }

    void drawButton(ST7796S::MSP4021& tft, int x, int width, const char* text) {
        tft.rectFill(x, BUTTON_Y, width, BUTTON_H, tft.rgb(40, 54, 72));
        tft.textCenter(x, BUTTON_Y, width, BUTTON_H, text);
    }

    void drawName(ST7796S::MSP4021& tft, int y, int width, std::string name) {
        while (!name.empty() && tft.textWidth(name.c_str()) > width) {
            auto end = name.size() - 1;
            while (end > 0 && (static_cast<unsigned char>(name[end]) & 0xC0U) == 0x80U) { --end; }
            name.resize(end);
        }
        if (!name.empty()) { tft.textCenterLeft(40, y, width, 27, name.c_str()); }
    }
}

void screens::GameResults::open(const services::gameplay::Snapshot& state) {
    page = 0;
    view = View::Ranking;
    rounds = state.roundCount;
    mode = state.mode;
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
        char subtitle[64];
        std::snprintf(subtitle, sizeof(subtitle), "%u round%s | Tap a player",
                      rounds, rounds == 1 ? "" : "s");
        char title[24];
        std::snprintf(title, sizeof(title), "Mode %s results", services::gameplay::modeCode(mode));
        drawFrame(tft, title, subtitle, "Back");
        tft.textCenterLeft(40, 79, 165, 28, "Rank / Player");
        tft.textCenterRight(220, 79, 108, 28, "Total (sec)");
        tft.textCenterRight(332, 79, 108, 28, "Best (sec)");
        if (playerCounterSaveFailed || weaponCounterSaveFailed) {
            const char* message = "Weapon round count incomplete";
            if (playerCounterSaveFailed) {
                message = weaponCounterSaveFailed ? "Player and weapon round counts incomplete"
                                                  : "Player round counts incomplete";
            }
            tft.textCenterLeft(24, 228, 432, 17, message);
        }
    } else {
        clearResultRows(tft);
    }

    const auto first = page * ROWS;
    for (std::size_t row = 0; row < ROWS && first + row < results.size(); ++row) {
        const auto& result = results[first + row];
        const int y = RESULT_ROW_Y + static_cast<int>(row) * RESULT_ROW_HEIGHT;
        drawName(tft, y, 170, std::to_string(result.rank) + ". " + result.name);
        drawTime(tft, 220, y, result.totalMs);
        drawTime(tft, 332, y, result.bestMs);
    }
    drawNavigation(tft, page, results.size());
    if (fullRedraw || archiveChanged) { drawArchiveStatus(tft); }
}

void screens::GameResults::drawArchiveStatus(ST7796S::MSP4021& tft) const {
    const uint16_t background = tft.rgb(17, 26, 38);
    tft.rectFill(RETRY_X, BUTTON_Y, CLEAR_X + CLEAR_WIDTH - RETRY_X, BUTTON_H, background);
    if (canRetry(archiveStatus)) { drawButton(tft, RETRY_X, RETRY_WIDTH, "Retry"); }
    if (archiveStatus == ArchiveStatus::Full) { drawButton(tft, CLEAR_X, CLEAR_WIDTH, "Clear history"); }
    tft.rectFill(24, 298, 432, 22, background);
    tft.textCenterLeft(24, 298, 432, 22, archiveMessage(archiveStatus));
}

void screens::GameResults::drawRoundTimes(ST7796S::MSP4021& tft, bool fullRedraw) const {
    const auto& result = results[selectedPlayer];
    if (fullRedraw) {
        drawFrame(tft, "Round times", "Tap a round to view intervals", "Back");
        drawName(tft, 79, 265, result.name);
        tft.textCenterRight(332, 79, 108, 28, "Time (sec)");
        char total[48];
        std::snprintf(total, sizeof(total), "Total time: %llu . %03llu sec",
                      static_cast<unsigned long long>(result.totalMs / 1000),
                      static_cast<unsigned long long>(result.totalMs % 1000));
        tft.textCenterLeft(24, 298, 432, 22, total);
    } else {
        clearResultRows(tft);
    }

    const auto first = roundPage * ROWS;
    for (std::size_t row = 0; row < ROWS && first + row < result.rounds.size(); ++row) {
        const auto timeMs = result.rounds[first + row].totalMs;
        const int y = RESULT_ROW_Y + static_cast<int>(row) * RESULT_ROW_HEIGHT;
        char label[24];
        std::snprintf(label, sizeof(label), "Round %u", static_cast<unsigned>(first + row + 1));
        tft.textCenterLeft(40, y, 165, 27, label);
        if (timeMs == result.bestMs) {
            tft.setTextColor(tft.rgb(102, 221, 175));
            tft.textCenter(220, y, 108, 27, "Best");
            tft.setTextColor(tft.rgb(245, 248, 252));
        }
        drawTime(tft, 332, y, timeMs);
    }
    drawNavigation(tft, roundPage, result.rounds.size());
}

const services::gameplay::PassageResult* screens::GameResults::selectedPassage() const {
    const auto& passages = services::gameplay::passageResults();
    const auto index = results[selectedPlayer].rounds[selectedRound].passageIndex;
    return index < passages.size() ? &passages[index] : nullptr;
}

void screens::GameResults::drawIntervals(ST7796S::MSP4021& tft, bool fullRedraw) const {
    char subtitle[48];
    std::snprintf(subtitle, sizeof(subtitle), "Round %u | Seconds", static_cast<unsigned>(selectedRound + 1));
    passageIntervals::draw(tft, subtitle, selectedPassage(), intervalPage, fullRedraw);
}

screens::GameResults::Action screens::GameResults::handleTouch(int x, int y) {
    if (headerButton::contains(x, y)) {
        if (view == View::Ranking) { return Action::Back; }
        view = view == View::Intervals ? View::Rounds : View::Ranking;
        return Action::ViewChanged;
    }
    if (view != View::Intervals && x >= 24 && x < 456 && y >= RESULT_ROW_Y &&
        y < RESULT_ROW_Y + static_cast<int>(ROWS) * RESULT_ROW_HEIGHT) {
        const auto row = (y - RESULT_ROW_Y) / RESULT_ROW_HEIGHT;
        if (view == View::Ranking) {
            const auto index = page * ROWS + row;
            if (index >= results.size()) { return Action::None; }
            selectedPlayer = index;
            roundPage = 0;
            view = View::Rounds;
        } else {
            const auto index = roundPage * ROWS + row;
            if (index >= results[selectedPlayer].rounds.size()) { return Action::None; }
            selectedRound = index;
            intervalPage = 0;
            view = View::Intervals;
        }
        return Action::ViewChanged;
    }
    if (y < BUTTON_Y || y >= BUTTON_Y + BUTTON_H) { return Action::None; }
    if (view == View::Ranking && canRetry(archiveStatus) && x >= RETRY_X && x < RETRY_X + RETRY_WIDTH) {
        return Action::RetryArchive;
    }
    if (view == View::Ranking && archiveStatus == ArchiveStatus::Full && x >= CLEAR_X && x < CLEAR_X + CLEAR_WIDTH) {
        return Action::ClearHistory;
    }
    auto& currentPage = view == View::Intervals ? intervalPage : view == View::Rounds ? roundPage : page;
    auto count = results.size();
    if (view == View::Rounds) {
        count = results[selectedPlayer].rounds.size();
    } else if (view == View::Intervals) {
        count = passageIntervals::count(selectedPassage());
    }
    if (x >= PREVIOUS_X && x < PREVIOUS_X + NAV_W && currentPage > 0) {
        --currentPage;
        pageDirty = true;
        return Action::PageChanged;
    }
    if (x >= NEXT_X && x < NEXT_X + NAV_W && (currentPage + 1) * ROWS < count) {
        ++currentPage;
        pageDirty = true;
        return Action::PageChanged;
    }
    return Action::None;
}
