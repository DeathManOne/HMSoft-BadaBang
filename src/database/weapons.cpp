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
#include "utilities/text.h"
#include <cmath>
#include <limits>
#include <utility>

namespace {
    constexpr char NAME_KEY[] = "name";
    constexpr char MAX_SHOTS_KEY[] = "max_shots";
    constexpr char ENERGY_KEY[] = "energy_j";
    constexpr uint32_t MILLIJOULES_PER_JOULE = 1000;

    using utilities::json::Reader;

    bool readWeaponName(const Reader& object, std::string& name) {
        char buffer[database::weapons::MAX_NAME_BYTES + 1];
        if (!object.string(NAME_KEY, buffer, sizeof(buffer))) { return false; }
        name = buffer;
        return true;
    }

    bool readWeapon(const Reader& object, void* context) {
        auto& weapons = *static_cast<std::vector<database::weapons::Weapon>*>(context);
        database::weapons::Weapon weapon;
        if (!readWeaponName(object, weapon.name) || !database::weapons::isValidName(weapon.name)) { return false; }

        weapon.hasRoundCount = object.unsignedInteger(database::roundCount::KEY, weapon.roundCount);
        object.unsignedInteger(MAX_SHOTS_KEY, weapon.maxShots);
        double energy = 0;

        if (object.number(ENERGY_KEY, energy) && energy > 0) {
            const double milliJoules = std::round(energy * MILLIJOULES_PER_JOULE);
            if (milliJoules <= std::numeric_limits<uint32_t>::max()) {
                weapon.energyMilliJoules = static_cast<uint32_t>(milliJoules);
            }
        }
        weapons.push_back(std::move(weapon));
        return true;
    }

    bool readCatalog(const Reader& root, std::vector<database::weapons::Weapon>& weapons, const char** closingBracket = nullptr) {
        return root.visitObjects(database::weapons::CATALOG_KEY, readWeapon, &weapons, closingBracket);
    }

    struct WeaponEdit {
        std::size_t index       = 0;
        std::size_t count       = 0;
        const char* begin       = nullptr;
        const char* end         = nullptr;
        const char* previousEnd = nullptr;
        const char* nextBegin   = nullptr;
        std::string name;
        const char* lastEnd     = nullptr;
    };

    bool locateWeapon(const Reader& object, void* context) {
        auto& edit = *static_cast<WeaponEdit*>(context);
        const auto position = edit.count++;

        if (position == edit.index) {
            if (!readWeaponName(object, edit.name)) { return false; }
            edit.begin       = object.openingBrace();
            edit.end         = object.closingBrace() + 1;
            edit.previousEnd = edit.lastEnd;
        } else if (position == edit.index + 1) {
            edit.nextBegin   = object.openingBrace();
        }
        edit.lastEnd = object.closingBrace() + 1;
        return true;
    }

    bool findWeaponForEdit(const std::string& content, std::size_t index, const std::string& expectedName, WeaponEdit& edit) {
        edit.index = index;
        const Reader root(utilities::json::skipUtf8Bom(content.c_str()));
        return root.visitObjects(database::weapons::CATALOG_KEY, locateWeapon, &edit) && edit.begin && edit.name == expectedName;
    }

}

bool database::weapons::isValidName(const std::string& name) {
    return !name.empty() && name.size() <= MAX_NAME_BYTES;
}

bool database::weapons::parseMaxShots(const std::string& text, uint64_t& result) {
    uint64_t value = 0;
    if (!text.empty() &&
        (
            !utilities::text::parseUnsigned(text.data(), text.data() + text.size(), value) ||
            !hasConfiguredValue(value)
        )
    ) { return false; }
    result = value;
    return true;
}

bool database::weapons::parseEnergy(const std::string& text, uint32_t& result) {
    uint64_t value            = 0;
    unsigned fractionalDigits = 0;
    bool separator            = false;
    const auto limit          = (std::numeric_limits<uint32_t>::max)();

    for (const char digit : text) {
        if ((digit == '.' || digit == ',') && !separator) {
            separator = true;
            continue;
        }

        if (!utilities::text::isDecimalDigit(digit))           { return false; }
        if (separator && ++fractionalDigits > ENERGY_DECIMALS) { return false; }

        value = value * 10 + static_cast<unsigned>(digit - '0');
        if (value > limit)                                     { return false; }
    }

    if (!text.empty() && !hasConfiguredValue(value))           { return false; }
    while (fractionalDigits++ < ENERGY_DECIMALS)               { value *= 10; }
    if (value > limit)                                         { return false; }

    result = static_cast<uint32_t>(value);
    return true;
}

