#pragma once

#include "services/bluetooth.h"

namespace core::boot {
    /**
     * @brief Runs the ordered HMSoft startup sequence.
     * @param onHit Callback that receives decoded target impacts.
     */
    void run(services::bluetooth::HitHandler onHit);
}
