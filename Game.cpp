#include "Game.hpp"
#include "Cushion.hpp"
#include <cmath>
#include <string>

namespace {
	const sf::Color Background(255, 255, 255);
	const sf::Color TextColor(15, 15, 15);

	const sf::Vector2f TableCenter(640.0f, 360.0f);
	const sf::Vector2f TableSize(1040.0f, 500.0f);
	const float PocketRadius = 22.0f;

	const float BallRadius = 12.0f;
	const float CueBallStartRatio = 0.75f; 

	const float Friction = 220.0f;        
	const float Restitution = 0.85f;     
	const float PhysicsStep = 1.0f / 240.0f; 

	const float PowerBarWidth = 400.0f;
	const float PowerBarHeight = 18.0f;

	bool loadSystemFont(sf::Font& font) {
		return font.loadFromFile("C:/Windows/Fonts/arial.ttf") ||
			font.loadFromFile("C:/Windows/Fonts/segoeui.ttf");
	}

	bool contains(const sf::FloatRect& bounds, const sf::Vector2f& point) {
		return bounds.contains(point.x, point.y);
	}
}

Game::Game()
	: window(sf::VideoMode(1280, 720), "SimulasiBilliard"),
	currentState(AppState::MainMenu),
	fontLoaded(loadSystemFont(font)),
	table(TableCenter, TableSize),
	physics(Friction, Restitution),
	inputHandler(cueController) {
	window.setVerticalSyncEnabled(true);
	window.setKeyRepeatEnabled(false);
	setupMenuText();
	setupTable();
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

void Game::setupTable() {
	const sf::FloatRect area = table.getPlayArea();
	const float left = area.left;
	const float right = area.left + area.width;
	const float top = area.top;
	const float bottom = area.top + area.height;
	const float midX = area.left + area.width / 2.0f;

	table.addPocket(Pocket(sf::Vector2f(left, top), PocketRadius));
	table.addPocket(Pocket(sf::Vector2f(right, top), PocketRadius));
	table.addPocket(Pocket(sf::Vector2f(left, bottom), PocketRadius));
	table.addPocket(Pocket(sf::Vector2f(right, bottom), PocketRadius));
	table.addPocket(Pocket(sf::Vector2f(midX, top), PocketRadius));
	table.addPocket(Pocket(sf::Vector2f(midX, bottom), PocketRadius));

	const float t = 14.0f;
	const float bevel = 10.0f;
	const float cornerGap = PocketRadius * 1.2f;
	const float middleGap = PocketRadius * 1.1f;

	table.addCushion(Cushion({
		sf::Vector2f(left + cornerGap, top), 
		sf::Vector2f(midX - middleGap, top), 
		sf::Vector2f(midX - middleGap - bevel * 0.6f, top + t), 
		sf::Vector2f(left + cornerGap + bevel, top + t)}, Restitution));
	table.addCushion(Cushion({
		sf::Vector2f(midX + middleGap, top), 
		sf::Vector2f(right - cornerGap, top),
		sf::Vector2f(right - cornerGap - bevel, top + t), 
		sf::Vector2f(midX + middleGap + bevel * 0.6f, top + t)}, Restitution));
	table.addCushion(Cushion({
		sf::Vector2f(left + cornerGap + bevel, bottom - t), 
		sf::Vector2f(midX - middleGap - bevel * 0.6f, bottom - t),
		sf::Vector2f(midX - middleGap, bottom), 
		sf::Vector2f(left + cornerGap, bottom)}, Restitution));
	table.addCushion(Cushion({
		sf::Vector2f(midX + middleGap + bevel * 0.6f, bottom - t), 
		sf::Vector2f(right - cornerGap - bevel, bottom - t),
		sf::Vector2f(right - cornerGap, bottom), 
		sf::Vector2f(midX + middleGap, bottom)}, Restitution));
	table.addCushion(Cushion({
		sf::Vector2f(left, top + cornerGap), 
		sf::Vector2f(left + t, top + cornerGap + bevel),
		sf::Vector2f(left + t, bottom - cornerGap - bevel), 
		sf::Vector2f(left, bottom - cornerGap)}, Restitution));
	table.addCushion(Cushion({
		sf::Vector2f(right - t, top + cornerGap + bevel), 
		sf::Vector2f(right, top + cornerGap),
		sf::Vector2f(right, bottom - cornerGap), 
		sf::Vector2f(right - t, bottom - cornerGap - bevel)}, Restitution));

}

void Game::startGame() {
	const sf::FloatRect area = table.getPlayArea();

	balls.clear();
	balls.push_back(Ball(
		sf::Vector2f(area.left + area.width * CueBallStartRatio, area.top + area.height / 2.0f),
		BallRadius,
		BallType::Cue));

	cueController.reset();
	currentState = AppState::Playing;
}

bool Game::anyBallMoving() const {
	for (std::size_t i = 0; i < balls.size(); ++i) {
		if (!balls[i].getIsActive()) {
			continue;
		}

		const sf::Vector2f velocity = balls[i].getVelocity();
		if (velocity.x != 0.0f || velocity.y != 0.0f) {
			return true;
		}
	}
	return false;
}

void Game::centerText(sf::Text& text, float centerX, float topY) {
	const sf::FloatRect bounds = text.getLocalBounds();
	text.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top);
	text.setPosition(centerX, topY);
}

