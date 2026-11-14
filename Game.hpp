#pragma once

#include <SFML/Graphics.hpp>
#include <vector>
#include <cmath>
#include <iostream>

enum class AppState {
	MainMenu,
	Playing,
	Instructions
};

enum class BallType {
	Cue,
	Solid,
	Striped,
	EightBall
};
class Ball {
private:
	sf::Vector2f position;
	sf::Vector2f velocity;
	float radius;
	BallType type;
	bool isActive;
	sf::CircleShape shape;
public:
	Ball(sf::Vector2f startPosition, float r, BallType t) : position(startPosition), velocity(0.f, 0.f), radius(r), type(t), isActive(true) {
		shape.setRadius(radius);
		shape.setOrigin(radius, radius);
		shape.setPosition(position);

		if (t == BallType::Cue) {
			shape.setFillColor(sf::Color::White);
		}
		else if (t == BallType::Solid) {
			shape.setFillColor(sf::Color::Yellow);
		}
		else if (t == BallType::Striped) {
			shape.setFillColor(sf::Color::Blue);
		}
		else {
			shape.setFillColor(sf::Color::Black);
		}
	}

	void update(float dt) {
		if (!isActive) {
			return;
		}
		position += velocity * dt;
		shape.setPosition(position);
	}

	void applyImpulse(sf::Vector2f impulse) {
		velocity += impulse;
	}

	void stop() {
		velocity = sf::Vector2f(0.f, 0.f);
	}

	void draw(sf::RenderWindow& window) {
		if (isActive) {
			window.draw(shape);
		}
	}

	void setPocketed() {
		isActive = false;
		stop();
	}

	sf::Vector2f getPosition() const {
		return position;
	}

	void setPosition(sf::Vector2f pos) {
		position = pos;
		shape.setPosition(position);
	}

	sf::Vector2f getVelocity() const {
		return velocity;
	}

	void setVelocity(sf::Vector2f vel) {
		velocity = vel;
	}

	float getRadius() const {
		return radius;
	}

	bool getIsActive() const {
		return isActive;
	}

	BallType getType() const {
		return type;
	}
};

class Pocket {
private:
	sf::Vector2f position;
	float radius;
	sf::CircleShape shape;
public:
	Pocket(sf::Vector2f pos, float r) : position(pos), radius(r) {
		shape.setRadius(radius);
		shape.setOrigin(radius, radius);
		shape.setPosition(position);
		shape.setFillColor(sf::Color::Black);
	}

	bool contains(const Ball& ball) const {
		float dx = ball.getPosition().x - position.x;
		float dy = ball.getPosition().y - position.y;
		float distance = std::sqrt(dx * dx + dy * dy);
		return distance <= radius;
	}

	void capture(Ball& ball) {
		ball.setPocketed();
	}

	sf::Vector2f getPosition() const {
		return position;
	}

	float getRadius() const {
		return radius;
	}

	void draw(sf::RenderWindow& window) {
		window.draw(shape);
	}
};

class Table {
private:
	sf::FloatRect bounds;
	sf::FloatRect playArea;
	std::vector<Pocket> pockets;
	sf::RectangleShape tableShape;
public:
	Table(sf::Vector2f centerPosition, sf::Vector2f size) {
		tableShape.setSize(size);
		tableShape.setOrigin(size.x / 2.0f, size.y / 2.0f);
		tableShape.setPosition(centerPosition);
		tableShape.setFillColor(sf::Color(25, 112, 67));
		tableShape.setOutlineThickness(18.0f);
		tableShape.setOutlineColor(sf::Color(92, 53, 30));

		float left = centerPosition.x - size.x / 2.0f;
		float top = centerPosition.y - size.y / 2.0f;
		bounds = sf::FloatRect(left, top, size.x, size.y);

		float outline = 18.0f;
		playArea = sf::FloatRect(left + outline, top + outline, size.x - 2 * outline, size.y - 2 * outline);
	}

	void addPocket(const Pocket& pocket) {
		pockets.push_back(pocket);
	}

