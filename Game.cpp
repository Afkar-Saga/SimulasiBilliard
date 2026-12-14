#include "Game.hpp"
#include "Cushion.hpp"
#include <algorithm>
#include <cmath>
#include <string>

namespace {
	const sf::Color Background(236, 242, 238);
	const sf::Color TextColor(15, 15, 15);
	const sf::Color MutedColor(110, 110, 110);

	const sf::Vector2f TableCenter(640.0f, 360.0f);
	const sf::Vector2f TableSize(936.0f, 450.0f);
	const float PocketRadius = 22.0f;

	const float BallRadius = 12.0f;
	const float CueBallStartRatio = 0.75f;
	const float RackGap = 1.0f;

	const int RackLayout[15] = { 1, 9, 2, 10, 8, 3, 11, 4, 12, 5, 13, 6, 14, 15, 7 };

	const sf::Color BallPalette[7] = {
		sf::Color(245, 200, 30),
		sf::Color(30, 80, 190),
		sf::Color(205, 40, 40),
		sf::Color(110, 50, 150),
		sf::Color(240, 130, 30),
		sf::Color(225, 90, 165),
		sf::Color(130, 30, 30)
	};

	const float Friction = 220.0f;
	const float Restitution = 0.85f;
	const float PhysicsStep = 1.0f / 240.0f;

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
	: window(sf::VideoMode(1280, 720), "SimulasiBilliard", sf::Style::Default, sf::ContextSettings(0,0,8)),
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
	const float centerPocketRadius = PocketRadius * 0.82f;

	table.addPocket(Pocket(sf::Vector2f(left, top), PocketRadius));
	table.addPocket(Pocket(sf::Vector2f(right, top), PocketRadius));
	table.addPocket(Pocket(sf::Vector2f(left, bottom), PocketRadius));
	table.addPocket(Pocket(sf::Vector2f(right, bottom), PocketRadius));
	table.addPocket(Pocket(sf::Vector2f(midX, top - 3.0f), centerPocketRadius));
	table.addPocket(Pocket(sf::Vector2f(midX, bottom + 3.0f), centerPocketRadius));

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
		balls.push_back(Ball(positionOfNumber[number], BallRadius, type));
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
	result.cueFirstHitType = physics.GetCueFirstHitType();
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

