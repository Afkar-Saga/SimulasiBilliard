#pragma once

#include <SFML/Graphics.hpp>
#include <string>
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

enum class GameMode {
	Classic,
	ChaosNoTurn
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
	sf::Text chaosText;
	sf::Text backText;
	sf::Text helpTitleText;

	Table table;
	PhysicsEngine physics;
	std::vector<Ball> balls;
	CueController cueController;
	InputHandler inputHandler;
	CueController playerTwoCueController;
	InputHandler playerTwoInputHandler;
	GameState gameState;
	TurnManager turnManager;
	GameMode gameMode;
	bool shotInProgress;
	float chaosFoulCooldowns[2];
	bool chaosShotPending[2];
	bool chaosPlayerLocked[2];
	bool chaosFoulCommitted[2];
	bool chaosScoredThisShot[2];

	void processEvents();
	void update(float deltaTime);
	void render();
	void setupMenuText();
	void setupTable();
	void setupBalls();
	void startGame(GameMode mode = GameMode::Classic);
	bool anyBallMoving() const;
	void finishShot();
	void finishChaosPlayerShot(int playerIndex);
	void processChaosPocketEvents();
	void commitChaosFoul(int playerIndex, const std::string& reason);
	bool isChaosWrongFirstContact(int playerIndex) const;
	void handleChaosInput(const sf::Event& event);
	Ball* getChaosCueBall(int playerId);
	bool canChaosPlayerShoot(int playerIndex) const;
	void beginPlacement();
	void handlePlacementEvent(const sf::Event& event);
	bool isValidCuePosition(sf::Vector2f position) const;
	void centerText(sf::Text& text, float centerX, float topY);
	void drawMenu();
	void drawGameScene();
	void drawBalls();
	void drawHUD();
	void drawChaosHUD();
	void drawChaosPowerBars();
	void drawPlacementIndicator();
	void drawGameOver();
	void drawPowerBar();
	void drawInstructions();
};
