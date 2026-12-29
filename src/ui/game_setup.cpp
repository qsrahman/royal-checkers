#include "ui/game_setup.h"

#include <algorithm>

namespace checkers {

bool canUndoTurns(const Game& game, const GameSetup& setup) {
    if (!setup.computer) {
        return game.canUndo();
    }
    const std::vector<HistoryEntry> history = game.moveHistory();
    return std::any_of(history.begin(), history.end(),
                       [&](const HistoryEntry& entry) { return !setup.isComputer(entry.side); });
}

bool undoTurns(Game& game, const GameSetup& setup) {
    if (!canUndoTurns(game, setup)) {
        return false;
    }
    // After undoing a turn the side to move is the side that played it, so stop once the
    // undone turn was the human's.
    do {
        game.undo();
    } while (setup.isComputer(game.sideToMove()));
    return true;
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