	Ball probe(position, radius, BallType::Cue);
	const std::vector<Cushion>& cushions = table.getCushions();
	for (std::size_t i = 0; i < cushions.size(); ++i) {
		cushions[i].resolveCollision(probe);
		const sf::Vector2f moved = probe.getPosition() - position;
		if (moved.x != 0.0f || moved.y != 0.0f) {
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
				if (sf::FloatRect(500.0f, 322.0f, 280.0f, 68.0f).contains(mousePosition.x, mousePosition.y)) {
					startGame();
				}
				else if (sf::FloatRect(500.0f, 405.0f, 280.0f, 68.0f).contains(mousePosition.x, mousePosition.y)) {
					currentState = AppState::Instructions;
				}
				else if (sf::FloatRect(500.0f, 488.0f, 280.0f, 68.0f).contains(mousePosition.x, mousePosition.y)) {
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
				else if (event.type == sf::Event::MouseButtonPressed &&
					event.mouseButton.button == sf::Mouse::Left) {
					const sf::Vector2f mouse = window.mapPixelToCoords(
						sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
					if (sf::FloatRect(390.0f, 475.0f, 220.0f, 58.0f).contains(mouse.x, mouse.y)) {
						startGame();
					}
					else if (sf::FloatRect(630.0f, 475.0f, 260.0f, 58.0f).contains(mouse.x, mouse.y)) {
						currentState = AppState::MainMenu;
					}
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

	const sf::FloatRect buttonBounds[3] = {
		sf::FloatRect(500.0f, 322.0f, 280.0f, 68.0f),
		sf::FloatRect(500.0f, 405.0f, 280.0f, 68.0f),
		sf::FloatRect(500.0f, 488.0f, 280.0f, 68.0f)
	};
	sf::Text* labels[3] = { &startText, &instructionsText, &exitText };
	for (int i = 0; i < 3; ++i) {
		const bool hovered = contains(buttonBounds[i], mouse);
		sf::RectangleShape button(sf::Vector2f(buttonBounds[i].width, buttonBounds[i].height));
		button.setPosition(buttonBounds[i].left, buttonBounds[i].top);
		button.setFillColor(i == 0
			? (hovered ? sf::Color(35, 119, 78) : sf::Color(27, 99, 64))
			: (hovered ? sf::Color(226, 235, 229) : sf::Color(239, 244, 240)));
		button.setOutlineThickness(1.0f);
		button.setOutlineColor(i == 0 ? sf::Color(19, 76, 49) : sf::Color(199, 212, 203));
		window.draw(button);
		labels[i]->setFillColor(i == 0 ? sf::Color::White : sf::Color(35, 65, 49));
	}

	window.draw(titleText);
	window.draw(groupText);
	window.draw(startText);
	window.draw(instructionsText);
	window.draw(exitText);
}

void Game::drawBalls() {
	for (std::size_t i = 0; i < balls.size(); ++i) {
		Ball& ball = balls[i];
		if (!ball.getIsActive()) {
			continue;
		}
		const sf::Vector2f position = ball.getPosition();
		const float radius = ball.getRadius();

		sf::CircleShape shadow(radius, 64);
		shadow.setOrigin(radius, radius);
		shadow.setFillColor(sf::Color(0, 0, 0, 65));
		shadow.setPosition(position.x + 2.0f, position.y + 2.5f);
		window.draw(shadow);

		ball.draw(window);

		const BallType type = ball.getType();

		if (type == BallType::Solid || type == BallType::EightBall) {
			sf::CircleShape fill(radius, 64); //Menyamakan jumlah segmen dengan lingkaran utama 
			fill.setOrigin(radius, radius);
			fill.setPosition(position);
			fill.setFillColor(type == BallType::EightBall ? sf::Color(20, 20, 20) : BallPalette[(i - 1) % 7]);
			window.draw(fill);
		}
		else if (type == BallType::Striped) {
			sf::VertexArray band(sf::TriangleStrip);
			const sf::Color color = BallPalette[(i - 9) % 7];
			const int steps = 16;
			for (int s = 0; s <= steps; ++s) {
				const float x = -radius + 2.0f * radius * static_cast<float>(s) / static_cast<float>(steps);
				const float limit = std::sqrt(std::max(0.0f, radius * radius - x * x));
				const float y = std::min(limit, radius * 0.55f);
				band.append(sf::Vertex(sf::Vector2f(position.x + x, position.y - y), color));
				band.append(sf::Vertex(sf::Vector2f(position.x + x, position.y + y), color));
			}
			window.draw(band);
		}

		if (fontLoaded && i >= 1) {
			sf::CircleShape disc(radius * 0.58f, 64);
			disc.setOrigin(disc.getRadius(), disc.getRadius());
			disc.setPosition(position);
			disc.setFillColor(sf::Color(250, 250, 245));
			window.draw(disc);

			sf::Text number = makeText(font, std::to_string(i), 11, TextColor);
			const sf::FloatRect numberBounds = number.getLocalBounds();
			number.setOrigin(std::floor(numberBounds.left + numberBounds.width / 2.0f),
				std::floor(numberBounds.top + numberBounds.height / 2.0f));
			number.setPosition(std::floor(position.x), std::floor(position.y));
			window.draw(number);
		}

		sf::CircleShape ring(radius, 64);
		ring.setOrigin(radius, radius);
		ring.setPosition(position);
		ring.setFillColor(sf::Color::Transparent);
		ring.setOutlineThickness(1.2f);
		ring.setOutlineColor(sf::Color(40, 40, 40, 200));
		window.draw(ring);

		sf::CircleShape highlight(radius * 0.3f, 64);
		highlight.setOrigin(highlight.getRadius(), highlight.getRadius());
		highlight.setFillColor(sf::Color(255, 255, 255, 110));
		highlight.setPosition(position.x - radius * 0.35f, position.y - radius * 0.35f);
		window.draw(highlight);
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
		placeText(title, panelX + 12.0f, panelTop + 6.0f, Align::Left);
		window.draw(title);

		sf::Text count = makeText(font, "Sisa: " + std::to_string(remaining) + " bola", 22, TextColor);
		placeText(count, panelX + 12.0f, panelTop + 30.0f, Align::Left);
		window.draw(count);

		std::string owner = (ownerIndex >= 0) ? gameState.getPlayer(ownerIndex).getName() : "Belum ada pemilik";
		if (ownerIndex >= 0 && remaining == 0) {
			owner += " - tinggal bola 8";
		}
		sf::Text ownerText = makeText(font, owner, 16, MutedColor);
		placeText(ownerText, panelX + 12.0f, panelTop + 56.0f, Align::Left);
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
			valid ? "Klik kiri untuk menempatkan cue ball" : "Posisi tidak valid (menimpa bola, pocket, atau bantalan)",
			20, TextColor);
		placeText(hint, 640.0f, 634.0f, Align::Center);
		window.draw(hint);
	}
}

void Game::drawGameOver() {
	sf::RectangleShape dim(sf::Vector2f(1280.0f, 720.0f));
	dim.setFillColor(sf::Color(8, 17, 24, 190));
	window.draw(dim);

	if (!fontLoaded) {
		return;
	}

	const sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
	sf::RectangleShape panel(sf::Vector2f(560.0f, 420.0f));
	panel.setPosition(360.0f, 180.0f);
	panel.setFillColor(sf::Color(243, 247, 245));
	panel.setOutlineThickness(3.0f);
	panel.setOutlineColor(sf::Color(201, 161, 78));
	window.draw(panel);

	const Player& winner = gameState.getPlayer(gameState.getWinnerIndex());
	sf::Text eyebrow = makeText(font, "PERTANDINGAN SELESAI", 18, sf::Color(76, 112, 98), true);
	placeText(eyebrow, 640.0f, 220.0f, Align::Center);
	window.draw(eyebrow);

	sf::Text title = makeText(font, winner.getName() + " menang!", 54, sf::Color(24, 55, 42), true);
	placeText(title, 640.0f, 264.0f, Align::Center);
	window.draw(title);

	std::string reasonText = gameState.getMessage();
	if (reasonText.size() > 54) {
		const std::size_t split = reasonText.rfind(' ', 54);
		if (split != std::string::npos) {
			reasonText.replace(split, 1, "\n");
		}
	}
	sf::Text reason = makeText(font, reasonText, 20, sf::Color(75, 83, 80));
	placeText(reason, 640.0f, 346.0f, Align::Center);
	window.draw(reason);

	sf::RectangleShape replay(sf::Vector2f(220.0f, 58.0f));
	replay.setPosition(390.0f, 475.0f);
	replay.setFillColor(sf::FloatRect(390.0f, 475.0f, 220.0f, 58.0f).contains(mouse.x, mouse.y)
		? sf::Color(35, 119, 78) : sf::Color(27, 99, 64));
	replay.setOutlineThickness(1.0f);
	replay.setOutlineColor(sf::Color(19, 76, 49));
	window.draw(replay);
	sf::Text replayText = makeText(font, "Main Lagi", 23, sf::Color::White, true);
	placeText(replayText, 500.0f, 490.0f, Align::Center);
	window.draw(replayText);

	sf::RectangleShape menu(sf::Vector2f(260.0f, 58.0f));
	menu.setPosition(630.0f, 475.0f);
	menu.setFillColor(sf::FloatRect(630.0f, 475.0f, 260.0f, 58.0f).contains(mouse.x, mouse.y)
		? sf::Color(227, 233, 229) : sf::Color(215, 224, 219));
	menu.setOutlineThickness(1.0f);
	menu.setOutlineColor(sf::Color(153, 173, 162));
	window.draw(menu);
	sf::Text menuText = makeText(font, "Kembali ke Menu", 22, sf::Color(35, 65, 49), true);
	placeText(menuText, 760.0f, 490.0f, Align::Center);
	window.draw(menuText);

	sf::Text hint = makeText(font, "Enter untuk bermain lagi", 16, sf::Color(111, 124, 117));
	placeText(hint, 640.0f, 555.0f, Align::Center);
	window.draw(hint);
}

void Game::drawGameScene() {
	table.draw(window);
	drawBalls();

	const bool gameOver = gameState.isGameOver();
	const bool placing = gameState.isBallInHand() && !gameOver;

	if (!gameOver && !placing && balls[0].getIsActive() && !anyBallMoving()) {
		cueController.draw(window, balls[0], balls, table, Restitution);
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
	sf::RectangleShape panel(sf::Vector2f(1040.0f, 540.0f));
	panel.setPosition(120.0f, 70.0f);
	panel.setFillColor(sf::Color(250, 252, 250));
	panel.setOutlineThickness(2.0f);
	panel.setOutlineColor(sf::Color(191, 207, 197));
	window.draw(panel);

	sf::Text helpTitle = makeText(font, "Petunjuk", 48, sf::Color(24, 75, 49), true);
	placeText(helpTitle, 640.0f, 105.0f, Align::Center);
	window.draw(helpTitle);

	const char* instructions[] = {
		"Bidik dengan mouse, atau tekan A/D atau panah kiri/kanan (Shift = lebih halus)",
		"Tahan Spasi atau klik kiri untuk mengisi kekuatan, lalu lepas untuk memukul",
		"Kelompok Solid atau Stripe ditentukan oleh kelompok bola pertama yang masuk",
		"Foul: cue masuk pocket, tidak menyentuh bola, atau kontak pertama bukan kelompok sendiri",
		"Setelah foul, pemain berikutnya menempatkan cue ball dengan klik kiri",
		"Masukkan semua bola kelompok sebelum bola 8; bola 8 terlalu awal berarti kalah"
	};
	for (int i = 0; i < 6; ++i) {
		sf::Text line = makeText(font, instructions[i], 22, sf::Color(48, 65, 55));
		placeText(line, 640.0f, 200.0f + 55.0f * i, Align::Center);
		window.draw(line);
	}

	const sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
	backText.setFillColor(contains(backText.getGlobalBounds(), mouse) ? sf::Color(90, 90, 90) : TextColor);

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
