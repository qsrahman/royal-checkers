#pragma once

#include <optional>
#include <vector>

#include "game/board.h"
#include "game/game.h"

namespace checkers {

// What the board should emphasize. Pure data so the panel needs no rules knowledge.
struct BoardHighlights {
    // Square of the piece being moved (its current square during a multi-jump).
    std::optional<Square> selected;
    std::vector<Square> destinations;
    bool destinationsAreCaptures = false;
    // Squares touched by the most recent turn: its origin and every landing.
    std::vector<Square> lastMove;
    // While nothing is selected and a capture is mandatory: the pieces that may capture.
    std::vector<Square> mustCapture;
};

// Turns clicks into one complete legal turn. All legality comes from Game::legalMoves(); the
// selector only narrows those turns by the origin square and the landings chosen so far.
// The owner plays completedMove() when click() returns Completed and calls reset() whenever
// the game changes by other means (undo, redo, new game).
class MoveSelector {
public:
    enum class Outcome { Ignored, Selected, Deselected, Advanced, Completed };

    Outcome click(const Game& game, Square square);

    // Valid only right after click() returned Completed.
    const Move& completedMove() const noexcept { return completed_; }

    // A multi-jump is under way: the turn cannot be abandoned or switched to another piece.
    bool isMidJump() const noexcept { return !path_.empty(); }

    void reset() noexcept;

    // Whether clicking `square` would do something: pick a piece, or choose a landing.
    bool isActionable(const Game& game, Square square) const;

    BoardHighlights highlights(const Game& game) const;

    // The game's board with a partly chosen multi-jump shown: the jumper sits on its latest
    // landing and the pieces jumped so far are removed. Equals game.board() otherwise.
    Board displayBoard(const Game& game) const;

private:
    // Legal turns from the selected square that extend the landings chosen so far.
    std::vector<Move> candidates(const Game& game) const;
    bool canMoveFrom(const Game& game, Square square) const;

    std::optional<Square> selected_;
    std::vector<Square> path_;
    Move completed_;
};

}  // namespace checkers
