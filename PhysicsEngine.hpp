#ifndef PHYSICS_ENGINE_HPP
#define PHYSICS_ENGINE_HPP

#include <vector>
#include "Ball.hpp"
#include "Table.hpp"
#include "Cushion.hpp"

class PhysicsEngine {
private:
    float friction;
    float restitution;
    float timeStep;
	bool cuePocketed;
    bool cueHitObjectBall;
    BallType cueFirstHitType;
    std::vector<BallType> pocketedBalls;
public:
    PhysicsEngine(float fric, float rest, float tStep = 0.016f);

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
    void resetShotEvents();
    void update(std::vector<Ball>& balls, const Table& table, float dt);
};

#endif
