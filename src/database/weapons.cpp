/*
 * src/database/weapons.cpp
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

#include "database/weapons.h"
#include "database/roundCount.h"
#include "utilities/json/reader.h"
#include "utilities/json/writer.h"
#include <cmath>
#include <limits>
#include <utility>

namespace {
    constexpr std::size_t NAME_CAPACITY = 96;
    constexpr char NAME_KEY[] = "name";
    constexpr char MAX_SHOTS_KEY[] = "max_shots";
    constexpr char ENERGY_KEY[] = "energy_j";

    bool isValidName(const std::string& name) {
        return !name.empty() && name.size() < NAME_CAPACITY;
    }

    using utilities::json::Reader;

    Reader readRoot(const std::string& content) {
        return Reader(content.c_str() + utilities::json::utf8BomSize(content.c_str()));
    }

    bool readWeapon(const utilities::json::Reader& object, void* context) {
        auto& weapons = *static_cast<std::vector<database::weapons::Weapon>*>(context);
        char name[NAME_CAPACITY];
        if (!object.string(NAME_KEY, name, sizeof(name)) || name[0] == '\0') { return false; }

        database::weapons::Weapon weapon;
        weapon.name = name;
        weapon.hasRoundCount = object.unsignedInteger(database::roundCount::KEY, weapon.roundCount);
        object.unsignedInteger(MAX_SHOTS_KEY, weapon.maxShots);
        double energy = 0;
        if (object.number(ENERGY_KEY, energy) && energy > 0) {
            const double milliJoules = std::round(energy * 1000.0);
            if (milliJoules <= std::numeric_limits<uint32_t>::max()) {
                weapon.energyMilliJoules = static_cast<uint32_t>(milliJoules);
            }
        }
        weapons.push_back(std::move(weapon));
        return true;
    }

    struct WeaponEdit {
        std::size_t index = 0;
        std::size_t count = 0;
        const char* begin = nullptr;
        const char* end = nullptr;
        const char* previousEnd = nullptr;
        const char* nextBegin = nullptr;
        std::string name;
        const char* lastEnd = nullptr;
    };

    bool locateWeapon(const Reader& object, void* context) {
        auto& edit = *static_cast<WeaponEdit*>(context);
        const auto position = edit.count++;
        if (position == edit.index) {
            char name[NAME_CAPACITY];
            if (!object.string(NAME_KEY, name, sizeof(name))) { return false; }
            edit.name = name;
            edit.begin = object.openingBrace();
            edit.end = object.closingBrace() + 1;
            edit.previousEnd = edit.lastEnd;
        } else if (position == edit.index + 1) {
            edit.nextBegin = object.openingBrace();
        }
        edit.lastEnd = object.closingBrace() + 1;
        return true;
    }

    bool findWeaponForEdit(const std::string& content, std::size_t index,
                           const std::string& expectedName, WeaponEdit& edit) {
        edit.index = index;
        return readRoot(content).visitObjects(database::weapons::CATALOG_KEY, locateWeapon, &edit) &&
               edit.begin && edit.name == expectedName;
    }

    bool setOptionalNumber(std::string& entry, const char* key, const std::string& value) {
        return utilities::json::setEncodedField(entry, key, value, value != "0");
    }
}

std::string database::weapons::formatEnergy(uint32_t milliJoules) {
    std::string value = std::to_string(milliJoules / 1000);
    const auto fraction = milliJoules % 1000;
    if (fraction != 0) {
        std::string decimals = std::to_string(1000 + fraction).substr(1);
        while (decimals.back() == '0') { decimals.pop_back(); }
        value += "." + decimals;
    }
    return value;
}

bool database::weapons::parse(const std::string& content, std::vector<Weapon>& weapons) {
    std::vector<Weapon> loaded;
    const auto offset = utilities::json::utf8BomSize(content.c_str());
    if (!utilities::json::isBlank(content, offset) &&
        !readRoot(content).visitObjects(CATALOG_KEY, readWeapon, &loaded)) {
        return false;
    }
    weapons.swap(loaded);
    return true;
}

bool database::weapons::append(std::string& content, const std::string& name, uint64_t maxShots,
                               uint32_t energyMilliJoules) {
    if (!isValidName(name)) { return false; }
    const auto offset = utilities::json::utf8BomSize(content.c_str());
    if (utilities::json::isBlank(content, offset)) { content += EMPTY_CATALOG; }
    std::vector<Weapon> existing;
    const char* closingBracket = nullptr;
    if (!readRoot(content).visitObjects(CATALOG_KEY, readWeapon, &existing, &closingBracket)) { return false; }

    char entry[704];
    utilities::json::Writer writer(entry, sizeof(entry));
    if (!writer.beginObject() || !writer.string(NAME_KEY, name.c_str()) ||
        !writer.unsignedInteger(roundCount::KEY, 0) ||
        (maxShots != 0 && !writer.unsignedInteger(MAX_SHOTS_KEY, maxShots)) ||
        (energyMilliJoules != 0 && !writer.number(ENERGY_KEY, energyMilliJoules / 1000.0, 3)) ||
        !writer.endObject()) {
        return false;
    }
    content.insert(closingBracket - content.c_str(), std::string(existing.empty() ? "" : ",") + entry);
    return true;
}

bool database::weapons::remove(std::string& content, std::size_t index, const std::string& expectedName) {
    WeaponEdit edit;
    if (!findWeaponForEdit(content, index, expectedName, edit)) { return false; }
    const char* begin = edit.previousEnd ? edit.previousEnd : edit.begin;
    const char* end = !edit.previousEnd && edit.nextBegin ? edit.nextBegin : edit.end;
    content.erase(begin - content.c_str(), end - begin);
    return true;
}

bool database::weapons::update(std::string& content, std::size_t index, const std::string& expectedName,
                               const std::string& name, uint64_t maxShots, uint32_t energyMilliJoules) {
    if (!isValidName(name)) { return false; }

    WeaponEdit edit;
    if (!findWeaponForEdit(content, index, expectedName, edit)) { return false; }

    const auto offset = edit.begin - content.c_str();
    const auto length = edit.end - edit.begin;
    std::string entry(edit.begin, edit.end);
    if (name != expectedName) {
        char encoded[640];
        utilities::json::Writer writer(encoded, sizeof(encoded));
        if (!writer.beginObject() || !writer.string(NAME_KEY, name.c_str()) || !writer.endObject()) { return false; }
        if (!utilities::json::copyEncodedField(entry, Reader(encoded), NAME_KEY)) { return false; }
    }
    if (!setOptionalNumber(entry, MAX_SHOTS_KEY, std::to_string(maxShots)) ||
        !setOptionalNumber(entry, ENERGY_KEY, formatEnergy(energyMilliJoules))) {
        return false;
    }
    content.replace(offset, length, entry);
    return true;
}

bool database::weapons::incrementRoundCount(std::string& content, std::size_t index,
                                           const std::string& expectedName) {
    WeaponEdit edit;
    if (!findWeaponForEdit(content, index, expectedName, edit)) { return false; }

    const std::string entry(edit.begin, edit.end);
    const Reader object(entry.c_str());
    roundCount::Edit counter;
    if (!roundCount::prepareIncrement(object, counter)) { return false; }
    const auto offset = (edit.begin - content.c_str()) + (counter.begin - entry.c_str());
    content.replace(offset, counter.end - counter.begin, counter.replacement);
    return true;
}
