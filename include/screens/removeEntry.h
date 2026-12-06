#pragma once

#include <string>

namespace ST7796S { class MSP4021; }

namespace screens {
    /** @brief Displays a confirmation prompt for deleting an entry. */
    class RemoveEntry final {
        std::string name;
        std::string details;
        bool failed = false;
        bool errorDirty = false;

    public:
        /** @brief Requests returned by the confirmation controls. */
        enum class Action { None, Cancel, Confirm };

        /**
         * @brief Sets the entry to display and clears any previous deletion error.
         * @param entryName Display name of the selected entry.
         * @param description Optional details shown beneath the name.
         */
        void open(const std::string& entryName, const std::string& description = {});

        /** @brief Marks the deletion as failed so the next draw can show the error. */
        void showError();

        /**
         * @brief Draws the confirmation screen or renders a newly reported error.
         * @param tft Display used to render the screen.
         * @param fullRedraw Whether to repaint the entire screen.
         */
        void draw(ST7796S::MSP4021& tft, bool fullRedraw);

        /**
         * @brief Maps a touch position to a confirmation action.
         * @param x Horizontal touch coordinate in pixels.
         * @param y Vertical touch coordinate in pixels.
         * @return Action::Confirm on Delete, Action::Cancel on Cancel, or Action::None elsewhere.
         */
        Action handleTouch(int x, int y) const;
    };
}
