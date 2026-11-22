#include "Game.hpp"
#include <algorithm>
#include <cmath>
#include <string>

namespace {
	const sf::Color Background(255, 255, 255);
	const sf::Color TextColor(15, 15, 15);
	const sf::Color MutedColor(110, 110, 110);

	const sf::Vector2f TableCenter(640.0f, 360.0f);
	const sf::Vector2f TableSize(1040.0f, 500.0f);
	const float PocketRadius = 22.0f;

	const float BallRadius = 12.0f;
	const float CueBallStartRatio = 0.75f; 
	const float RackGap = 1.0f;           

	const int RackLayout[15] = { 1, 9, 2, 10, 8, 3, 11, 4, 12, 5, 13, 6, 14, 15, 7 };

	const float Friction = 220.0f;          
	const float Restitution = 0.85f;         
	const float PhysicsStep = 1.0f / 240.0f; 

	const float IconRadius = 8.0f;
	const float IconStep = 20.0f;

	const float PowerBarWidth = 400.0f;
	const float PowerBarHeight = 18.0f;

	enum class Align { Left, Center, Right };

	bool loadSystemFont(sf::Font& font) {
		return font.loadFromFile("C:/Windows/Fonts/arial.ttf") ||
			font.loadFromFile("C:/Windows/Fonts/segoeui.ttf");
	}

	bool contains(const sf::FloatRect& bounds, const sf::Vector2f& point) {
		return bounds.contains(point.x, point.y);
	}

	sf::Text makeText(const sf::Font& font, const std::string& content, unsigned int size,
		const sf::Color& color, bool bold = false) {
		sf::Text text;
		text.setFont(font);
		text.setString(content);
		text.setCharacterSize(size);
		text.setFillColor(color);
		if (bold) {
			text.setStyle(sf::Text::Bold);
		}
		return text;
	}

	void placeText(sf::Text& text, float x, float y, Align align) {
		const sf::FloatRect bounds = text.getLocalBounds();
		float originX = bounds.left;
		if (align == Align::Center) {
			originX = bounds.left + bounds.width / 2.0f;
		}
		else if (align == Align::Right) {
			originX = bounds.left + bounds.width;
		}
		text.setOrigin(originX, bounds.top);
		text.setPosition(x, y);
	}

	sf::Vector2f clampToArea(sf::Vector2f position, const sf::FloatRect& area, float margin) {
		position.x = std::max(area.left + margin, std::min(position.x, area.left + area.width - margin));
		position.y = std::max(area.top + margin, std::min(position.y, area.top + area.height - margin));
		return position;
	}

	int countActive(const std::vector<Ball>& balls, BallType type) {
		int count = 0;
		for (std::size_t i = 0; i < balls.size(); ++i) {
			if (balls[i].getType() == type && balls[i].getIsActive()) {
				++count;
			}
		}
		return count;
	}
}

Game::Game()
	: window(sf::VideoMode(1280, 720), "SimulasiBilliard"),
	currentState(AppState::MainMenu),
	fontLoaded(loadSystemFont(font)),
	table(TableCenter, TableSize),
	physics(Friction, Restitution),
	inputHandler(cueController),
	turnManager(gameState),
	shotInProgress(false) {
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
	centerText(helpTitleText, 640.0f, 110.0f);

	backText.setFont(font);
	backText.setString("Kembali");
	backText.setCharacterSize(36);
	backText.setFillColor(TextColor);
	centerText(backText, 640.0f, 560.0f);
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
}

