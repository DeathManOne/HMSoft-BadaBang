#include "core/game.h"

game::game(int countTargets) {
    this->_TARGETS = new std::map<int, bool>();
    for (int c = 0; c < countTargets; c++)
        { this->_TARGETS->insert({c + 1, false}); }

    this->_PLAYERS_TARGETS = new std::vector<std::vector<int>>();
}

game::~game() {
    delete this->_TARGETS;

    delete this->_PLAYERS_TARGETS;
}

void game::changeTargetValue(int number, bool touched) {
    this->_TARGETS->at(number) = touched;
}

void game::addPlayerTarget(int playerPosition, int number) {
    this->_PLAYERS_TARGETS->at(playerPosition).push_back(number);
}

void game::addPlayersTargets() {
    this->_PLAYERS_TARGETS->push_back({});
}

int game::getCurrentPlayerPosition() {
    int currentPlayer = this->_PLAYERS_TARGETS->size() ;
    if (currentPlayer <= 0) {
        this->addPlayersTargets();
        currentPlayer++;
    }
    return --currentPlayer;
}

int game::countPlayerTargets(int playerPosition) const {
    return this->_PLAYERS_TARGETS->at(playerPosition).size();
}

bool game::isOver() const {
    bool isOver = true;
    for (auto target = this->_TARGETS->begin(); target != this->_TARGETS->end(); ++target)
        { isOver &= target->second; }
    return isOver;
}

void game::targetTouched(int playerPosition, int number) {
    this->addPlayerTarget(playerPosition, number);
    this->changeTargetValue(number, true);
}
