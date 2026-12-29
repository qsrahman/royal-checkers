#include <gtest/gtest.h>

#include <utility>
#include <vector>

#include "ui/move_selector.h"

namespace checkers {
namespace {

Square at(int row, int col) {
    return Square{ row, col };
}

Piece man(Side side) {
    return Piece{ side, PieceType::Man };
}

Move makeMove(std::vector<Square> path, std::vector<Piece> captured = {}) {
    Move move;
    move.from = path.front();
    move.landings.assign(path.begin() + 1, path.end());
    move.captured = std::move(captured);
    return move;
}

using Outcome = MoveSelector::Outcome;

TEST(MoveSelectorTest, OrdinaryMoveIsSelectThenDestination) {
    Game game;
    MoveSelector selector;

    EXPECT_EQ(selector.click(game, at(2, 1)), Outcome::Selected);
    const BoardHighlights highlights = selector.highlights(game);
    ASSERT_TRUE(highlights.selected.has_value());
    EXPECT_EQ(*highlights.selected, at(2, 1));
    EXPECT_EQ(highlights.destinations, (std::vector<Square>{ at(3, 0), at(3, 2) }));
    EXPECT_FALSE(highlights.destinationsAreCaptures);

    EXPECT_EQ(selector.click(game, at(3, 2)), Outcome::Completed);
    EXPECT_EQ(selector.completedMove(), makeMove({ at(2, 1), at(3, 2) }));
    EXPECT_TRUE(game.isLegalMove(selector.completedMove()));
    EXPECT_FALSE(selector.highlights(game).selected.has_value());
}

TEST(MoveSelectorTest, SwitchesDeselectsAndIgnoresInvalidClicks) {
    const Game game;
    MoveSelector selector;

    // Empty square, opponent piece, and a Black piece with no legal move (back row is blocked).
    EXPECT_EQ(selector.click(game, at(4, 1)), Outcome::Ignored);
    EXPECT_EQ(selector.click(game, at(5, 0)), Outcome::Ignored);
    EXPECT_EQ(selector.click(game, at(0, 1)), Outcome::Ignored);
    EXPECT_FALSE(selector.highlights(game).selected.has_value());

    EXPECT_EQ(selector.click(game, at(2, 1)), Outcome::Selected);
    EXPECT_EQ(selector.click(game, at(2, 3)), Outcome::Selected);
    EXPECT_EQ(*selector.highlights(game).selected, at(2, 3));
    EXPECT_EQ(selector.click(game, at(4, 5)), Outcome::Ignored);
    EXPECT_EQ(*selector.highlights(game).selected, at(2, 3));
    EXPECT_EQ(selector.click(game, at(2, 3)), Outcome::Deselected);
    EXPECT_FALSE(selector.highlights(game).selected.has_value());
}

TEST(MoveSelectorTest, MandatoryCaptureOnlyAllowsCapturingPieces) {
    Board board;
    board.setPiece(at(3, 2), man(Side::Black));
    board.setPiece(at(4, 3), man(Side::Red));
    board.setPiece(at(0, 1), man(Side::Black));
    const Game game(board, Side::Black);
    MoveSelector selector;

    EXPECT_EQ(selector.highlights(game).mustCapture, (std::vector<Square>{ at(3, 2) }));
    EXPECT_EQ(selector.click(game, at(0, 1)), Outcome::Ignored);

    EXPECT_EQ(selector.click(game, at(3, 2)), Outcome::Selected);
    const BoardHighlights highlights = selector.highlights(game);
    EXPECT_EQ(highlights.destinations, (std::vector<Square>{ at(5, 4) }));
    EXPECT_TRUE(highlights.destinationsAreCaptures);
    EXPECT_TRUE(highlights.mustCapture.empty());

    // An ordinary step is not a destination while a capture is available.
    EXPECT_EQ(selector.click(game, at(4, 1)), Outcome::Ignored);
    EXPECT_EQ(selector.click(game, at(5, 4)), Outcome::Completed);
    EXPECT_EQ(selector.completedMove(), makeMove({ at(3, 2), at(5, 4) }, { man(Side::Red) }));
}

TEST(MoveSelectorTest, MultiJumpContinuesWithTheSamePieceAndCannotBeAbandoned) {
    Board board;
    board.setPiece(at(2, 1), man(Side::Black));
    board.setPiece(at(3, 2), man(Side::Red));
    board.setPiece(at(5, 4), man(Side::Red));
    board.setPiece(at(0, 5), man(Side::Black));
    const Game game(board, Side::Black);
    MoveSelector selector;

    ASSERT_EQ(selector.click(game, at(2, 1)), Outcome::Selected);
    EXPECT_EQ(selector.click(game, at(4, 3)), Outcome::Advanced);
    EXPECT_TRUE(selector.isMidJump());

    const BoardHighlights highlights = selector.highlights(game);
    EXPECT_EQ(*highlights.selected, at(4, 3));
    EXPECT_EQ(highlights.destinations, (std::vector<Square>{ at(6, 5) }));
    EXPECT_TRUE(highlights.destinationsAreCaptures);

    const Board shown = selector.displayBoard(game);
    EXPECT_FALSE(shown.pieceAt(at(2, 1)).has_value());
    EXPECT_FALSE(shown.pieceAt(at(3, 2)).has_value());
    EXPECT_EQ(shown.pieceAt(at(4, 3)), man(Side::Black));
    EXPECT_EQ(shown.pieceAt(at(5, 4)), man(Side::Red));
    EXPECT_EQ(game.board().pieceAt(at(3, 2)), man(Side::Red));

    // Neither deselecting, restarting from the origin, nor picking another piece is allowed.
    EXPECT_EQ(selector.click(game, at(4, 3)), Outcome::Ignored);
    EXPECT_EQ(selector.click(game, at(2, 1)), Outcome::Ignored);
    EXPECT_EQ(selector.click(game, at(0, 5)), Outcome::Ignored);
    EXPECT_TRUE(selector.isMidJump());

    EXPECT_EQ(selector.click(game, at(6, 5)), Outcome::Completed);
    EXPECT_EQ(selector.completedMove(),
              makeMove({ at(2, 1), at(4, 3), at(6, 5) }, { man(Side::Red), man(Side::Red) }));
    EXPECT_FALSE(selector.isMidJump());
    EXPECT_EQ(selector.displayBoard(game), game.board());
}

TEST(MoveSelectorTest, BranchingJumpOffersEachFirstLanding) {
    Board board;
    board.setPiece(at(2, 3), man(Side::Black));
    board.setPiece(at(3, 2), man(Side::Red));
    board.setPiece(at(3, 4), man(Side::Red));
    const Game game(board, Side::Black);
    MoveSelector selector;

    ASSERT_EQ(selector.click(game, at(2, 3)), Outcome::Selected);
    EXPECT_EQ(selector.highlights(game).destinations, (std::vector<Square>{ at(4, 1), at(4, 5) }));
    EXPECT_EQ(selector.click(game, at(4, 5)), Outcome::Completed);
    EXPECT_EQ(selector.completedMove(), makeMove({ at(2, 3), at(4, 5) }, { man(Side::Red) }));
}

TEST(MoveSelectorTest, StaleSelectionIsDroppedWhenThePositionChanges) {
    const Game start;
    MoveSelector selector;
    ASSERT_EQ(selector.click(start, at(2, 1)), Outcome::Selected);

    Board board;
    board.setPiece(at(0, 1), man(Side::Black));
    board.setPiece(at(7, 2), man(Side::Red));
    const Game other(board, Side::Black);
    EXPECT_FALSE(selector.highlights(other).selected.has_value());
    EXPECT_EQ(selector.click(other, at(2, 1)), Outcome::Ignored);
    EXPECT_EQ(selector.click(other, at(0, 1)), Outcome::Selected);
}

TEST(MoveSelectorTest, IsActionableMatchesWhatAClickWouldDo) {
    const Game game;
    MoveSelector selector;

    EXPECT_TRUE(selector.isActionable(game, at(2, 1)));
    EXPECT_FALSE(selector.isActionable(game, at(0, 1)));  // blocked piece
    EXPECT_FALSE(selector.isActionable(game, at(5, 0)));  // opponent piece
    EXPECT_FALSE(selector.isActionable(game, at(3, 0)));  // empty, nothing selected

    ASSERT_EQ(selector.click(game, at(2, 1)), Outcome::Selected);
    EXPECT_TRUE(selector.isActionable(game, at(3, 0)));  // destination
    EXPECT_TRUE(selector.isActionable(game, at(2, 1)));  // deselect
    EXPECT_TRUE(selector.isActionable(game, at(2, 3)));  // switch piece
    EXPECT_FALSE(selector.isActionable(game, at(4, 5)));
}

TEST(MoveSelectorTest, MidJumpOnlyTheNextLandingIsActionable) {
    Board board;
    board.setPiece(at(2, 1), man(Side::Black));
    board.setPiece(at(3, 2), man(Side::Red));
    board.setPiece(at(5, 4), man(Side::Red));
    board.setPiece(at(0, 5), man(Side::Black));
    const Game game(board, Side::Black);
    MoveSelector selector;
    selector.click(game, at(2, 1));
    selector.click(game, at(4, 3));

    EXPECT_TRUE(selector.isActionable(game, at(6, 5)));
    EXPECT_FALSE(selector.isActionable(game, at(4, 3)));
    EXPECT_FALSE(selector.isActionable(game, at(0, 5)));
}

TEST(MoveSelectorTest, HighlightsIncludeTheLastTurnsSquares) {
    Game game;
    MoveSelector selector;
    EXPECT_TRUE(selector.highlights(game).lastMove.empty());

    ASSERT_TRUE(game.playMove(makeMove({ at(2, 1), at(3, 2) })));
    EXPECT_EQ(selector.highlights(game).lastMove, (std::vector<Square>{ at(2, 1), at(3, 2) }));
}

TEST(MoveSelectorTest, FinishedGameAcceptsNoClicks) {
    Board board;
    board.setPiece(at(2, 1), man(Side::Black));
    const Game game(board, Side::Black);
    ASSERT_NE(game.status(), GameStatus::Ongoing);

    MoveSelector selector;
    EXPECT_EQ(selector.click(game, at(2, 1)), Outcome::Ignored);
    EXPECT_TRUE(selector.highlights(game).mustCapture.empty());
}

TEST(MoveSelectorTest, ResetClearsSelectionAndMultiJump) {
    Board board;
    board.setPiece(at(2, 1), man(Side::Black));
    board.setPiece(at(3, 2), man(Side::Red));
    board.setPiece(at(5, 4), man(Side::Red));
    const Game game(board, Side::Black);
    MoveSelector selector;

    selector.click(game, at(2, 1));
    selector.click(game, at(4, 3));
    ASSERT_TRUE(selector.isMidJump());
    selector.reset();
    EXPECT_FALSE(selector.isMidJump());
    EXPECT_FALSE(selector.highlights(game).selected.has_value());
    EXPECT_EQ(selector.displayBoard(game), game.board());
}

}  // namespace
}  // namespace checkers
