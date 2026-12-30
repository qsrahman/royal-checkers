#include "game/board.h"

#include <algorithm>
#include <cassert>

namespace checkers {

namespace {

constexpr int kStartingRows = 3;

constexpr std::size_t indexOf(Square square) noexcept {
    return static_cast<std::size_t>(square.row * kBoardSize + square.col);
}

}  // namespace

Board Board::startingPosition() {
    Board board;
    for (int row = 0; row < kBoardSize; ++row) {
        for (int col = 0; col < kBoardSize; ++col) {
            const Square square{ row, col };
            if (!isPlayableSquare(square)) {
                continue;
            }
            if (row < kStartingRows) {
                board.setPiece(square, Piece{ Side::Black, PieceType::Man });
            } else if (row >= kBoardSize - kStartingRows) {
                board.setPiece(square, Piece{ Side::Red, PieceType::Man });
            }
        }
    }
    return board;
}

std::optional<Piece> Board::pieceAt(Square square) const noexcept {
    if (!isOnBoard(square)) {
        return std::nullopt;
    }
    return squares_[indexOf(square)];
}

void Board::setPiece(Square square, Piece piece) {
    if (!isPlayableSquare(square)) {
        assert(false && "setPiece requires a playable dark square");
        return;
    }
    squares_[indexOf(square)] = piece;
}

void Board::clearSquare(Square square) {
    if (!isOnBoard(square)) {
        assert(false && "clearSquare requires an on-board square");
        return;
    }
    squares_[indexOf(square)].reset();
}

int Board::countPieces(Side side) const noexcept {
    return static_cast<int>(std::count_if(
        squares_.begin(), squares_.end(),
        [side](const auto& square) { return square.has_value() && square->side == side; }));
}

bool Board::operator==(const Board& other) const noexcept {
    return squares_ == other.squares_;
}

bool Board::operator!=(const Board& other) const noexcept {
    return !(*this == other);
}

}  // namespace checkers
