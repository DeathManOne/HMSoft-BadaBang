#pragma once

#include "services/bluetooth.h"
#include <cstddef>
#include <string>

namespace ST7796S { class MSP4021; }

namespace screens {
    class Bluetooth final {
        std::string previousStatus;
        std::string previousName;
        std::string previousDetails;
        bool previousCanConnect = false;
        bool previousCanNext = false;

    public:
        /** @brief Actions requested by the Bluetooth screen controls. */
        enum class Action { None, Back, Scan, Next, Connect };

        /**
         * @brief Draws the Bluetooth screen or refreshes the status, device details, and controls that changed.
         * @param tft Display used to render the screen.
         * @param result Selected scan result, or nullptr when no device is selected.
         * @param selection One-based position displayed for the selected device. Ignored when result is nullptr.
         * @param count Total number of scan results.
         * @param status Status text, or nullptr to clear it.
         * @param fullRedraw Whether to repaint the entire screen.
         */
        void draw(ST7796S::MSP4021& tft, const services::bluetooth::ScanResult* result,
                  std::size_t selection, std::size_t count, const char* status, bool fullRedraw);

        /**
         * @brief Maps a touch position to a button action regardless of button visibility.
         * @param x Horizontal touch coordinate in pixels.
         * @param y Vertical touch coordinate in pixels.
         * @return The action for the touched button area, or Action::None outside all button areas.
         */
        Action handleTouch(int x, int y) const;
    };
}
