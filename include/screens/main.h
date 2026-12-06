#pragma once

#include "services/gameplay.h"

namespace ST7796S {
    class MSP4021;
}

namespace screens {
    /** @brief Renders Mode 01 and defines the hit areas for its controls. */
    class Main final {
        services::gameplay::Snapshot previousState;
        unsigned long previousTotalMs = 0;
        bool previousTotalAvailable = false;
        bool previousConnected = false;
        bool previousTargetSignal = false;
        bool previousRunning = false;
        const char* previousAction = "";
        bool previousActionEnabled = false;
        bool previousShowResults = false;

    public:
        /**
         * @brief Renders the passage, with partial updates for changed fields.
         * @param tft Initialized display instance.
         * @param state Progress and timing values to render.
         * @param connected Whether the BLE link is active.
         * @param running Whether a passage is actively being timed.
         * @param liveElapsedMs Elapsed passage time in milliseconds while running.
         * @param touchReady Whether touch calibration is available.
         * @param targetSignal Whether a valid frame has been received on the active BLE link.
         * @param reconnectStatus Optional replacement label for the main action button while disconnected.
         * @param fullRedraw Whether the previous screen contents must be replaced.
         */
        void draw(ST7796S::MSP4021& tft, const services::gameplay::Snapshot& state, bool connected,
                  bool running, unsigned long liveElapsedMs, bool touchReady, bool targetSignal, const char* reconnectStatus,
                  bool fullRedraw);
        /**
         * @brief Tests whether the touchscreen coordinates fall inside the action button.
         * @param x Horizontal coordinate in pixels.
         * @param y Vertical coordinate in pixels.
         * @return True if the coordinates are inside the button.
         */
        bool handleTouch(int x, int y) const;
        /**
         * @brief Checks the shared Home and Cancel game hit area.
         * @param x Horizontal coordinate in pixels.
         * @param y Vertical coordinate in pixels.
         * @return True when the coordinates fall inside the header button.
         */
        bool handleHomeTouch(int x, int y) const;
        /**
         * @brief Checks the area used by Results after the final passage.
         * @param x Horizontal coordinate in pixels.
         * @param y Vertical coordinate in pixels.
         * @return True when the coordinates fall inside the area. The caller checks whether Results is available.
         */
        bool handleResultsTouch(int x, int y) const;
    };
}
