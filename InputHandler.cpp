#include "InputHandler.hpp"

namespace {
    const float KeyboardAimSpeed = 1.2f; 
    const float FineAimFactor = 0.25f;    
}

InputHandler::InputHandler(CueController& controller) : cueController(controller) {
}

void InputHandler::handleCueEvent(const sf::Event& event, const sf::RenderWindow& window, Ball& cueBall, bool canShoot) {
    if (event.type == sf::Event::LostFocus) {
        cueController.cancelCharge();
        return;
    }

    if (!canShoot) {
        return;
    }

    switch (event.type) {
    case sf::Event::MouseMoved:
        cueController.aimAtPoint(cueBall.getPosition(), window.mapPixelToCoords(
            sf::Vector2i(event.mouseMove.x, event.mouseMove.y)));
        break;

    case sf::Event::KeyPressed:
        if (event.key.code == sf::Keyboard::Space) {
            cueController.beginCharge();
        }
        break;

    case sf::Event::KeyReleased:
        if (event.key.code == sf::Keyboard::Space) {
            cueController.release(cueBall);
        }
        break;

    case sf::Event::MouseButtonPressed:
        if (event.mouseButton.button == sf::Mouse::Left) {
            cueController.beginCharge();
        }
        else if (event.mouseButton.button == sf::Mouse::Right) {
            cueController.cancelCharge();
        }
        break;

    case sf::Event::MouseButtonReleased:
        if (event.mouseButton.button == sf::Mouse::Left) {
            cueController.release(cueBall);
        }
        break;

    default:
        break;
    }
}

void InputHandler::updateKeyboardAim(float dt, const sf::RenderWindow& window) {
    if (!window.hasFocus()) {
        return;
    }

    float turn = 0.0f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Left)) {
        turn -= 1.0f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Right)) {
        turn += 1.0f;
    }
    if (turn == 0.0f) {
        return;
    }

    float speed = KeyboardAimSpeed;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::LShift) || sf::Keyboard::isKeyPressed(sf::Keyboard::RShift)) {
        speed *= FineAimFactor;
    }

    cueController.rotateAim(turn * speed * dt);
}

PlacementInput InputHandler::handlePlacementEvent(const sf::Event& event, const sf::RenderWindow& window, sf::Vector2f& position) {
    if (event.type == sf::Event::MouseMoved) {
        position = window.mapPixelToCoords(sf::Vector2i(event.mouseMove.x, event.mouseMove.y));
        return PlacementInput::Move;
    }

    if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
        position = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
        return PlacementInput::Confirm;
    }

    return PlacementInput::None;
}
