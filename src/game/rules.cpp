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

bool isJumpDelta(int dRow, int dCol) noexcept {
    return (dRow == 2 || dRow == -2) && (dCol == 2 || dCol == -2);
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

std::vector<Move> generateCaptures(const Board& board, Side side) {
    std::vector<Move> captures;

    for (int row = 0; row < kBoardSize; ++row) {
        for (int col = 0; col < kBoardSize; ++col) {
            const Square from{ row, col };
            const auto piece = board.pieceAt(from);
            if (!piece.has_value() || piece->side != side) {
                continue;
            }

            if (piece->type == PieceType::Man) {
                const int nextRow = row + 2 * forwardDelta(side);
                for (const int dCol : kFileDeltas) {
                    const Move move{ from, { nextRow, col + 2 * dCol } };
                    if (isCaptureMoveValid(board, side, move)) {
                        captures.push_back(move);
                    }
                }
            } else {
                for (const int dRow : kRankDeltas) {
                    for (const int dCol : kFileDeltas) {
                        const Move move{ from, { row + 2 * dRow, col + 2 * dCol } };
                        if (isCaptureMoveValid(board, side, move)) {
                            captures.push_back(move);
                        }
                    }
                }
            }
        }
    }
    return captures;
}

bool isCaptureMoveValid(const Board& board, Side side, const Move& move) {
    if (!isPlayableSquare(move.from) || !isPlayableSquare(move.to)) {
        return false;
    }

    const auto piece = board.pieceAt(move.from);
    if (!piece.has_value() || piece->side != side) {
        return false;
    }

    const int dRow = move.to.row - move.from.row;
    const int dCol = move.to.col - move.from.col;
    if (!isJumpDelta(dRow, dCol)) {
        return false;
    }

    const int rowDelta = dRow / 2;
    const int colDelta = dCol / 2;
    if (piece->type == PieceType::Man && rowDelta != forwardDelta(side)) {
        return false;
    }

    const Square jumped{ move.from.row + rowDelta, move.from.col + colDelta };
    const auto jumpedPiece = board.pieceAt(jumped);
    if (!jumpedPiece.has_value() || jumpedPiece->side == side) {
        return false;
    }

    return !board.pieceAt(move.to).has_value();
}

std::vector<Move> generateLegalMoves(const Board& board, Side side) {
    std::vector<Move> moves = generateCaptures(board, side);
    if (moves.empty()) {
        moves = generateOrdinaryMoves(board, side);
    }
    return moves;
}

bool isLegalMove(const Board& board, Side side, const Move& move) {
    if (!generateCaptures(board, side).empty()) {
        return isCaptureMoveValid(board, side, move);
    }
    return isOrdinaryMoveValid(board, side, move);
}

Board applyMove(const Board& board, const Move& move) {
    Board result = board;

    const auto source = result.pieceAt(move.from);
    assert(source.has_value());
    assert(!result.pieceAt(move.to).has_value());

    Piece moved = *source;
    const int dRow = move.to.row - move.from.row;
    const int dCol = move.to.col - move.from.col;
    if (isJumpDelta(dRow, dCol)) {
        const Square captured{ move.from.row + dRow / 2, move.from.col + dCol / 2 };
        assert(result.pieceAt(captured).has_value());
        result.clearSquare(captured);
    }

    result.clearSquare(move.from);
    if (moved.type == PieceType::Man && isPromotionRank(moved.side, move.to.row)) {
        moved.type = PieceType::King;
    }
    result.setPiece(move.to, moved);
    return result;
}

}  // namespace checkers
