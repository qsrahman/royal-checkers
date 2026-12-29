#include "ui/move_selector.h"

#include <algorithm>

namespace checkers {

namespace {

void addUnique(std::vector<Square>& squares, Square square) {
    if (std::find(squares.begin(), squares.end(), square) == squares.end()) {
        squares.push_back(square);
    }
}

}  // namespace

std::vector<Move> MoveSelector::candidates(const Game& game) const {
    std::vector<Move> result;
    if (!selected_.has_value()) {
        return result;
    }
    for (const Move& move : game.legalMoves()) {
        if (move.from == *selected_ && move.landings.size() > path_.size() &&
            std::equal(path_.begin(), path_.end(), move.landings.begin())) {
            result.push_back(move);
        }
    }
    return result;
}

bool MoveSelector::canMoveFrom(const Game& game, Square square) const {
    const std::vector<Move>& legal = game.legalMoves();
    return std::any_of(legal.begin(), legal.end(),
                       [&](const Move& move) { return move.from == square; });
}

void MoveSelector::reset() noexcept {
    selected_.reset();
    path_.clear();
}

MoveSelector::Outcome MoveSelector::click(const Game& game, Square square) {
    // A selection made against an earlier position may no longer lead anywhere.
    const std::vector<Move> options = candidates(game);
    if (options.empty()) {
        reset();
    }

    for (const Move& move : options) {
        if (move.landings[path_.size()] != square) {
            continue;
        }
        path_.push_back(square);
        const auto finished = std::find_if(options.begin(), options.end(),
                                           [&](const Move& m) { return m.landings == path_; });
        if (finished == options.end()) {
            return Outcome::Advanced;
        }
        completed_ = *finished;
        reset();
        return Outcome::Completed;
    }

    if (isMidJump()) {
        return Outcome::Ignored;
    }
    if (selected_.has_value() && *selected_ == square) {
        reset();
        return Outcome::Deselected;
    }
    if (canMoveFrom(game, square)) {
        selected_ = square;
        return Outcome::Selected;
    }
    return Outcome::Ignored;
}

bool MoveSelector::isActionable(const Game& game, Square square) const {
    for (const Move& move : candidates(game)) {
        if (move.landings[path_.size()] == square) {
            return true;
        }
    }
    return !isMidJump() && canMoveFrom(game, square);
}

BoardHighlights MoveSelector::highlights(const Game& game) const {
    BoardHighlights result;
    if (const Move* last = game.lastMove()) {
        result.lastMove.push_back(last->from);
        result.lastMove.insert(result.lastMove.end(), last->landings.begin(), last->landings.end());
    }
    const std::vector<Move> options = candidates(game);

    if (!options.empty()) {
        result.selected = path_.empty() ? *selected_ : path_.back();
        for (const Move& move : options) {
            addUnique(result.destinations, move.landings[path_.size()]);
        }
        result.destinationsAreCaptures = options.front().isCapture();
        return result;
    }

    if (game.captureRequired()) {
        for (const Move& move : game.legalMoves()) {
            addUnique(result.mustCapture, move.from);
        }
    }
    return result;
}

Board MoveSelector::displayBoard(const Game& game) const {
    Board board = game.board();
    if (path_.empty() || !selected_.has_value()) {
        return board;
    }

    const auto jumper = board.pieceAt(*selected_);
    if (!jumper.has_value()) {
        return board;
    }
    Square current = *selected_;
    board.clearSquare(current);
    for (const Square landing : path_) {
        board.clearSquare(capturedSquare(current, landing));
        current = landing;
    }
    board.setPiece(current, *jumper);
    return board;
}

}  // namespace checkers
