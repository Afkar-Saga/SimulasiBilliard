#include "TurnManager.hpp"
#include <cstddef>
#include <string>

namespace {
    BallGroup groupOf(BallType type) {
        return type == BallType::Solid ? BallGroup::Solid : BallGroup::Striped;
    }

    BallGroup oppositeOf(BallGroup group) {
        return group == BallGroup::Solid ? BallGroup::Striped : BallGroup::Solid;
    }

    const char* groupName(BallGroup group) {
        return group == BallGroup::Solid ? "Solid" : "Stripe";
    }
}

TurnManager::TurnManager(GameState& state) : gameState(state) {
}

void TurnManager::evaluateShot(const ShotResult& result) {
    if (gameState.isGameOver()) {
        return;
    }

    const int shooterIndex = gameState.getActiveIndex();
    const int opponentIndex = 1 - shooterIndex;
    Player& shooter = gameState.getActivePlayer();
    Player& opponent = gameState.getOpponent();

    const BallGroup assignedGroup = shooter.getGroup();
    const bool legalEightBallContact = shooter.hasClearedGroup() &&
        result.cueFirstHitType == BallType::EightBall;
    const bool wrongFirstContact = assignedGroup != BallGroup::None && result.cueHitObjectBall &&
        !legalEightBallContact &&
        (assignedGroup == BallGroup::Solid
            ? result.cueFirstHitType != BallType::Solid
            : result.cueFirstHitType != BallType::Striped);
    const bool foul = result.cuePocketed || !result.cueHitObjectBall || wrongFirstContact;

    bool shooterScored = false;
    std::string message;

    for (std::size_t i = 0; i < result.pocketed.size(); ++i) {
        const BallType type = result.pocketed[i];

        if (type == BallType::Cue) {
            continue;
        }

        if (type == BallType::EightBall) {
            const bool legal = !foul && shooter.hasClearedGroup();
            gameState.setBallInHand(false);

            if (legal) {
                gameState.setWinner(shooterIndex);
                gameState.setMessage(shooter.getName() + " memasukkan bola 8 setelah semua bola kelompoknya. " +
                    shooter.getName() + " menang!");
            }
            else {
                gameState.setWinner(opponentIndex);
                gameState.setMessage(shooter.getName() + " memasukkan bola 8 sebelum semua bola kelompoknya. " + opponent.getName() + " menang!");
            }
            return;
        }

        const BallGroup group = groupOf(type);

        if (!shooter.hasGroup()) {
            shooter.setGroup(group);
            opponent.setGroup(oppositeOf(group));
            message += shooter.getName() + " mendapat " + groupName(group) + ". ";
        }

        Player& owner = (shooter.getGroup() == group) ? shooter : opponent;
        owner.addPocketed();

        if (shooter.getGroup() == group) {
            shooterScored = true;
        }
    }

    if (foul) {
        message += result.cuePocketed
            ? "Foul: cue ball masuk pocket. "
            : wrongFirstContact
                ? "Foul: kontak pertama cue ball bukan kelompok sendiri. "
                : "Foul: cue ball tidak mengenai bola objek. ";
        gameState.switchTurn();
        gameState.setBallInHand(true);
        message += gameState.getActivePlayer().getName() + " menempatkan cue ball.";
    }
    else if (shooterScored) {
        message += shooter.getName() + " memasukkan bola dan lanjut menembak.";
    }
    else {
        gameState.switchTurn();
        message += "Tidak ada bola kelompok yang masuk. Giliran " + gameState.getActivePlayer().getName() + ".";
    }

    gameState.setMessage(message);
}
