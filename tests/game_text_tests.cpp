#include <gtest/gtest.h>

#include "game/game.h"
#include "ui/game_text.h"

namespace checkers {
namespace {

Move makeMove(std::vector<Square> path, std::vector<Piece> captured = {}) {
    Move move;
    move.from = path.front();
    move.landings.assign(path.begin() + 1, path.end());
    move.captured = std::move(captured);
    return move;
}

TEST(GameTextTest, NamesEachDifficulty) {
    EXPECT_STREQ(difficultyName(Difficulty::Easy), "Easy");
    EXPECT_STREQ(difficultyName(Difficulty::Medium), "Medium");
    EXPECT_STREQ(difficultyName(Difficulty::Hard), "Hard");
}

TEST(GameTextTest, DescribesEachEndReason) {
    EXPECT_EQ(describeEndReason(Game()), "");

    Board board;
    board.setPiece({ 2, 1 }, Piece{ Side::Black, PieceType::Man });
    EXPECT_EQ(describeEndReason(Game(board, Side::Black)), "Red has no pieces left");

    Board blocked;
    blocked.setPiece({ 7, 0 }, Piece{ Side::Red, PieceType::Man });
    blocked.setPiece({ 6, 1 }, Piece{ Side::Black, PieceType::Man });
    blocked.setPiece({ 5, 2 }, Piece{ Side::Black, PieceType::Man });
    EXPECT_EQ(describeEndReason(Game(blocked, Side::Red)), "Red has no legal moves");

    Board kings;
    kings.setPiece({ 0, 1 }, Piece{ Side::Black, PieceType::King });
    kings.setPiece({ 7, 0 }, Piece{ Side::Red, PieceType::King });
    EXPECT_EQ(describeEndReason(Game(kings, Side::Black, 80)),
              "40 moves each without a capture or crowning");
}

TEST(GameTextTest, NamesTheSides) {
    EXPECT_STREQ(sideName(Side::Black), "Black");
    EXPECT_STREQ(sideName(Side::Red), "Red");
}

TEST(GameTextTest, SquareNumbersRunOneToThirtyTwoFromBlacksSide) {
    EXPECT_EQ(squareNumber({ 0, 1 }), 1);
    EXPECT_EQ(squareNumber({ 0, 7 }), 4);
    EXPECT_EQ(squareNumber({ 1, 0 }), 5);
    EXPECT_EQ(squareNumber({ 3, 2 }), 14);
    EXPECT_EQ(squareNumber({ 7, 6 }), 32);

    int playable = 0;
    for (int row = 0; row < kBoardSize; ++row) {
        for (int col = 0; col < kBoardSize; ++col) {
            const int number = squareNumber({ row, col });
            if (isPlayableSquare({ row, col })) {
                ++playable;
                EXPECT_GE(number, 1);
                EXPECT_LE(number, 32);
            } else {
                EXPECT_EQ(number, 0);
            }
        }
    }
    EXPECT_EQ(playable, 32);
}

TEST(GameTextTest, DescribesOrdinaryCaptureAndMultiJumpMoves) {
    const Piece red{ Side::Red, PieceType::Man };
    EXPECT_EQ(describeMove(makeMove({ { 2, 1 }, { 3, 2 } })), "9-14");
    EXPECT_EQ(describeMove(makeMove({ { 3, 2 }, { 5, 4 } }, { red })), "14x23");
    EXPECT_EQ(describeMove(makeMove({ { 2, 1 }, { 4, 3 }, { 6, 5 } }, { red, red })), "9x18x27");
}

TEST(GameTextTest, CountsPiecesCapturedFromTheBoard) {
    Board board = Board::startingPosition();
    EXPECT_EQ(piecesCapturedBy(board, Side::Black), 0);
    EXPECT_EQ(piecesCapturedBy(board, Side::Red), 0);

    board.clearSquare({ 5, 0 });
    board.clearSquare({ 5, 2 });
    board.clearSquare({ 0, 1 });
    EXPECT_EQ(piecesCapturedBy(board, Side::Black), 2);
    EXPECT_EQ(piecesCapturedBy(board, Side::Red), 1);
}

}  // namespace
}  // namespace checkers
