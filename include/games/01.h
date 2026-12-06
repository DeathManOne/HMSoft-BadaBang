#pragma once

#include "core/game.h"

/** @brief Game mode that records each configured target once per turn. */
class gameMode01 : public game {
    private:
        const int _GAME_MODE = 1;
    public:
        /** @copydoc game::game */
        gameMode01(int countTargets, std::vector<std::string> playersUsername, const char *weaponName, int weaponMaxShoots)
            : game(countTargets, playersUsername, weaponName, weaponMaxShoots) {};
        /** @return Mode identifier 1. */
        int getGameMode() const override;
        /** @copydoc game::getWinner */
        int getWinner() const override;
        /**
         * @brief Records a hit when the target exists and has not already been marked.
         * @param playerPosition Zero-based index of an existing player history.
         * @param number One-based target number.
         */
        void targetTouched(int playerPosition, int number) override;
};
