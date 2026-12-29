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

// A deterministic position reached by playing `plies` turns, choosing varied (not just first)
// moves so that captures, kings and crowded middlegames show up. Stops early if the game ends.
TurnState positionAfter(int plies) {
    Game game;
    for (int i = 0; i < plies && game.status() == GameStatus::Ongoing; ++i) {
        const std::vector<Move>& legal = game.legalMoves();
        game.playMove(legal[static_cast<std::size_t>(i * 3 + 1) % legal.size()]);
    }
    return game.turnState();
}

std::vector<TurnState> samplePositions() {
    std::vector<TurnState> positions;
    for (const int plies : { 0, 3, 6, 10, 14, 18, 24, 30, 40 }) {
        positions.push_back(positionAfter(plies));
    }

    Board jumps;
    jumps.setPiece(at(2, 1), man(Side::Black));
    jumps.setPiece(at(3, 2), man(Side::Red));
    jumps.setPiece(at(5, 4), man(Side::Red));
    jumps.setPiece(at(2, 5), man(Side::Black));
    jumps.setPiece(at(3, 6), man(Side::Red));
    jumps.setPiece(at(7, 6), man(Side::Red));
    positions.push_back(TurnState{ jumps, Side::Black, 0 });

    Board kings;
    kings.setPiece(at(3, 2), king(Side::Black));
    kings.setPiece(at(4, 3), man(Side::Red));
    kings.setPiece(at(4, 5), man(Side::Red));
    kings.setPiece(at(6, 1), man(Side::Black));
    kings.setPiece(at(7, 4), king(Side::Red));
    positions.push_back(TurnState{ kings, Side::Black, 20 });
    positions.push_back(TurnState{ kings, Side::Red, 0 });
    return positions;
}

TEST(SearchAlphaBetaTest, ScoresExactlyLikeMinimaxForBothEvaluations) {
    for (const TurnState& position : samplePositions()) {
        for (const Evaluation evaluation : { Evaluation::Material, Evaluation::Positional }) {
            for (int depth = 1; depth <= 4; ++depth) {
                const SearchResult reference = searchMinimax(position, depth, evaluation);
                const SearchResult pruned = searchAlphaBeta(position, depth, evaluation);
                EXPECT_EQ(pruned.score, reference.score) << "depth " << depth;
                EXPECT_EQ(pruned.bestMove.has_value(), reference.bestMove.has_value());
                EXPECT_LE(pruned.nodes, reference.nodes) << "depth " << depth;
            }
        }
    }
}

TEST(SearchAlphaBetaTest, BestMoveIsLegalAndAsGoodAsMinimaxsBest) {
    for (const TurnState& position : samplePositions()) {
        for (const Evaluation evaluation : { Evaluation::Material, Evaluation::Positional }) {
            const int depth = 3;
            const SearchResult pruned = searchAlphaBeta(position, depth, evaluation);
            ASSERT_TRUE(pruned.bestMove.has_value());
            EXPECT_TRUE(isLegal(position, *pruned.bestMove));

            // Searching the chosen move on its own with plain minimax must give the same
            // score, unless it ends the game (whose ply count then differs by one).
            const TurnState child = applyTurn(position, *pruned.bestMove);
            std::vector<Move> childMoves;
            if (statusOf(child, childMoves) == GameStatus::Ongoing) {
                EXPECT_EQ(-searchMinimax(child, depth - 1, evaluation).score, pruned.score);
            }
        }
    }
}

TEST(SearchAlphaBetaTest, VisitsFarFewerPositionsThanMinimax) {
    const TurnState start{ Board::startingPosition(), Side::Black, 0 };
    const SearchResult reference = searchMinimax(start, 6);
    const SearchResult pruned = searchAlphaBeta(start, 6);
    EXPECT_EQ(pruned.score, reference.score);
    EXPECT_LT(pruned.nodes * 3, reference.nodes);
}

TEST(SearchAlphaBetaTest, FindsTheWinningCaptureAndTheBiggerMultiJump) {
    Board win;
    win.setPiece(at(2, 1), man(Side::Black));
    win.setPiece(at(3, 2), man(Side::Red));
    const SearchResult won = searchAlphaBeta(TurnState{ win, Side::Black, 0 }, 3);
    ASSERT_TRUE(won.bestMove.has_value());
    EXPECT_EQ(won.score, kWinScore - 1);

    Board jumps;
    jumps.setPiece(at(2, 1), man(Side::Black));
    jumps.setPiece(at(3, 2), man(Side::Red));
    jumps.setPiece(at(5, 4), man(Side::Red));
    jumps.setPiece(at(2, 5), man(Side::Black));
    jumps.setPiece(at(3, 6), man(Side::Red));
    const SearchResult bigger = searchAlphaBeta(TurnState{ jumps, Side::Black, 0 }, 1);
    ASSERT_TRUE(bigger.bestMove.has_value());
    EXPECT_EQ(bigger.bestMove->captured.size(), 2u);
}

