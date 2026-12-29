#include "ai/ai.h"

#include <algorithm>
#include <cassert>
#include <vector>

namespace checkers {

namespace {

// Score of a finished game for the side to move. A win scores higher the sooner it comes.
int finishedScore(const TurnState& state, GameStatus status, int ply) {
    if (status == GameStatus::Draw) {
        return 0;
    }
    // statusOf names the winner. It is normally the opponent of the side to move (the side to
    // move is stuck), but it is the side to move when the opponent has no pieces left.
    const bool sideToMoveWins = (status == GameStatus::RedWins) == (state.sideToMove == Side::Red);
    return sideToMoveWins ? kWinScore - ply : -(kWinScore - ply);
}

// Score of `state` for its side to move, searching `depth` more turns. `ply` is the distance
// from the root and only shapes the scores of decided games.
int negamax(const TurnState& state, int depth, int ply, long& nodes) {
    ++nodes;

    std::vector<Move> legal;
    const GameStatus status = statusOf(state, legal);
    if (status != GameStatus::Ongoing) {
        return finishedScore(state, status, ply);
    }
    if (depth == 0) {
        return evaluateMaterial(state.board, state.sideToMove);
    }

    int best = -kWinScore - 1;
    for (const Move& move : legal) {
        best = std::max(best, -negamax(applyTurn(state, move), depth - 1, ply + 1, nodes));
    }
    return best;
}

}  // namespace

int evaluateMaterial(const Board& board, Side perspective) {
    int score = 0;
    for (int row = 0; row < kBoardSize; ++row) {
        for (int col = 0; col < kBoardSize; ++col) {
            const auto piece = board.pieceAt(Square{ row, col });
            if (!piece.has_value()) {
                continue;
            }
            const int value = piece->type == PieceType::King ? kKingValue : kManValue;
            score += piece->side == perspective ? value : -value;
        }
    }
    return score;
}

SearchResult searchMinimax(const TurnState& root, int depth) {
    assert(depth >= 1 && "searchMinimax requires a positive depth");

    SearchResult result;
    result.nodes = 1;

    std::vector<Move> legal;
    const GameStatus status = statusOf(root, legal);
    if (status != GameStatus::Ongoing) {
        result.score = finishedScore(root, status, 0);
        return result;
    }

    result.score = -kWinScore - 1;
    for (const Move& move : legal) {
        const int score = -negamax(applyTurn(root, move), depth - 1, 1, result.nodes);
        if (score > result.score) {
            result.score = score;
            result.bestMove = move;
        }
    }
    return result;
}

}  // namespace checkers
