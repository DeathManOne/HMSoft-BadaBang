#pragma once

namespace ST7796S { class MSP4021; }

namespace screens {
    class Home final {
        bool previousConnected = false;
        bool previousTouchReady = false;
        bool previousAutoConnectPending = false;
        bool previousTargetSignal = false;

    public:
        /** @brief Actions requested by the home screen controls. */
        enum class Action { None, Players, Weapons, Play, Connect, Disconnect, Settings };

        /**
         * @brief Draws the home screen or refreshes the controls and status that changed.
         * @param tft Display used to render the screen.
         * @param connected Whether the BLE link is active.
         * @param touchReady Whether touch calibration is ready.
         * @param autoConnectPending Whether automatic BLE connection is pending.
         * @param targetSignal Whether a signal has been received from the target.
         * @param fullRedraw Whether to repaint the entire screen.
         */
        void draw(ST7796S::MSP4021& tft, bool connected, bool touchReady, bool autoConnectPending, bool targetSignal, bool fullRedraw);

        /**
         * @brief Maps a touch position to a home screen action.
         * @param x Horizontal touch coordinate in pixels.
         * @param y Vertical touch coordinate in pixels.
         * @param connected Whether the BLE link is active.
         * @return The action for the touched control, or Action::None outside the controls.
         */
        Action handleTouch(int x, int y, bool connected) const;
    };
}
