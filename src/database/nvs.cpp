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
#include "database/nvs.h"
#include "utilities/text.h"

namespace nvs  = database::nvs;
namespace text = utilities::text;

namespace {
    Preferences _prefs;

    bool _ready = false;
    constexpr const char* NAMESPACE = "hmsoft";
    constexpr const char* KEY_BT_AUTO_CONNECT = "bt_auto";
    constexpr const char* KEY_BT_PEER = "bt_peer";

    struct TouchCalibration {
        bool swapXY  = false;
        bool invertX = false;
        bool invertY = false;
        float cxa    = 0.0f;
        float cxb    = 0.0f;
        float cxc    = 0.0f;
        float cya    = 0.0f;
        float cyb    = 0.0f;
        float cyc    = 0.0f;
    };

    struct TouchCalibrationKeys {
        const char* valid;
        const char* swapXY;
        const char* invertX;
        const char* invertY;
        const char* cxa;
        const char* cxb;
        const char* cxc;
        const char* cya;
        const char* cyb;
        const char* cyc;
    };

    // TOUCHSCREEN NORMAL
    constexpr TouchCalibrationKeys TOUCH_NORMAL_KEYS {
        "tn_ok",
        "tn_sxy", "tn_ix",  "tn_iy",
        "tn_cxa", "tn_cxb", "tn_cxc",
        "tn_cya", "tn_cyb", "tn_cyc"
    };

    // WIFI
    constexpr const char* KEY_WIFI_SSID         = "wifi_ssid";
    constexpr const char* KEY_WIFI_PASSWORD     = "wifi_pass";
    constexpr const char* KEY_WIFI_CREDENTIALS  = "wifi_creds";

    bool validWifiCredentials(const nvs::WifiCredentials& credentials) {
        return credentials.ssid[0] != '\0' &&
               text::isTerminated(credentials.ssid, sizeof(credentials.ssid)) &&
               text::isTerminated(credentials.password, sizeof(credentials.password));
    }
    constexpr const char* KEY_WIFI_BOOT_MODE    = "wifi_boot";

    constexpr const char* DEFAULT_WIFI_SSID     = "";
    constexpr const char* DEFAULT_WIFI_PASSWORD = "";
    constexpr uint8_t DEFAULT_WIFI_BOOT_MODE    = 0;

    bool _getTouchCalibration(const TouchCalibrationKeys& keys, TouchCalibration& calibration) {
        if (!_ready && !nvs::begin())           { return false; }
        if (!_prefs.getBool(keys.valid, false)) { return false; }

        TouchCalibration stored {};
        stored.swapXY  = _prefs.getBool(keys.swapXY,  false);
        stored.invertX = _prefs.getBool(keys.invertX, false);
        stored.invertY = _prefs.getBool(keys.invertY, false);
        stored.cxa     = _prefs.getFloat(keys.cxa, 0.0f);
        stored.cxb     = _prefs.getFloat(keys.cxb, 0.0f);
        stored.cxc     = _prefs.getFloat(keys.cxc, 0.0f);
        stored.cya     = _prefs.getFloat(keys.cya, 0.0f);
        stored.cyb     = _prefs.getFloat(keys.cyb, 0.0f);
        stored.cyc     = _prefs.getFloat(keys.cyc, 0.0f);

        calibration = stored;
        return true;
    }

    bool _setTouchCalibration(const TouchCalibrationKeys& keys, const TouchCalibration& calibration) {
        if (!_ready && !nvs::begin()) { return false;}

        bool success = true;
        success = _prefs.putBool(keys.swapXY,  calibration.swapXY)  > 0U && success;
        success = _prefs.putBool(keys.invertX, calibration.invertX) > 0U && success;
        success = _prefs.putBool(keys.invertY, calibration.invertY) > 0U && success;
        success = _prefs.putFloat(keys.cxa, calibration.cxa) > 0U && success;
        success = _prefs.putFloat(keys.cxb, calibration.cxb) > 0U && success;
        success = _prefs.putFloat(keys.cxc, calibration.cxc) > 0U && success;
        success = _prefs.putFloat(keys.cya, calibration.cya) > 0U && success;
        success = _prefs.putFloat(keys.cyb, calibration.cyb) > 0U && success;
        success = _prefs.putFloat(keys.cyc, calibration.cyc) > 0U && success;

        if (!success) {
            _prefs.remove(keys.valid);
            return false;
        }
        return _prefs.putBool(keys.valid, true) > 0U;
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
    if (!begin())
        { return false; }
    const String stored = _prefs.getString(KEY_BT_PEER, "");
    return stored.length() == BLUETOOTH_ADDRESS_TEXT_SIZE - 1 && text::copy(address, size, stored.c_str());
}

bool nvs::setBluetoothPeer(const char* address) {
    return address != nullptr && begin() && _prefs.putString(KEY_BT_PEER, address) > 0U;
}

bool nvs::getTouchCalibrationNormal(
    bool& swapXY,  bool& invertX, bool& invertY,
    float& cxa,    float& cxb,    float& cxc,
    float& cya,    float& cyb,    float& cyc
) {
    TouchCalibration calibration {};
    if (!_getTouchCalibration(TOUCH_NORMAL_KEYS, calibration)) { return false; }

    swapXY  = calibration.swapXY;
    invertX = calibration.invertX;
    invertY = calibration.invertY;
    cxa     = calibration.cxa;
    cxb     = calibration.cxb;
    cxc     = calibration.cxc;
    cya     = calibration.cya;
    cyb     = calibration.cyb;
    cyc     = calibration.cyc;

    return true;
}

bool nvs::setTouchCalibrationNormal(
    const bool swapXY, const bool invertX, const bool invertY,
    const float cxa,   const float cxb,    const float cxc,
    const float cya,   const float cyb,    const float cyc
) {
    TouchCalibration calibration {};
    calibration.swapXY  = swapXY;
    calibration.invertX = invertX;
    calibration.invertY = invertY;
    calibration.cxa     = cxa;
    calibration.cxb     = cxb;
    calibration.cxc     = cxc;
    calibration.cya     = cya;
    calibration.cyb     = cyb;
    calibration.cyc     = cyc;

    return _setTouchCalibration(TOUCH_NORMAL_KEYS, calibration);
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
        if (_prefs.getBytes(KEY_WIFI_CREDENTIALS, &stored, sizeof(stored)) != sizeof(stored)) { return false; }
    } else if (!getWifiSSID(stored.ssid, sizeof(stored.ssid)) ||
               !getWifiPassword(stored.password, sizeof(stored.password))) { return false; }

    if (!validWifiCredentials(stored)) { return false; }
    credentials = stored;
    return true;
}

bool nvs::setWifiCredentials(const WifiCredentials& credentials) {
    if (!_ready && !begin()) { return false; }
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
