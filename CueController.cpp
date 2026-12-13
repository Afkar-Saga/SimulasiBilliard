#include "CueController.hpp"
#include <cmath>

namespace {
    const float PI = 3.14159265f;

    const float MaxShotSpeed = 1500.0f;
    const float ChargeTime = 1.5f;      
    const float MinPower = 0.05f;       

    const float AimGuideLength = 900.0f;    // panjang total lintasan (piksel)
    const int MaxGuideBounces = 2;          // jumlah pantulan bantalan yang ditampilkan
    const float GuideStep = 1.0f;           // jarak tiap langkah simulasi (piksel)
    const float DeflectionLength = 120.0f;  // panjang garis arah setelah tumbukan bola
    const float CueLength = 380.0f;
    const float CueThickness = 7.0f;
    const float CueGap = 6.0f;         
    const float CueMaxPullBack = 90.0f; 

    float dot(sf::Vector2f a, sf::Vector2f b) {
        return a.x * b.x + a.y * b.y;
    }

    float length(sf::Vector2f v) {
        return std::sqrt(dot(v, v));
    }

    sf::Vector2f normalized(sf::Vector2f v) {
        const float size = length(v);
        return size > 0.0001f ? v / size : sf::Vector2f(0.0f, 0.0f);
    }

    void drawLine(sf::RenderWindow& window, sf::Vector2f from, sf::Vector2f to, sf::Color color) {
        sf::Color faded = color;
        faded.a = 60;
        const sf::Vertex line[] = { sf::Vertex(from, color), sf::Vertex(to, faded) };
        window.draw(line, 2, sf::Lines);
    }
}

CueController::CueController() : state(CueState::Aiming), power(0.0f), angle(3.14159f) {
}

void CueController::update(float dt) {
    if (state != CueState::Charging) {
        return;
    }

    power += dt / ChargeTime;
    if (power > 1.0f) {
        power = 1.0f;
    }
}

void CueController::aimAtPoint(sf::Vector2f from, sf::Vector2f target) {
    const sf::Vector2f delta = target - from;

    if (delta.x * delta.x + delta.y * delta.y < 1.0f) {
        return;
    }

    angle = std::atan2(delta.y, delta.x);
}

void CueController::rotateAim(float deltaRadians) {
    angle += deltaRadians;
}

void CueController::beginCharge() {
    if (state != CueState::Aiming) {
        return;
    }

    state = CueState::Charging;
    power = 0.0f;
}

void CueController::cancelCharge() {
    state = CueState::Aiming;
    power = 0.0f;
}

bool CueController::release(Ball& cueBall) {
    if (state != CueState::Charging) {
        return false;
    }

    const float shotPower = power;
    cancelCharge();

    if (shotPower < MinPower) {
        return false;
    }

    cueBall.applyImpulse(getAimDirection() * (shotPower * MaxShotSpeed));
    return true;
}

void CueController::reset() {
    state = CueState::Aiming;
    power = 0.0f;
    angle = 3.14159f;
}

