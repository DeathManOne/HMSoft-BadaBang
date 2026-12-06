#pragma once

/** @brief Shared bounds of the top-right button on TFT screens. */
namespace screens::headerButton {
    /** @brief Left edge in pixels. */
    constexpr int X = 296;
    /** @brief Top edge in pixels. */
    constexpr int Y = 20;
    /** @brief Button width in pixels. */
    constexpr int WIDTH = 160;
    /** @brief Button height in pixels. */
    constexpr int HEIGHT = 40;

    /**
     * @brief Tests whether a touch falls within the button bounds.
     * @param x Horizontal touch coordinate in pixels.
     * @param y Vertical touch coordinate in pixels.
     * @return True for points inside the bounds, including the left and top edges
     *         and excluding the right and bottom edges.
     */
    inline bool contains(int x, int y) {
        return x >= X && x < X + WIDTH && y >= Y && y < Y + HEIGHT;
    }
}
