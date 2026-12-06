#pragma once

#include <Arduino.h>

namespace HMSoft {
    /** @brief Initializes the HMSoft firmware and its hardware services. */
    void setup();
    /** @brief Processes BLE events and touchscreen input for one iteration. */
    void loop();
}

