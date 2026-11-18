#include "CueController.hpp"
#include <cmath>

namespace {
    const float PI = 3.14159265f;

    const float MaxShotSpeed = 1500.0f;
    const float ChargeTime = 1.5f;      
    const float MinPower = 0.05f;       

    const float AimGuideLength = 260.0f;
    const float CueLength = 380.0f;
    const float CueThickness = 7.0f;
    const float CueGap = 6.0f;         
    const float CueMaxPullBack = 90.0f; 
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

void CueController::draw(sf::RenderWindow& window, const Ball& cueBall) const {
    const sf::Vector2f direction = getAimDirection();
    const sf::Vector2f ballPosition = cueBall.getPosition();
    const float radius = cueBall.getRadius();

    const sf::Vector2f guideStart = ballPosition + direction * (radius + 2.0f);
    const sf::Vector2f guideEnd = guideStart + direction * AimGuideLength;
    const sf::Vertex guide[] = {
        sf::Vertex(guideStart, sf::Color(255, 255, 255, 170)),
        sf::Vertex(guideEnd, sf::Color(255, 255, 255, 0))
    };
    window.draw(guide, 2, sf::Lines);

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
