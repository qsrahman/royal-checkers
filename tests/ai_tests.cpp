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
    // Some of Red's replies leave Black a capture to make, which the search plays out instead
    // of stopping at the horizon, so there are more positions than the plain tree has.
    EXPECT_GT(searchMinimax(start, 2).nodes, 1 + 7 + 7 * 7);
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

TEST(EvaluatePositionalTest, TheSearchHorizonScoresLikeThePublicEvaluator) {
    // At depth 1 every leaf is a quiet position with Red to move, scored by the search from the
    // legal turns it already has; that must equal the stand-alone evaluator.
    const TurnState start{ Board::startingPosition(), Side::Black, 0 };
    int expected = -kWinScore;
    for (const Move& move : generateLegalMoves(start.board, start.sideToMove)) {
        const TurnState child = applyTurn(start, move);
        expected = std::max(expected, -evaluatePositional(child.board, child.sideToMove));
    }
    EXPECT_EQ(searchAlphaBeta(start, 1, Evaluation::Positional).score, expected);
    EXPECT_EQ(searchMinimax(start, 1, Evaluation::Positional).score, expected);
}

TEST(EvaluateTest, SelectsTheRequestedEvaluation) {
    const Board board = positionAfter(10).board;
    EXPECT_EQ(evaluate(board, Side::Black, Evaluation::Material),
              evaluateMaterial(board, Side::Black));
    EXPECT_EQ(evaluate(board, Side::Red, Evaluation::Positional),
              evaluatePositional(board, Side::Red));
}

constexpr Difficulty kAllDifficulties[] = { Difficulty::Easy, Difficulty::Medium,
                                            Difficulty::Hard };

TEST(DifficultyTest, LevelsDifferInEffortAndHardIsTheStrongestEvaluator) {
    const DifficultySettings easy = settingsFor(Difficulty::Easy);
    const DifficultySettings medium = settingsFor(Difficulty::Medium);
    const DifficultySettings hard = settingsFor(Difficulty::Hard);

    EXPECT_LT(easy.nodeBudget, medium.nodeBudget);
    EXPECT_LT(medium.nodeBudget, hard.nodeBudget);
    EXPECT_LT(easy.maxDepth, medium.maxDepth);
    EXPECT_LE(medium.maxDepth, hard.maxDepth);
    EXPECT_EQ(easy.evaluation, Evaluation::Material);
    EXPECT_EQ(medium.evaluation, Evaluation::Material);
    EXPECT_EQ(hard.evaluation, Evaluation::Positional);
}

TEST(SearchBestMoveTest, EveryLevelReturnsALegalMoveWithinItsBudget) {
    // Hard spends its whole budget on most positions, which is slow in a debug build, so it is
    // only tried on the starting position.
    const std::vector<TurnState> positions = samplePositions();
    for (std::size_t index = 0; index < positions.size(); ++index) {
        const TurnState& position = positions[index];
        for (const Difficulty difficulty : kAllDifficulties) {
            if (difficulty == Difficulty::Hard && index >= 1) {
                continue;
            }
            const DifficultySettings settings = settingsFor(difficulty);
            const SearchResult result = searchBestMove(position, settings);
            ASSERT_TRUE(result.bestMove.has_value());
            EXPECT_TRUE(isLegal(position, *result.bestMove));
            EXPECT_GE(result.depth, 1);
            EXPECT_LE(result.depth, settings.maxDepth);
            EXPECT_LE(result.nodes, settings.nodeBudget);
        }
    }
}

TEST(SearchBestMoveTest, SameInputAlwaysGivesTheSameResultAndLeavesItUnchanged) {
    const TurnState start = positionAfter(12);
    const TurnState copy = start;
    for (const Difficulty difficulty : { Difficulty::Easy, Difficulty::Medium }) {
        const SearchResult first = searchBestMove(start, difficulty);
        const SearchResult second = searchBestMove(start, difficulty);
        ASSERT_TRUE(first.bestMove.has_value());
        EXPECT_EQ(*first.bestMove, *second.bestMove);
        EXPECT_EQ(first.score, second.score);
        EXPECT_EQ(first.nodes, second.nodes);
        EXPECT_EQ(first.depth, second.depth);
    }
    EXPECT_EQ(start.board, copy.board);
    EXPECT_EQ(start.sideToMove, copy.sideToMove);
}

TEST(SearchBestMoveTest, ALargerBudgetSearchesDeeperAndAFixedDepthMatchesAlphaBeta) {
    const TurnState start = positionAfter(12);
    const DifficultySettings small{ Evaluation::Material, 12, 300 };
    const DifficultySettings large{ Evaluation::Material, 12, 30000 };

    const SearchResult shallow = searchBestMove(start, small);
    const SearchResult deep = searchBestMove(start, large);
    EXPECT_LT(shallow.depth, deep.depth);
    EXPECT_LE(shallow.nodes, small.nodeBudget);

    // The result is that of the last completed iteration, however the budget ended.
    for (const SearchResult& result : { shallow, deep }) {
        ASSERT_TRUE(result.bestMove.has_value());
        EXPECT_EQ(result.score, searchAlphaBeta(start, result.depth).score);
    }
}

