#include "ai/ai.h"

#include <algorithm>
#include <cassert>
#include <vector>

namespace checkers {

namespace {

// Weights for Evaluation::Positional, in the same units as a man's value (100). They are small
// enough that material usually decides, and positional terms break ties between similar moves.
constexpr int kAdvancementPerRow = 5;  // per row a man has advanced from its back rank
constexpr int kNearCrowning = 15;      // extra for a man one step from the king row
constexpr int kCenterBonus = 4;        // per piece on the central 4x4 squares
constexpr int kMobilityPerMove = 3;    // per legal turn more than the opponent has

// A value above any reachable score, used as an open alpha-beta bound.
constexpr int kInfinity = kWinScore + 1;

bool isCenterSquare(Square square) noexcept {
    return square.row >= 2 && square.row <= 5 && square.col >= 2 && square.col <= 5;
}

Side otherSide(Side side) noexcept {
    return side == Side::Red ? Side::Black : Side::Red;
}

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

// The score of a position that needs no further search (finished game or horizon), if it is one.
std::optional<int> immediateScore(const TurnState& state, GameStatus status, int depth, int ply,
                                  Evaluation evaluation) {
    if (status != GameStatus::Ongoing) {
        return finishedScore(state, status, ply);
    }
    if (depth == 0) {
        return evaluate(state.board, state.sideToMove, evaluation);
    }
    return std::nullopt;
}

// Captures first (longer chains first), then crowning moves, so that good moves are searched
// early and prune more. The sort is stable: equal moves keep their generated order.
int orderingScore(const Move& move) {
    return 100 * static_cast<int>(move.captured.size()) + (move.promoted ? 50 : 0);
}

void orderMoves(std::vector<Move>& moves) {
    std::stable_sort(moves.begin(), moves.end(), [](const Move& lhs, const Move& rhs) {
        return orderingScore(lhs) > orderingScore(rhs);
    });
}

// Score of `state` for its side to move, searching `depth` more turns. `ply` is the distance
// from the root and only shapes the scores of decided games.
int negamax(const TurnState& state, int depth, int ply, Evaluation evaluation, long& nodes) {
    ++nodes;

    std::vector<Move> legal;
    const GameStatus status = statusOf(state, legal);
    if (const auto score = immediateScore(state, status, depth, ply, evaluation)) {
        return *score;
    }

    int best = -kInfinity;
    for (const Move& move : legal) {
        best =
            std::max(best, -negamax(applyTurn(state, move), depth - 1, ply + 1, evaluation, nodes));
    }
    return best;
}

// Fail-soft alpha-beta: the result is exact when it lies inside (alpha, beta) and otherwise
// only a bound on the true score, which is all the caller needs.
int alphaBeta(const TurnState& state, int depth, int ply, int alpha, int beta,
              Evaluation evaluation, long& nodes) {
    ++nodes;

    std::vector<Move> legal;
    const GameStatus status = statusOf(state, legal);
    if (const auto score = immediateScore(state, status, depth, ply, evaluation)) {
        return *score;
    }

    orderMoves(legal);
    int best = -kInfinity;
    for (const Move& move : legal) {
        const int score = -alphaBeta(applyTurn(state, move), depth - 1, ply + 1, -beta, -alpha,
                                     evaluation, nodes);
        best = std::max(best, score);
        alpha = std::max(alpha, score);
        if (alpha >= beta) {
            break;
        }
    }
    return best;
}

int mobility(const Board& board, Side side) {
    return static_cast<int>(generateLegalMoves(board, side).size());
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

int evaluatePositional(const Board& board, Side perspective) {
    int score = evaluateMaterial(board, perspective);

    for (int row = 0; row < kBoardSize; ++row) {
        for (int col = 0; col < kBoardSize; ++col) {
            const Square square{ row, col };
            const auto piece = board.pieceAt(square);
            if (!piece.has_value()) {
                continue;
            }

            int bonus = isCenterSquare(square) ? kCenterBonus : 0;
            if (piece->type == PieceType::Man) {
                const int advanced = piece->side == Side::Black ? row : kBoardSize - 1 - row;
                bonus += advanced * kAdvancementPerRow;
                if (advanced == kBoardSize - 2) {
                    bonus += kNearCrowning;
                }
            }
            score += piece->side == perspective ? bonus : -bonus;
        }
    }

    score +=
        kMobilityPerMove * (mobility(board, perspective) - mobility(board, otherSide(perspective)));
    return score;
}

int evaluate(const Board& board, Side perspective, Evaluation evaluation) {
    return evaluation == Evaluation::Positional ? evaluatePositional(board, perspective)
                                                : evaluateMaterial(board, perspective);
}

SearchResult searchMinimax(const TurnState& root, int depth, Evaluation evaluation) {
    assert(depth >= 1 && "searchMinimax requires a positive depth");

    SearchResult result;
    result.nodes = 1;

    std::vector<Move> legal;
    const GameStatus status = statusOf(root, legal);
    if (status != GameStatus::Ongoing) {
        result.score = finishedScore(root, status, 0);
        return result;
    }

    result.score = -kInfinity;
    for (const Move& move : legal) {
        const int score = -negamax(applyTurn(root, move), depth - 1, 1, evaluation, result.nodes);
        if (score > result.score) {
            result.score = score;
            result.bestMove = move;
        }
    }
    return result;
}

SearchResult searchAlphaBeta(const TurnState& root, int depth, Evaluation evaluation) {
    assert(depth >= 1 && "searchAlphaBeta requires a positive depth");

    SearchResult result;
    result.nodes = 1;

    std::vector<Move> legal;
    const GameStatus status = statusOf(root, legal);
    if (status != GameStatus::Ongoing) {
        result.score = finishedScore(root, status, 0);
        return result;
    }

    orderMoves(legal);
    result.score = -kInfinity;
    for (const Move& move : legal) {
        // Only a move that beats the best so far matters, so search the rest with that bound.
        const int score = -alphaBeta(applyTurn(root, move), depth - 1, 1, -kInfinity, -result.score,
                                     evaluation, result.nodes);
        if (score > result.score) {
            result.score = score;
            result.bestMove = move;
        }
    }
    return result;
}

}  // namespace checkers
