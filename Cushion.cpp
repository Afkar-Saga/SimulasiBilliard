#include "Cushion.hpp"
#include <algorithm>
#include <cmath>

namespace {
    sf::Vector2f closestPointOnSegment(sf::Vector2f a, sf::Vector2f b, sf::Vector2f p) {
        sf::Vector2f ab = b - a;
        float lengthSq = ab.x * ab.x + ab.y * ab.y;
        if (lengthSq == 0.0f) {
            return a;
        }
        float t = ((p.x - a.x) * ab.x + (p.y - a.y) * ab.y) / lengthSq;
        t = std::max(0.0f, std::min(1.0f, t));
        return a + ab * t;
    }
}

Cushion::Cushion(const std::array<sf::Vector2f, 4>& vertices, float restitution) : points(vertices), restitution(restitution) {
    cushionShape.setPointCount(4);
    for (std::size_t i = 0; i < 4; ++i) {
        cushionShape.setPoint(i, points[i]);
    }

    cushionShape.setFillColor(sf::Color(22, 118, 66));
    cushionShape.setOutlineThickness(1.5f);
    cushionShape.setOutlineColor(sf::Color(14, 82, 45));
}

void Cushion::resolveCollision(Ball& ball) const {
    if (!ball.getIsActive()) {
        return;
    }

    sf::Vector2f center = ball.getPosition();
    float radius = ball.getRadius();

    sf::Vector2f bestClosest = points[0];
    float minDistSq = 1e9f;

    for (std::size_t i = 0; i < 4; ++i) {
        sf::Vector2f a = points[i];
        sf::Vector2f b = points[(i + 1) % 4];
        sf::Vector2f closest = closestPointOnSegment(a, b, center);

        float dx = center.x - closest.x;
        float dy = center.y - closest.y;
        float distSq = dx * dx + dy * dy;

        if (distSq < minDistSq) {
            minDistSq = distSq;
            bestClosest = closest;
        }
    }

    if (minDistSq < radius * radius) {
        float dist = std::sqrt(minDistSq);
        sf::Vector2f normal;

        if (dist > 0.0001f) {
            normal = { (center.x - bestClosest.x) / dist, (center.y - bestClosest.y) / dist };
        }
        else {
            normal = { 0.0f, -1.0f };
        }

        float overlap = radius - dist;
        ball.setPosition(center + normal * overlap);

        sf::Vector2f vel = ball.getVelocity();
        float vn = vel.x * normal.x + vel.y * normal.y;
        if (vn < 0.0f) {
            sf::Vector2f reflectedVel = vel - (1.0f + restitution) * vn * normal;
            ball.setVelocity(reflectedVel);
        }
    }
}

void Cushion::draw(sf::RenderWindow& window) const {
    auto shadow = cushionShape; 
    shadow.move(2.5f, 2.5f);
    shadow.setFillColor(sf::Color(0, 0, 0, 50));
    shadow.setOutlineThickness(0.0f);
    window.draw(shadow);

    window.draw(cushionShape);
}