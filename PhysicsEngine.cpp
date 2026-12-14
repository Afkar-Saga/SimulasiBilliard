#include "PhysicsEngine.hpp"
#include <cmath>
#include <algorithm>

PhysicsEngine::PhysicsEngine(float fric, float rest, float tStep) : friction(fric), restitution(rest), timeStep(tStep), cuePocketed(false), cueHitObjectBall(false), cueFirstHitType(BallType::Cue), chaosMode(false) {
	for (int i = 0; i < 2; ++i) {
		chaosCueShotPending[i] = false;
		chaosCueHitObjectBall[i] = false;
		chaosCuePocketed[i] = false;
		chaosCueFirstHitType[i] = BallType::Cue;
	}
}

void PhysicsEngine::setChaosMode(bool enabled) {
	chaosMode = enabled;
	for (int i = 0; i < 2; ++i) {
		chaosCueShotPending[i] = false;
		chaosCueHitObjectBall[i] = false;
		chaosCuePocketed[i] = false;
		chaosCueFirstHitType[i] = BallType::Cue;
	}
}

bool PhysicsEngine::isChaosMode() const {
	return chaosMode;
}

void PhysicsEngine::beginChaosShot(int playerId) {
	const int index = playerId - 1;
	if (index < 0 || index >= 2) {
		return;
	}
	chaosCueShotPending[index] = true;
	chaosCueHitObjectBall[index] = false;
	chaosCuePocketed[index] = false;
	chaosCueFirstHitType[index] = BallType::Cue;
}

void PhysicsEngine::endChaosShot(int playerId) {
	const int index = playerId - 1;
	if (index >= 0 && index < 2) {
		chaosCueShotPending[index] = false;
	}
}

bool PhysicsEngine::hasChaosCueHitObjectBall(int playerId) const {
	const int index = playerId - 1;
	return index >= 0 && index < 2 && chaosCueHitObjectBall[index];
}

bool PhysicsEngine::wasChaosCuePocketed(int playerId) const {
	const int index = playerId - 1;
	return index >= 0 && index < 2 && chaosCuePocketed[index];
}

BallType PhysicsEngine::getChaosCueFirstHitType(int playerId) const {
	const int index = playerId - 1;
	return index >= 0 && index < 2 ? chaosCueFirstHitType[index] : BallType::Cue;
}

