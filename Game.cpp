#include "Game.hpp"
#include <string>
#include <iostream>

namespace {
	const sf::Color Background(255, 255, 255);
	const sf::Color TextColor(15, 15, 15);

	bool loadSystemFont(sf::Font& font) {
		return font.loadFromFile("C:/Windows/Fonts/arial.ttf") ||
			font.loadFromFile("C:/Windows/Fonts/segoeui.ttf");
	}

	bool contains(const sf::FloatRect& bounds, const sf::Vector2f& point) {
		return bounds.contains(point.x, point.y);
	}
}

Game::Game() : window(sf::VideoMode(1280, 720), "SimulasiBilliard"), currentState(AppState::MainMenu), fontLoaded(loadSystemFont(font)), table(nullptr), physicsEngine(nullptr) {
	window.setVerticalSyncEnabled(true);
	setupMenuText();
	initGameObjects();
}

Game::~Game() {
	delete table;
	delete physicsEngine;
}

void Game::initGameObjects() {
	table = new Table(sf::Vector2f(640.0f, 360.0f), sf::Vector2f(1040.0f, 500.0f));

	table->addPocket(Pocket(sf::Vector2f(120.f, 110.f), 30.f));
	table->addPocket(Pocket(sf::Vector2f(640.f, 110.f), 30.f));
	table->addPocket(Pocket(sf::Vector2f(1160.f, 110.f), 30.f));
	table->addPocket(Pocket(sf::Vector2f(120.f, 610.f), 30.f));
	table->addPocket(Pocket(sf::Vector2f(640.f, 610.f), 30.f));
	table->addPocket(Pocket(sf::Vector2f(1160.f, 610.f), 30.f));

	balls.clear();
	balls.push_back(Ball(sf::Vector2f(300.f, 360.f), 15.f, BallType::Cue));
	balls.push_back(Ball(sf::Vector2f(800.f, 360.f), 15.f, BallType::Solid));

	physicsEngine = new PhysicsEngine(0.98f, 0.8f); //test gesekan = 0.98, pantulan = 0.8
}

void Game::run() {
	sf::Clock clock;

	while (window.isOpen()) {
		float deltaTime = clock.restart().asSeconds();
		if (deltaTime > 0.05f) {
			deltaTime = 0.05f;
		}

		processEvents();
		update(deltaTime);
		render();
	}
}

void Game::setupMenuText() {
	if (!fontLoaded) {
		return;
	}

	titleText.setFont(font);
	titleText.setString("SimulasiBilliard");
	titleText.setCharacterSize(76);
	titleText.setFillColor(TextColor);
	centerText(titleText, 640.0f, 92.0f);

	groupText.setFont(font);
	groupText.setString("Kelompok 3");
	groupText.setCharacterSize(38);
	groupText.setFillColor(TextColor);
	centerText(groupText, 640.0f, 194.0f);

	startText.setFont(font);
	startText.setString("Mulai");
	startText.setCharacterSize(42);
	startText.setFillColor(TextColor);
	centerText(startText, 640.0f, 337.0f);

	instructionsText.setFont(font);
	instructionsText.setString("Petunjuk");
	instructionsText.setCharacterSize(42);
	instructionsText.setFillColor(TextColor);
	centerText(instructionsText, 640.0f, 420.0f);

	exitText.setFont(font);
	exitText.setString("Keluar");
	exitText.setCharacterSize(42);
	exitText.setFillColor(TextColor);
	centerText(exitText, 640.0f, 503.0f);

	helpTitleText.setFont(font);
	helpTitleText.setString("Petunjuk");
	helpTitleText.setCharacterSize(48);
	helpTitleText.setFillColor(TextColor);
	centerText(helpTitleText, 640.0f, 150.0f);

	backText.setFont(font);
	backText.setString("Kembali");
	backText.setCharacterSize(36);
	backText.setFillColor(TextColor);
	centerText(backText, 640.0f, 540.0f);
}

void Game::centerText(sf::Text& text, float centerX, float topY) {
	const sf::FloatRect bounds = text.getLocalBounds();
	text.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top);
	text.setPosition(centerX, topY);
}

void Game::processEvents() {
	sf::Event event;
	while (window.pollEvent(event)) {
		if (event.type == sf::Event::Closed) {
			window.close();
		}

		if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape) {
			if (currentState == AppState::Playing || currentState == AppState::Instructions) {
				currentState = AppState::MainMenu;
			}
			else {
				window.close();
			}
		}

		if (event.type == sf::Event::MouseButtonPressed &&
			event.mouseButton.button == sf::Mouse::Left && fontLoaded) {
			const sf::Vector2f mousePosition = window.mapPixelToCoords(
				sf::Vector2i(event.mouseButton.x, event.mouseButton.y));

			if (currentState == AppState::MainMenu) {
				if (contains(startText.getGlobalBounds(), mousePosition)) {
					currentState = AppState::Playing;
					if (!balls.empty()) {
						balls[0].applyImpulse(sf::Vector2f(600.f, 15.f));
					}
				}
				else if (contains(instructionsText.getGlobalBounds(), mousePosition)) {
					currentState = AppState::Instructions;
				}
				else if (contains(exitText.getGlobalBounds(), mousePosition)) {
					window.close();
				}
			}
			else if (currentState == AppState::Instructions &&
				contains(backText.getGlobalBounds(), mousePosition)) {
				currentState = AppState::MainMenu;
			}
		}
	}
}

void Game::update(float deltaTime) {
	if (currentState == AppState::Playing && table && physicsEngine) {
		physicsEngine->update(balls, *table, deltaTime);

		for (auto& ball : balls) {
			if (!ball.getIsActive()) {
				continue;
			}
			for (const auto& pocket : table->getPockets()) {
				if (pocket.contains(ball)) {
					const_cast<Pocket&>(pocket).capture(ball);
					std::cout << "Bola masuk pocket\n";
				}
			}
		}
	}
}

void Game::drawMenu() {
	if (!fontLoaded) {
		return;
	}

	const sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
	startText.setFillColor(contains(startText.getGlobalBounds(), mouse) ? sf::Color(90, 90, 90) : TextColor);
	instructionsText.setFillColor(contains(instructionsText.getGlobalBounds(), mouse) ? sf::Color(90, 90, 90) : TextColor);
	exitText.setFillColor(contains(exitText.getGlobalBounds(), mouse) ? sf::Color(90, 90, 90) : TextColor);

	window.draw(titleText);
	window.draw(groupText);
	window.draw(startText);
	window.draw(instructionsText);
	window.draw(exitText);
}

void Game::drawGameScene() {
	if (table) {
		table->draw(window);
	}
	for (auto& ball : balls) {
		ball.draw(window);
	}
}

void Game::drawInstructions() {
	if (!fontLoaded) {
		return;
	}

	sf::Text message;
	message.setFont(font);
	message.setString("Meja billiard akan ditampilkan di layar permainan.");
	message.setCharacterSize(26);
	message.setFillColor(TextColor);
	centerText(message, 640.0f, 300.0f);

	const sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
	backText.setFillColor(contains(backText.getGlobalBounds(), mouse) ? sf::Color(90, 90, 90) : TextColor);

	window.draw(helpTitleText);
	window.draw(message);
	window.draw(backText);
}

void Game::render() {
	window.clear(Background);

	if (currentState == AppState::MainMenu) {
		drawMenu();
	}
	else if (currentState == AppState::Playing) {
		drawGameScene();
	}
	else if (currentState == AppState::Instructions) {
		drawInstructions();
	}

	window.display();
}