void Game::processEvents() {
	sf::Event event;
	while (window.pollEvent(event)) {
		const bool wasPlaying = (currentState == AppState::Playing);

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
					startGame();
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

		if (wasPlaying && currentState == AppState::Playing && !balls.empty()) {
			const bool canShoot = balls[0].getIsActive() && !anyBallMoving();
			inputHandler.handleCueEvent(event, window, balls[0], canShoot);
		}
	}
}

void Game::update(float deltaTime) {
	if (currentState != AppState::Playing || balls.empty()) {
		return;
	}

	const int steps = static_cast<int>(std::ceil(deltaTime / PhysicsStep));
	if (steps > 0) {
		const float step = deltaTime / static_cast<float>(steps);
		for (int i = 0; i < steps; ++i) {
			physics.update(balls, table, step);
		}
	}

	if (!anyBallMoving()) {
		inputHandler.updateKeyboardAim(deltaTime, window);
		cueController.update(deltaTime);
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
	table.draw(window);

	for (std::size_t i = 0; i < balls.size(); ++i) {
		balls[i].draw(window);
	}

	if (!balls.empty() && balls[0].getIsActive() && !anyBallMoving()) {
		cueController.draw(window, balls[0]);
	}

	drawPowerBar();
}

void Game::drawPowerBar() {
	const float power = cueController.getPower();
	const float barX = 640.0f - PowerBarWidth / 2.0f;
	const float barY = 664.0f;

	sf::RectangleShape back(sf::Vector2f(PowerBarWidth, PowerBarHeight));
	back.setPosition(barX, barY);
	back.setFillColor(sf::Color(230, 230, 230));
	back.setOutlineThickness(2.0f);
	back.setOutlineColor(sf::Color(60, 60, 60));
	window.draw(back);

	if (power > 0.0f) {
		sf::RectangleShape fill(sf::Vector2f(PowerBarWidth * power, PowerBarHeight));
		fill.setPosition(barX, barY);
		fill.setFillColor(sf::Color(
			static_cast<sf::Uint8>(60.0f + 195.0f * power),
			static_cast<sf::Uint8>(190.0f - 130.0f * power),
			60));
		window.draw(fill);
	}

	if (!fontLoaded) {
		return;
	}

	sf::Text label;
	label.setFont(font);
	if (anyBallMoving()) {
		label.setString("...");
	}
	else {
		label.setString("Kekuatan: " + std::to_string(static_cast<int>(power * 100.0f + 0.5f)) + "%");
	}
	label.setCharacterSize(20);
	label.setFillColor(TextColor);
	centerText(label, 640.0f, 634.0f);
	window.draw(label);
}

void Game::drawInstructions() {
	if (!fontLoaded) {
		return;
	}

	sf::Text aimHint;
	aimHint.setFont(font);
	aimHint.setString("Bidik: gerakkan mouse, atau tekan A/D atau panah kiri/kanan (tahan Shift = lebih halus)");
	aimHint.setCharacterSize(26);
	aimHint.setFillColor(TextColor);
	centerText(aimHint, 640.0f, 280.0f);

	sf::Text shotHint;
	shotHint.setFont(font);
	shotHint.setString("Pukul: tahan Spasi atau klik kiri untuk mengisi kekuatan, lepas untuk memukul. Klik kanan = batal");
	shotHint.setCharacterSize(26);
	shotHint.setFillColor(TextColor);
	centerText(shotHint, 640.0f, 340.0f);

	const sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
	backText.setFillColor(contains(backText.getGlobalBounds(), mouse) ? sf::Color(90, 90, 90) : TextColor);

	window.draw(helpTitleText);
	window.draw(aimHint);
	window.draw(shotHint);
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
