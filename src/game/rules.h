#pragma once

#include <vector>

#include "game/board.h"

namespace checkers {

struct Move {
    Square from;
    Square to;
};

inline bool operator==(const Move& lhs, const Move& rhs) noexcept {
    return lhs.from == rhs.from && lhs.to == rhs.to;
}

inline bool operator!=(const Move& lhs, const Move& rhs) noexcept {
    return !(lhs == rhs);
}

// Non-capturing one-step moves.
std::vector<Move> generateOrdinaryMoves(const Board& board, Side side);
bool isOrdinaryMoveValid(const Board& board, Side side, const Move& move);

// Single-jump captures. Multi-jump turns are added in Step 2.4.
std::vector<Move> generateCaptures(const Board& board, Side side);
bool isCaptureMoveValid(const Board& board, Side side, const Move& move);

// Legal moves under the mandatory-capture rule: captures if any exist for the side,
// otherwise ordinary moves.
std::vector<Move> generateLegalMoves(const Board& board, Side side);
bool isLegalMove(const Board& board, Side side, const Move& move);

// Applies a valid ordinary move or single capture, removes the jumped piece for captures,
// and crowns a man reaching the opponent's back rank.
// Precondition: move is a valid ordinary move or capture for the moving side.
Board applyMove(const Board& board, const Move& move);

}  // namespace checkers