void Game::setupBalls() {
	const sf::FloatRect area = table.getPlayArea();
	const float centerY = area.top + area.height / 2.0f;

	balls.clear();
	balls.reserve(16);

	balls.push_back(Ball(
		sf::Vector2f(area.left + area.width * CueBallStartRatio, centerY),
		BallRadius,
		BallType::Cue));

	const float spacing = BallRadius * 2.0f + RackGap;
	const float rowStep = spacing * 0.8660254f; 
	const float apexX = area.left + area.width * (1.0f - CueBallStartRatio);
	const float direction = (CueBallStartRatio > 0.5f) ? -1.0f : 1.0f;

	sf::Vector2f slots[15];
	int slot = 0;
	for (int row = 0; row < 5; ++row) {
		for (int k = 0; k <= row; ++k) {
			slots[slot++] = sf::Vector2f(
				apexX + direction * static_cast<float>(row) * rowStep,
				centerY + (static_cast<float>(k) - static_cast<float>(row) / 2.0f) * spacing);
		}
	}

	sf::Vector2f positionOfNumber[16];
	for (int s = 0; s < 15; ++s) {
		positionOfNumber[RackLayout[s]] = slots[s];
	}

	for (int number = 1; number <= 15; ++number) {
		BallType type = BallType::Solid;
		if (number == 8) {
			type = BallType::EightBall;
		}
		else if (number > 8) {
			type = BallType::Striped;
		}
		balls.push_back(Ball(positionOfNumber[number], BallRadius, type, number));
	}
}

void Game::startGame() {
	gameState.reset();
	physics.resetShotEvents();
	shotInProgress = false;
	setupBalls();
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

void Game::finishShot() {
	ShotResult result;
	result.pocketed = physics.getPocketedBalls();
	result.cuePocketed = physics.IsCuePocketed();
	result.cueHitObjectBall = physics.HasCueHitObjectBall();
	physics.resetShotEvents();

	turnManager.evaluateShot(result);

	if (!gameState.isGameOver() && gameState.isBallInHand()) {
		beginPlacement();
	}
}

void Game::beginPlacement() {
	cueController.cancelCharge();

	Ball& cueBall = balls[0];
	const sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
	const sf::Vector2f position = clampToArea(mouse, table.getPlayArea(), cueBall.getRadius());

	cueBall.respawnAt(position);
	cueBall.setPosition(position);
}

void Game::handlePlacementEvent(const sf::Event& event) {
	sf::Vector2f mouse;
	const PlacementInput input = inputHandler.handlePlacementEvent(event, window, mouse);
	if (input == PlacementInput::None) {
		return;
	}

	Ball& cueBall = balls[0];
	const sf::Vector2f position = clampToArea(mouse, table.getPlayArea(), cueBall.getRadius());
	cueBall.setPosition(position);

	if (input == PlacementInput::Confirm && isValidCuePosition(position)) {
		gameState.setBallInHand(false);
	}
}

bool Game::isValidCuePosition(sf::Vector2f position) const {
	const float radius = balls[0].getRadius();

	for (std::size_t i = 1; i < balls.size(); ++i) {
		if (!balls[i].getIsActive()) {
			continue;
		}

		const sf::Vector2f delta = balls[i].getPosition() - position;
		const float minDistance = radius + balls[i].getRadius();
		if (delta.x * delta.x + delta.y * delta.y < minDistance * minDistance) {
			return false;
		}
	}

	const std::vector<Pocket>& pockets = table.getPockets();
	for (std::size_t i = 0; i < pockets.size(); ++i) {
		const sf::Vector2f delta = pockets[i].getPosition() - position;
		const float limit = pockets[i].getRadius() + radius;
		if (delta.x * delta.x + delta.y * delta.y <= limit * limit) {
			return false;
		}
	}

	return true;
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
			if (gameState.isGameOver()) {
				if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Return) {
					startGame();
				}
			}
			else if (gameState.isBallInHand()) {
				handlePlacementEvent(event);
			}
			else {
				const bool canShoot = balls[0].getIsActive() && !anyBallMoving();
				inputHandler.handleCueEvent(event, window, balls[0], canShoot);
			}
		}
	}
}

