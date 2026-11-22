#ifndef GAME_STATE_HPP
#define GAME_STATE_HPP

#include <string>
#include "Player.hpp"

class GameState {
private:
    Player players[2];
    int activeIndex;
    int winnerIndex; 
    bool ballInHand;
    std::string message;
public:
    GameState();

    void reset();

    Player& getPlayer(int index);
    const Player& getPlayer(int index) const;
    Player& getActivePlayer();
    const Player& getActivePlayer() const;
    Player& getOpponent();
    int getActiveIndex() const;
    void switchTurn();

    bool isBallInHand() const;
    void setBallInHand(bool value);

    bool isGameOver() const;
    int getWinnerIndex() const;
    void setWinner(int index);

    const std::string& getMessage() const;
    void setMessage(const std::string& text);
};

#endif
