#ifndef TURN_MANAGER_HPP
#define TURN_MANAGER_HPP

#include <vector>
#include "Ball.hpp"
#include "GameState.hpp"

struct ShotResult {
    std::vector<BallType> pocketed;  
    bool cuePocketed;           
    bool cueHitObjectBall;     

    ShotResult() : cuePocketed(false), cueHitObjectBall(false) {}
};

class TurnManager {
private:
    GameState& gameState;
public:
    explicit TurnManager(GameState& state);

    void evaluateShot(const ShotResult& result);
};

#endif