std::string database::weapons::formatEnergy(uint32_t milliJoules) {
    std::string value   = std::to_string(milliJoules / MILLIJOULES_PER_JOULE);
    const auto fraction = milliJoules % MILLIJOULES_PER_JOULE;

    if (fraction != 0) {
        std::string decimals = std::to_string(MILLIJOULES_PER_JOULE + fraction).substr(1);
        while (decimals.back() == '0') { decimals.pop_back(); }
        value += "." + decimals;
    }
    return value;
}

bool database::weapons::parse(const std::string& content, std::vector<Weapon>& weapons) {
    std::vector<Weapon> loaded;
    const auto offset = utilities::json::utf8BomSize(content.c_str());
    if (!utilities::json::isBlank(content, offset) && !readCatalog(Reader(content.c_str() + offset), loaded)) {
        return false;
    }
    weapons.swap(loaded);
    return true;
}

bool database::weapons::append(std::string& content, const Draft& draft) {
    if (!isValidName(draft.name)) { return false; }

    const auto offset          = utilities::json::utf8BomSize(content.c_str());
    const bool initialize      = utilities::json::isBlank(content, offset);
    const char* const source   = initialize ? EMPTY_CATALOG : content.c_str() + offset;
    std::vector<Weapon> existing;
    const char* closingBracket = nullptr;

    if (!readCatalog(Reader(source), existing, &closingBracket)) {
        return false;
    }

    char entry[704];
    utilities::json::Writer writer(entry, sizeof(entry));

    if (
        !writer.beginObject()                        ||
        !writer.string(NAME_KEY, draft.name.c_str()) ||
        !writer.unsignedInteger(roundCount::KEY, 0)  ||
        (
            hasConfiguredValue(draft.maxShots)                      &&
            !writer.unsignedInteger(MAX_SHOTS_KEY, draft.maxShots)
        ) ||
        (
            hasConfiguredValue(draft.energyMilliJoules) &&
            !writer.number(ENERGY_KEY, static_cast<double>(draft.energyMilliJoules) / MILLIJOULES_PER_JOULE, ENERGY_DECIMALS)
        ) ||
        !writer.endObject()
    ) { return false; }

    const auto insertionOffset = (initialize ? content.size() : offset) + (closingBracket - source);
    if (initialize) { content += EMPTY_CATALOG; }

    content.insert(insertionOffset, std::string(existing.empty() ? "" : ",") + entry);
    return true;
}

bool database::weapons::remove(std::string& content, std::size_t index, const std::string& expectedName) {
    WeaponEdit edit;
    if (!findWeaponForEdit(content, index, expectedName, edit)) { return false; }

    const char* begin = edit.previousEnd ? edit.previousEnd : edit.begin;
    const char* end   = !edit.previousEnd && edit.nextBegin ? edit.nextBegin : edit.end;
    content.erase(begin - content.c_str(), end - begin);
    return true;
}

bool database::weapons::update(std::string& content, std::size_t index, const std::string& expectedName, const Draft& draft) {
    if (!isValidName(draft.name)) { return false; }

    WeaponEdit edit;
    if (!findWeaponForEdit(content, index, expectedName, edit)) { return false; }

    const auto offset = edit.begin - content.c_str();
    const auto length = edit.end - edit.begin;
    std::string entry(edit.begin, edit.end);

    if (draft.name != expectedName) {
        char encoded[640];
        utilities::json::Writer writer(encoded, sizeof(encoded));
        if (!writer.beginObject() || !writer.string(NAME_KEY, draft.name.c_str()) || !writer.endObject()) { return false; }
        if (!utilities::json::copyEncodedField(entry, Reader(encoded), NAME_KEY))                         { return false; }
    }

    if (!utilities::json::setEncodedField(entry, MAX_SHOTS_KEY, std::to_string(draft.maxShots),  hasConfiguredValue(draft.maxShots)) ||
        !utilities::json::setEncodedField(entry, ENERGY_KEY, formatEnergy(draft.energyMilliJoules), hasConfiguredValue(draft.energyMilliJoules))) {
        return false;
    }
    content.replace(offset, length, entry);
    return true;
}

bool database::weapons::incrementRoundCount(std::string& content, std::size_t index, const std::string& expectedName) {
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
