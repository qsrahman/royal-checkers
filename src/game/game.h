#pragma once

#include <cstddef>
#include <vector>

#include "game/board.h"
#include "game/rules.h"

namespace checkers {

// Consecutive plies without a capture or promotion after which the game is drawn (40 moves
// per player).
inline constexpr int kNoProgressDrawPlies = 80;

enum class GameStatus { Ongoing, RedWins, BlackWins, Draw };

// Why a finished game ended. A game with no pieces or no moves is a win; the other two are draws.
enum class EndReason { None, NoPieces, NoMoves, Repetition, NoProgress };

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

// Everything that decides the next turn's legality and the draw rules except repetition
// history. Cheap to copy, so an AI search can apply turns on its own copy without a Game.
struct TurnState {
    Board board;
    Side sideToMove = Side::Black;
    int noProgressPlies = 0;
};

// Applies a legal complete turn: switches side and updates the no-progress counter.
TurnState applyTurn(const TurnState& state, const Move& move);

// Status ignoring threefold repetition (which needs history). Fills `legal` with the side
// to move's legal turns while the game is ongoing, and clears it otherwise.
GameStatus statusOf(const TurnState& state, std::vector<Move>& legal);

// Compact applied-turn record for display in the move history.
struct HistoryEntry {
    Side side = Side::Black;
    Move move;
};

class Game {
public:
    // Starts a new standard game with Black to move.
    Game();
    // `noProgressPlies` seeds the 80-ply draw counter, for restoring a saved position.
    Game(Board board, Side sideToMove, int noProgressPlies = 0);

    const Board& board() const noexcept;
    Side sideToMove() const noexcept;

    // Lightweight snapshot for consumers that must not share Game state, such as
    // an AI search worker.
    PositionKey position() const noexcept;
    // Position plus no-progress counter, for search. Repetition history is not included.
    const TurnState& turnState() const noexcept;

    // The positions before the current one that could still recur, oldest first: those since
    // the last capture or promotion (a capture changes the piece count and a promotion a
    // piece, so nothing before one can repeat). Together with turnState() it is what a
    // search needs to recognize a third occurrence. Excludes the redo branch.
    std::vector<PositionKey> earlierPositions() const;

    // Wins take precedence over draws. A draw is declared after threefold repetition
    // or 80 consecutive player moves without a capture or promotion.
    GameStatus status() const noexcept;
    // EndReason::None while the game is ongoing.
    EndReason endReason() const noexcept;

    // Empty when the game is over.
    const std::vector<Move>& legalMoves() const noexcept;
    bool isLegalMove(const Move& move) const;
    // True when the side to move must capture. Turns are all captures or none are, so this
    // is whether the legal turns are captures; false once the game is over.
    bool captureRequired() const noexcept;

    // Applies a legal complete turn and alternates the side to move. Playing a move
    // after undo discards the redo branch. Returns false without changing state if
    // the game is over or the move is not legal.
    bool playMove(const Move& move);

    // Undo and redo one complete turn, including terminal and draw states.
    bool canUndo() const noexcept;
    bool canRedo() const noexcept;
    bool undo();
    bool redo();

    // For persistence: the position the game started from, every recorded turn (the applied
    // ones followed by the redo branch), and how many of them are applied. Replaying the turns
    // from the start with playMove rebuilds the game, including its repetition history.
    const TurnState& initialState() const noexcept;
    const std::vector<Move>& recordedMoves() const noexcept;
    std::size_t appliedCount() const noexcept;

    // Applied turns in order, excluding the redo branch.
    std::vector<HistoryEntry> moveHistory() const;
    // The most recently applied turn, or nullptr at the start of the game.
    const Move* lastMove() const noexcept;

private:
    // Status and legal moves are fixed once a state exists, so they are computed once when
    // the snapshot is created. `legal` is empty unless the game is ongoing.
    struct Snapshot {
        TurnState state;
        GameStatus status = GameStatus::Ongoing;
        std::vector<Move> legal;
    };

    const Snapshot& currentState() const noexcept;
    // Builds the snapshot for `state` as the next entry after states_.
    Snapshot makeSnapshot(TurnState state) const;

    // states_[currentIndex_] is the current state and moves_[i] leads from states_[i]
    // to states_[i + 1]. Entries after currentIndex_ form the redo branch.
    std::vector<Snapshot> states_;
    std::vector<Move> moves_;
    std::size_t currentIndex_ = 0;
};

}  // namespace checkers
