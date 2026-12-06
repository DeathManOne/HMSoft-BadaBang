#include "games/01.h"

int gameMode01::getGameMode() const {
    return this->_GAME_MODE;
}

int gameMode01::getWinner() const {
    return game::getWinner();
}

void gameMode01::targetTouched(int playerPosition, int number) {
    const auto target = this->_TARGETS->find(number);
    if (target == this->_TARGETS->end() || target->second) {
        return;
    }
    game::targetTouched(playerPosition, number);
}
