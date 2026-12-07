#ifndef TABLE_HPP
#define TABLE_HPP

#include <SFML/Graphics.hpp>
#include <cstddef>
#include <vector>
#include "Pocket.hpp"
#include "Cushion.hpp"

class RoundedRectangleShape : public sf::Shape {
public:
    RoundedRectangleShape(sf::Vector2f size, float cornerRadius, std::size_t cornerSegments = 8);

    void setSize(sf::Vector2f size);
    std::size_t getPointCount() const override;
    sf::Vector2f getPoint(std::size_t index) const override;

private:
    sf::Vector2f size;
    float cornerRadius;
    std::size_t cornerSegments;
};

class Table {
private:
    sf::FloatRect bounds;
    sf::FloatRect playArea;
    std::vector<Pocket> pockets;
    std::vector<Cushion> cushions;
    RoundedRectangleShape tableShape;
public:
    Table(sf::Vector2f centerPosition, sf::Vector2f size);
    void addPocket(const Pocket& pocket);
    void addCushion(const Cushion& cushion);
    void draw(sf::RenderWindow& window);
    bool contains(sf::Vector2f position) const;
    Pocket* getPocketAt(sf::Vector2f position);
    sf::FloatRect getPlayArea() const;
	const std::vector<Pocket>& getPockets() const;
    const std::vector<Cushion>& getCushions() const;
};

#endif
