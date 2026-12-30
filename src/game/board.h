#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace checkers {

inline constexpr int kBoardSize = 8;
enum class Side : std::uint8_t { Red, Black };
enum class PieceType : std::uint8_t { Man, King };

struct Piece {
    Side side;
    PieceType type;
};

inline bool operator==(const Piece& lhs, const Piece& rhs) noexcept {
    return lhs.side == rhs.side && lhs.type == rhs.type;
}

inline bool operator!=(const Piece& lhs, const Piece& rhs) noexcept {
    return !(lhs == rhs);
}

// Row 0 is the top row (Black's back rank) and row 7 is the bottom row (Red's back rank),
// matching the classic orientation with Black at the top.
struct Square {
    int row = 0;
    int col = 0;
};

inline bool operator==(const Square& lhs, const Square& rhs) noexcept {
    return lhs.row == rhs.row && lhs.col == rhs.col;
}

inline bool operator!=(const Square& lhs, const Square& rhs) noexcept {
    return !(lhs == rhs);
}

constexpr bool isOnBoard(Square square) noexcept {
    return square.row >= 0 && square.row < kBoardSize && square.col >= 0 && square.col < kBoardSize;
}

// Playable squares are the dark squares. With column 0 on the left as seen with Red at the
// bottom, the lower-left corner (7, 0) is dark, so row + column is odd for playable squares.
constexpr bool isPlayableSquare(Square square) noexcept {
    return isOnBoard(square) && ((square.row + square.col) % 2 == 1);
}

constexpr Side opponentOf(Side side) noexcept {
    return side == Side::Red ? Side::Black : Side::Red;
}

class Board {
public:
    Board() = default;

    static Board startingPosition();

    std::optional<Piece> pieceAt(Square square) const noexcept;
    // Invalid squares are ignored in release builds and asserted in debug builds.
    void setPiece(Square square, Piece piece);
    void clearSquare(Square square);

    int countPieces(Side side) const noexcept;

    // Calls callback(Square, Piece) for every piece, in row-major order.
    template <typename Callback>
    void forEachPiece(Callback&& callback) const {
        for (int row = 0; row < kBoardSize; ++row) {
            for (int col = 0; col < kBoardSize; ++col) {
                const Square square{ row, col };
                if (const auto piece = pieceAt(square)) {
                    callback(square, *piece);
                }
            }
        }
    }

    bool operator==(const Board& other) const noexcept;
    bool operator!=(const Board& other) const noexcept;

private:
    std::array<std::optional<Piece>, static_cast<std::size_t>(kBoardSize* kBoardSize)> squares_{};
};

}  // namespace checkers
