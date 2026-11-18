#ifndef INPUT_HANDLER_HPP
#define INPUT_HANDLER_HPP

#include <SFML/Graphics.hpp>
#include "Ball.hpp"
#include "CueController.hpp"

class InputHandler {
private:
    CueController& cueController;
public:
    explicit InputHandler(CueController& controller);

    void handleCueEvent(const sf::Event& event, const sf::RenderWindow& window, Ball& cueBall, bool canShoot);

    void updateKeyboardAim(float dt, const sf::RenderWindow& window);
};

#endif
