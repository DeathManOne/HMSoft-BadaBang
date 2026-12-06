#pragma once

#include "services/storage.h"

namespace ST7796S { class MSP4021; }

namespace screens {
    /** @brief Renders the paginated player roster and its management controls. */
    class Players final {
        unsigned previousPlayersRevision = 0;
        std::size_t playersPage = 0;
        std::size_t previousPage = 0;
        bool previousDeleting = false;

        void drawEntries(ST7796S::MSP4021& tft, services::storage::Status storageStatus) const;

    public:
        /** @brief Navigation result or request concerning the selected player. */
        enum class Action { None, Home, PlayersPageChanged, AddPlayer, PlayerStats, RemovePlayer };
        /** @return The zero-based roster index captured for Action::PlayerStats or Action::RemovePlayer. */
        std::size_t selectedPlayerIndex() const { return playerIndex; }

        /**
         * @brief Draws the roster and updates rows or controls when their state changes.
         * @param tft Initialized display instance.
         * @param storageStatus Current SD card and roster status.
         * @param fullRedraw Whether to repaint the entire screen.
         */
        void draw(ST7796S::MSP4021& tft, services::storage::Status storageStatus, bool fullRedraw);
        /**
         * @brief Handles pagination, removal mode and player selection.
         * @param x Horizontal coordinate in pixels.
         * @param y Vertical coordinate in pixels.
         * @return The selected action, or Action::None when no enabled control was pressed.
         */
        Action handleTouch(int x, int y);
        /** @brief Selects the page that contains the active player with the highest ID. */
        void showNewestPlayer();

    private:
        std::size_t playerIndex = 0;
        bool deleting = false;
    };
}
