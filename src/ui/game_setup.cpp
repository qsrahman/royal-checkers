#include "ui/game_setup.h"

namespace checkers {

bool canUndoTurns(const Game& game, const GameSetup& setup) {
    if (!setup.computer) {
        return game.canUndo();
    }
    // Turns alternate and one side is the computer, so two applied turns include a human one;
    // a single turn is the human's unless the computer opened.
    const std::size_t applied = game.appliedCount();
    return applied >= 2 || (applied == 1 && !setup.isComputer(game.initialState().sideToMove));
}

bool undoTurns(Game& game, const GameSetup& setup) {
    if (!canUndoTurns(game, setup)) {
        return false;
    }
    // After undoing a turn the side to move is the side that played it, so stop once the
    // undone turn was the human's.
    bool undone = false;
    while (game.undo()) {
        undone = true;
        if (!setup.isComputer(game.sideToMove())) {
            break;
        }
    }
    return undone;
}

bool redoTurns(Game& game, const GameSetup& setup) {
    if (!game.redo()) {
        return false;
    }
    while (setup.isComputer(game.sideToMove()) && game.canRedo()) {
        game.redo();
    }
    return true;
}

}  // namespace checkers