// Lintasan diprediksi dengan menggerakkan bola bayangan sedikit demi sedikit.
// Pantulannya memakai Cushion::resolveCollision, sama seperti fisika permainan.
void CueController::drawAimGuide(sf::RenderWindow& window, const Ball& cueBall,
    const std::vector<Ball>& balls, const Table& table, float restitution) const {
    const float radius = cueBall.getRadius();

    Ball probe(cueBall.getPosition(), radius, BallType::Cue);
    probe.setVelocity(getAimDirection());  // panjang 1, jadi update(x) = maju x piksel

    sf::VertexArray path(sf::Lines);
    std::vector<sf::Vector2f> bouncePoints;
    const Ball* hitBall = nullptr;
    int bounces = 0;

    for (float travelled = 0.0f; travelled < AimGuideLength && !hitBall; travelled += GuideStep) {
        const sf::Vector2f previous = probe.getPosition();
        probe.update(GuideStep);

        bool pocketed = false;
        for (const Pocket& pocket : table.getPockets()) {
            pocketed = pocketed || pocket.contains(probe);
        }

        const sf::Vector2f velocityBefore = probe.getVelocity();
        if (!pocketed) {
            for (const Cushion& cushion : table.getCushions()) {
                cushion.resolveCollision(probe);
            }
        }

        // Bagian yang tertutup cue ball tidak digambar
        if (travelled > radius + 2.0f) {
            const sf::Uint8 alpha = static_cast<sf::Uint8>(200.0f - 130.0f * travelled / AimGuideLength);
            path.append(sf::Vertex(previous, sf::Color(255, 255, 255, alpha)));
            path.append(sf::Vertex(probe.getPosition(), sf::Color(255, 255, 255, alpha)));
        }

        if (pocketed) {
            break;
        }

        if (probe.getVelocity() != velocityBefore) {
            if (++bounces > MaxGuideBounces) {
                break;
            }
            bouncePoints.push_back(probe.getPosition());
            probe.setVelocity(normalized(probe.getVelocity()));
        }

        for (const Ball& ball : balls) {
            if (ball.getType() == BallType::Cue || !ball.getIsActive()) {
                continue;
            }

            const sf::Vector2f delta = ball.getPosition() - probe.getPosition();
            if (length(delta) < radius + ball.getRadius() && dot(probe.getVelocity(), delta) > 0.0f) {
                hitBall = &ball;
                break;
            }
        }
    }

    window.draw(path);

    for (const sf::Vector2f& point : bouncePoints) {
        sf::CircleShape marker(3.0f);
        marker.setOrigin(3.0f, 3.0f);
        marker.setPosition(point);
        marker.setFillColor(sf::Color(255, 255, 255, 200));
        window.draw(marker);
    }

    if (!hitBall) {
        return;
    }

    // Posisi cue ball saat menyentuh bola sasaran
    sf::CircleShape ghost(radius, 32);
    ghost.setOrigin(radius, radius);
    ghost.setPosition(probe.getPosition());
    ghost.setFillColor(sf::Color::Transparent);
    ghost.setOutlineThickness(1.0f);
    ghost.setOutlineColor(sf::Color(255, 255, 255, 170));
    window.draw(ghost);

    // Pembagian kecepatan sama dengan PhysicsEngine::resolveBallCollision
    const sf::Vector2f incoming = probe.getVelocity();
    const sf::Vector2f normal = normalized(hitBall->getPosition() - probe.getPosition());
    const sf::Vector2f objectVelocity = normal * ((1.0f + restitution) * 0.5f * dot(incoming, normal));
    const sf::Vector2f cueVelocity = incoming - objectVelocity;

    const sf::Vector2f objectStart = hitBall->getPosition() + normal * hitBall->getRadius();
    drawLine(window, objectStart, objectStart + objectVelocity * DeflectionLength,
        sf::Color(255, 220, 60, 230));
    drawLine(window, probe.getPosition(), probe.getPosition() + cueVelocity * DeflectionLength,
        sf::Color(120, 210, 255, 230));
}

void CueController::draw(sf::RenderWindow& window, const Ball& cueBall,
    const std::vector<Ball>& balls, const Table& table, float restitution) const {
    const sf::Vector2f direction = getAimDirection();
    const sf::Vector2f ballPosition = cueBall.getPosition();
    const float radius = cueBall.getRadius();

    drawAimGuide(window, cueBall, balls, table, restitution);

    const float pullBack = power * CueMaxPullBack;
    sf::RectangleShape stick(sf::Vector2f(CueLength, CueThickness));
    stick.setOrigin(CueLength, CueThickness / 2.0f); 
    stick.setPosition(ballPosition - direction * (radius + CueGap + pullBack));
    stick.setRotation(angle * 180.0f / PI);
    stick.setFillColor(sf::Color(222, 184, 135));
    stick.setOutlineThickness(1.0f);
    stick.setOutlineColor(sf::Color(92, 53, 30));
    window.draw(stick);
}

CueState CueController::getState() const {
    return state;
}

bool CueController::isCharging() const {
    return state == CueState::Charging;
}

float CueController::getPower() const {
    return power;
}

float CueController::getAimAngle() const {
    return angle;
}

sf::Vector2f CueController::getAimDirection() const {
    return sf::Vector2f(std::cos(angle), std::sin(angle));
}
