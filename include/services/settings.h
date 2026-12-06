#pragma once

namespace services::settings {
    /** @brief Touch orientation and affine coefficients for the normal display orientation. */
    struct Calibration {
        bool swapXY = false;
        bool invertX = false;
        bool invertY = false;
        float coeffXA = 0.0f;
        float coeffXB = 0.0f;
        float coeffXC = 0.0f;
        float coeffYA = 0.0f;
        float coeffYB = 0.0f;
        float coeffYC = 0.0f;
    };

    /** @brief Persisted BLE client configuration. */
    struct Bluetooth {
        /** @brief Whether automatic connection is enabled. */
        bool autoConnect = false;
        /** @brief Null-terminated peer address, or an empty string when unavailable. */
        char peer[18] = {};
    };

    /**
     * @brief Loads the saved calibration for the normal display orientation.
     * @param calibration Destination for the saved coefficients.
     * @return True when a calibration was loaded.
     */
    bool getTouchCalibration(Calibration& calibration);
    /**
     * @brief Stores the calibration for the normal display orientation.
     * @param calibration Coefficients and orientation flags to save.
     * @return True when storage reports success.
     */
    bool setTouchCalibration(const Calibration& calibration);
    /** @return Saved BLE configuration with automatic connection off and no peer as defaults. */
    Bluetooth bluetooth();
    /**
     * @brief Stores the automatic BLE connection setting.
     * @param enabled Whether automatic connection is enabled.
     * @return True when storage reports success.
     */
    bool setBluetoothAutoConnect(bool enabled);
    /**
     * @brief Stores the address of the last successfully connected BLE peripheral.
     * @param address Null-terminated peer address in XX:XX:XX:XX:XX:XX format.
     * @return True when storage reports success.
     */
    bool setBluetoothPeer(const char* address);
}
