#include "Table.hpp"
#include <cmath>

Table::Table(sf::Vector2f centerPosition, sf::Vector2f size) {
    tableShape.setSize(size);
    tableShape.setOrigin(size.x / 2.0f, size.y / 2.0f);
    tableShape.setPosition(centerPosition);
    tableShape.setFillColor(sf::Color(25, 112, 67));
    tableShape.setOutlineThickness(18.0f);
    tableShape.setOutlineColor(sf::Color(92, 53, 30));

    float left = centerPosition.x - size.x / 2.0f;
    float top = centerPosition.y - size.y / 2.0f;
    bounds = sf::FloatRect(left, top, size.x, size.y);

    playArea = bounds;
}

void Table::addPocket(const Pocket& pocket) {
    pockets.push_back(pocket);
}

void Table::addCushion(const Cushion& cushion) {
    cushions.push_back(cushion);
}

void Table::draw(sf::RenderWindow& window) {
    window.draw(tableShape);
    for (auto& cushion : cushions) {
        cushion.draw(window);
    }
    for (auto& pocket : pockets) {
        pocket.draw(window);
    }
}

bool Table::contains(sf::Vector2f position) const {
    return playArea.contains(position);
}

Pocket* Table::getPocketAt(sf::Vector2f position) {
    for (auto& pocket : pockets) {
        float dx = position.x - pocket.getPosition().x;
        float dy = position.y - pocket.getPosition().y;
        float distance = sqrt(dx * dx + dy * dy);
        if (distance <= pocket.getRadius()) {
            return &pocket;
        }
    }
    return nullptr;
}

sf::FloatRect Table::getPlayArea() const {
    return playArea;
}

const std::vector<Pocket>& Table::getPockets() const {
	return pockets;
}

const std::vector<Cushion>& Table::getCushions() const{
    return cushions;
}