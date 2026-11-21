#ifndef TABLE_HPP
#define TABLE_HPP

#include <SFML/Graphics.hpp>
#include <vector>
#include "Pocket.hpp"

class Table {
private:
    sf::FloatRect bounds;
    sf::FloatRect playArea;
    std::vector<Pocket> pockets;
    sf::RectangleShape tableShape;
public:
    Table(sf::Vector2f centerPosition, sf::Vector2f size);
    void addPocket(const Pocket& pocket);
    void draw(sf::RenderWindow& window);
    bool contains(sf::Vector2f position) const;
    Pocket* getPocketAt(sf::Vector2f position);
    sf::FloatRect getPlayArea() const;
	const std::vector<Pocket>& getPockets() const;
};

#endif