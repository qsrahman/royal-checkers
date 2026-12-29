#include <gtest/gtest.h>

#include <algorithm>
#include <utility>
#include <vector>

#include "ai/ai.h"

namespace checkers {
namespace {

Square at(int row, int col) {
    return Square{ row, col };
}

Piece man(Side side) {
    return Piece{ side, PieceType::Man };
}

Piece king(Side side) {
    return Piece{ side, PieceType::King };
}

bool isLegal(const TurnState& state, const Move& move) {
    const std::vector<Move> legal = generateLegalMoves(state.board, state.sideToMove);
    return std::find(legal.begin(), legal.end(), move) != legal.end();
}

TEST(EvaluateMaterialTest, StartingPositionIsBalanced) {
    const Board board = Board::startingPosition();
    EXPECT_EQ(evaluateMaterial(board, Side::Black), 0);
    EXPECT_EQ(evaluateMaterial(board, Side::Red), 0);
}

TEST(EvaluateMaterialTest, KingsAreWorthMoreThanMenAndSignFollowsPerspective) {
    Board board;
    board.setPiece(at(0, 1), king(Side::Black));
    board.setPiece(at(7, 0), man(Side::Red));
    EXPECT_EQ(evaluateMaterial(board, Side::Black), kKingValue - kManValue);
    EXPECT_EQ(evaluateMaterial(board, Side::Red), kManValue - kKingValue);
    EXPECT_GT(kKingValue, kManValue);
}

TEST(SearchMinimaxTest, ReturnsALegalMoveFromTheStartingPositionAtEveryDepth) {
    const TurnState start{ Board::startingPosition(), Side::Black, 0 };
    for (int depth = 1; depth <= 4; ++depth) {
        const SearchResult result = searchMinimax(start, depth);
        ASSERT_TRUE(result.bestMove.has_value()) << "depth " << depth;
        EXPECT_TRUE(isLegal(start, *result.bestMove)) << "depth " << depth;
    }
}

TEST(SearchMinimaxTest, PlaysTheOnlyLegalMove) {
    Board board;
    board.setPiece(at(3, 2), man(Side::Black));
    board.setPiece(at(4, 3), man(Side::Red));
    board.setPiece(at(0, 7), man(Side::Red));
    const TurnState state{ board, Side::Black, 0 };

    const std::vector<Move> legal = generateLegalMoves(board, Side::Black);
    ASSERT_EQ(legal.size(), 1u);
    const SearchResult result = searchMinimax(state, 3);
    ASSERT_TRUE(result.bestMove.has_value());
    EXPECT_EQ(*result.bestMove, legal.front());
}

TEST(SearchMinimaxTest, PrefersTheMultiJumpThatWinsMoreMaterial) {
    Board board;
    // A double jump for the man at (2,1), or a single jump for the man at (2,5).
    board.setPiece(at(2, 1), man(Side::Black));
    board.setPiece(at(3, 2), man(Side::Red));
    board.setPiece(at(5, 4), man(Side::Red));
    board.setPiece(at(2, 5), man(Side::Black));
    board.setPiece(at(3, 6), man(Side::Red));
    const TurnState state{ board, Side::Black, 0 };

    const SearchResult result = searchMinimax(state, 1);
    ASSERT_TRUE(result.bestMove.has_value());
    EXPECT_EQ(result.bestMove->captured.size(), 2u);
    EXPECT_EQ(result.bestMove->from, at(2, 1));
}

TEST(SearchMinimaxTest, FindsAnImmediateWinAndScoresItBySpeed) {
    Board board;
    board.setPiece(at(2, 1), man(Side::Black));
    board.setPiece(at(3, 2), man(Side::Red));
    const TurnState state{ board, Side::Black, 0 };

    const SearchResult result = searchMinimax(state, 3);
    ASSERT_TRUE(result.bestMove.has_value());
    EXPECT_EQ(result.bestMove->captured.size(), 1u);
    // The win comes after one turn, so it scores kWinScore minus one ply.
    EXPECT_EQ(result.score, kWinScore - 1);
}

TEST(SearchMinimaxTest, AvoidsAMoveThatLosesImmediately) {
    // Stepping to (3,2) lets Red jump Black's last piece; stepping to (3,0) is safe.
    Board board;
    board.setPiece(at(2, 1), man(Side::Black));
    board.setPiece(at(4, 3), man(Side::Red));
    const TurnState state{ board, Side::Black, 0 };

    const SearchResult result = searchMinimax(state, 2);
    ASSERT_TRUE(result.bestMove.has_value());
    EXPECT_EQ(*result.bestMove, (Move{ at(2, 1), { at(3, 0) }, {}, false }));
    EXPECT_GT(result.score, -kWinScore / 2);
}

TEST(SearchMinimaxTest, ScoresADrawAsZeroEvenWhenAheadOnMaterial) {
    Board board;
    board.setPiece(at(0, 1), king(Side::Black));
    board.setPiece(at(0, 3), king(Side::Black));
    board.setPiece(at(7, 0), king(Side::Red));

    // One more quiet move reaches 80 plies without progress, which is a draw.
    EXPECT_EQ(searchMinimax(TurnState{ board, Side::Black, 79 }, 1).score, 0);
    EXPECT_GT(searchMinimax(TurnState{ board, Side::Black, 0 }, 1).score, 0);
}

TEST(SearchMinimaxTest, ReportsNoMoveForAFinishedGame) {
    Board board;
    board.setPiece(at(2, 1), man(Side::Black));
    const TurnState state{ board, Side::Black, 0 };

    const SearchResult result = searchMinimax(state, 3);
    EXPECT_FALSE(result.bestMove.has_value());
    EXPECT_EQ(result.score, kWinScore);
    EXPECT_EQ(result.nodes, 1);
}

TEST(SearchMinimaxTest, DoesNotModifyItsInputAndIsDeterministic) {
    const TurnState start{ Board::startingPosition(), Side::Black, 0 };
    const TurnState copy = start;

    const SearchResult first = searchMinimax(start, 4);
    const SearchResult second = searchMinimax(start, 4);

    EXPECT_EQ(start.board, copy.board);
    EXPECT_EQ(start.sideToMove, copy.sideToMove);
    EXPECT_EQ(start.noProgressPlies, copy.noProgressPlies);
    ASSERT_TRUE(first.bestMove.has_value());
    EXPECT_EQ(*first.bestMove, *second.bestMove);
    EXPECT_EQ(first.score, second.score);
    EXPECT_EQ(first.nodes, second.nodes);
}

TEST(SearchMinimaxTest, SearchEffortGrowsWithDepthAndMatchesTheGameTree) {
    const TurnState start{ Board::startingPosition(), Side::Black, 0 };
    // Opening branching is 7 for Black, then 7 for Red; every leaf is visited without pruning.
    EXPECT_EQ(searchMinimax(start, 1).nodes, 1 + 7);
    EXPECT_EQ(searchMinimax(start, 2).nodes, 1 + 7 + 7 * 7);
    EXPECT_GT(searchMinimax(start, 4).nodes, searchMinimax(start, 3).nodes);
}

}  // namespace
}  // namespace checkers
