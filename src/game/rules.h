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

// Ordinary (non-capturing) moves. Captures and the mandatory-capture rule are added in
// later steps, so these functions do not consider captures yet.
std::vector<Move> generateOrdinaryMoves(const Board& board, Side side);

bool isOrdinaryMoveValid(const Board& board, Side side, const Move& move);

// Applies a valid ordinary move and crowns a man that reaches the opponent's back rank.
// Precondition: isOrdinaryMoveValid(board, piece side, move) is true.
Board applyOrdinaryMove(const Board& board, const Move& move);

}  // namespace checkers
