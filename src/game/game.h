#pragma once

#include <vector>

#include "game/board.h"
#include "game/rules.h"

namespace checkers {

enum class GameStatus { Ongoing, RedWins, BlackWins };

class Game {
public:
    // Starts a new standard game with Black to move.
    Game();
    Game(Board board, Side sideToMove);

    const Board& board() const noexcept;
    Side sideToMove() const noexcept;

    // Win by no pieces or by no legal move is detected for either side.
    GameStatus status() const;

    // Empty when the game is over.
    std::vector<Move> legalMoves() const;
    bool isLegalMove(const Move& move) const;

    // Applies a legal complete turn and alternates the side to move. Returns false
    // without changing state if the game is over or the move is not legal.
    bool playMove(const Move& move);

private:
    Board board_;
    Side sideToMove_ = Side::Black;
};

}  // namespace checkers
