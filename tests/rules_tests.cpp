#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <ostream>
#include <vector>

#include "game/board.h"
#include "game/rules.h"

namespace checkers {

std::ostream& operator<<(std::ostream& os, const Move& move) {
    return os << "(" << move.from.row << "," << move.from.col << ") -> (" << move.to.row << ","
              << move.to.col << ")";
}

namespace {

Move step(int fromRow, int fromCol, int toRow, int toCol) {
    return Move{ { fromRow, fromCol }, { toRow, toCol } };
}

Piece man(Side side) {
    return Piece{ side, PieceType::Man };
}

Piece king(Side side) {
    return Piece{ side, PieceType::King };
}

bool moveLess(const Move& lhs, const Move& rhs) {
    if (lhs.from.row != rhs.from.row) {
        return lhs.from.row < rhs.from.row;
    }
    if (lhs.from.col != rhs.from.col) {
        return lhs.from.col < rhs.from.col;
    }
    if (lhs.to.row != rhs.to.row) {
        return lhs.to.row < rhs.to.row;
    }
    return lhs.to.col < rhs.to.col;
}

void expectMoves(std::vector<Move> actual, std::vector<Move> expected) {
    std::sort(actual.begin(), actual.end(), moveLess);
    std::sort(expected.begin(), expected.end(), moveLess);
    EXPECT_EQ(actual, expected);
}

TEST(OrdinaryMovesTest, BlackManMovesDiagonallyForward) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));

    expectMoves(generateOrdinaryMoves(board, Side::Black), { step(3, 2, 4, 1), step(3, 2, 4, 3) });
}

TEST(OrdinaryMovesTest, RedManMovesDiagonallyForward) {
    Board board;
    board.setPiece({ 4, 5 }, man(Side::Red));

    expectMoves(generateOrdinaryMoves(board, Side::Red), { step(4, 5, 3, 4), step(4, 5, 3, 6) });
}

TEST(OrdinaryMovesTest, KingMovesInAllFourDiagonalDirections) {
    for (const Side side : { Side::Red, Side::Black }) {
        Board board;
        board.setPiece({ 3, 2 }, king(side));

        expectMoves(generateOrdinaryMoves(board, side),
                    { step(3, 2, 2, 1), step(3, 2, 2, 3), step(3, 2, 4, 1), step(3, 2, 4, 3) });
    }
}

TEST(OrdinaryMovesTest, MovesAtBoardEdgesStayOnBoard) {
    {
        Board board;
        board.setPiece({ 3, 0 }, man(Side::Black));
        expectMoves(generateOrdinaryMoves(board, Side::Black), { step(3, 0, 4, 1) });
    }
    {
        Board board;
        board.setPiece({ 4, 7 }, man(Side::Red));
        expectMoves(generateOrdinaryMoves(board, Side::Red), { step(4, 7, 3, 6) });
    }
    {
        Board board;
        board.setPiece({ 0, 1 }, king(Side::Black));
        expectMoves(generateOrdinaryMoves(board, Side::Black),
                    { step(0, 1, 1, 0), step(0, 1, 1, 2) });
    }
    {
        Board board;
        board.setPiece({ 7, 6 }, king(Side::Red));
        expectMoves(generateOrdinaryMoves(board, Side::Red),
                    { step(7, 6, 6, 5), step(7, 6, 6, 7) });
    }
}

TEST(OrdinaryMovesTest, OnlyRequestedSideGeneratesMoves) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));
    board.setPiece({ 4, 5 }, man(Side::Red));

    expectMoves(generateOrdinaryMoves(board, Side::Black), { step(3, 2, 4, 1), step(3, 2, 4, 3) });
    expectMoves(generateOrdinaryMoves(board, Side::Red), { step(4, 5, 3, 4), step(4, 5, 3, 6) });
}

TEST(OrdinaryMovesTest, OpponentPiecesBlockDestinations) {
    Board board;
    board.setPiece({ 3, 2 }, king(Side::Black));
    board.setPiece({ 4, 1 }, man(Side::Red));
    board.setPiece({ 2, 3 }, man(Side::Red));

    expectMoves(generateOrdinaryMoves(board, Side::Black), { step(3, 2, 2, 1), step(3, 2, 4, 3) });
}

TEST(OrdinaryMovesTest, OwnPiecesBlockDestinations) {
    Board board;
    board.setPiece({ 3, 2 }, king(Side::Black));
    board.setPiece({ 4, 1 }, man(Side::Black));

    expectMoves(generateOrdinaryMoves(board, Side::Black),
                { step(3, 2, 2, 1), step(3, 2, 2, 3), step(3, 2, 4, 3), step(4, 1, 5, 0),
                  step(4, 1, 5, 2) });
}

TEST(OrdinaryMovesTest, StandardStartingPositionHasSevenMovesPerSide) {
    const Board board = Board::startingPosition();

    const std::vector<Move> blackMoves = generateOrdinaryMoves(board, Side::Black);
    const std::vector<Move> redMoves = generateOrdinaryMoves(board, Side::Red);

    expectMoves(blackMoves,
                { step(2, 1, 3, 0), step(2, 1, 3, 2), step(2, 3, 3, 2), step(2, 3, 3, 4),
                  step(2, 5, 3, 4), step(2, 5, 3, 6), step(2, 7, 3, 6) });
    expectMoves(redMoves, { step(5, 0, 4, 1), step(5, 2, 4, 1), step(5, 2, 4, 3), step(5, 4, 4, 3),
                            step(5, 4, 4, 5), step(5, 6, 4, 5), step(5, 6, 4, 7) });

    for (const Move& move : blackMoves) {
        EXPECT_TRUE(isOrdinaryMoveValid(board, Side::Black, move)) << move;
    }
    for (const Move& move : redMoves) {
        EXPECT_TRUE(isOrdinaryMoveValid(board, Side::Red, move)) << move;
    }
}

