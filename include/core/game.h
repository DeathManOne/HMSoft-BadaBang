#pragma once

#include <Arduino.h>
#include <map>
#include <vector>

/** @brief Stores target state and per-player attempt histories for game modes. */
class game {
    protected:
        std::map<int, bool> *_TARGETS;
        std::vector<std::vector<int>> *_PLAYERS_TARGETS;
        /**
         * @brief Updates the hit flag for a configured target.
         * @param number One-based target number.
         * @param touched New hit flag.
         */
        void changeTargetValue(int number, bool touched = false);
        /**
         * @brief Appends an attempt to an existing player history.
         * @param playerPosition Zero-based player index.
         * @param number Target number, or zero for a miss.
         */
        void addPlayerTarget(int playerPosition, int number);
        /** @brief Appends an empty player history. */
        void addPlayersTargets();
    public:
        /**
         * @brief Creates a game with target numbers starting at one.
         * @param countTargets Number of targets.
         */
        explicit game(int countTargets);
        /** @brief Releases the state owned by the game. */
        ~game();
        /**
         * @brief Initializes the first player history when needed.
         * @return Zero-based index of the last initialized history.
         */
        int getCurrentPlayerPosition();
        /**
         * @brief Counts recorded attempts for an existing player history.
         * @param playerPosition Zero-based player index.
         * @return Number of recorded entries.
         */
        int countPlayerTargets(int playerPosition) const;
        /** @return True when all configured targets have been marked as hit. */
        bool isOver() const;
        /**
         * @brief Records the target in the player history and marks it as hit.
         * @param playerPosition Zero-based index of an existing player history.
         * @param number One-based configured target number.
         */
        virtual void targetTouched(int playerPosition, int number);
};