TEST(SearchAlphaBetaTest, DoesNotModifyItsInputAndIsDeterministic) {
    const TurnState start = positionAfter(10);
    const TurnState copy = start;

    const SearchResult first = searchAlphaBeta(start, 5, Evaluation::Positional);
    const SearchResult second = searchAlphaBeta(start, 5, Evaluation::Positional);

    EXPECT_EQ(start.board, copy.board);
    EXPECT_EQ(start.sideToMove, copy.sideToMove);
    EXPECT_EQ(start.noProgressPlies, copy.noProgressPlies);
    ASSERT_TRUE(first.bestMove.has_value());
    EXPECT_EQ(*first.bestMove, *second.bestMove);
    EXPECT_EQ(first.score, second.score);
    EXPECT_EQ(first.nodes, second.nodes);
}

TEST(SearchAlphaBetaTest, ReportsNoMoveForAFinishedGame) {
    Board board;
    board.setPiece(at(2, 1), man(Side::Black));
    const SearchResult result = searchAlphaBeta(TurnState{ board, Side::Black, 0 }, 3);
    EXPECT_FALSE(result.bestMove.has_value());
    EXPECT_EQ(result.score, kWinScore);
    EXPECT_EQ(result.nodes, 1);
}

TEST(EvaluatePositionalTest, StartingPositionIsBalancedAndPerspectivesMirror) {
    const Board start = Board::startingPosition();
    EXPECT_EQ(evaluatePositional(start, Side::Black), 0);
    EXPECT_EQ(evaluatePositional(start, Side::Red), 0);

    for (const TurnState& position : samplePositions()) {
        EXPECT_EQ(evaluatePositional(position.board, Side::Black),
                  -evaluatePositional(position.board, Side::Red));
    }
}

TEST(EvaluatePositionalTest, MaterialStillDominates) {
    Board board;
    board.setPiece(at(0, 1), man(Side::Black));  // Black's least advanced man
    board.setPiece(at(7, 0), man(Side::Red));
    board.setPiece(at(5, 2), man(Side::Red));  // Red is well advanced but Black is a man up
    board.setPiece(at(6, 1), man(Side::Red));
    EXPECT_LT(evaluatePositional(board, Side::Black), 0);

    board.setPiece(at(2, 3), man(Side::Black));
    board.setPiece(at(2, 5), man(Side::Black));
    board.setPiece(at(2, 7), man(Side::Black));
    EXPECT_GT(evaluatePositional(board, Side::Black), 0);
}

TEST(EvaluatePositionalTest, RewardsAdvancementCrowningProximityCenterAndMobility) {
    auto manScore = [](Square black) {
        Board board;
        board.setPiece(black, man(Side::Black));
        board.setPiece(at(0, 7), man(Side::Red));  // fixed, immobile Red man
        return evaluatePositional(board, Side::Black);
    };
    EXPECT_GT(manScore(at(5, 2)), manScore(at(3, 2)));  // more advanced
    EXPECT_GT(manScore(at(6, 1)), manScore(at(5, 2)));  // one step from crowning
    EXPECT_GT(manScore(at(3, 2)), manScore(at(3, 0)));  // central and more mobile

    auto kingScore = [](Square black) {
        Board board;
        board.setPiece(black, king(Side::Black));
        board.setPiece(at(0, 1), king(Side::Red));
        return evaluatePositional(board, Side::Black);
    };
    EXPECT_GT(kingScore(at(7, 2)), kingScore(at(7, 0)));  // two moves instead of one
}

TEST(EvaluateTest, SelectsTheRequestedEvaluation) {
    const Board board = positionAfter(10).board;
    EXPECT_EQ(evaluate(board, Side::Black, Evaluation::Material),
              evaluateMaterial(board, Side::Black));
    EXPECT_EQ(evaluate(board, Side::Red, Evaluation::Positional),
              evaluatePositional(board, Side::Red));
}

}  // namespace
}  // namespace checkers