TEST(OrdinaryMoveValidationTest, AcceptsValidManAndKingMoves) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));
    board.setPiece({ 4, 5 }, king(Side::Red));

    EXPECT_TRUE(isOrdinaryMoveValid(board, Side::Black, step(3, 2, 4, 1)));
    EXPECT_TRUE(isOrdinaryMoveValid(board, Side::Black, step(3, 2, 4, 3)));
    EXPECT_TRUE(isOrdinaryMoveValid(board, Side::Red, step(4, 5, 3, 4)));
    EXPECT_TRUE(isOrdinaryMoveValid(board, Side::Red, step(4, 5, 5, 4)));
}

TEST(OrdinaryMoveValidationTest, RejectsNonDiagonalAndMultiSquareMoves) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));

    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, step(3, 2, 3, 4)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, step(3, 2, 5, 2)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, step(3, 2, 5, 0)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, step(3, 2, 3, 2)));
}

TEST(OrdinaryMoveValidationTest, RejectsBackwardMovesForMen) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));
    board.setPiece({ 4, 5 }, man(Side::Red));

    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, step(3, 2, 2, 1)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, step(3, 2, 2, 3)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Red, step(4, 5, 5, 4)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Red, step(4, 5, 5, 6)));
}

TEST(OrdinaryMoveValidationTest, RejectsWrongSideOrEmptySource) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));

    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Red, step(3, 2, 4, 1)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, step(1, 0, 2, 1)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Red, step(1, 0, 2, 1)));
}

TEST(OrdinaryMoveValidationTest, RejectsOccupiedDestinations) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));
    board.setPiece({ 4, 1 }, man(Side::Black));
    board.setPiece({ 4, 3 }, man(Side::Red));

    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, step(3, 2, 4, 1)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, step(3, 2, 4, 3)));
}

TEST(OrdinaryMoveValidationTest, RejectsOffBoardSquares) {
    Board board;
    board.setPiece({ 3, 0 }, man(Side::Black));
    board.setPiece({ 0, 1 }, man(Side::Black));
    board.setPiece({ 7, 0 }, man(Side::Red));

    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, step(3, 0, 4, -1)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, step(0, 1, -1, 0)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, step(-1, 1, 0, 0)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Red, step(7, 0, 8, 1)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Black, step(8, 1, 7, 0)));
    EXPECT_FALSE(isOrdinaryMoveValid(board, Side::Red, step(7, 0, 6, 8)));
}

TEST(OrdinaryMoveApplyTest, MovesPieceAndLeavesOriginalBoardUnchanged) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));
    board.setPiece({ 0, 1 }, man(Side::Red));
    const Board before = board;

    const Board after = applyOrdinaryMove(board, step(3, 2, 4, 1));

    EXPECT_FALSE(after.pieceAt({ 3, 2 }).has_value());
    ASSERT_TRUE(after.pieceAt({ 4, 1 }).has_value());
    EXPECT_EQ(*after.pieceAt({ 4, 1 }), man(Side::Black));
    ASSERT_TRUE(after.pieceAt({ 0, 1 }).has_value());
    EXPECT_EQ(*after.pieceAt({ 0, 1 }), man(Side::Red));
    EXPECT_EQ(after.countPieces(Side::Black), 1);
    EXPECT_EQ(board, before);
}

TEST(OrdinaryMoveApplyTest, BlackManIsCrownedOnRedBackRank) {
    Board board;
    board.setPiece({ 6, 1 }, man(Side::Black));

    const std::array<Move, 2> moves = { step(6, 1, 7, 0), step(6, 1, 7, 2) };
    for (const Move& move : moves) {
        ASSERT_TRUE(isOrdinaryMoveValid(board, Side::Black, move)) << move;
        const Board after = applyOrdinaryMove(board, move);
        EXPECT_FALSE(after.pieceAt(move.from).has_value());
        ASSERT_TRUE(after.pieceAt(move.to).has_value());
        EXPECT_EQ(*after.pieceAt(move.to), king(Side::Black));
    }
}

TEST(OrdinaryMoveApplyTest, RedManIsCrownedOnBlackBackRank) {
    Board board;
    board.setPiece({ 1, 2 }, man(Side::Red));

    const std::array<Move, 2> moves = { step(1, 2, 0, 1), step(1, 2, 0, 3) };
    for (const Move& move : moves) {
        ASSERT_TRUE(isOrdinaryMoveValid(board, Side::Red, move)) << move;
        const Board after = applyOrdinaryMove(board, move);
        EXPECT_FALSE(after.pieceAt(move.from).has_value());
        ASSERT_TRUE(after.pieceAt(move.to).has_value());
        EXPECT_EQ(*after.pieceAt(move.to), king(Side::Red));
    }
}

TEST(OrdinaryMoveApplyTest, ManNotReachingBackRankStaysMan) {
    Board board;
    board.setPiece({ 3, 2 }, man(Side::Black));

    const Board after = applyOrdinaryMove(board, step(3, 2, 4, 1));

    ASSERT_TRUE(after.pieceAt({ 4, 1 }).has_value());
    EXPECT_EQ(*after.pieceAt({ 4, 1 }), man(Side::Black));
}

TEST(OrdinaryMoveApplyTest, KingRemainsKingOnBackRank) {
    Board board;
    board.setPiece({ 6, 1 }, king(Side::Black));

    const Board after = applyOrdinaryMove(board, step(6, 1, 7, 2));

    ASSERT_TRUE(after.pieceAt({ 7, 2 }).has_value());
    EXPECT_EQ(*after.pieceAt({ 7, 2 }), king(Side::Black));
}

}  // namespace
}  // namespace checkers
