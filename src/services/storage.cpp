/*
 * src/services/storage.cpp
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

#include "services/storage.h"
#include "database/games.h"
#include "database/roundCount.h"
#include "utilities/json/reader.h"

#include <Arduino.h>
#include <SDCard.h>
#include <SPI.h>
#include <algorithm>
#include <cstring>
#include <memory>
#include <utility>

namespace storage = services::storage;

namespace {
    constexpr char PLAYERS_TEMP[] = FILE_PLAYERS ".tmp";
    constexpr char PLAYERS_BACKUP[] = FILE_PLAYERS ".bak";
    constexpr size_t MAX_CATALOG_FILE_BYTES = 16U * 1024U;
    constexpr char GAMES_TEMP[] = FILE_GAMES ".tmp";
    constexpr char GAMES_BACKUP[] = FILE_GAMES ".bak";
    constexpr char WEAPONS_TEMP[] = FILE_WEAPONS ".tmp";
    constexpr char WEAPONS_BACKUP[] = FILE_WEAPONS ".bak";
    SPIClass sdSpi(HSPI);
    std::unique_ptr<SDCard> card;
    storage::Status cardStatus = storage::Status::Unavailable;
    std::vector<database::players::Player> roster;
    unsigned rosterRevision = 0;
    unsigned catalogRevision = 0;

    struct FileBuffer {
        size_t limit = MAX_CATALOG_FILE_BYTES;
        std::string text;
        bool rejected = false;
        bool limitExceeded = false;
    };

    bool readFileChunk(const uint8_t* bytes, size_t length, void* context) {
        auto& buffer = *static_cast<FileBuffer*>(context);
        buffer.limitExceeded = length > buffer.limit - buffer.text.size();
        if (buffer.limitExceeded || std::memchr(bytes, 0, length)) {
            buffer.rejected = true;
            return false;
        }
        buffer.text.append(reinterpret_cast<const char*>(bytes), length);
        return true;
    }

    bool readDataFile(const char* path, FileBuffer& buffer) {
        return card->fileRead(path, readFileChunk, &buffer) && !buffer.rejected;
    }

    bool readOptionalDataFile(const char* path, FileBuffer& buffer, bool& hadFile) {
        hadFile = card->fileExists(path);
        return !hadFile || readDataFile(path, buffer);
    }

    bool verifyEmptyGameHistory() {
        FileBuffer buffer;
        buffer.limit = sizeof(database::games::EMPTY_ARCHIVE) - 1;
        return readDataFile(FILE_GAMES, buffer) && buffer.text == database::games::EMPTY_ARCHIVE;
    }

    services::gameplay::ArchiveStatus archiveCapacityStatus(
        FileBuffer& buffer, const std::vector<services::gameplay::PassageResult>& passages,
        const std::string& weaponName, services::gameplay::Mode mode) {
        using services::gameplay::ArchiveStatus;
        using database::games::AppendResult;
        std::string().swap(buffer.text);
        const auto result = database::games::append(buffer.text, passages, weaponName, buffer.limit, mode);
        if (result == AppendResult::GameTooLarge) { return ArchiveStatus::GameTooLarge; }
        return result == AppendResult::Appended ? ArchiveStatus::Full : ArchiveStatus::InvalidHistory;
    }

    bool restoreBackup(const char* path, const char* backup) {
        return card->fileExists(path) || !card->fileExists(backup) || card->fileRename(backup, path);
    }

    bool readPlayerRoster(FileBuffer& buffer, bool& hadFile) {
        if (!storage::canAddPlayer() || !restoreBackup(FILE_PLAYERS, PLAYERS_BACKUP)) { return false; }
        return readOptionalDataFile(FILE_PLAYERS, buffer, hadFile);
    }

    bool readPlayersForEdit(FileBuffer& buffer) {
        bool hadFile = false;
        return cardStatus == storage::Status::PlayersLoaded && readPlayerRoster(buffer, hadFile) && hadFile;
    }

    bool readWeaponCatalog(FileBuffer& buffer, bool& hadFile) {
        if (!storage::canAddWeapon()) { return false; }
        return readOptionalDataFile(FILE_WEAPONS, buffer, hadFile);
    }

    bool readWeaponsForEdit(FileBuffer& buffer) {
        bool hadFile = false;
        return readWeaponCatalog(buffer, hadFile) && hadFile;
    }

    enum class ArchiveRead { Ready, CardUnavailable, RestoreFailed, ReadFailed };

    bool restoreGameArchive() {
        return restoreBackup(FILE_GAMES, GAMES_BACKUP);
    }

    ArchiveRead readGameArchive(FileBuffer& buffer, bool* hadFile = nullptr) {
        if (cardStatus == storage::Status::Unavailable) { return ArchiveRead::CardUnavailable; }
        if (!restoreGameArchive()) { return ArchiveRead::RestoreFailed; }

        buffer.limit = storage::MAX_GAME_FILE_BYTES;
        bool exists = false;
        const bool readable = readOptionalDataFile(FILE_GAMES, buffer, exists);
        if (hadFile) { *hadFile = exists; }
        return readable ? ArchiveRead::Ready : ArchiveRead::ReadFailed;
    }

    bool replaceDataFile(const std::string& content, bool hadFile, const char* path,
                         const char* temporary, const char* backup, size_t maxBytes) {
        if (content.size() > maxBytes || !card->fileWrite(temporary, content.c_str())) {
            return false;
        }
        if (hadFile && (!card->fileDelete(backup) || !card->fileRename(path, backup))) {
            return false;
        }
        if (card->fileRename(temporary, path)) { return true; }
        restoreBackup(path, backup);
        return false;
    }

    bool writeGameArchive(const std::string& content, bool hadFile) {
        return replaceDataFile(content, hadFile, FILE_GAMES, GAMES_TEMP, GAMES_BACKUP, storage::MAX_GAME_FILE_BYTES);
    }

    bool writeEmptyGameArchive() {
        return writeGameArchive(database::games::EMPTY_ARCHIVE, card->fileExists(FILE_GAMES));
    }

    bool writePlayers(const std::string& content, bool hadFile, std::vector<database::players::Player>& candidate) {
        if (!replaceDataFile(content, hadFile, FILE_PLAYERS, PLAYERS_TEMP, PLAYERS_BACKUP, MAX_CATALOG_FILE_BYTES)) {
            return false;
        }
        roster.swap(candidate);
        ++rosterRevision;
        return true;
    }

    bool writeWeapons(const std::string& content, bool hadFile) {
        return replaceDataFile(content, hadFile, FILE_WEAPONS, WEAPONS_TEMP, WEAPONS_BACKUP, MAX_CATALOG_FILE_BYTES);
    }

    bool writeWeaponCatalog(const std::string& content, bool hadFile) {
        if (!writeWeapons(content, hadFile)) { return false; }
        ++catalogRevision;
        return true;
    }

    struct CounterRanges {
        std::vector<std::pair<const char*, const char*>> values;
    };

    bool locateCounter(const utilities::json::Reader& entry, void* context) {
        const char* begin = nullptr;
        const char* end = nullptr;
        bool duplicate = false;
        if (entry.valueRange(database::roundCount::KEY, begin, end, &duplicate) &&
            (end - begin != 1 || *begin != '0')) {
            static_cast<CounterRanges*>(context)->values.emplace_back(begin, end);
        }
        return !duplicate;
    }

    bool zeroCounters(std::string& content, const char* array, bool& changed) {
        const auto first = utilities::json::utf8BomSize(content.c_str());
        if (utilities::json::isBlank(content, first)) { return true; }
        CounterRanges ranges;
        const char* source = content.c_str();
        if (!utilities::json::Reader(source + first).visitObjects(array, locateCounter, &ranges)) { return false; }
        if (ranges.values.empty()) { return true; }

        std::string updated;
        updated.reserve(content.size());
        const char* cursor = source;
        for (const auto& range : ranges.values) {
            updated.append(cursor, range.first - cursor);
            updated += '0';
            cursor = range.second;
        }
        updated.append(cursor, source + content.size() - cursor);
        content.swap(updated);
        changed = true;
        return true;
    }
}

void storage::begin() {
    ++rosterRevision;
    ++catalogRevision;
    roster.clear();
    cardStatus = Status::Unavailable;
    card.reset();
    card.reset(new SDCard());
    sdSpi.begin(SD_CLK, SD_MISO, SD_MOSI, SD_CS);
    if (!card->initialize(sdSpi, SD_CS)) { return; }

    cardStatus = Status::MissingPlayers;
    FileBuffer buffer;
    bool hadFile = false;
    if (!readPlayerRoster(buffer, hadFile)) {
        cardStatus = Status::InvalidPlayers;
    } else if (hadFile) {
        cardStatus = database::players::parse(buffer.text.c_str(), roster)
            ? Status::PlayersLoaded : Status::InvalidPlayers;
    }
    restoreGameArchive();
}

storage::Status storage::status() {
    return cardStatus;
}

const std::vector<database::players::Player>& storage::players() {
    return roster;
}

unsigned storage::playersRevision() {
    return rosterRevision;
}

bool storage::canAddPlayer() {
    return cardStatus == Status::MissingPlayers || cardStatus == Status::PlayersLoaded;
}

bool storage::addPlayer(const database::players::Draft& draft) {
    FileBuffer buffer;
    bool hadFile = false;
    if (!readPlayerRoster(buffer, hadFile)) { return false; }
    if (!hadFile) {
        if (cardStatus == Status::PlayersLoaded) { return false; }
        buffer.text = "{\"players\":[]}";
    }

    std::vector<database::players::Player> candidate;
    if (!database::players::append(buffer.text, draft, candidate) || !writePlayers(buffer.text, hadFile, candidate)) {
        return false;
    }

    cardStatus = Status::PlayersLoaded;
    return true;
}

bool storage::countCompletedRound(unsigned round, const std::vector<gameplay::PassageResult>& passages) {
    std::vector<uint64_t> participantIds;
    for (const auto& passage : passages) {
        if (passage.round == round && !passage.guest &&
            std::find(participantIds.begin(), participantIds.end(), passage.playerId) == participantIds.end()) {
            participantIds.push_back(passage.playerId);
        }
    }
    if (participantIds.empty()) { return true; }

    FileBuffer buffer;
    std::vector<database::players::Player> candidate;
    return readPlayersForEdit(buffer) &&
           database::players::incrementRoundCounts(buffer.text, participantIds, candidate) &&
           writePlayers(buffer.text, true, candidate);
}

bool storage::removePlayer(uint64_t id) {
    FileBuffer buffer;
    std::vector<database::players::Player> candidate;
    return readPlayersForEdit(buffer) &&
           database::players::remove(buffer.text, id, candidate) &&
           writePlayers(buffer.text, true, candidate);
}

bool storage::updatePlayer(uint64_t id, const database::players::Draft& draft) {
    FileBuffer buffer;
    std::vector<database::players::Player> candidate;
    return readPlayersForEdit(buffer) &&
           database::players::update(buffer.text, id, draft, candidate) &&
           writePlayers(buffer.text, true, candidate);
}

services::gameplay::ArchiveStatus storage::saveGame(const std::vector<gameplay::PassageResult>& passages,
                                                   const std::string& weaponName, gameplay::Mode mode) {
    using gameplay::ArchiveStatus;
    FileBuffer buffer;
    bool hadFile = false;
    switch (readGameArchive(buffer, &hadFile)) {
        case ArchiveRead::CardUnavailable: return ArchiveStatus::CardUnavailable;
        case ArchiveRead::RestoreFailed: return ArchiveStatus::WriteFailed;
        case ArchiveRead::ReadFailed:
            if (buffer.limitExceeded) { return archiveCapacityStatus(buffer, passages, weaponName, mode); }
            return buffer.rejected ? ArchiveStatus::InvalidHistory : ArchiveStatus::ReadFailed;
        case ArchiveRead::Ready: break;
    }
    using database::games::AppendResult;
    switch (database::games::append(buffer.text, passages, weaponName, buffer.limit, mode)) {
        case AppendResult::Invalid: return ArchiveStatus::InvalidHistory;
        case AppendResult::Full: return ArchiveStatus::Full;
        case AppendResult::GameTooLarge: return ArchiveStatus::GameTooLarge;
        case AppendResult::Appended: break;
    }
    return writeGameArchive(buffer.text, hadFile) ? ArchiveStatus::Saved : ArchiveStatus::WriteFailed;
}

bool storage::playerStats(uint64_t playerId, database::games::PlayerStats& result) {
    FileBuffer buffer;
    return readGameArchive(buffer) == ArchiveRead::Ready &&
           database::games::playerStats(buffer.text, playerId, result);
}

bool storage::playerHistory(uint64_t playerId, std::vector<database::games::ArchivedPassage>& result) {
    FileBuffer buffer;
    return readGameArchive(buffer) == ArchiveRead::Ready &&
           database::games::playerHistory(buffer.text, playerId, result);
}

bool storage::passageDetails(uint64_t playerId, const database::games::ArchivedPassage& entry,
                             gameplay::PassageResult& result) {
    FileBuffer buffer;
    return readGameArchive(buffer) == ArchiveRead::Ready &&
           database::games::passageDetails(buffer.text, playerId, entry, result);
}

bool storage::loadWeapons(std::vector<database::weapons::Weapon>& weapons) {
    FileBuffer buffer;
    bool hadFile = false;
    return readWeaponCatalog(buffer, hadFile) &&
           database::weapons::parse(buffer.text, weapons);
}

unsigned storage::weaponsRevision() {
    return catalogRevision;
}

bool storage::countWeaponRound(const gameplay::WeaponSelection& weapon) {
    if (weapon.name.empty()) { return true; }
    if (weapon.catalogRevision != catalogRevision) { return false; }

    FileBuffer buffer;
    return readWeaponsForEdit(buffer) &&
           database::weapons::incrementRoundCount(buffer.text, weapon.index, weapon.name) &&
           writeWeapons(buffer.text, true);
}

bool storage::canAddWeapon() {
    return cardStatus != Status::Unavailable && restoreBackup(FILE_WEAPONS, WEAPONS_BACKUP);
}

bool storage::addWeapon(const std::string& name, uint64_t maxShots, uint32_t energyMilliJoules) {
    FileBuffer buffer;
    bool hadFile = false;
    return readWeaponCatalog(buffer, hadFile) &&
           database::weapons::append(buffer.text, name, maxShots, energyMilliJoules) &&
           writeWeaponCatalog(buffer.text, hadFile);
}

bool storage::removeWeapon(std::size_t index, const std::string& expectedName) {
    FileBuffer buffer;
    return readWeaponsForEdit(buffer) &&
           database::weapons::remove(buffer.text, index, expectedName) &&
           writeWeaponCatalog(buffer.text, true);
}

bool storage::updateWeapon(std::size_t index, const std::string& expectedName,
                           const std::string& name, uint64_t maxShots, uint32_t energyMilliJoules) {
    FileBuffer buffer;
    return readWeaponsForEdit(buffer) &&
           database::weapons::update(buffer.text, index, expectedName, name, maxShots, energyMilliJoules) &&
           writeWeaponCatalog(buffer.text, true);
}

bool storage::clearWeapons() {
    return canAddWeapon() && writeWeaponCatalog(database::weapons::EMPTY_CATALOG, card->fileExists(FILE_WEAPONS));
}

bool storage::clearPlayers() {
    FileBuffer buffer;
    bool hadFile = false;
    if (!readPlayerRoster(buffer, hadFile)) { return false; }
    if (!hadFile) { return cardStatus == Status::MissingPlayers; }

    std::vector<database::players::Player> emptyRoster;
    return database::players::clear(buffer.text) &&
           writePlayers(buffer.text, true, emptyRoster);
}

bool storage::clearGameHistory() {
    if (cardStatus == Status::Unavailable || !restoreGameArchive()) { return false; }
    if (!writeEmptyGameArchive()) {
        return false;
    }
    return card->fileDelete(GAMES_BACKUP) && verifyEmptyGameHistory();
}

bool storage::gameHistorySizes(std::size_t& archiveBytes, std::size_t& backupBytes) {
    if (cardStatus == Status::Unavailable) { return false; }
    archiveBytes = card->fileSize(FILE_GAMES);
    backupBytes = card->fileSize(GAMES_BACKUP);
    return true;
}

storage::ClearStatisticsResult storage::clearStatistics() {
    if (!canAddPlayer() || !canAddWeapon() || !restoreBackup(FILE_PLAYERS, PLAYERS_BACKUP) ||
        !restoreGameArchive()) {
        return ClearStatisticsResult::Unavailable;
    }

    FileBuffer playerFile;
    FileBuffer weaponFile;
    std::vector<database::players::Player> candidate;
    bool playersChanged = false;
    bool weaponsChanged = false;
    const bool hasPlayers = card->fileExists(FILE_PLAYERS);
    const bool hasWeapons = card->fileExists(FILE_WEAPONS);
    if ((hasPlayers && (!readDataFile(FILE_PLAYERS, playerFile) ||
                        !zeroCounters(playerFile.text, database::players::ROSTER_KEY, playersChanged) ||
                        !database::players::parse(playerFile.text.c_str(), candidate))) ||
        (hasWeapons && (!readDataFile(FILE_WEAPONS, weaponFile) ||
                        !zeroCounters(weaponFile.text, database::weapons::CATALOG_KEY, weaponsChanged)))) {
        return ClearStatisticsResult::InvalidCatalog;
    }
    if (playersChanged && !writePlayers(playerFile.text, true, candidate)) {
        return ClearStatisticsResult::PlayersFailed;
    }
    if (weaponsChanged && !writeWeapons(weaponFile.text, true)) {
        return ClearStatisticsResult::WeaponsFailed;
    }
    if (!writeEmptyGameArchive()) {
        return ClearStatisticsResult::HistoryFailed;
    }

    bool cleaned = true;
    for (const char* path : {PLAYERS_BACKUP, WEAPONS_BACKUP, GAMES_BACKUP, PLAYERS_TEMP, WEAPONS_TEMP, GAMES_TEMP}) {
        if (!card->fileDelete(path)) { cleaned = false; }
    }
    return cleaned && verifyEmptyGameHistory() ? ClearStatisticsResult::Cleared : ClearStatisticsResult::CleanupFailed;
}
