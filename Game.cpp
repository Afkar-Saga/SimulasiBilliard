#include "Game.hpp"

Game::Game() : window(sf::VideoMode(1280, 720), "Simulasi Billiard"), currentState(AppState::MainMenu) {
	window.setVerticalSyncEnabled(true);
}

void Game::run() {
	sf::Clock clock;

	while (window.isOpen()) {
		float deltaTime = clock.restart().asSeconds();
		if (deltaTime > 0.05f) {
			deltaTime = 0.05f; // Batasi deltaTime untuk menghindari lonjakan
		}
		processEvents();
		update(deltaTime);
		render();
	}
}

void Game::processEvents() {
	sf::Event event;

	while (window.pollEvent(event)) {
		if (event.type == sf::Event::Closed) {
			window.close();
		}

		if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape) {
			window.close();
		}
	}
}

void Game::update(float deltaTime) {
	
}

void Game::render() {
	window.clear(sf::Color(24, 28, 36));
	window.display();
}