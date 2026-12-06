#pragma once

#include <string>

namespace ST7796S { class MSP4021; }

namespace screens {
    /** @brief Renders the Mode 01 setup for player order, round count and equipment selection. */
    class GameSelection final {
        unsigned previousRounds = 0;
        unsigned previousPlayerCount = 0;
        unsigned previousPlayerSlot = 0;
        std::string previousPlayer;
        bool previousCanSelectPlayer = false;
        bool previousCanChangeCount = false;
        std::string previousWeapon;
        bool previousCanSelectWeapon = false;

    public:
        /** @brief Setup control selected on the touchscreen. */
        enum class Action { None, Back, FewerRounds, MoreRounds, FewerPlayers, MorePlayers,
                            PreviousPlayer, NextPlayer, PreviousWeapon, NextWeapon, Continue };

        /**
         * @brief Draws the setup and refreshes the controls whose values have changed.
         * @param tft Initialized display instance.
         * @param rounds Configured number of rounds.
         * @param playerCount Configured number of players.
         * @param playerSlot One-based position currently being assigned in the turn order.
         * @param player Display label for the current player or guest selection.
         * @param canSelectPlayer Whether to show player selection arrows.
         * @param canChangeCount Whether to show controls for changing the number of players.
         * @param weapon Selected catalogue label, or an empty string for no selection.
         * @param canSelectWeapon Whether to show equipment selection arrows.
         * @param fullRedraw Whether to repaint the entire screen.
         */
        void draw(ST7796S::MSP4021& tft, unsigned rounds, unsigned playerCount, unsigned playerSlot,
                  const std::string& player, bool canSelectPlayer, bool canChangeCount,
                  const std::string& weapon, bool canSelectWeapon, bool fullRedraw);
        /**
         * @brief Identifies the control at the given coordinates. The caller checks whether the action is available.
         * @param x Horizontal coordinate in pixels.
         * @param y Vertical coordinate in pixels.
         * @return The selected action, or Action::None outside the controls.
         */
        Action handleTouch(int x, int y) const;
    };
}
