#ifndef PHYSICS_ENGINE_HPP
#define PHYSICS_ENGINE_HPP

#include <vector>
#include "Ball.hpp"
#include "Table.hpp"
#include "Cushion.hpp"

struct ChaosPocketEvent {
	BallType ballType;
	int playerId;
};

class PhysicsEngine {
private:
    float friction;
    float restitution;
    float timeStep;
	bool cuePocketed;
    bool cueHitObjectBall;
    BallType cueFirstHitType;
    std::vector<BallType> pocketedBalls;
    bool chaosMode;
	std::vector<ChaosPocketEvent> chaosPocketEvents;
    bool isSpawnClear(sf::Vector2f pos, const std::vector<Ball>& balls, std::size_t ignoreIndex) const;
public:
    PhysicsEngine(float fric, float rest, float tStep = 0.016f);

	void setChaosMode(bool enabled);
	bool isChaosMode() const;

    void applyFriction(Ball& ball, float dt);
    void resolveWallCollision(Ball& ball, const Table& table);
    void resolveBallCollision(Ball& a, Ball& b);
	void resolvePocketCollision(Ball& ball, const Table& table);
    void resolveCushionCollision(Ball& ball, const Table& table);
	bool areBallsStopped(const std::vector<Ball>& balls) const;
    bool IsCuePocketed() const;
	void resetCuePocketed();
    bool HasCueHitObjectBall() const;
    BallType GetCueFirstHitType() const;
    const std::vector<BallType>& getPocketedBalls() const;
	const std::vector<ChaosPocketEvent>& getChaosPocketEvents() const;
	void clearChaosPocketEvents();
    void resetShotEvents();
    void update(std::vector<Ball>& balls, const Table& table, float dt);
};

#endif
