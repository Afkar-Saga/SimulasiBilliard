#pragma once

#include <SFML/Graphics.hpp>
#include <vector>

#include "Ball.hpp"
#include "CueController.hpp"
#include "GameState.hpp"
#include "InputHandler.hpp"
#include "PhysicsEngine.hpp"
#include "Table.hpp"
#include "TurnManager.hpp"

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
	GameState gameState;
	TurnManager turnManager;
	bool shotInProgress;

	void processEvents();
	void update(float deltaTime);
	void render();
	void setupMenuText();
	void setupTable();
	void setupBalls();
	void startGame();
	bool anyBallMoving() const;
	void finishShot();
	void beginPlacement();
	void handlePlacementEvent(const sf::Event& event);
	bool isValidCuePosition(sf::Vector2f position) const;
	void centerText(sf::Text& text, float centerX, float topY);
	void drawMenu();
	void drawGameScene();
	void drawBalls();
	void drawHUD();
	void drawPlacementIndicator();
	void drawGameOver();
	void drawPowerBar();
	void drawInstructions();
};
