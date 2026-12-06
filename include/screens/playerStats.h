#pragma once

#include "database/games.h"
#include "database/players.h"

namespace ST7796S { class MSP4021; }

namespace screens {
    /** @brief Displays a player's saved round count and archived timing statistics. */
    class PlayerStats final {
        std::string name;
        uint64_t rounds = 0;
        database::games::PlayerStats stats;
        bool historyAvailable = false;

    public:
        /**
         * @brief Loads the player details and looks up their archived timings.
         * @param player Registered player whose statistics will be displayed.
         */
        void open(const database::players::Player& player);
        /**
         * @brief Draws the player details, round count and archive summary.
         * @param tft Initialized display instance.
         */
        void draw(ST7796S::MSP4021& tft) const;
        /**
         * @param x Horizontal coordinate in pixels.
         * @param y Vertical coordinate in pixels.
         * @return True when the coordinates fall inside Back.
         */
        bool wantsBack(int x, int y) const;
        /**
         * @param x Horizontal coordinate in pixels.
         * @param y Vertical coordinate in pixels.
         * @return True when the coordinates fall inside Edit.
         */
        bool wantsEdit(int x, int y) const;
        /**
         * @param x Horizontal coordinate in pixels.
         * @param y Vertical coordinate in pixels.
         * @return True when the coordinates fall inside History.
         */
        bool wantsHistory(int x, int y) const;
    };
}
