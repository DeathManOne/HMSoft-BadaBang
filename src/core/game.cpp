#include "core/game.h"

game::game(int countTargets, std::vector<std::string> playersUsername, const char *weaponName, int weaponMaxShoots) {
    this->_TARGETS = new std::map<int, bool>();
    for (int c = 0; c < countTargets; c++)
        { this->_TARGETS->insert({c + 1, false}); }

    this->_PLAYERS = new std::vector<std::string>(playersUsername);
    this->_PLAYERS_TARGETS = new std::vector<std::vector<int>>();

    this->_WEAPON_NAME = new std::string(weaponName);
    this->_WEAPON_MAX_SHOOTS = new int(weaponMaxShoots);
}

game::~game() {
    delete this->_TARGETS;

    delete this->_PLAYERS;
    delete this->_PLAYERS_TARGETS;

    delete this->_WEAPON_NAME;
    delete this->_WEAPON_MAX_SHOOTS;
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

void game::resetTargets() {
    for (auto target = this->_TARGETS->begin(); target != this->_TARGETS->end(); ++target)
        { this->changeTargetValue(target->first); }
    this->setWeaponLastShoot();
    this->addPlayersTargets();
}

int game::getCurrentPlayerPosition() {
    int currentPlayer = this->_PLAYERS_TARGETS->size() ;
    if (currentPlayer <= 0) {
        this->addPlayersTargets();
        currentPlayer++;
    }
    return --currentPlayer;
}

std::string game::getCurrentPlayerUsername(int position) const {
    return this->_PLAYERS->at(position);
}

std::vector<int> game::getPlayerTargets(int playerPosition) const {
    return this->_PLAYERS_TARGETS->at(playerPosition);
}

int game::countPlayerTargets(int playerPosition) const {
    return this->_PLAYERS_TARGETS->at(playerPosition).size();
}

std::string game::getNextPlayerUsername(int currentPlayerPosition) const {
    return this->_PLAYERS->at(currentPlayerPosition);
}

int game::countPlayers() const {
    return this->_PLAYERS->size();
}

std::vector<std::string> game::getPlayersUsernames() const {
    return *this->_PLAYERS;
}

std::vector<std::vector<int>> game::getPlayersTargets() const {
    return *this->_PLAYERS_TARGETS;
}

std::string game::getWeaponName() const {
    return *this->_WEAPON_NAME;
}

int game::getWeaponMaxShoots () const {
    return *this->_WEAPON_MAX_SHOOTS;
}

void game::setWeaponLastShoot(bool lastShoot) {
    this->_WEAPON_LAST_SHOOT = lastShoot;
}

bool game::getWeaponLastShoot() const {
    return this->_WEAPON_LAST_SHOOT;
}

bool game::isOver() const {
    bool isOver = true;
    for (auto target = this->_TARGETS->begin(); target != this->_TARGETS->end(); ++target)
        { isOver &= target->second; }
    return isOver;
}

bool game::isWinner(int playerPosition) const {
    return playerPosition == this->getWinner();
}

void game::targetMissed(int playerPosition) {
    this->_PLAYERS_TARGETS->at(playerPosition).push_back(0);
}

int game::getGameMode() const {
    return this->_GAME_MODE;
}

int game::getWinner() const {
    int cp = this->countPlayers();
    int winnerPosition = cp;
    int winnerTargetsTouched = this->getWeaponMaxShoots();

    for (int playerPosition = 0; playerPosition < cp; playerPosition++) {
        int currentPlayerTargetsTouched = this->getPlayerTargets(playerPosition).size();
        if (currentPlayerTargetsTouched < winnerTargetsTouched) {
            winnerPosition = playerPosition;
            winnerTargetsTouched = currentPlayerTargetsTouched;
        } else if (currentPlayerTargetsTouched == winnerTargetsTouched)
            { winnerPosition = cp; }
    }
    return winnerPosition;
}

void game::targetTouched(int playerPosition, int number) {
    this->addPlayerTarget(playerPosition, number);
    this->changeTargetValue(number, true);
}
