#include "Game.hpp"
#include "Cushion.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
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
	const float ChaosFoulPenalty = 5.0f;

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
	playerTwoInputHandler(playerTwoCueController),
	turnManager(gameState),
	gameMode(GameMode::Classic),
	shotInProgress(false),
	chaosFoulCooldowns{ 0.0f, 0.0f } {
	chaosShotPending[0] = false;
	chaosShotPending[1] = false;
	chaosPlayerLocked[0] = false;
	chaosPlayerLocked[1] = false;
	chaosFoulCommitted[0] = false;
	chaosFoulCommitted[1] = false;
	chaosScoredThisShot[0] = false;
	chaosScoredThisShot[1] = false;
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

	chaosText.setFont(font);
	chaosText.setString("Mode Chaos");
	chaosText.setCharacterSize(42);
	chaosText.setFillColor(TextColor);
	centerText(chaosText, 640.0f, 420.0f);

	instructionsText.setFont(font);
	instructionsText.setString("Petunjuk");
	instructionsText.setCharacterSize(42);
	instructionsText.setFillColor(TextColor);
	centerText(instructionsText, 640.0f, 503.0f);

	exitText.setFont(font);
	exitText.setString("Keluar");
	exitText.setCharacterSize(42);
	exitText.setFillColor(TextColor);
	centerText(exitText, 640.0f, 586.0f);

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
	if (gameMode == GameMode::ChaosNoTurn) {
		balls.reserve(17);
		const sf::Vector2f playerOneCue(area.left + area.width * 0.20f, centerY + 62.0f);
		const sf::Vector2f playerTwoCue(area.left + area.width * 0.80f, centerY - 62.0f);
		balls.push_back(Ball(playerOneCue, BallRadius, BallType::Cue, 1));
		balls.push_back(Ball(playerTwoCue, BallRadius, BallType::Cue, 2));

		const float spacing = BallRadius * 2.0f + RackGap;
		const float rowStep = spacing * 0.8660254f;
		const float apexX = area.left + area.width * 0.5f - 2.0f * rowStep;
		sf::Vector2f slots[15];
		int slot = 0;
		for (int row = 0; row < 5; ++row) {
			for (int k = 0; k <= row; ++k) {
				slots[slot++] = sf::Vector2f(
					apexX + static_cast<float>(row) * rowStep,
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
		cueController.reset();
		playerTwoCueController.reset();
		cueController.aimAtPoint(playerOneCue, playerOneCue + sf::Vector2f(100.0f, 0.0f));
		playerTwoCueController.aimAtPoint(playerTwoCue, playerTwoCue - sf::Vector2f(100.0f, 0.0f));
		return;
	}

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

void Game::startGame(GameMode mode) {
	gameMode = mode;
	gameState.reset();
	gameState.setBallInHand(false);
	physics.resetShotEvents();
	physics.setChaosMode(gameMode == GameMode::ChaosNoTurn);
	shotInProgress = false;
	chaosFoulCooldowns[0] = 0.0f;
	chaosFoulCooldowns[1] = 0.0f;
	chaosShotPending[0] = false;
	chaosShotPending[1] = false;
	chaosPlayerLocked[0] = false;
	chaosPlayerLocked[1] = false;
	chaosFoulCommitted[0] = false;
	chaosFoulCommitted[1] = false;
	chaosScoredThisShot[0] = false;
	chaosScoredThisShot[1] = false;
	setupBalls();
	cueController.reset();
	playerTwoCueController.reset();
	if (gameMode == GameMode::ChaosNoTurn && balls.size() > 1) {
		cueController.aimAtPoint(balls[0].getPosition(), balls[0].getPosition() + sf::Vector2f(100.0f, 0.0f));
		playerTwoCueController.aimAtPoint(balls[1].getPosition(), balls[1].getPosition() - sf::Vector2f(100.0f, 0.0f));
	}
	currentState = AppState::Playing;
}

Ball* Game::getChaosCueBall(int playerId) {
	for (std::size_t i = 0; i < balls.size(); ++i) {
		if (balls[i].getType() == BallType::Cue && balls[i].getOwnerId() == playerId) {
			return &balls[i];
		}
	}
	return nullptr;
}

bool Game::canChaosPlayerShoot(int playerIndex) const {
	if (gameMode != GameMode::ChaosNoTurn || gameState.isGameOver() ||
		gameState.isBallInHand() || playerIndex < 0 || playerIndex > 1 ||
		chaosFoulCooldowns[playerIndex] > 0.0f || chaosShotPending[playerIndex] ||
		chaosPlayerLocked[playerIndex]) {
		return false;
	}

	const int playerId = playerIndex + 1;
	for (std::size_t i = 0; i < balls.size(); ++i) {
		if (balls[i].getType() == BallType::Cue && balls[i].getOwnerId() == playerId) {
			const sf::Vector2f velocity = balls[i].getVelocity();
			return balls[i].getIsActive() && velocity.x * velocity.x + velocity.y * velocity.y <= 0.01f;
		}
	}
	return false;
}

void Game::handleChaosInput(const sf::Event& event) {
	if (event.type == sf::Event::LostFocus) {
		cueController.cancelCharge();
		playerTwoCueController.cancelCharge();
		return;
	}
	if (event.type != sf::Event::KeyPressed && event.type != sf::Event::KeyReleased) {
		return;
	}

	int playerIndex = -1;
	sf::Keyboard::Key shotKey = sf::Keyboard::Unknown;
	if (event.key.code == sf::Keyboard::Space) {
		playerIndex = 0;
		shotKey = sf::Keyboard::Space;
	}
	else if (event.key.code == sf::Keyboard::Return) {
		playerIndex = 1;
		shotKey = sf::Keyboard::Return;
	}
	if (playerIndex < 0 || event.key.code != shotKey) {
		return;
	}

	CueController& controller = playerIndex == 0 ? cueController : playerTwoCueController;
	Ball* cueBall = getChaosCueBall(playerIndex + 1);
	if (!cueBall) {
		return;
	}

	if (event.type == sf::Event::KeyPressed) {
		if (canChaosPlayerShoot(playerIndex)) {
			controller.beginCharge();
		}
		return;
	}

	if (!canChaosPlayerShoot(playerIndex)) {
		controller.cancelCharge();
		return;
	}
	if (controller.release(*cueBall)) {
		cueBall->setLastHitBy(playerIndex + 1);
		physics.beginChaosShot(playerIndex + 1);
		chaosShotPending[playerIndex] = true;
		chaosPlayerLocked[playerIndex] = true;
		chaosFoulCommitted[playerIndex] = false;
		chaosScoredThisShot[playerIndex] = false;
	}
}

bool Game::isChaosWrongFirstContact(int playerIndex) const {
	const Player& player = gameState.getPlayer(playerIndex);
	if (!player.hasGroup() || !physics.hasChaosCueHitObjectBall(playerIndex + 1)) {
		return false;
	}
	const BallType first = physics.getChaosCueFirstHitType(playerIndex + 1);
	if (player.hasClearedGroup() && first == BallType::EightBall) return false;
	return player.getGroup() == BallGroup::Solid ? first != BallType::Solid : first != BallType::Striped;
}

void Game::commitChaosFoul(int playerIndex, const std::string& reason) {
	if (playerIndex < 0 || playerIndex > 1 || chaosFoulCommitted[playerIndex]) return;
	chaosFoulCommitted[playerIndex] = true;
	chaosShotPending[playerIndex] = false;
	chaosFoulCooldowns[playerIndex] = ChaosFoulPenalty;
	physics.endChaosShot(playerIndex + 1);
	gameState.setMessage(gameState.getPlayer(playerIndex).getName() + " melakukan foul (" + reason + "). Tunggu 5 detik.");
}

void Game::finishChaosPlayerShot(int playerIndex) {
	if (playerIndex < 0 || playerIndex > 1 || !chaosShotPending[playerIndex]) return;
	if (physics.wasChaosCuePocketed(playerIndex + 1)) commitChaosFoul(playerIndex, "cue masuk pocket");
	else if (!physics.hasChaosCueHitObjectBall(playerIndex + 1)) commitChaosFoul(playerIndex, "tidak menyentuh bola");
	else if (isChaosWrongFirstContact(playerIndex)) commitChaosFoul(playerIndex, "kontak pertama salah");
	else {
		chaosShotPending[playerIndex] = false;
		physics.endChaosShot(playerIndex + 1);
		if (!chaosScoredThisShot[playerIndex]) gameState.setMessage(gameState.getPlayer(playerIndex).getName() + " selesai menembak. Kedua pemain bebas menembak.");
	}
}

void Game::processChaosPocketEvents() {
	const std::vector<ChaosPocketEvent> events = physics.getChaosPocketEvents();
	physics.clearChaosPocketEvents();
	for (std::size_t i = 0; i < events.size() && !gameState.isGameOver(); ++i) {
		const ChaosPocketEvent& event = events[i];
		int actor = event.playerId - 1;
		if (actor < 0 || actor > 1) actor = 0;
		if (event.ballType == BallType::Cue) {
			commitChaosFoul(actor, "cue masuk pocket");
			continue;
		}
		Player& shooter = gameState.getPlayer(actor);
		Player& opponent = gameState.getPlayer(1 - actor);
		if (event.ballType == BallType::EightBall) {
			const bool legal = shooter.hasClearedGroup() && !chaosFoulCommitted[actor] &&
				physics.hasChaosCueHitObjectBall(actor + 1) && !isChaosWrongFirstContact(actor) &&
				!physics.wasChaosCuePocketed(actor + 1);
			const int winner = legal ? actor : 1 - actor;
			gameState.setWinner(winner);
			gameState.setMessage(legal ? shooter.getName() + " memasukkan bola 8 secara sah dan menang!" :
				shooter.getName() + " memasukkan bola 8 secara tidak sah. " + opponent.getName() + " menang!");
			break;
		}
		const BallGroup group = event.ballType == BallType::Solid ? BallGroup::Solid : BallGroup::Striped;
		if (!shooter.hasGroup()) {
			shooter.setGroup(group);
			opponent.setGroup(group == BallGroup::Solid ? BallGroup::Striped : BallGroup::Solid);
		}
		Player& owner = shooter.getGroup() == group ? shooter : opponent;
		owner.addPocketed();
		if (owner.getId() == shooter.getId()) chaosScoredThisShot[actor] = true;
	}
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
				if (sf::FloatRect(500.0f, 323.0f, 280.0f, 58.0f).contains(mousePosition.x, mousePosition.y)) {
					startGame(GameMode::Classic);
				}
				else if (sf::FloatRect(500.0f, 406.0f, 280.0f, 58.0f).contains(mousePosition.x, mousePosition.y)) {
					startGame(GameMode::ChaosNoTurn);
				}
				else if (sf::FloatRect(500.0f, 489.0f, 280.0f, 58.0f).contains(mousePosition.x, mousePosition.y)) {
					currentState = AppState::Instructions;
				}
				else if (sf::FloatRect(500.0f, 572.0f, 280.0f, 58.0f).contains(mousePosition.x, mousePosition.y)) {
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
					startGame(gameMode);
				}
				else if (event.type == sf::Event::MouseButtonPressed &&
					event.mouseButton.button == sf::Mouse::Left) {
					const sf::Vector2f mouse = window.mapPixelToCoords(
						sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
					if (sf::FloatRect(390.0f, 475.0f, 220.0f, 58.0f).contains(mouse.x, mouse.y)) {
						startGame(gameMode);
					}
					else if (sf::FloatRect(630.0f, 475.0f, 260.0f, 58.0f).contains(mouse.x, mouse.y)) {
						currentState = AppState::MainMenu;
					}
				}
			}
			else if (gameMode == GameMode::ChaosNoTurn) {
				handleChaosInput(event);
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
	if (gameMode == GameMode::ChaosNoTurn) {
		for (int i = 0; i < 2; ++i) {
			chaosFoulCooldowns[i] = std::max(0.0f, chaosFoulCooldowns[i] - deltaTime);
		}
	}

	if (currentState != AppState::Playing || balls.empty()) {
		return;
	}

	if (gameState.isGameOver() || gameState.isBallInHand()) {
		return;
	}

	if (gameMode == GameMode::ChaosNoTurn) {
		const int steps = static_cast<int>(std::ceil(deltaTime / PhysicsStep));
		if (steps > 0) {
			const float step = deltaTime / static_cast<float>(steps);
			for (int i = 0; i < steps; ++i) {
				physics.update(balls, table, step);
				processChaosPocketEvents();
				if (gameState.isGameOver()) break;
			}
		}
		for (int i = 0; i < 2 && !gameState.isGameOver(); ++i) {
			Ball* cue = getChaosCueBall(i + 1);
			if (chaosShotPending[i] && (!cue || !cue->getIsActive() ||
				cue->getVelocity().x * cue->getVelocity().x + cue->getVelocity().y * cue->getVelocity().y <= 0.01f)) {
				finishChaosPlayerShot(i);
			}
		}
		if (!anyBallMoving()) {
			for (int i = 0; i < 2; ++i) {
				chaosPlayerLocked[i] = false;
				chaosFoulCommitted[i] = false;
				chaosScoredThisShot[i] = false;
			}
		}
		inputHandler.updateKeyboardAim(deltaTime, window, sf::Keyboard::A, sf::Keyboard::D,
			sf::Keyboard::isKeyPressed(sf::Keyboard::LShift),
			sf::Keyboard::isKeyPressed(sf::Keyboard::LControl));
		playerTwoInputHandler.updateKeyboardAim(deltaTime, window, sf::Keyboard::Left, sf::Keyboard::Right,
			sf::Keyboard::isKeyPressed(sf::Keyboard::RShift),
			sf::Keyboard::isKeyPressed(sf::Keyboard::RControl));
		cueController.update(deltaTime);
		playerTwoCueController.update(deltaTime);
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

	const sf::FloatRect buttonBounds[4] = {
		sf::FloatRect(500.0f, 323.0f, 280.0f, 58.0f),
		sf::FloatRect(500.0f, 406.0f, 280.0f, 58.0f),
		sf::FloatRect(500.0f, 489.0f, 280.0f, 58.0f),
		sf::FloatRect(500.0f, 572.0f, 280.0f, 58.0f)
	};
	sf::Text* labels[4] = { &startText, &chaosText, &instructionsText, &exitText };
	for (int i = 0; i < 4; ++i) {
		const bool hovered = contains(buttonBounds[i], mouse);
		sf::RectangleShape button(sf::Vector2f(buttonBounds[i].width, buttonBounds[i].height));
		button.setPosition(buttonBounds[i].left, buttonBounds[i].top);
		button.setFillColor(i == 0 || i == 1
			? (hovered ? sf::Color(35, 119, 78) : sf::Color(27, 99, 64))
			: (hovered ? sf::Color(226, 235, 229) : sf::Color(239, 244, 240)));
		button.setOutlineThickness(1.0f);
		button.setOutlineColor(i == 0 || i == 1 ? sf::Color(19, 76, 49) : sf::Color(199, 212, 203));
		window.draw(button);
		labels[i]->setFillColor(i == 0 || i == 1 ? sf::Color::White : sf::Color(35, 65, 49));
	}

	window.draw(titleText);
	window.draw(groupText);
	window.draw(startText);
	window.draw(chaosText);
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
		const std::size_t modeOffset = gameMode == GameMode::ChaosNoTurn ? 1 : 0;
		const std::size_t ballNumber = i >= modeOffset ? i - modeOffset : 0;

		if (type == BallType::Solid || type == BallType::EightBall) {
			sf::CircleShape fill(radius, 64); //Menyamakan jumlah segmen dengan lingkaran utama 
			fill.setOrigin(radius, radius);
			fill.setPosition(position);
			fill.setFillColor(type == BallType::EightBall ? sf::Color(20, 20, 20) : BallPalette[(ballNumber - 1) % 7]);
			window.draw(fill);
		}
		else if (type == BallType::Striped) {
			sf::VertexArray band(sf::TriangleStrip);
			const sf::Color color = BallPalette[(ballNumber - 9) % 7];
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

		if (type == BallType::Cue && gameMode == GameMode::ChaosNoTurn) {
			sf::CircleShape cueColor(radius, 64);
			cueColor.setOrigin(radius, radius);
			cueColor.setPosition(position);
			cueColor.setFillColor(ball.getOwnerId() == 2 ? sf::Color(180, 220, 255) : sf::Color(250, 250, 245));
			window.draw(cueColor);
		}

		if (fontLoaded && type != BallType::Cue) {
			sf::CircleShape disc(radius * 0.58f, 64);
			disc.setOrigin(disc.getRadius(), disc.getRadius());
			disc.setPosition(position);
			disc.setFillColor(sf::Color(250, 250, 245));
			window.draw(disc);

			sf::Text number = makeText(font, std::to_string(ballNumber), 11, TextColor);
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
	if (gameMode == GameMode::ChaosNoTurn) {
		drawChaosHUD();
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

void Game::drawChaosHUD() {
	const sf::FloatRect area = table.getPlayArea();
	const float panelWidth = 300.0f;
	const float panelHeight = 86.0f;
	const float panelY = 8.0f;

	for (int playerIndex = 0; playerIndex < 2; ++playerIndex) {
		const float panelX = playerIndex == 0 ? area.left + 6.0f : area.left + area.width - panelWidth - 6.0f;
		const Player& player = gameState.getPlayer(playerIndex);
		const BallType groupBall = player.getGroup() == BallGroup::Solid ? BallType::Solid : BallType::Striped;
		const int remaining = player.hasGroup() ? countActive(balls, groupBall) : 7;

		sf::RectangleShape panel(sf::Vector2f(panelWidth, panelHeight));
		panel.setPosition(panelX, panelY);
		panel.setFillColor(sf::Color(245, 247, 245, 235));
		panel.setOutlineThickness(2.0f);
		panel.setOutlineColor(playerIndex == 0 ? sf::Color(46, 110, 185) : sf::Color(190, 112, 54));
		window.draw(panel);

		sf::Text name = makeText(font, player.getName(), 19, TextColor, true);
		placeText(name, panelX + 12.0f, panelY + 6.0f, Align::Left);
		window.draw(name);

		std::string groupText = player.hasGroup()
			? std::string(player.getGroup() == BallGroup::Solid ? "Solid" : "Stripe") + " tersisa: " + std::to_string(remaining)
			: "Kelompok belum ditentukan";
		sf::Text group = makeText(font, groupText, 16, MutedColor);
		placeText(group, panelX + 12.0f, panelY + 30.0f, Align::Left);
		window.draw(group);

		std::string status;
		if (chaosFoulCooldowns[playerIndex] > 0.0f) {
			std::ostringstream countdown;
			countdown << std::fixed << std::setprecision(1) << chaosFoulCooldowns[playerIndex];
			status = "Foul - tunggu " + countdown.str() + " dtk";
		}
		else {
			Ball* cueBall = getChaosCueBall(playerIndex + 1);
			const sf::Vector2f velocity = cueBall ? cueBall->getVelocity() : sf::Vector2f();
			status = !cueBall || !cueBall->getIsActive() ? "Cue ball kembali ke meja" :
				chaosShotPending[playerIndex] ? "Pukulan berjalan" :
				(velocity.x * velocity.x + velocity.y * velocity.y > 0.01f) ? "Cue ball bergerak" : "Siap menembak";
		}
		sf::Text statusText = makeText(font, status, 16,
			chaosFoulCooldowns[playerIndex] > 0.0f ? sf::Color(180, 45, 40) : sf::Color(40, 100, 65), true);
		placeText(statusText, panelX + 12.0f, panelY + 57.0f, Align::Left);
		window.draw(statusText);
	}

	sf::Text modeLabel = makeText(font, "CHAOS / NO-TURN", 20, MutedColor, true);
	placeText(modeLabel, 640.0f, 25.0f, Align::Center);
	window.draw(modeLabel);

	if (!gameState.getMessage().empty()) {
		sf::RectangleShape messagePanel(sf::Vector2f(1000.0f, 32.0f));
		messagePanel.setPosition(140.0f, 601.0f);
		messagePanel.setFillColor(sf::Color(22, 48, 37, 238));
		messagePanel.setOutlineThickness(1.0f);
		messagePanel.setOutlineColor(sf::Color(207, 220, 211));
		window.draw(messagePanel);

		sf::Text message = makeText(font, gameState.getMessage(), 16, sf::Color::White);
		placeText(message, 640.0f, 607.0f, Align::Center);
		window.draw(message);
	}
}

void Game::drawChaosPowerBars() {
	const float barWidth = 300.0f;
	const float barHeight = 14.0f;
	const float barY = 674.0f;
	const float positions[2] = { 320.0f, 660.0f };
	const float powers[2] = { cueController.getPower(), playerTwoCueController.getPower() };
	const char* labels[2] = { "P1  A/D + tahan Space", "P2  Left/Right + tahan Enter" };
	const sf::Color colors[2] = { sf::Color(46, 110, 185), sf::Color(210, 128, 54) };

	for (int playerIndex = 0; playerIndex < 2; ++playerIndex) {
		if (fontLoaded) {
			sf::Text label = makeText(font, labels[playerIndex], 17, TextColor, true);
			placeText(label, positions[playerIndex] + barWidth / 2.0f, 638.0f, Align::Center);
			window.draw(label);
		}

		sf::RectangleShape background(sf::Vector2f(barWidth, barHeight));
		background.setPosition(positions[playerIndex], barY);
		background.setFillColor(sf::Color(225, 229, 226));
		background.setOutlineThickness(1.0f);
		background.setOutlineColor(sf::Color(80, 90, 84));
		window.draw(background);

		if (powers[playerIndex] > 0.0f) {
			sf::RectangleShape fill(sf::Vector2f(barWidth * powers[playerIndex], barHeight));
			fill.setPosition(positions[playerIndex], barY);
			fill.setFillColor(colors[playerIndex]);
			window.draw(fill);
		}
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

	if (gameMode == GameMode::ChaosNoTurn) {
		if (!gameOver) {
			for (int playerIndex = 0; playerIndex < 2; ++playerIndex) {
				Ball* cueBall = getChaosCueBall(playerIndex + 1);
				CueController& controller = playerIndex == 0 ? cueController : playerTwoCueController;
				const sf::Vector2f velocity = cueBall ? cueBall->getVelocity() : sf::Vector2f();
				if (cueBall && cueBall->getIsActive() && velocity.x * velocity.x + velocity.y * velocity.y <= 0.01f &&
					(chaosFoulCooldowns[playerIndex] <= 0.0f || controller.isCharging())) {
					controller.draw(window, *cueBall, balls, table, Restitution);
				}
			}
		}
	}
	else if (!gameOver && !placing && balls[0].getIsActive() && !anyBallMoving()) {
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
	if (gameMode == GameMode::ChaosNoTurn) {
		drawChaosPowerBars();
		return;
	}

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
		"Mode klasik: bidik dengan mouse atau A/D dan panah kiri/kanan",
		"Tahan Spasi atau klik kiri untuk mengisi kekuatan, lalu lepas untuk memukul",
		"Kelompok Solid atau Stripe ditentukan oleh kelompok bola pertama yang masuk",
		"Foul klasik: cue masuk pocket, tidak menyentuh bola, atau salah kontak pertama",
		"Setelah foul klasik, pemain berikutnya menempatkan cue ball dengan klik kiri",
		"Masukkan semua bola kelompok sebelum bola 8; bola 8 terlalu awal berarti kalah",
		"Chaos: P1 A/D, tahan-lepas Space, LShift presisi, LCtrl lebih cepat",
		"Chaos: P2 panah, tahan-lepas Enter, RShift presisi, RCtrl lebih cepat",
		"Kedua pemain bebas memilih penembak berikutnya; pelaku foul menunggu 5 detik"
	};
	for (int i = 0; i < 9; ++i) {
		sf::Text line = makeText(font, instructions[i], i < 6 ? 20 : 19, sf::Color(48, 65, 55));
		placeText(line, 640.0f, 175.0f + 41.0f * i, Align::Center);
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