bool PhysicsEngine::isSpawnClear(sf::Vector2f pos, const std::vector<Ball>& balls, std::size_t ignoreIndex) const {
    const float spawnRadius = balls[ignoreIndex].getRadius();
	for (std::size_t i = 0; i < balls.size(); i++) {
		if (i == ignoreIndex || !balls[i].getIsActive()) {
			continue;
		}
		sf::Vector2f delta = balls[i].getPosition() - pos;
		float minDistance = spawnRadius + balls[i].getRadius() + 2.0f;
		if (sqrt(delta.x * delta.x + delta.y * delta.y) < minDistance) {
			return false;
		}
	}
	return true;
}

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

		sf::Vector2f hitPoint = (a.getPosition() + b.getPosition()) * 0.5f; //Efek tumbukan bola dengan bola
		float impactSpeed = std::abs(velocityAlongNormal);
		if (impactSpeed > 15.0f) {
			collisionEvents.push_back({ hitPoint, impactSpeed, false });
		}

        if (velocityAlongNormal < 0.0f && (a.getType() == BallType::Cue) != (b.getType() == BallType::Cue)) {
            const Ball& cueBall = a.getType() == BallType::Cue ? a : b;
            const Ball& objectBall = a.getType() == BallType::Cue ? b : a;
            if (!chaosMode) {
                cueHitObjectBall = true;
                if (cueFirstHitType == BallType::Cue) {
                    cueFirstHitType = objectBall.getType();
                }
            }
			else {
				const int playerIndex = cueBall.getOwnerId() - 1;
				const sf::Vector2f cueVelocity = cueBall.getVelocity();
				if (playerIndex >= 0 && playerIndex < 2 && chaosCueShotPending[playerIndex] &&
					(cueVelocity.x * cueVelocity.x + cueVelocity.y * cueVelocity.y) > 0.01f &&
					!chaosCueHitObjectBall[playerIndex]) {
					chaosCueHitObjectBall[playerIndex] = true;
					chaosCueFirstHitType[playerIndex] = objectBall.getType();
				}
			}
        }

		if (chaosMode) {
			const sf::Vector2f speedA = a.getVelocity();
			const sf::Vector2f speedB = b.getVelocity();
			if (a.getType() == BallType::Cue && b.getType() != BallType::Cue &&
				speedA.x * speedA.x + speedA.y * speedA.y < 0.01f && b.getLastHitBy() != -1) {
				a.setLastHitBy(b.getLastHitBy());
			}
			else if (b.getType() == BallType::Cue && a.getType() != BallType::Cue &&
				speedB.x * speedB.x + speedB.y * speedB.y < 0.01f && a.getLastHitBy() != -1) {
				b.setLastHitBy(a.getLastHitBy());
			}
		}

		if (a.getLastHitBy() != -1 && b.getType() != BallType::Cue) {
			b.setLastHitBy(a.getLastHitBy());
		}
        else if (b.getLastHitBy() != -1 && a.getType() != BallType::Cue) {
			a.setLastHitBy(b.getLastHitBy());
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
				if (!chaosMode) {
					cuePocketed = true;
				}
                if (chaosMode) {
					int hitterId = ball.getLastHitBy();
					if (hitterId < 1 || hitterId > 2) {
						hitterId = ball.getOwnerId();
					}
					const int playerIndex = hitterId - 1;
					if (playerIndex >= 0 && playerIndex < 2) {
						chaosCuePocketed[playerIndex] = true;
					}
					chaosPocketEvents.push_back({ BallType::Cue, hitterId });
                    ball.startRespawnTimer(1.5f);
                }
			}
			else if (chaosMode) {
				ChaosPocketEvent event{ ball.getType(), ball.getLastHitBy() };
				chaosPocketEvents.push_back(event);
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
		sf::Vector2f velocityBefore = ball.getVelocity(); //Efek tumbukan bola dengan cushion
        cushion.resolveCollision(ball);
		sf::Vector2f velocityAfter = ball.getVelocity();

		sf::Vector2f deltaV = velocityAfter - velocityBefore;
		float impactSpeed = sqrt(deltaV.x * deltaV.x + deltaV.y * deltaV.y);

		if (impactSpeed > 15.0f) {
			collisionEvents.push_back({ ball.getPosition(), impactSpeed, true });
		}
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
            if (chaosMode && balls[i].getType() == BallType::Cue) {
				if (balls[i].updateRespawnTimer(dt) && isSpawnClear(balls[i].getStartPosition(), balls, i)) {
					balls[i].respawn();
				}
            }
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

const std::vector<CollisionEvent>& PhysicsEngine::getCollisionEvents() const {
	return collisionEvents;
}

const std::vector<ChaosPocketEvent>& PhysicsEngine::getChaosPocketEvents() const {
	return chaosPocketEvents;
}

void PhysicsEngine::clearCollisionEvents() {
	collisionEvents.clear();
}

void PhysicsEngine::clearChaosPocketEvents() {
	chaosPocketEvents.clear();
}

void PhysicsEngine::resetShotEvents() {
    cuePocketed = false;
    cueHitObjectBall = false;
    cueFirstHitType = BallType::Cue;
    pocketedBalls.clear();
	collisionEvents.clear();
	chaosPocketEvents.clear();
	for (int i = 0; i < 2; ++i) {
		chaosCueShotPending[i] = false;
		chaosCueHitObjectBall[i] = false;
		chaosCuePocketed[i] = false;
		chaosCueFirstHitType[i] = BallType::Cue;
	}
}