TEST(SearchBestMoveTest, StopsAtTheDepthLimitWhenTheBudgetIsAmple) {
    const TurnState start = positionAfter(12);
    const DifficultySettings settings{ Evaluation::Positional, 4, 1000000 };
    const SearchResult result = searchBestMove(start, settings);
    EXPECT_EQ(result.depth, 4);
    EXPECT_EQ(result.score, searchAlphaBeta(start, 4, Evaluation::Positional).score);
}

TEST(SearchBestMoveTest, AlwaysFinishesTheFirstIterationEvenWithATinyBudget) {
    const TurnState start{ Board::startingPosition(), Side::Black, 0 };
    const SearchResult result =
        searchBestMove(start, DifficultySettings{ Evaluation::Material, 6, 1 });
    ASSERT_TRUE(result.bestMove.has_value());
    EXPECT_TRUE(isLegal(start, *result.bestMove));
    EXPECT_EQ(result.depth, 1);
}

TEST(SearchBestMoveTest, StopsDeepeningOnceTheGameIsDecidedAndFindsTheWin) {
    Board board;
    board.setPiece(at(2, 1), man(Side::Black));
    board.setPiece(at(3, 2), man(Side::Red));
    const SearchResult result =
        searchBestMove(TurnState{ board, Side::Black, 0 }, Difficulty::Hard);
    ASSERT_TRUE(result.bestMove.has_value());
    EXPECT_EQ(result.score, kWinScore - 1);
    EXPECT_EQ(result.depth, 1);
}

TEST(SearchBestMoveTest, ReportsNoMoveForAFinishedGame) {
    Board board;
    board.setPiece(at(2, 1), man(Side::Black));
    const SearchResult result =
        searchBestMove(TurnState{ board, Side::Black, 0 }, Difficulty::Easy);
    EXPECT_FALSE(result.bestMove.has_value());
    EXPECT_EQ(result.score, kWinScore);
    EXPECT_EQ(result.nodes, 1);
}

// Two kings (Black) against one (Red), far apart. Black's king on (0,1) and Red's on (7,6)
// each step out and back, so the start position recurs every four plies.
Board shuffleBoard() {
    Board board;
    board.setPiece(at(0, 1), king(Side::Black));
    board.setPiece(at(3, 4), king(Side::Black));
    board.setPiece(at(7, 6), king(Side::Red));
    return board;
}

Move step(Square from, Square to) {
    Move move;
    move.from = from;
    move.landings = { to };
    return move;
}

// Plays the first `plies` plies of the shuffle, starting with `first`'s side to move.
Game shuffledGame(Side first, int plies) {
    Game game(shuffleBoard(), first);
    const Move blackOut = step(at(0, 1), at(1, 0));
    const Move blackBack = step(at(1, 0), at(0, 1));
    const Move redOut = step(at(7, 6), at(6, 7));
    const Move redBack = step(at(6, 7), at(7, 6));
    const Move blackCycle[] = { blackOut, blackBack };
    const Move redCycle[] = { redOut, redBack };
    int blackPlies = 0;
    int redPlies = 0;
    Side side = first;
    for (int i = 0; i < plies; ++i) {
        const Move& move =
            side == Side::Black ? blackCycle[blackPlies++ % 2] : redCycle[redPlies++ % 2];
        EXPECT_TRUE(game.playMove(move));
        side = side == Side::Black ? Side::Red : Side::Black;
    }
    return game;
}

// Whether playing `move` would end the game as a draw.
bool drawsTheGame(const Game& game, const Move& move) {
    Game copy = game;
    return copy.playMove(move) && copy.status() == GameStatus::Draw;
}

TEST(SearchRepetitionTest, TheSideAheadAvoidsAMoveThatRepeatsThePositionForTheThirdTime) {
    // Red, Black, Red, Black return to the start (2nd occurrence); three more plies later
    // Black's move back to (0,1) would be the 3rd.
    const Game game = shuffledGame(Side::Red, 7);
    ASSERT_EQ(game.sideToMove(), Side::Black);
    const Move repeating = step(at(1, 0), at(0, 1));
    ASSERT_TRUE(drawsTheGame(game, repeating));

    for (const Evaluation evaluation : { Evaluation::Material, Evaluation::Positional }) {
        const SearchResult result =
            searchAlphaBeta(game.turnState(), 4, evaluation, game.earlierPositions());
        ASSERT_TRUE(result.bestMove.has_value());
        EXPECT_FALSE(drawsTheGame(game, *result.bestMove));
        EXPECT_GT(result.score, 0);
    }
    const SearchResult played =
        searchBestMove(game.turnState(), Difficulty::Medium, game.earlierPositions());
    ASSERT_TRUE(played.bestMove.has_value());
    EXPECT_FALSE(drawsTheGame(game, *played.bestMove));
}

