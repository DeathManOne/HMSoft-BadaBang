#pragma once

/** @brief Shared two-by-two button layout for the Home and Settings screens. */
namespace screens::menuGrid {
    /** @brief Rectangular bounds of a menu button in pixels. */
    struct Cell {
        int x;      ///< Left edge.
        int y;      ///< Top edge.
        int width;  ///< Horizontal span.
        int height; ///< Vertical span.

        /**
         * @brief Tests whether a touch falls within the cell.
         * @param px Horizontal touch coordinate in pixels.
         * @param py Vertical touch coordinate in pixels.
         * @return True when the point is inside, with the right and bottom edges excluded.
         */
        bool contains(int px, int py) const {
            return px >= x && px < x + width && py >= y && py < y + height;
        }
    };

    constexpr Cell TOP_LEFT{24, 102, 208, 66};      ///< Upper-left button bounds.
    constexpr Cell TOP_RIGHT{248, 102, 208, 66};    ///< Upper-right button bounds.
    constexpr Cell BOTTOM_LEFT{24, 190, 208, 66};   ///< Lower-left button bounds.
    constexpr Cell BOTTOM_RIGHT{248, 190, 208, 66}; ///< Lower-right button bounds.
}
