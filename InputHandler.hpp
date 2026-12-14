#ifndef INPUT_HANDLER_HPP
#define INPUT_HANDLER_HPP

#include <SFML/Graphics.hpp>
#include "Ball.hpp"
#include "CueController.hpp"

enum class PlacementInput {
    None,
    Move,
    Confirm
};

class InputHandler {
private:
    CueController& cueController;
public:
    explicit InputHandler(CueController& controller);

    void handleCueEvent(const sf::Event& event, const sf::RenderWindow& window, Ball& cueBall, bool canShoot);

    void updateKeyboardAim(float dt, const sf::RenderWindow& window);
    void updateKeyboardAim(float dt, const sf::RenderWindow& window,
        sf::Keyboard::Key leftKey, sf::Keyboard::Key rightKey);
    void updateKeyboardAim(float dt, const sf::RenderWindow& window,
        sf::Keyboard::Key leftKey, sf::Keyboard::Key rightKey,
        bool fineAim, bool fastAim);

    PlacementInput handlePlacementEvent(const sf::Event& event, const sf::RenderWindow& window, sf::Vector2f& position);
};

#endif
