#pragma once

#include <Arduino.h>
#include <map>
#include <vector>

/** @brief Stores target state and per-player attempt histories for game modes. */
class game {
    private:
        const int _GAME_MODE = 0;
        std::vector<std::string> *_PLAYERS;
        std::string *_WEAPON_NAME;
        int *_WEAPON_MAX_SHOOTS;
        bool _WEAPON_LAST_SHOOT = false;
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
         * @param playersUsername Player names in turn order.
         * @param weaponName Null-terminated equipment name stored with the game.
         * @param weaponMaxShoots Configured attempt limit.
         */
        game(int countTargets, std::vector<std::string> playersUsername, const char *weaponName, int weaponMaxShoots);
        /** @brief Releases the state owned by the game. */
        ~game();
        /** @brief Clears target flags and the last-attempt flag, then opens an empty history. */
        void resetTargets();
        /**
         * @brief Initializes the first player history when needed.
         * @return Zero-based index of the last initialized history.
         */
        int getCurrentPlayerPosition();
        /**
         * @brief Looks up a player name by position.
         * @param position Zero-based player index.
         * @return Player name.
         */
        std::string getCurrentPlayerUsername(int position) const;
        /**
         * @brief Returns a copy of an existing player history.
         * @param playerPosition Zero-based player index.
         * @return Attempt history in recorded order, with zero representing a miss.
         */
        std::vector<int> getPlayerTargets(int playerPosition) const;
        /**
         * @brief Counts recorded attempts for an existing player history.
         * @param playerPosition Zero-based player index.
         * @return Number of recorded entries.
         */
        int countPlayerTargets(int playerPosition) const;
        /**
         * @brief Looks up the player name at the supplied position.
         * @param currentPlayerPosition Zero-based index to look up.
         * @return Player name at that index.
         */
        std::string getNextPlayerUsername(int currentPlayerPosition) const;
        /** @return Number of configured players. */
        int countPlayers() const;
        /** @return Copy of the player names in turn order. */
        std::vector<std::string> getPlayersUsernames() const;
        /** @return Copy of initialized player histories in turn order. */
        std::vector<std::vector<int>> getPlayersTargets() const;
        /** @return The equipment name stored with the game. */
        std::string getWeaponName() const;
        /** @return Configured attempt limit. */
        int getWeaponMaxShoots () const;
        /**
         * @brief Changes the last-attempt flag.
         * @param lastShoot New flag value.
         */
        void setWeaponLastShoot(bool lastShoot = false);
        /** @return The last-attempt flag. */
        bool getWeaponLastShoot() const;
        /** @return True when all configured targets have been marked as hit. */
        bool isOver() const;
        /**
         * @brief Tests a player index against the result of getWinner().
         * @param playerPosition Zero-based player index.
         * @return True if the index matches the winner.
         */
        bool isWinner(int playerPosition) const;
        /**
         * @brief Records a miss as a zero entry in an existing history.
         * @param playerPosition Zero-based player index.
         */
        void targetMissed(int playerPosition);
        /** @return Numeric game mode identifier. */
        virtual int getGameMode() const;
        /**
         * @brief Finds the unique player with the shortest history below the configured attempt limit.
         * @pre A history has been initialized for every player.
         * @return Zero-based winning player index, or countPlayers() when no winner is found.
         */
        virtual int getWinner() const;
        /**
         * @brief Records the target in the player history and marks it as hit.
         * @param playerPosition Zero-based index of an existing player history.
         * @param number One-based configured target number.
         */
        virtual void targetTouched(int playerPosition, int number);
};
