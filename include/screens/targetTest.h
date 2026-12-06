#pragma once

#include <array>

namespace ST7796S { class MSP4021; }

namespace screens {
    /** @brief Displays per-target hit counts and rearm status during the diagnostic test. */
    class TargetTest final {
        using HitCounts = std::array<unsigned, COUNT_TARGET>;
        HitCounts hits{};
        HitCounts previousHits{};
        bool previousConnected = false;
        unsigned previousRearming = 0;

    public:
        /** @brief Navigation result or request to connect or reset the test. */
        enum class Action { None, Back, Connect, Reset };

        /** @brief Clears all diagnostic hit counts. */
        void reset() { hits.fill(0); }
        /**
         * @brief Increments the diagnostic counter of a target that registered a hit.
         * @param target One-based target number.
         * @return True when the counter was incremented.
         */
        bool recordTarget(int target);
        /**
         * @brief Updates the target indicators and connection controls. A disconnection clears the counts.
         * @param tft Initialized display instance.
         * @param connected Whether the BLE link is active.
         * @param rearming One bit per target still within its rearm window, with target 1 in bit zero.
         * @param fullRedraw Whether to repaint the entire screen.
         */
        void draw(ST7796S::MSP4021& tft, bool connected, unsigned rearming, bool fullRedraw);
        /**
         * @brief Identifies the action for a touch on the test screen.
         * @param x Horizontal coordinate in pixels.
         * @param y Vertical coordinate in pixels.
         * @param connected Whether the BLE link is active.
         * @return The selected action, or Action::None when no enabled control was pressed.
         */
        Action handleTouch(int x, int y, bool connected) const;
    };
}
