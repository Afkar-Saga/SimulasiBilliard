#include "Table.hpp"
#include <algorithm>
#include <cmath>

RoundedRectangleShape::RoundedRectangleShape(sf::Vector2f shapeSize, float radius, std::size_t segments)
    : size(shapeSize), cornerRadius(radius), cornerSegments(std::max<std::size_t>(1, segments)) {
    update();
}

void RoundedRectangleShape::setSize(sf::Vector2f shapeSize) {
    size = shapeSize;
    update();
}

std::size_t RoundedRectangleShape::getPointCount() const {
    return 4 * (cornerSegments + 1);
}

sf::Vector2f RoundedRectangleShape::getPoint(std::size_t index) const {
    const std::size_t pointsPerCorner = cornerSegments + 1;
    const std::size_t corner = index / pointsPerCorner;
    const std::size_t point = index % pointsPerCorner;
    const float radius = std::min(cornerRadius, std::min(size.x, size.y) / 2.0f);
    const float angle = (-90.0f + static_cast<float>(corner) * 90.0f +
        90.0f * static_cast<float>(point) / static_cast<float>(cornerSegments)) * 3.14159265f / 180.0f;

    sf::Vector2f center;
    switch (corner) {
    case 0: center = sf::Vector2f(size.x - radius, radius); break;
    case 1: center = sf::Vector2f(size.x - radius, size.y - radius); break;
    case 2: center = sf::Vector2f(radius, size.y - radius); break;
    default: center = sf::Vector2f(radius, radius); break;
    }

    return sf::Vector2f(center.x + std::cos(angle) * radius, center.y + std::sin(angle) * radius);
}

Table::Table(sf::Vector2f centerPosition, sf::Vector2f size)
    : tableShape(size, 20.0f) {
    tableShape.setFillColor(sf::Color(25, 112, 67));
    tableShape.setOutlineThickness(32.0f);
    tableShape.setOutlineColor(sf::Color(92, 53, 30));
    tableShape.setOrigin(size.x / 2.0f, size.y / 2.0f);
    tableShape.setPosition(centerPosition);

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
    for (auto& pocket : pockets) {
        pocket.draw(window);
    }
    for (auto& cushion : cushions) {
        cushion.draw(window);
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