TEST(SearchRepetitionTest, TheSideBehindTakesTheDrawByRepetition) {
    const Game game = shuffledGame(Side::Black, 7);
    ASSERT_EQ(game.sideToMove(), Side::Red);
    const Move repeating = step(at(6, 7), at(7, 6));
    ASSERT_TRUE(drawsTheGame(game, repeating));

    const SearchResult result =
        searchAlphaBeta(game.turnState(), 4, Evaluation::Material, game.earlierPositions());
    ASSERT_TRUE(result.bestMove.has_value());
    EXPECT_TRUE(drawsTheGame(game, *result.bestMove));
    EXPECT_EQ(result.score, 0);  // a draw, instead of being a king down
}

TEST(SearchRepetitionTest, WithoutTheGamesHistoryTheRepeatLooksLikeAnOrdinaryMove) {
    const Game game = shuffledGame(Side::Black, 7);
    const SearchResult blind = searchAlphaBeta(game.turnState(), 4, Evaluation::Material);
    EXPECT_LT(blind.score, 0);  // Red is a king down and cannot see the draw it has
}

TEST(SearchRepetitionTest, PrunedAndPlainSearchAgreeWhenRepetitionMatters) {
    for (const Side first : { Side::Black, Side::Red }) {
        for (const int plies : { 0, 3, 5, 7 }) {
            const Game game = shuffledGame(first, plies);
            for (int depth = 1; depth <= 6; ++depth) {
                const SearchResult plain = searchMinimax(
                    game.turnState(), depth, Evaluation::Material, game.earlierPositions());
                const SearchResult pruned = searchAlphaBeta(
                    game.turnState(), depth, Evaluation::Material, game.earlierPositions());
                EXPECT_EQ(pruned.score, plain.score) << plies << " plies, depth " << depth;
            }
        }
    }
}

TEST(SearchRepetitionTest, ARepetitionWithinTheSearchedLineAloneIsNotYetADraw) {
    // Starting fresh, the start position has occurred once; going out and back twice inside the
    // search would need depth 8 to make a third occurrence, so depth 4 sees nothing special.
    const Game game = shuffledGame(Side::Black, 0);
    EXPECT_GT(searchAlphaBeta(game.turnState(), 4, Evaluation::Material).score, 0);
}

TEST(SearchHorizonTest, AHangingPieceOnTheLastTurnIsNotMissed) {
    // Black's only man must step to (4,1) or (4,3); Red has a man ready to jump either square.
    Board board;
    board.setPiece(at(3, 2), man(Side::Black));
    board.setPiece(at(5, 0), man(Side::Red));
    board.setPiece(at(5, 4), man(Side::Red));
    const TurnState state{ board, Side::Black, 0 };

    // At depth 1 the search ends with Red to move and a capture pending. Stopping there would
    // score both moves as a man down; playing the capture out shows the game is lost.
    EXPECT_EQ(searchAlphaBeta(state, 1).score, -(kWinScore - 2));
    EXPECT_EQ(searchMinimax(state, 1).score, -(kWinScore - 2));
}

TEST(SearchHorizonTest, TheSafeMoveIsChosenOverTheHangingOne) {
    Board board;
    board.setPiece(at(3, 2), man(Side::Black));
    board.setPiece(at(5, 4), man(Side::Red));
    const TurnState state{ board, Side::Black, 0 };

    for (const int depth : { 1, 2, 3 }) {
        const SearchResult result = searchAlphaBeta(state, depth);
        ASSERT_TRUE(result.bestMove.has_value());
        EXPECT_EQ(result.bestMove->landings.front(), at(4, 1)) << "depth " << depth;
        EXPECT_EQ(result.score, 0);
    }
}

TEST(SearchHorizonTest, CaptureExtensionIsBoundedAndCountedInTheNodes) {
    // A forced exchange chain: every Red reply to a Black move is a capture.
    Board board;
    board.setPiece(at(3, 2), man(Side::Black));
    board.setPiece(at(5, 4), man(Side::Red));
    board.setPiece(at(7, 6), man(Side::Red));
    board.setPiece(at(0, 1), man(Side::Black));
    const TurnState state{ board, Side::Black, 0 };

    const SearchResult shallow = searchAlphaBeta(state, 1);
    EXPECT_GE(shallow.nodes, 3);
    EXPECT_LT(shallow.nodes, 100);
}

}  // namespace
}  // namespace checkers
