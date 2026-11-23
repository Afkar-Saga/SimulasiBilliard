#pragma once
#include <SFML/Graphics.hpp>
#include <array>
#include "Ball.hpp"

class Cushion {
private:
	sf::ConvexShape cushionShape;
	std::array<sf::Vector2f, 4> points;
	float restitution;
public:
	Cushion(const std::array<sf::Vector2f, 4>& vertices, float rest);
	void resolveCollision(Ball& ball) const;
	void draw(sf::RenderWindow& window) const;
};