#pragma once

#include <SFML/Graphics.hpp>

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

	void processEvents();
	void update(float deltaTime);
	void render();
	void setupMenuText();
	void centerText(sf::Text& text, float centerX, float topY);
	void drawMenu();
	void drawGameScene();
	void drawInstructions();
};
