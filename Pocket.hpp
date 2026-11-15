#ifndef POCKET_HPP
#define POCKET_HPP

#include <SFML/Graphics.hpp>
#include "Ball.hpp"

class Pocket {
private:
    sf::Vector2f position;
    float radius;
    sf::CircleShape shape;
public:
    Pocket(sf::Vector2f pos, float r);
    bool contains(const Ball& ball) const;
    void capture(Ball& ball);
    sf::Vector2f getPosition() const;
    float getRadius() const;
    void draw(sf::RenderWindow& window);
};

#endif