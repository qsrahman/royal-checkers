#pragma once

#include <vector>

#include "game/board.h"
#include "game/rules.h"

namespace checkers {

enum class GameStatus { Ongoing, RedWins, BlackWins, Draw };

// Identity used for repetition detection: the board and the side to move.
struct PositionKey {
    Board board;
    Side sideToMove = Side::Black;
};

inline bool operator==(const PositionKey& lhs, const PositionKey& rhs) noexcept {
    return lhs.board == rhs.board && lhs.sideToMove == rhs.sideToMove;
}

inline bool operator!=(const PositionKey& lhs, const PositionKey& rhs) noexcept {
    return !(lhs == rhs);
}

class Game {
public:
    // Starts a new standard game with Black to move.
    Game();
    Game(Board board, Side sideToMove);

    const Board& board() const noexcept;
    Side sideToMove() const noexcept;

    // Wins take precedence over draws. A draw is declared after threefold repetition
    // or 80 consecutive player moves without a capture or promotion.
    GameStatus status() const;

    // Empty when the game is over.
    std::vector<Move> legalMoves() const;
    bool isLegalMove(const Move& move) const;

    // Applies a legal complete turn and alternates the side to move. Returns false
    // without changing state if the game is over or the move is not legal.
    bool playMove(const Move& move);

private:
    bool isThreefoldRepetition() const;

    Board board_;
    Side sideToMove_ = Side::Black;
    int noProgressPlies_ = 0;
    std::vector<PositionKey> positions_;
};

}  // namespace checkers
