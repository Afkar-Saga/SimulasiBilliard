#ifndef PHYSICS_ENGINE_HPP
#define PHYSICS_ENGINE_HPP

#include <vector>
#include "Ball.hpp"
#include "Table.hpp"

class PhysicsEngine {
private:
    float friction;
    float restitution;
    float timeStep;
public:
    PhysicsEngine(float fric, float rest, float tStep = 0.016f);

    void applyFriction(Ball& ball, float dt);
    void resolveWallCollision(Ball& ball, const Table& table);
    void resolveBallCollision(Ball& a, Ball& b);
    void update(std::vector<Ball>& balls, const Table& table, float dt);
};

#endif