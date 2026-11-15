#include "Ball.hpp"

Ball::Ball(sf::Vector2f startPosition, float r, BallType t) : position(startPosition), radius(r), type(t), isActive(true) {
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

BallType Ball::getType() const {
    return type;
}