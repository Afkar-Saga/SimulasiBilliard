#ifndef CUE_CONTROLLER_HPP
#define CUE_CONTROLLER_HPP

#include <SFML/Graphics.hpp>
#include "Ball.hpp"

enum class CueState {
    Aiming,  
    Charging  
};

class CueController {
private:
    CueState state;
    float power;  
    float angle;  
public:
    CueController();

    void update(float dt);

    void aimAtPoint(sf::Vector2f from, sf::Vector2f target);

    void rotateAim(float deltaRadians);

    void beginCharge();
    void cancelCharge();

    bool release(Ball& cueBall);

    void reset();

    void draw(sf::RenderWindow& window, const Ball& cueBall) const;

    CueState getState() const;
    bool isCharging() const;
    float getPower() const;
    float getAimAngle() const;
    sf::Vector2f getAimDirection() const;
};

#endif
