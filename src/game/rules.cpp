#include "game/rules.h"

#include <cassert>

namespace checkers {

namespace {

constexpr int kFileDeltas[] = { -1, 1 };
constexpr int kRankDeltas[] = { -1, 1 };

int forwardDelta(Side side) noexcept {
    return side == Side::Black ? 1 : -1;
}

bool isPromotionRank(Side side, int row) noexcept {
    return side == Side::Black ? row == kBoardSize - 1 : row == 0;
}

bool isEmptyPlayableSquare(const Board& board, Square square) {
    return isPlayableSquare(square) && !board.pieceAt(square).has_value();
}

}  // namespace

std::vector<Move> generateOrdinaryMoves(const Board& board, Side side) {
    std::vector<Move> moves;

    for (int row = 0; row < kBoardSize; ++row) {
        for (int col = 0; col < kBoardSize; ++col) {
            const Square from{ row, col };
            const auto piece = board.pieceAt(from);
            if (!piece.has_value() || piece->side != side) {
                continue;
            }

            if (piece->type == PieceType::Man) {
                const int nextRow = row + forwardDelta(side);
                for (const int dCol : kFileDeltas) {
                    const Square to{ nextRow, col + dCol };
                    if (isEmptyPlayableSquare(board, to)) {
                        moves.push_back({ from, to });
                    }
                }
            } else {
                for (const int dRow : kRankDeltas) {
                    for (const int dCol : kFileDeltas) {
                        const Square to{ row + dRow, col + dCol };
                        if (isEmptyPlayableSquare(board, to)) {
                            moves.push_back({ from, to });
                        }
                    }
                }
            }
        }
    }
    return moves;
}

bool isOrdinaryMoveValid(const Board& board, Side side, const Move& move) {
    if (!isPlayableSquare(move.from) || !isPlayableSquare(move.to)) {
        return false;
    }

    const auto piece = board.pieceAt(move.from);
    if (!piece.has_value() || piece->side != side) {
        return false;
    }
    if (board.pieceAt(move.to).has_value()) {
        return false;
    }

    const int dRow = move.to.row - move.from.row;
    const int dCol = move.to.col - move.from.col;
    if (dCol != -1 && dCol != 1) {
        return false;
    }

    if (piece->type == PieceType::King) {
        return dRow == -1 || dRow == 1;
    }
    return dRow == forwardDelta(side);
}

Board applyOrdinaryMove(const Board& board, const Move& move) {
    Board result = board;

    const auto source = result.pieceAt(move.from);
    assert(source.has_value());
    assert(!result.pieceAt(move.to).has_value());

    Piece moved = *source;
    result.clearSquare(move.from);
    if (moved.type == PieceType::Man && isPromotionRank(moved.side, move.to.row)) {
        moved.type = PieceType::King;
    }
    result.setPiece(move.to, moved);
    return result;
}

}  // namespace checkers
