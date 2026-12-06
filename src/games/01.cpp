#include "games/01.h"

void gameMode01::targetTouched(int playerPosition, int number) {
    const auto target = this->_TARGETS->find(number);
    if (target == this->_TARGETS->end() || target->second) {
        return;
    }
    game::targetTouched(playerPosition, number);
}
