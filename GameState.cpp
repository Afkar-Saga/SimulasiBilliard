#include "GameState.hpp"

GameState::GameState() : activeIndex(0), winnerIndex(-1), ballInHand(false) {
    reset();
}

void GameState::reset() {
    players[0] = Player(1, "Pemain 1");
    players[1] = Player(2, "Pemain 2");
    activeIndex = 0;
    winnerIndex = -1;
    ballInHand = false;
    message = "Pemain 1 memulai permainan.";
}

Player& GameState::getPlayer(int index) {
    return players[index];
}

const Player& GameState::getPlayer(int index) const {
    return players[index];
}

Player& GameState::getActivePlayer() {
    return players[activeIndex];
}

const Player& GameState::getActivePlayer() const {
    return players[activeIndex];
}

Player& GameState::getOpponent() {
    return players[1 - activeIndex];
}

int GameState::getActiveIndex() const {
    return activeIndex;
}

void GameState::switchTurn() {
    activeIndex = 1 - activeIndex;
}

bool GameState::isBallInHand() const {
    return ballInHand;
}

void GameState::setBallInHand(bool value) {
    ballInHand = value;
}

bool GameState::isGameOver() const {
    return winnerIndex >= 0;
}

int GameState::getWinnerIndex() const {
    return winnerIndex;
}

void GameState::setWinner(int index) {
    winnerIndex = index;
}

const std::string& GameState::getMessage() const {
    return message;
}

void GameState::setMessage(const std::string& text) {
    message = text;
}
