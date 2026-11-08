#pragma once

#include <SFML/Graphics.hpp>

enum class AppState {
	MainMenu,
	Playing,
	Paused,
	Result
};

class Game {
public:
	Game();
	void run();

private:
	sf::RenderWindow window;
	AppState currentState;

	void processEvents();
	void update(float deltaTime);
	void render();
};