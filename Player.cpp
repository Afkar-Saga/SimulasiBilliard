#include "Player.hpp"

const int Player::GroupSize;

Player::Player() : id(0), name(""), group(BallGroup::None), pocketedCount(0) {
}

Player::Player(int playerId, const std::string& playerName)
    : id(playerId), name(playerName), group(BallGroup::None), pocketedCount(0) {
}

void Player::reset() {
    group = BallGroup::None;
    pocketedCount = 0;
}

void Player::setGroup(BallGroup newGroup) {
    group = newGroup;
}

void Player::addPocketed() {
    if (pocketedCount < GroupSize) {
        ++pocketedCount;
    }
}

int Player::getId() const {
    return id;
}

const std::string& Player::getName() const {
    return name;
}

BallGroup Player::getGroup() const {
    return group;
}

bool Player::hasGroup() const {
    return group != BallGroup::None;
}

int Player::getPocketedCount() const {
    return pocketedCount;
}

int Player::getRemainingCount() const {
    return GroupSize - pocketedCount;
}

bool Player::hasClearedGroup() const {
    return hasGroup() && pocketedCount >= GroupSize;
}
