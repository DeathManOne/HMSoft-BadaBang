#pragma once

#include "core/game.h"

/** @brief Game mode that records each configured target once per turn. */
class gameMode01 : public game {
    public:
        using game::game;
        /**
         * @brief Records a hit when the target exists and has not already been marked.
         * @param playerPosition Zero-based index of an existing player history.
         * @param number One-based target number.
         */
        void targetTouched(int playerPosition, int number) override;
};