void Game::update(float deltaTime) {
	if (currentState != AppState::Playing || balls.empty()) {
		return;
	}

	if (gameState.isGameOver() || gameState.isBallInHand()) {
		return;
	}

	if (!shotInProgress && anyBallMoving()) {
		shotInProgress = true;
		physics.resetShotEvents();
	}

	const int steps = static_cast<int>(std::ceil(deltaTime / PhysicsStep));
	if (steps > 0) {
		const float step = deltaTime / static_cast<float>(steps);
		for (int i = 0; i < steps; ++i) {
			physics.update(balls, table, step);
		}
	}

	if (shotInProgress && !anyBallMoving()) {
		shotInProgress = false;
		finishShot();
		return;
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

void Game::drawBalls() {
	const sf::Font* ballFont = fontLoaded ? &font : nullptr;

	for (std::size_t i = 0; i < balls.size(); ++i) {
		balls[i].draw(window, ballFont);
	}
}

void Game::drawHUD() {
	if (!fontLoaded) {
		return;
	}

	const sf::FloatRect area = table.getPlayArea();
	const float panelWidth = 300.0f;
	const float panelHeight = 76.0f;
	const float panelTop = 8.0f;
	const bool gameOver = gameState.isGameOver();

	bool onTable[16] = { false };
	for (std::size_t i = 0; i < balls.size(); ++i) {
		if (balls[i].getIsActive()) {
			onTable[balls[i].getNumber()] = true;
		}
	}

	for (int side = 0; side < 2; ++side) {
		const BallGroup group = (side == 0) ? BallGroup::Solid : BallGroup::Striped;
		const BallType type = (side == 0) ? BallType::Solid : BallType::Striped;
		const float panelX = (side == 0) ? area.left : area.left + area.width - panelWidth;

		int ownerIndex = -1;
		for (int p = 0; p < 2; ++p) {
			if (gameState.getPlayer(p).getGroup() == group) {
				ownerIndex = p;
			}
		}
		const bool isActiveGroup = !gameOver && ownerIndex >= 0 && ownerIndex == gameState.getActiveIndex();
		const int remaining = countActive(balls, type);

		sf::RectangleShape panel(sf::Vector2f(panelWidth, panelHeight));
		panel.setPosition(panelX, panelTop);
		panel.setFillColor(sf::Color(245, 245, 245));
		panel.setOutlineThickness(isActiveGroup ? 3.0f : 1.5f);
		panel.setOutlineColor(isActiveGroup ? sf::Color(30, 110, 200) : sf::Color(150, 150, 150));
		window.draw(panel);

		sf::Text title = makeText(font, side == 0 ? "Solid (1-7)" : "Stripe (9-15)", 20, TextColor, true);
		placeText(title, panelX + 12.0f, panelTop + 4.0f, Align::Left);
		window.draw(title);

		sf::Text count = makeText(font, "Sisa: " + std::to_string(remaining) + " bola", 18, TextColor);
		placeText(count, panelX + panelWidth - 12.0f, panelTop + 5.0f, Align::Right);
		window.draw(count);

		const int firstNumber = (side == 0) ? 1 : 9;
		for (int k = 0; k < Player::GroupSize; ++k) {
			const int number = firstNumber + k;
			const sf::Vector2f center(panelX + 12.0f + IconRadius + static_cast<float>(k) * IconStep, panelTop + 38.0f);
			Ball::drawSymbol(window, center, IconRadius, number, nullptr,
				onTable[number] ? static_cast<sf::Uint8>(255) : static_cast<sf::Uint8>(55), false);
		}

		std::string owner = (ownerIndex >= 0) ? gameState.getPlayer(ownerIndex).getName() : "Belum ada pemilik";
		if (ownerIndex >= 0 && remaining == 0) {
			owner += " - tinggal bola 8";
		}
		sf::Text ownerText = makeText(font, owner, 16, MutedColor);
		placeText(ownerText, panelX + 12.0f, panelTop + 55.0f, Align::Left);
		window.draw(ownerText);
	}

	sf::Text turnLabel = makeText(font, gameOver ? "Pertandingan selesai" : "Giliran", 18, MutedColor);
	placeText(turnLabel, 640.0f, panelTop + 2.0f, Align::Center);
	window.draw(turnLabel);

	if (!gameOver) {
		sf::Text turnName = makeText(font, gameState.getActivePlayer().getName(), 36, TextColor, true);
		placeText(turnName, 640.0f, panelTop + 24.0f, Align::Center);
		window.draw(turnName);
	}

	if (!gameOver && !gameState.getMessage().empty()) {
		sf::Text message = makeText(font, gameState.getMessage(), 18, sf::Color(40, 40, 40));
		placeText(message, 640.0f, 690.0f, Align::Center);
		window.draw(message);
	}
}

void Game::drawPlacementIndicator() {
	const Ball& cueBall = balls[0];
	const bool valid = isValidCuePosition(cueBall.getPosition());
	const float radius = cueBall.getRadius() + 5.0f;

	sf::CircleShape ring(radius, 40);
	ring.setOrigin(radius, radius);
	ring.setPosition(cueBall.getPosition());
	ring.setFillColor(sf::Color::Transparent);
	ring.setOutlineThickness(3.0f);
	ring.setOutlineColor(valid ? sf::Color(40, 180, 60) : sf::Color(210, 40, 40));
	window.draw(ring);

	if (fontLoaded) {
		sf::Text hint = makeText(font,
			valid ? "Klik kiri untuk menempatkan cue ball" : "Posisi tidak valid",
			20, TextColor);
		placeText(hint, 640.0f, 634.0f, Align::Center);
		window.draw(hint);
	}
}

void Game::drawGameOver() {
	sf::RectangleShape dim(sf::Vector2f(1280.0f, 720.0f));
	dim.setFillColor(sf::Color(0, 0, 0, 150));
	window.draw(dim);

	if (!fontLoaded) {
		return;
	}

	const Player& winner = gameState.getPlayer(gameState.getWinnerIndex());

	sf::Text title = makeText(font, winner.getName() + " menang!", 60, sf::Color::White, true);
	placeText(title, 640.0f, 240.0f, Align::Center);
	window.draw(title);

	sf::Text reason = makeText(font, gameState.getMessage(), 22, sf::Color(230, 230, 230));
	placeText(reason, 640.0f, 330.0f, Align::Center);
	window.draw(reason);

	sf::Text hint = makeText(font, "Tekan Enter untuk bermain lagi, Esc untuk kembali ke menu", 26, sf::Color::White);
	placeText(hint, 640.0f, 400.0f, Align::Center);
	window.draw(hint);
}

void Game::drawGameScene() {
	table.draw(window);
	drawBalls();

	const bool gameOver = gameState.isGameOver();
	const bool placing = gameState.isBallInHand() && !gameOver;

	if (!gameOver && !placing && balls[0].getIsActive() && !anyBallMoving()) {
		cueController.draw(window, balls[0]);
	}

	drawHUD();

	if (placing) {
		drawPlacementIndicator();
	}
	else if (!gameOver) {
		drawPowerBar();
	}

	if (gameOver) {
		drawGameOver();
	}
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
		label.setString("Menunggu semua bola berhenti...");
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

	const char* lines[] = {
		"Bidik: gerakkan mouse, atau tekan A/D atau panah kiri/kanan (tahan Shift = lebih halus)",
		"Pukul: tahan Spasi atau klik kiri untuk mengisi kekuatan, lepas untuk memukul. Klik kanan = batal"
	};
	const char* rules[] = {
		"Kelompok bola (Solid 1-7 atau Stripe 9-15) ditentukan oleh bola pertama yang masuk.",
		"Foul: cue ball masuk pocket, atau cue ball tidak mengenai bola objek mana pun.",
		"Setelah foul, pemain berikutnya menempatkan cue ball secara bebas (klik kiri).",
		"Masukkan semua bola kelompok, lalu bola 8. Bola 8 masuk lebih awal berarti kalah."
	};

	float y = 210.0f;
	for (int i = 0; i < 2; ++i) {
		sf::Text line = makeText(font, lines[i], 26, TextColor);
		placeText(line, 640.0f, y, Align::Center);
		window.draw(line);
		y += 50.0f;
	}

	y += 20.0f;
	for (int i = 0; i < 4; ++i) {
		sf::Text rule = makeText(font, rules[i], 24, TextColor);
		placeText(rule, 640.0f, y, Align::Center);
		window.draw(rule);
		y += 42.0f;
	}

	const sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
	backText.setFillColor(contains(backText.getGlobalBounds(), mouse) ? sf::Color(90, 90, 90) : TextColor);

	window.draw(helpTitleText);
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
