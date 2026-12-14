#include "Ball.hpp"

Ball::Ball(sf::Vector2f startPos, float r, BallType t, int owner) : startPosition(startPos), position(startPos), radius(r), type(t), isActive(true), respawnTimer(0.0f), ownerId(owner), lastHitBy(owner) {
	shape.setPointCount(64); //Memperkecil jumlah segmen untuk membuat lingkaran lebih halus
	shape.setRadius(radius);
    shape.setOrigin(radius, radius);
    shape.setPosition(position);
}

void Ball::update(float dt) {
    if (!isActive) {
        return;
    }
    position += velocity * dt;
    shape.setPosition(position);
}

void Ball::applyImpulse(sf::Vector2f impulse) {
    velocity += impulse;
}

void Ball::stop() {
    velocity = sf::Vector2f(0.f, 0.f);
}

void Ball::draw(sf::RenderWindow& window) {
    if (isActive) {
        window.draw(shape);
    }
}

void Ball::setPocketed() {
    isActive = false;
    stop();
}

void Ball::respawn() {
	isActive = true;
	respawnTimer = 0.0f;
	lastHitBy = ownerId;
	stop();
	position = startPosition;
	shape.setPosition(position);
}

void Ball::respawnAt(sf::Vector2f pos) {
	isActive = true;
	respawnTimer = 0.0f;
	lastHitBy = ownerId;
	stop();
	position = pos;
	shape.setPosition(position);
}

void Ball::startRespawnTimer(float delay) {
	setPocketed();
	respawnTimer = delay;
}

bool Ball::updateRespawnTimer(float dt) {
	if (isActive) {
		return false;
	}
	if (respawnTimer > 0.0f) {
		respawnTimer -= dt;
	}
	if (respawnTimer <= 0.0f) {
		respawnTimer = 0.0f;
		return true;
	}
	return false;
}

void Ball::setOwnerId(int id) {
	ownerId = id;
	if (type == BallType::Cue) {
		lastHitBy = id;
	}
}

int Ball::getOwnerId() const {
	return ownerId;
}

void Ball::setLastHitBy(int playerId) {
	lastHitBy = playerId;
}

int Ball::getLastHitBy() const {
	return lastHitBy;
}

sf::Vector2f Ball::getStartPosition() const {
	return startPosition;
}

sf::Vector2f Ball::getPosition() const {
    return position;
}

void Ball::setPosition(sf::Vector2f pos) {
    position = pos;
    shape.setPosition(position);
}

sf::Vector2f Ball::getVelocity() const {
    return velocity;
}

void Ball::setVelocity(sf::Vector2f vel) {
    velocity = vel;
}

float Ball::getRadius() const {
    return radius;
}

bool Ball::getIsActive() const {
    return isActive;
}

bool Ball::isPocketed() const {
	return !isActive;
}

BallType Ball::getType() const {
    return type;
}
