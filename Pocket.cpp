#include "Pocket.hpp"
#include <cmath>

Pocket::Pocket(sf::Vector2f pos, float r) : position(pos), radius(r) {
    shape.setPointCount(64);
    shape.setRadius(radius);
    shape.setOrigin(radius, radius);
    shape.setPosition(position);
    shape.setFillColor(sf::Color::Black);
}

bool Pocket::contains(const Ball& ball) const {
    float dx = ball.getPosition().x - position.x;
    float dy = ball.getPosition().y - position.y;
    float distance = sqrt(dx * dx + dy * dy);
    return distance <= radius;
}

void Pocket::capture(Ball& ball) {
    ball.setPocketed();
}

sf::Vector2f Pocket::getPosition() const {
    return position;
}

float Pocket::getRadius() const {
    return radius;
}

void Pocket::draw(sf::RenderWindow& window) {
    window.draw(shape);
}