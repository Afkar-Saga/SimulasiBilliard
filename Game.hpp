#pragma once

#include <SFML/Graphics.hpp>
#include <vector>

#include "Ball.hpp"
#include "CueController.hpp"
#include "InputHandler.hpp"
#include "PhysicsEngine.hpp"
#include "Table.hpp"

enum class AppState {
	MainMenu,
	Playing,
	Instructions
};

class Game {
public:
	Game();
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

	Table table;
	PhysicsEngine physics;
	std::vector<Ball> balls; 
	CueController cueController;
	InputHandler inputHandler;

	void processEvents();
	void update(float deltaTime);
	void render();
	void setupMenuText();
	void setupTable();
	void startGame();
	bool anyBallMoving() const;
	void centerText(sf::Text& text, float centerX, float topY);
	void drawMenu();
	void drawGameScene();
	void drawPowerBar();
	void drawInstructions();
};
