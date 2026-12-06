#pragma once

#include "services/gameplay.h"

namespace ST7796S { class MSP4021; }

namespace screens::passageIntervals {
    /**
     * @brief Counts the rows needed to display both interval lists side by side.
     * @param passage Round result, or nullptr when unavailable.
     * @return Length of the longer list, or zero when the result is unavailable.
     */
    std::size_t count(const services::gameplay::PassageResult* passage);

    /**
     * @brief Displays the intervals between all hits and between first hits on distinct targets.
     * @param tft Display used to render the screen.
     * @param subtitle Subtitle displayed beneath the screen title.
     * @param passage Round result, or nullptr to display an unavailable message.
     * @param page Zero-based index of the page to display.
     * @param fullRedraw Whether to redraw the frame and round time along with the rows and navigation.
     */
    void draw(ST7796S::MSP4021& tft, const char* subtitle,
              const services::gameplay::PassageResult* passage, std::size_t page, bool fullRedraw);
}
