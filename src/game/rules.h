#pragma once

#include <cassert>
#include <vector>

#include "game/board.h"

namespace checkers {

// A complete turn. `landings` lists the destination of each step in order, and
// `captured` lists the pieces removed by each jump in order (empty for an ordinary
// move). Each captured square is the midpoint between that step's start and landing.
struct Move {
    Square from;
    std::vector<Square> landings;
    std::vector<Piece> captured;
    bool promoted = false;

    // Precondition: landings is non-empty.
    Square to() const noexcept {
        assert(!landings.empty());
        return landings.back();
    }
    bool isCapture() const noexcept { return !captured.empty(); }
};

inline bool operator==(const Move& lhs, const Move& rhs) noexcept {
    return lhs.from == rhs.from && lhs.landings == rhs.landings && lhs.captured == rhs.captured &&
           lhs.promoted == rhs.promoted;
}

inline bool operator!=(const Move& lhs, const Move& rhs) noexcept {
    return !(lhs == rhs);
}

// The square jumped over by a capture step from `from` to `to` (two squares apart diagonally).
constexpr Square capturedSquare(Square from, Square to) noexcept {
    return Square{ (from.row + to.row) / 2, (from.col + to.col) / 2 };
}

// Non-capturing one-step moves.
std::vector<Move> generateOrdinaryMoves(const Board& board, Side side);

// Complete capture sequences for a selected piece. A sequence continues with the same
// piece until no further capture exists, unless a man is crowned, which ends the turn.
std::vector<Move> generateCaptureSequences(const Board& board, Side side, Square from);

// Complete capture sequences available to the side.
std::vector<Move> generateCaptures(const Board& board, Side side);

// Legal complete turns under the mandatory-capture rule: complete capture sequences if
// any exist for the side, otherwise ordinary moves.
std::vector<Move> generateLegalMoves(const Board& board, Side side);
bool isLegalMove(const Board& board, Side side, const Move& move);

// Applies a valid complete turn, removing all captured pieces and crowning a man that
// reaches the opponent's back rank. A malformed move leaves the board unchanged (and
// asserts in debug builds); legality is the caller's responsibility.
Board applyMove(const Board& board, const Move& move);

}  // namespace checkers
