#pragma once

#include <cstddef>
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

// Compact applied-turn record for display in the move history.
struct HistoryEntry {
    Side side = Side::Black;
    Move move;
};

class Game {
public:
    // Starts a new standard game with Black to move.
    Game();
    Game(Board board, Side sideToMove);

    const Board& board() const noexcept;
    Side sideToMove() const noexcept;

    // Lightweight snapshot for consumers that must not share Game state, such as
    // an AI search worker.
    PositionKey position() const noexcept;

    // Wins take precedence over draws. A draw is declared after threefold repetition
    // or 80 consecutive player moves without a capture or promotion.
    GameStatus status() const;

    // Empty when the game is over.
    std::vector<Move> legalMoves() const;
    bool isLegalMove(const Move& move) const;

    // Applies a legal complete turn and alternates the side to move. Playing a move
    // after undo discards the redo branch. Returns false without changing state if
    // the game is over or the move is not legal.
    bool playMove(const Move& move);

    // Undo and redo one complete turn, including terminal and draw states.
    bool canUndo() const noexcept;
    bool canRedo() const noexcept;
    bool undo();
    bool redo();

    // Applied turns in order, excluding the redo branch.
    std::vector<HistoryEntry> moveHistory() const;

private:
    struct Snapshot {
        PositionKey position;
        int noProgressPlies = 0;
    };

    const Snapshot& currentState() const noexcept;
    // Evaluates the current status and, when provided, outputs the side's legal moves.
    GameStatus evaluateStatus(std::vector<Move>* legalMoves) const;
    bool isThreefoldRepetition() const;

    // states_[currentIndex_] is the current state and moves_[i] leads from states_[i]
    // to states_[i + 1]. Entries after currentIndex_ form the redo branch.
    // Each snapshot stores the PositionKey used for repetition detection.
    std::vector<Snapshot> states_;
    std::vector<Move> moves_;
    std::size_t currentIndex_ = 0;
};

}  // namespace checkers
