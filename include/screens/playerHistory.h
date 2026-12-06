#pragma once

#include "database/games.h"
#include "database/players.h"

namespace ST7796S { class MSP4021; }

namespace screens {
    /** @brief Displays a registered player's archived passages and interval details. */
    class PlayerHistory final {
        std::string name;
        std::vector<database::games::ArchivedPassage> entries;
        std::size_t page = 0;
        bool available = false;
        uint64_t playerId = 0;
        bool showingPassage = false;
        bool passageAvailable = false;
        bool pageDirty = false;
        std::size_t selectedPassage = 0;
        std::size_t intervalPage = 0;
        services::gameplay::PassageResult intervals{};

    public:
        /** @brief Navigation result for the list or passage detail view. */
        enum class Action { None, Back, PageChanged, ViewChanged };
        /**
         * @brief Loads the player's archive list and opens its first page.
         * @param player Registered player whose ID is used to look up passages.
         */
        void open(const database::players::Player& player);
        /**
         * @brief Draws the active view or refreshes its changed page.
         * @param tft Initialized display instance.
         * @param fullRedraw Whether to repaint the entire screen, including after a view change.
         */
        void draw(ST7796S::MSP4021& tft, bool fullRedraw);
        /**
         * @brief Handles pagination and loads interval details when a passage is selected.
         * @param x Horizontal coordinate in pixels.
         * @param y Vertical coordinate in pixels.
         * @return The navigation action, or Action::None when no enabled control was pressed.
         */
        Action handleTouch(int x, int y);
    };
}
