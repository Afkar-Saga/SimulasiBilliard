#ifndef BALL_HPP
#define BALL_HPP

#include <SFML/Graphics.hpp>

enum class BallType {
    Cue, 
    Solid, 
    Striped, 
    EightBall
};

class Ball {
private:
	sf::Vector2f startPosition;
    sf::Vector2f position;
    sf::Vector2f velocity;
    float radius;
    BallType type;
    bool isActive;
    sf::CircleShape shape;
public:
    Ball(sf::Vector2f startPos, float r, BallType t);
    void update(float dt);
    void applyImpulse(sf::Vector2f impulse);
    void stop();
    void draw(sf::RenderWindow& window);
    void setPocketed();
    void respawn();
    void respawnAt(sf::Vector2f pos);

    sf::Vector2f getPosition() const;
    void setPosition(sf::Vector2f pos);
    sf::Vector2f getVelocity() const;
    void setVelocity(sf::Vector2f vel);
    float getRadius() const;
    bool getIsActive() const;
	bool isPocketed() const;
    BallType getType() const;
};

#endif