	void draw(sf::RenderWindow& window) {
		window.draw(tableShape);
		for (auto& pocket : pockets) {
			pocket.draw(window);
		}
	}

	bool contains(sf::Vector2f position) const {
		return playArea.contains(position);
	}

	Pocket* getPocketAt(sf::Vector2f position) {
		for (auto& pocket : pockets) {
			float dx = position.x - pocket.getPosition().x;
			float dy = position.y - pocket.getPosition().y;
			float distance = std::sqrt(dx * dx + dy * dy);
			if (distance <= pocket.getRadius()) {
				return &pocket;
			}
		}
		return nullptr;
	}

	sf::FloatRect getPlayArea() const {
		return playArea;
	}

	const std::vector<Pocket>& getPockets() const {
		return pockets;
	}
};

class PhysicsEngine {
private:
	float friction;
	float restitution;
	float timeStep;
public:
	PhysicsEngine(float fric, float rest, float tStep = 0.016f) : friction(fric), restitution(rest), timeStep(tStep) {}

	void applyFriction(Ball& ball, float dt) {
		sf::Vector2f vel = ball.getVelocity();
		float speed = std::sqrt(vel.x * vel.x + vel.y * vel.y);
		if (speed > 0.1f) {
			sf::Vector2f frictionForce = -friction * vel / speed;
			ball.setVelocity(vel + frictionForce * dt);
		}
		else {
			ball.stop();
		}
	}

	void resolveWallCollision(Ball& ball, const Table& table) {
		sf::FloatRect playArea = table.getPlayArea();
		sf::Vector2f pos = ball.getPosition();
		sf::Vector2f vel = ball.getVelocity();
		float r = ball.getRadius();
		if (pos.x - r < playArea.left) {
			pos.x = playArea.left + r;
			vel.x = std::abs(vel.x) * restitution;
		}
		else if (pos.x + r > playArea.left + playArea.width) {
			pos.x = playArea.left + playArea.width - r;
			vel.x = -std::abs(vel.x) * restitution;
		}

		if (pos.y - r < playArea.top) {
			pos.y = playArea.top + r;
			vel.y = std::abs(vel.y) * restitution;
		}
		else if (pos.y + r > playArea.top + playArea.height) {
			pos.y = playArea.top + playArea.height - r;
			vel.y = -std::abs(vel.y) * restitution;
		}

		ball.setPosition(pos);
		ball.setVelocity(vel);
	}

	void resolveBallCollision(Ball& a, Ball& b) {
		sf::Vector2f delta = a.getPosition() - b.getPosition();
		float distance = std::sqrt(delta.x * delta.x + delta.y * delta.y);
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

			float impulse = -(1 + restitution) * velocityAlongNormal / 2.f;
			sf::Vector2f impulseVector = impulse * normal;

			a.setVelocity(a.getVelocity() + impulseVector);
			b.setVelocity(b.getVelocity() - impulseVector);
		}
	}

	void update(std::vector<Ball>& balls, const Table& table, float dt) {
		for (size_t i = 0; i < balls.size(); i++) {
			if (!balls[i].getIsActive()) {
				continue;
			}
			applyFriction(balls[i], dt);
			balls[i].update(dt);
			resolveWallCollision(balls[i], table);
			for (size_t j = i + 1; j < balls.size(); j++) {
				if (balls[j].getIsActive()) {
					resolveBallCollision(balls[i], balls[j]);
				}
			}
		}
	}
};

class Game {
public:
	Game();
	~Game();
	void run();
private:
	sf::RenderWindow window;
	AppState currentState;
	sf::Font font;
	bool fontLoaded;

	sf::Text titleText;
	sf::Text groupText;
	sf::Text startText;
	sf::Text instructionsText;
	sf::Text exitText;
	sf::Text backText;
	sf::Text helpTitleText;

	Table* table;
	std::vector<Ball> balls;
	PhysicsEngine* physicsEngine;

	void initGameObjects();
	void processEvents();
	void update(float deltaTime);
	void render();
	void setupMenuText();
	void centerText(sf::Text& text, float centerX, float topY);
	void drawMenu();
	void drawGameScene();
	void drawInstructions();
};