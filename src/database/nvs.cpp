/*
 * src/database/nvs.cpp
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

#include <Preferences.h>
#include <WString.h>
#include "database/nvs.h"
#include "utilities/text.h"

namespace nvs  = database::nvs;
namespace text = utilities::text;

namespace {
    Preferences _prefs;

    bool _ready                               = false;
    constexpr const char* NAMESPACE           = "hmsoft";
    constexpr const char* KEY_BT_AUTO_CONNECT = "bt_auto";
    constexpr const char* KEY_BT_PEER         = "bt_peer";

    using nvs::TouchCalibration;

    template <typename Value>
    struct CalibrationField {
        const char* key;
        Value TouchCalibration::* member;
    };

    constexpr char TOUCH_VALID_KEY[] = "tn_ok";
    constexpr CalibrationField<bool> TOUCH_FLAGS[] = {
        {"tn_sxy", &TouchCalibration::swapXY},
        {"tn_ix", &TouchCalibration::invertX},
        {"tn_iy", &TouchCalibration::invertY}
    };
    constexpr CalibrationField<float> TOUCH_COEFFICIENTS[] = {
        {"tn_cxa", &TouchCalibration::coeffXA},
        {"tn_cxb", &TouchCalibration::coeffXB},
        {"tn_cxc", &TouchCalibration::coeffXC},
        {"tn_cya", &TouchCalibration::coeffYA},
        {"tn_cyb", &TouchCalibration::coeffYB},
        {"tn_cyc", &TouchCalibration::coeffYC}
    };

    constexpr const char* KEY_WIFI_SSID         = "wifi_ssid";
    constexpr const char* KEY_WIFI_PASSWORD     = "wifi_pass";
    constexpr const char* KEY_WIFI_CREDENTIALS  = "wifi_creds";

    bool validWifiCredentials(const nvs::WifiCredentials& credentials) {
        return credentials.ssid[0] != '\0' &&
               text::isTerminated(credentials.ssid,     sizeof(credentials.ssid))     &&
               text::isTerminated(credentials.password, sizeof(credentials.password));
    }

    constexpr const char* KEY_WIFI_BOOT_MODE    = "wifi_boot";
    constexpr const char* DEFAULT_WIFI_SSID     = "";
    constexpr const char* DEFAULT_WIFI_PASSWORD = "";
    constexpr uint8_t DEFAULT_WIFI_BOOT_MODE    = 0;

    bool _getTouchCalibration(TouchCalibration& calibration) {
        if (!_ready && !nvs::begin())                { return false; }
        if (!_prefs.getBool(TOUCH_VALID_KEY, false)) { return false; }

        TouchCalibration stored{};
        for (const auto& field : TOUCH_FLAGS)        { stored.*field.member = _prefs.getBool(field.key, false); }
        for (const auto& field : TOUCH_COEFFICIENTS) { stored.*field.member = _prefs.getFloat(field.key, 0.0f); }

        calibration = stored;
        return true;
    }

    bool _setTouchCalibration(const TouchCalibration& calibration) {
        if (!_ready && !nvs::begin()) { return false; }
        if (_prefs.putBool(TOUCH_VALID_KEY, false) == 0U) { return false; }

        bool success = true;
        for (const auto& field : TOUCH_FLAGS)        { success = _prefs.putBool(field.key,  calibration.*field.member) > 0U && success; }
        for (const auto& field : TOUCH_COEFFICIENTS) { success = _prefs.putFloat(field.key, calibration.*field.member) > 0U && success; }

        if (!success) {
            _prefs.remove(TOUCH_VALID_KEY);
            return false;
        }
        return _prefs.putBool(TOUCH_VALID_KEY, true) > 0U;
    }

}

bool nvs::begin() {
    if (_ready) { return true; }
    _ready = _prefs.begin(NAMESPACE, false);
    return _ready;
}

bool nvs::getBluetoothAutoConnect() {
    return begin() && _prefs.getBool(KEY_BT_AUTO_CONNECT, false);
}

bool nvs::setBluetoothAutoConnect(bool enabled) {
    return begin() && _prefs.putBool(KEY_BT_AUTO_CONNECT, enabled) > 0U;
}

bool nvs::getBluetoothPeer(char* address, size_t size) {
    if (!begin()) { return false; }
    const String stored = _prefs.getString(KEY_BT_PEER, "");
    return stored.length() == BLUETOOTH_ADDRESS_TEXT_SIZE - 1 && text::copy(address, size, stored.c_str());
}

bool nvs::setBluetoothPeer(const char* address) {
    return address != nullptr && begin() && _prefs.putString(KEY_BT_PEER, address) > 0U;
}

bool nvs::getTouchCalibrationNormal(TouchCalibration& calibration) {
    return _getTouchCalibration(calibration);
}

bool nvs::setTouchCalibrationNormal(const TouchCalibration& calibration) {
    return _setTouchCalibration(calibration);
}

bool nvs::getWifiSSID(char* buffer, size_t size) {
    if (!_ready && !begin())  { return false; }
    if (!buffer || size == 0) { return false; }

    const String value = _prefs.getString(KEY_WIFI_SSID, DEFAULT_WIFI_SSID);
    return text::copy(buffer, size, value.c_str());
}

bool nvs::getWifiCredentials(WifiCredentials& credentials) {
    if (!_ready && !begin()) { return false; }

    WifiCredentials stored;
    if (_prefs.isKey(KEY_WIFI_CREDENTIALS)) {
        if (_prefs.getBytes(KEY_WIFI_CREDENTIALS, &stored, sizeof(stored)) != sizeof(stored))
            { return false; }
    } else if (
        !getWifiSSID(stored.ssid, sizeof(stored.ssid)) ||
        !getWifiPassword(stored.password, sizeof(stored.password))
    ) { return false; }

    if (!validWifiCredentials(stored)) { return false; }
    credentials = stored;
    return true;
}

bool nvs::setWifiCredentials(const WifiCredentials& credentials) {
    if (!_ready && !begin())                { return false; }
    if (!validWifiCredentials(credentials)) { return false; }
    return _prefs.putBytes(KEY_WIFI_CREDENTIALS, &credentials, sizeof(credentials)) == sizeof(credentials);
}

bool nvs::getWifiPassword(char* buffer, size_t size) {
    if (!_ready && !begin())  { return false; }
    if (!buffer || size == 0) { return false; }

    const String value = _prefs.getString(KEY_WIFI_PASSWORD, DEFAULT_WIFI_PASSWORD);
    return text::copy(buffer, size, value.c_str());
}

uint8_t nvs::getWifiBootMode() {
    if ( !_ready && !begin())
        { return DEFAULT_WIFI_BOOT_MODE; }
    return _prefs.getUChar(KEY_WIFI_BOOT_MODE, DEFAULT_WIFI_BOOT_MODE);
}

bool nvs::setWifiBootMode(uint8_t mode) {
    if (!_ready && !begin())
        { return false; }
    return (_prefs.putUChar(KEY_WIFI_BOOT_MODE, mode) > 0);
}
