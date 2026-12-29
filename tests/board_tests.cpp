#include <gtest/gtest.h>

#include "game/board.h"

namespace checkers {
namespace {

TEST(SquareTest, BoardBounds) {
    EXPECT_TRUE(isOnBoard({ 0, 0 }));
    EXPECT_TRUE(isOnBoard({ 7, 7 }));
    EXPECT_TRUE(isOnBoard({ 0, 7 }));
    EXPECT_TRUE(isOnBoard({ 7, 0 }));

    EXPECT_FALSE(isOnBoard({ -1, 0 }));
    EXPECT_FALSE(isOnBoard({ 0, -1 }));
    EXPECT_FALSE(isOnBoard({ 8, 0 }));
    EXPECT_FALSE(isOnBoard({ 0, 8 }));
    EXPECT_FALSE(isOnBoard({ -1, -1 }));
    EXPECT_FALSE(isOnBoard({ 8, 8 }));
}

TEST(SquareTest, OnlyDarkSquaresArePlayable) {
    int playableCount = 0;
    for (int row = 0; row < kBoardSize; ++row) {
        for (int col = 0; col < kBoardSize; ++col) {
            const bool expectedPlayable = ((row + col) % 2) == 1;
            EXPECT_EQ(isPlayableSquare({ row, col }), expectedPlayable)
                << "row " << row << ", col " << col;
            if (expectedPlayable) {
                ++playableCount;
            }
        }
    }
    EXPECT_EQ(playableCount, 32);

    // Dark corners are lower-left as seen with Red at the bottom and upper-right for Black.
    EXPECT_TRUE(isPlayableSquare({ 7, 0 }));
    EXPECT_TRUE(isPlayableSquare({ 0, 7 }));
    EXPECT_FALSE(isPlayableSquare({ 0, 0 }));
    EXPECT_FALSE(isPlayableSquare({ 7, 7 }));
}

TEST(SquareTest, OffBoardSquaresAreNotPlayable) {
    EXPECT_FALSE(isPlayableSquare({ -1, 1 }));
    EXPECT_FALSE(isPlayableSquare({ 1, -1 }));
    EXPECT_FALSE(isPlayableSquare({ 8, 1 }));
    EXPECT_FALSE(isPlayableSquare({ 1, 8 }));
}

TEST(BoardTest, EmptyBoardHasNoPieces) {
    const Board board;
    EXPECT_EQ(board.countPieces(Side::Black), 0);
    EXPECT_EQ(board.countPieces(Side::Red), 0);
    for (int row = 0; row < kBoardSize; ++row) {
        for (int col = 0; col < kBoardSize; ++col) {
            EXPECT_FALSE(board.pieceAt({ row, col }).has_value());
        }
    }
}

TEST(BoardTest, StartingPositionHasTwelveMenPerSide) {
    const Board board = Board::startingPosition();

    EXPECT_EQ(board.countPieces(Side::Black), 12);
    EXPECT_EQ(board.countPieces(Side::Red), 12);

    int total = 0;
    for (int row = 0; row < kBoardSize; ++row) {
        for (int col = 0; col < kBoardSize; ++col) {
            if (board.pieceAt({ row, col }).has_value()) {
                ++total;
            }
        }
    }
    EXPECT_EQ(total, 24);
}

TEST(BoardTest, StartingPositionOccupiesOnlyPlayableSquaresInTheThreeNearestRows) {
    const Board board = Board::startingPosition();

    for (int row = 0; row < kBoardSize; ++row) {
        for (int col = 0; col < kBoardSize; ++col) {
            const Square square{ row, col };
            const auto piece = board.pieceAt(square);

            if (!isPlayableSquare(square)) {
                EXPECT_FALSE(piece.has_value()) << "light square " << row << "," << col;
            } else if (row <= 2) {
                ASSERT_TRUE(piece.has_value()) << "black square " << row << "," << col;
                EXPECT_EQ(piece->side, Side::Black);
                EXPECT_EQ(piece->type, PieceType::Man);
            } else if (row >= 5) {
                ASSERT_TRUE(piece.has_value()) << "red square " << row << "," << col;
                EXPECT_EQ(piece->side, Side::Red);
                EXPECT_EQ(piece->type, PieceType::Man);
            } else {
                EXPECT_FALSE(piece.has_value()) << "middle square " << row << "," << col;
            }
        }
    }
}

TEST(BoardTest, StartingPositionPlacesPiecesAtKnownLocations) {
    const Board board = Board::startingPosition();

    EXPECT_EQ(board.pieceAt({ 0, 1 }), (Piece{ Side::Black, PieceType::Man }));
    EXPECT_EQ(board.pieceAt({ 2, 7 }), (Piece{ Side::Black, PieceType::Man }));
    EXPECT_EQ(board.pieceAt({ 5, 0 }), (Piece{ Side::Red, PieceType::Man }));
    EXPECT_EQ(board.pieceAt({ 7, 6 }), (Piece{ Side::Red, PieceType::Man }));

    EXPECT_FALSE(board.pieceAt({ 0, 0 }).has_value());
    EXPECT_FALSE(board.pieceAt({ 3, 1 }).has_value());
    EXPECT_FALSE(board.pieceAt({ 4, 6 }).has_value());
    EXPECT_FALSE(board.pieceAt({ 7, 7 }).has_value());
}

TEST(BoardTest, PieceAtReturnsNothingOffBoard) {
    const Board board = Board::startingPosition();

    EXPECT_FALSE(board.pieceAt({ -1, 0 }).has_value());
    EXPECT_FALSE(board.pieceAt({ 0, 8 }).has_value());
    EXPECT_FALSE(board.pieceAt({ 8, 8 }).has_value());
}

TEST(BoardTest, SetAndClearSquare) {
    Board board;
    const Square square{ 3, 2 };
    ASSERT_TRUE(isPlayableSquare(square));

    board.setPiece(square, Piece{ Side::Red, PieceType::King });
    ASSERT_TRUE(board.pieceAt(square).has_value());
    EXPECT_EQ(*board.pieceAt(square), (Piece{ Side::Red, PieceType::King }));
    EXPECT_EQ(board.countPieces(Side::Red), 1);

    board.clearSquare(square);
    EXPECT_FALSE(board.pieceAt(square).has_value());
    EXPECT_EQ(board.countPieces(Side::Red), 0);
}

TEST(BoardTest, EqualityComparesAllSquares) {
    const Board starting = Board::startingPosition();
    const Board sameStarting = Board::startingPosition();
    Board changed = starting;
    changed.clearSquare({ 0, 1 });

    EXPECT_EQ(starting, sameStarting);
    EXPECT_NE(starting, changed);
    EXPECT_EQ(changed, changed);
}

}  // namespace
}  // namespace checkers
