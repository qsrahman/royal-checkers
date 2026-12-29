#pragma once

#include <optional>

#include "ai/ai.h"
#include "game/game.h"

namespace checkers {

struct ComputerOpponent {
    Side side = Side::Red;
    Difficulty difficulty = Difficulty::Medium;
};

// How a game is played, fixed for its whole length. Without a computer opponent two people
// share the board.
struct GameSetup {
    std::optional<ComputerOpponent> computer;

    // The side the computer plays, if any.
    bool isComputer(Side side) const noexcept { return computer && computer->side == side; }
    // True while the game is ongoing and it is the computer's turn.
    bool isComputerTurn(const Game& game) const noexcept {
        return game.status() == GameStatus::Ongoing && isComputer(game.sideToMove());
    }
};

// Undo and redo for a game. Against the computer one step covers the human's turn together
// with the computer's reply, so the human is always back on the move afterwards. Without a
// computer each step is one turn.

// False if there is nothing to undo, which against the computer includes a game in which the
// human has not moved yet (the computer's opening turn is not undone on its own).
bool canUndoTurns(const Game& game, const GameSetup& setup);
bool undoTurns(Game& game, const GameSetup& setup);

// Replays the recorded human turn and, if there is one, the computer's recorded reply. If the
// reply was never recorded (the human undid while the computer was still thinking), the
// computer is to move afterwards and the caller must search for it.
bool redoTurns(Game& game, const GameSetup& setup);

}  // namespace checkers
