#include "PhysicsEngine.hpp"
#include <cmath>
#include <algorithm>

PhysicsEngine::PhysicsEngine(float fric, float rest, float tStep) : friction(fric), restitution(rest), timeStep(tStep), cuePocketed(false), cueHitObjectBall(false), cueFirstHitType(BallType::Cue) {}

void PhysicsEngine::applyFriction(Ball& ball, float dt) {
    sf::Vector2f vel = ball.getVelocity();
    float speed = sqrt(vel.x * vel.x + vel.y * vel.y);

    if (speed > 0.1f && speed > friction * dt) {
        sf::Vector2f frictionForce = -friction * vel / speed;
        ball.setVelocity(vel + frictionForce * dt);
    }
    else {
        ball.stop();
    }
}

void PhysicsEngine::resolveWallCollision(Ball& ball, const Table& table) {
    sf::FloatRect playArea = table.getPlayArea();
    sf::Vector2f pos = ball.getPosition();
    sf::Vector2f vel = ball.getVelocity();
    float r = ball.getRadius();

    if (pos.x - r <= playArea.left) {
        pos.x = playArea.left + r;
        vel.x = abs(vel.x) * restitution;
    }
    else if (pos.x + r >= playArea.left + playArea.width) {
        pos.x = playArea.left + playArea.width - r;
        vel.x = -abs(vel.x) * restitution;
    }

    if (pos.y - r <= playArea.top) {
        pos.y = playArea.top + r;
        vel.y = abs(vel.y) * restitution;
    }
    else if (pos.y + r >= playArea.top + playArea.height) {
        pos.y = playArea.top + playArea.height - r;
        vel.y = -abs(vel.y) * restitution;
    }

    ball.setPosition(pos);
    ball.setVelocity(vel);
}

void PhysicsEngine::resolveBallCollision(Ball& a, Ball& b) {
    sf::Vector2f delta = a.getPosition() - b.getPosition();
    float distance = sqrt(delta.x * delta.x + delta.y * delta.y);
    float minDistance = a.getRadius() + b.getRadius();

    if (distance < minDistance && distance > 0.f) {
        float overlap = minDistance - distance;
        sf::Vector2f normal = delta / distance;
        a.setPosition(a.getPosition() + normal * (overlap * 0.5f));
        b.setPosition(b.getPosition() - normal * (overlap * 0.5f));

        sf::Vector2f relativeVelocity = a.getVelocity() - b.getVelocity();
        float velocityAlongNormal = relativeVelocity.x * normal.x + relativeVelocity.y * normal.y;

        if (velocityAlongNormal > 0) {
            return;
        }

        if (velocityAlongNormal < 0.0f && (a.getType() == BallType::Cue) != (b.getType() == BallType::Cue)) {
            cueHitObjectBall = true;
            if (cueFirstHitType == BallType::Cue) {
                cueFirstHitType = a.getType() == BallType::Cue ? b.getType() : a.getType();
            }
        }

        float impulse = -(1 + restitution) * velocityAlongNormal;
        impulse /= 2.f;
        sf::Vector2f impulseVector = impulse * normal;
        a.setVelocity(a.getVelocity() + impulseVector);
        b.setVelocity(b.getVelocity() - impulseVector);
    }
}

void PhysicsEngine::resolvePocketCollision(Ball& ball, const Table& table) {
	for (const auto& pocket : table.getPockets()) {
        if (pocket.contains(ball)) {
            ball.setPocketed();
            pocketedBalls.push_back(ball.getType());
			if (ball.getType() == BallType::Cue) {
				cuePocketed = true;
			}
			break;
        }
	}
}

void PhysicsEngine::resolveCushionCollision(Ball& ball, const Table& table) {
    if (!ball.getIsActive()) {
        return;
    }
    const auto& cushions = table.getCushions();
    for (const auto& cushion : cushions) {
        cushion.resolveCollision(ball);
    }
}

bool PhysicsEngine::areBallsStopped(const std::vector<Ball>& balls) const {
	for (const auto& ball : balls) {
		if (ball.getIsActive()) {
			sf::Vector2f vel = ball.getVelocity();
			if (std::abs(vel.x) > 0.1f || std::abs(vel.y) > 0.1f) {
				return false;
			}
		}
	}
	return true;
}

bool PhysicsEngine::IsCuePocketed() const {
	return cuePocketed;
}

void PhysicsEngine::resetCuePocketed() {
	cuePocketed = false;
}

void PhysicsEngine::update(std::vector<Ball>& balls, const Table& table, float dt) {
    for (size_t i = 0; i < balls.size(); i++) {
        if (!balls[i].getIsActive()) {
            continue;
        }
        applyFriction(balls[i], dt);
        balls[i].update(dt);

		resolvePocketCollision(balls[i], table);
		if (!balls[i].getIsActive()) {
			continue;
		}

        resolveCushionCollision(balls[i], table);

        for (size_t j = i + 1; j < balls.size(); j++) {
            if (balls[j].getIsActive()) {
                resolveBallCollision(balls[i], balls[j]);
            }
        }
    }
}

bool PhysicsEngine::HasCueHitObjectBall() const {
    return cueHitObjectBall;
}

BallType PhysicsEngine::GetCueFirstHitType() const {
    return cueFirstHitType;
}

const std::vector<BallType>& PhysicsEngine::getPocketedBalls() const {
    return pocketedBalls;
}

void PhysicsEngine::resetShotEvents() {
    cuePocketed = false;
    cueHitObjectBall = false;
    cueFirstHitType = BallType::Cue;
    pocketedBalls.clear();
}
